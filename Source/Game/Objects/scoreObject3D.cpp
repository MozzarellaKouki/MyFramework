#include "Game/Objects/scoreObject3D.h"

#include "Engine/Object/transform.h"
#include "Engine/Components/physicsComponent.h"
#include "Engine/Components/sprite3DComponent.h"
#include "Game/Objects/player3D.h"
#include "Game/Systems/scoreManager.h"
#include "Engine/Object/gameObjectManager.h"
#include "Engine/Audio/audioManager.h"

#include "Engine/Components/particleEmitterComponent.h"
#include "Game/Effects/particleTemperSettings.h"
#include "Engine/Collision/sphereColliderComponent.h"

#include "Engine/Input/keyboard.h"

void ScoreObject3D::Init()
{
    m_transform = GetTransform();
    m_physics = AddComponent<PhysicsComponent>();
    m_sprite = AddComponent<Sprite3DComponent>();

    m_transform->SetPosition({ 0, 0, 0 });
    m_transform->SetRotation({ 0, 0, 0 });
    m_transform->SetScale({ 10, 10, 10 });

    m_sprite->SetSprite( L"Asset/Texture/2DBillboard/cookie.png" );

    m_sprite->SetBillboard(BillboardType::Full);
    m_sprite->SetSortByDistance(true);

    m_Emitter = AddComponent<ParticleEmitterComponent>();
    m_Emitter->Configure( ParticleTemperSettings::ShockWave() );
    m_Emitter->SetBillboardType( BillboardType::Horizontal );

    // 取得判定（半径 0.8 × スケール10 = 約8）
    auto* collider = AddComponent<SphereColliderComponent>();
    collider->SetRadius(0.8f);
    collider->SetLayer(CollisionLayer::Item);
    collider->SetMask(CollisionLayer::Player);
}

void ScoreObject3D::Uninit()
{
}

void ScoreObject3D::Update(float deltaTime)
{
    if (m_Player == nullptr)
        return;

    m_Timer += deltaTime;
    if (m_Timer >= 5.0f)
    {
        m_Timer = 0.0f;

        auto* emitter = AddComponent<ParticleEmitterComponent>();
        emitter->Configure(ParticleTemperSettings::Smoke());
        emitter->SetBillboardType(BillboardType::Full);
        emitter->Play(1.5f);
    }
}

void ScoreObject3D::OnCollisionEnter(const Collision& collision)
{
    // マスクで Player だけと判定しているので、ここに来たら取得
    ScoreManager::AddScore(0, 1000);
    AudioManager::PlaySE(SEType::Get);
    Destroy();
}

void ScoreObject3D::Draw()
{
    GameObject::Draw();
}