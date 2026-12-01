#include "Engine/Core/main.h"
#include "Game/Objects/player3D.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/material.h"
#include "Engine/Resource/textureManager.h"
#include "Engine/Input/keyboard.h"
#include "Engine/Scene/world.h"
#include "Engine/Collision/boxColliderComponent.h"
#include "Game/Objects/explosion.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/texture.h"

#include "Engine/Components/sprite3DComponent.h"
#include "Engine/Components/particleEmitterComponent.h"
#include "Game/Effects/particleTemperSettings.h"
#include "Game/Systems/scoreManager.h"
#include "Engine/Audio/audioManager.h"



#include "Engine/Core/debugUtils.h"
#include "Engine/Graphics/screenFX.h"

#include <algorithm>
#include <cmath>

void Player3D::Init()
{

	m_transform = GetTransform();
	m_physics = AddComponent<PhysicsComponent>();
	m_renderer = AddComponent<MeshRendererComponent>();

	m_transform->SetPosition({ 0,0,0 });
	m_transform->SetRotation({ 0,0,0 });
	m_transform->SetScale({ 1,1,1 });

	m_physics->SetMass(1.0f);
	m_physics->SetUseGravity(true);

	auto* collider = AddComponent<BoxColliderComponent>();
	collider->SetSize({ 1.0f, 2.0f, 1.0f });
	collider->SetLayer(CollisionLayer::Player);


	
	SetState(Player3DState::Normal);

	//m_TestSE.Load("Asset/Sound/cursor_01.wav");



	//--------------------------------
	// OBJ読込
	//--------------------------------

	//共有メッシュとして読み込む（何度呼んでも読み込みは1回。シーン終了時に解放）
	auto mesh = ResourceManager::Load<Mesh>("Asset/model/player.obj");
	assert(mesh.IsValid());
	m_renderer->SetMesh(mesh);

	//--------------------------------
	// Material
	//--------------------------------

	MaterialData mat{};

	mat.color = { 1,1,1,1 };
	mat.texture = ResourceManager::Load<Texture>(L"Asset/texture/Brick.png"); 

	m_renderer->SetMaterial(mat);


	//常駐パーティクル
	auto* emitter = AddComponent<ParticleEmitterComponent>();
	emitter->Configure(ParticleTemperSettings::Rain());
	emitter->SetBillboardType(BillboardType::Full);
	emitter->Play();

	m_SmokeEmitter = AddComponent<ParticleEmitterComponent>();
	m_SmokeEmitter->Configure(ParticleTemperSettings::Smoke());
	m_SmokeEmitter->SetBillboardType( BillboardType::Full );

	//ブースト開始の衝撃波（毎回 AddComponent すると増え続けるので、1つを使い回す）
	ParticleTemper boostRing = ParticleTemperSettings::ShockWave();
	boostRing.MaxParticles = 3; //連打しても出るように
	m_BoostRingEmitter = AddComponent<ParticleEmitterComponent>();
	m_BoostRingEmitter->Configure(boostRing);
	m_BoostRingEmitter->SetBillboardType(BillboardType::Horizontal);

	//着地の輪
	m_LandingEmitter = AddComponent<ParticleEmitterComponent>();
	m_LandingEmitter->Configure(ParticleTemperSettings::LandingRing());
	m_LandingEmitter->SetBillboardType(BillboardType::Horizontal);
}

void Player3D::Uninit()
{

}

void Player3D::Update(float deltaTime)
{

	switch (m_State)
	{

		case Player3DState::Normal:
		InputMove();
		break;
	}   


	if (Keyboard_IsKeyDownTrigger(KK_ENTER))
	{
		m_Boost = !m_Boost;
		AudioManager::PlaySE(SEType::Cursor);

		if (m_Boost)
		{
			m_BoostFrameCount = 0;
			m_SmokeEmitter->Play();
			m_BoostRingEmitter->Emit(1, GetFootPosition());
			ScreenFX::Impact(0.4f); //ブースト開始の「ドン」
		}
		else
		{
			m_SmokeEmitter->Stop();
		}
	}

	if (m_Boost)
	{
		m_BoostFrameCount++;

		if (m_BoostFrameCount >= 3)
		{
			m_BoostFrameCount = 0;

			if (ScoreManager::GetScore(0) > 0)
			{
				ScoreManager::AddScore(0, -1);
			}
		}
	}


	UpdateJump(deltaTime);

	GameObject::Update(deltaTime);

	UpdateGround();
	UpdateStretch(deltaTime);
	UpdateSpeedEffect();
}


//==============================
//   ジャンプ
//==============================
namespace
{
	constexpr float JumpSpeed = 16.0f;      //飛び上がる速さ（重力 39.8 で高さ約 3.2）
	constexpr float CrouchTime = 0.08f;     //踏み込みの時間。ほんの一瞬「溜める」と気持ちよく見える
	constexpr float ImpactThreshold = 6.0f; //これより遅い着地（坂道の小さな段差など）では演出を出さない
	constexpr float ImpactMax = 20.0f;      //この速さ以上は最大の演出
}

void Player3D::UpdateJump(float deltaTime)
{
	//地面にいる時だけ、踏み込みを始められる
	if (m_IsGrounded && m_CrouchTimer < 0.0f && Keyboard_IsKeyDownTrigger(KK_SPACE))
	{
		m_CrouchTimer = 0.0f;
		m_StretchVelocity = -6.0f; //ぐっと潰れる
	}

	if (m_CrouchTimer < 0.0f)
		return;

	m_CrouchTimer += deltaTime;
	if (m_CrouchTimer < CrouchTime)
		return;

	//飛び上がる
	m_CrouchTimer = -1.0f;
	m_IsGrounded = false;

	Vector3 velocity = m_physics->GetVelocity();
	velocity.y = JumpSpeed;
	m_physics->SetVelocity(velocity);

	m_Stretch = 1.35f; //縦に伸びる
	m_StretchVelocity = 0.0f;

	m_SmokeEmitter->Emit(2, GetFootPosition()); //足元の土ぼこり
}


//地面へのめり込みを直し、着地した瞬間を見つける
void Player3D::UpdateGround()
{
	auto* collider = GetComponent<BoxColliderComponent>();
	if (!collider)
		return;

	Vector3 position = m_transform->GetPosition();
	float groundHeight = 0.0f;
	if (!GetWorld()->GetObjects().TryGetGroundHeight(position.x, position.z, groundHeight))
	{
		m_IsGrounded = false;
		return;
	}

	const float halfHeight = collider->GetWorldSize().y * 0.5f;
	const bool touching = (position.y - halfHeight <= groundHeight + 0.01f);
	float impactSpeed = 0.0f;

	if (touching)
	{
		if (position.y - halfHeight < groundHeight)
		{
			position.y = groundHeight + halfHeight;
			m_transform->SetPosition(position);
		}

		Vector3 velocity = m_physics->GetVelocity();
		if (velocity.y < 0.0f)
		{
			impactSpeed = -velocity.y; //地面にぶつかった速さ
			velocity.y = 0.0f;
			m_physics->SetVelocity(velocity);
		}
	}

	const bool wasGrounded = m_IsGrounded;
	m_IsGrounded = touching;

	if (!wasGrounded && m_IsGrounded)
		OnLanded(impactSpeed);
}


void Player3D::OnLanded(float impactSpeed)
{
	//どんな着地でも、速さに応じて潰れる
	m_Stretch = 1.0f - std::min(impactSpeed * 0.025f, 0.45f);
	m_StretchVelocity = 0.0f;

	if (impactSpeed < ImpactThreshold)
		return;

	//強い着地だけ、派手な演出を出す
	const float strength = std::min((impactSpeed - ImpactThreshold) / (ImpactMax - ImpactThreshold), 1.0f);

	Vector3 foot = GetFootPosition();
	foot.y += 0.05f; //地面と重なってちらつかないよう、少しだけ浮かせる
	m_LandingEmitter->Emit(1, foot);
	m_SmokeEmitter->Emit(2 + static_cast<int>(strength * 2.0f), foot);

	ScreenFX::Impact(0.3f + strength * 0.7f);
}


//==============================
//   見た目の伸び縮み（スクワッシュ＆ストレッチ）
//==============================
void Player3D::UpdateStretch(float deltaTime)
{
	//空中では、上下に速く動いているほど少し縦に伸ばす
	float target = 1.0f;
	if (!m_IsGrounded && m_CrouchTimer < 0.0f)
	{
		const float vy = std::fabs(m_physics->GetVelocity().y);
		target = 1.0f + std::min(vy * 0.01f, 0.15f);
	}

	//ばね：ずれに比例して戻ろうとし（Stiffness）、速さに比例してブレーキがかかる（Damping）
	//Damping を小さめにすると、戻るときに少し行き過ぎて「ぷるん」と揺れる
	constexpr float Stiffness = 300.0f;
	constexpr float Damping = 12.0f;

	const float accel = -Stiffness * (m_Stretch - target) - Damping * m_StretchVelocity;
	m_StretchVelocity += accel * deltaTime;
	m_Stretch += m_StretchVelocity * deltaTime;
	m_Stretch = std::clamp(m_Stretch, 0.5f, 1.6f);

	//体積を保つように、縦に伸びたら横は細く、潰れたら横に広がる
	const float side = 1.0f / std::sqrt(m_Stretch);

	//メッシュの原点は足元なので、pivot は原点のまま（足元を固定して伸び縮みする）
	m_renderer->SetVisualScale({ side, m_Stretch, side });
}


//==============================
//   ブースト中のスピード感
//==============================
void Player3D::UpdateSpeedEffect()
{
	if (!m_Boost)
	{
		ScreenFX::SetSpeed(0.0f);
		return;
	}

	//止まっている時はスピード感を出さない。ブースト中の最高速（約 24）で最大
	Vector3 velocity = m_physics->GetVelocity();
	const float horizontalSpeed = std::sqrt(velocity.x * velocity.x + velocity.z * velocity.z);
	ScreenFX::SetSpeed(std::min(horizontalSpeed / 24.0f, 1.0f));
}


Vector3 Player3D::GetFootPosition() const
{
	Vector3 position = m_transform->GetPosition();

	if (auto* collider = GetComponent<BoxColliderComponent>())
		position.y -= collider->GetWorldSize().y * 0.5f;

	return position;
}

void Player3D::Draw()
{
	//OutputDebugStringA("Polygon3D Draw\n");

	GameObject::Draw();
}



void Player3D::InputMove()
{

	Vector3 rot = m_transform->GetRotation();
	float yaw = rot.y;

	Vector3 forward;
	forward.x = sinf(yaw);
	forward.y = 0.0f;
	forward.z = cosf(yaw);

	Vector3 right;
	right.x = cosf(yaw);
	right.y = 0.0f;
	right.z = -sinf(yaw);
	float movePower = m_Boost ? 160.0f : 80.0f;

	if (Keyboard_IsKeyDown(KK_W))
	{
		m_physics->AddForce(forward * movePower);
	}

	if (Keyboard_IsKeyDown(KK_S))
	{
		m_physics->AddForce(forward * -movePower);
	}

	if (Keyboard_IsKeyDown(KK_D))
	{
		m_physics->AddForce(right * movePower);
	}

	if (Keyboard_IsKeyDown(KK_A))
	{
		m_physics->AddForce(right * -movePower);
	}

	if (Keyboard_IsKeyDown(KK_RIGHT))
	{
		m_transform->AddRotation({ 0, 0.1f, 0 });
	}

	if (Keyboard_IsKeyDown(KK_LEFT))
	{
		m_transform->AddRotation({ 0, -0.1f, 0 });
	}


}