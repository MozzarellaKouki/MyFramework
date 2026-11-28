#include "Engine/Components/particleEmitterComponent.h"
#include "Engine/Resource/textureManager.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Core/debugUtils.h"

#include "Engine/Object/transform.h"
#include "Engine/Graphics/transparentRenderManager.h"

#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/texture.h"
#include "Engine/Scene/world.h"


//==============================
//   Init
//==============================
void ParticleEmitterComponent::Init()
{
	m_Transform = RequireTransform("ParticleEmitterComponent");
	assert(m_Transform);

	m_Quad.Init();

}

void ParticleEmitterComponent::Configure(const ParticleTemper& temper) //生成後に渡す
{
	m_Temper = temper;
	m_Textures.clear();
	for (const auto& path : m_Temper.TexturePath)
	{
		m_Textures.push_back(ResourceManager::Load<Texture>(path));
	}

	//パーティクル数を確定
	m_Particles.clear();
	m_Particles.resize(m_Temper.MaxParticles);


	RegisterTransparentEmitter();
}


//==============================
//   Uninit
//==============================

void ParticleEmitterComponent::Uninit()
{
	UnregisterTransparentEmitter();

	m_Quad.Uninit();
}


//==============================
//   Update
//==============================
void ParticleEmitterComponent::Update(float deltaTime)
{
	for (auto& particle : m_Particles)
	{
		if (!particle.Alive)
			continue;

		UpdateMovement(particle, deltaTime);
		UpdateScale(particle, deltaTime);
		UpdateColor(particle, deltaTime);
		UpdateRotation(particle, deltaTime);
		UpdateLife(particle, deltaTime);

	}

	if (m_Playing)
	{
	
		//タイマー処理
		if (m_PlayTimer > 0.0f)
		{
			m_PlayTimer -= deltaTime;

			if (m_PlayTimer <= 0.0f)
			{
				Stop();
			}
		}


		//エミット処理
		if (m_Temper.EmitRate <= 0.0f) { DebugLog("!!! ParticleEmitterComponent : EmitRate <= 0 !!!"); return; }
		float interval = 1.0f / m_Temper.EmitRate;

		m_EmitTimer += deltaTime;
		while (m_EmitTimer >= interval)
		{
			Emit(1, m_Transform->GetPosition());

			m_EmitTimer -= interval;
		}

	}
	
}


void ParticleEmitterComponent::UpdateMovement(Particle& particle, float dt)
{
	particle.Velocity += particle.Acceleration * dt;
	particle.Position += particle.Velocity * dt;
}


void ParticleEmitterComponent::UpdateScale(Particle& particle, float dt)
{
	float t = 1.0f - particle.Life / particle.LifeLimit;
	particle.Scale = Lerp(particle.StartScale, particle.EndScale, t);
}


void ParticleEmitterComponent::UpdateColor(Particle& particle, float dt)
{
   
}


void ParticleEmitterComponent::UpdateRotation(Particle& particle, float dt)
{
	particle.Rotation += particle.RotationSpeed * dt;
}


void ParticleEmitterComponent::UpdateLife(Particle& particle, float dt)
{
	particle.Life -= dt;

	if (particle.Life <= 0.0f)
	{
		particle.Alive = false;
	}
}


//=================================
//           Draw
//=================================

void ParticleEmitterComponent::SubmitParticles(TransparentRenderManager& list)
{
	for (auto& particle : m_Particles)
	{
		if (!particle.Alive)
			continue;

		list.SubmitParticle(this, &particle);
	}
}

void ParticleEmitterComponent::RenderParticle(Particle& p)
{

	World* world = GetWorld();
	Camera* cam = world ? world->GetActiveCamera() : nullptr;
	if (!cam) return;

	DirectX::XMMATRIX B;

	switch (m_BillboardType)
	{
	case BillboardType::Full:
		B = cam->GetBillboardMatrix();
		break;

	case BillboardType::Horizontal:
		B = DirectX::XMMatrixRotationX(
			DirectX::XMConvertToRadians(90.0f));
		break;

	default:
		B = DirectX::XMMatrixIdentity();
		break;
	}

	DirectX::XMMATRIX S = DirectX::XMMatrixScaling
	(
		p.Scale,
		p.Scale,
		p.Scale
	);
	DirectX::XMMATRIX T = DirectX::XMMatrixTranslation
	(
		p.Position.x,
		p.Position.y,
		p.Position.z
	);
	DirectX::XMMATRIX R = DirectX::XMMatrixRotationZ(p.Rotation);


	Renderer::SetWorldMatrix(S * R * B * T);

	m_Quad.SetTexture(p.Texture);
	m_Quad.Draw();
}




void ParticleEmitterComponent::Emit(int count, Vector3 pos)
{
	for (auto& particle : m_Particles)
	{
		if (particle.Alive)
			continue;

		SetParticle(particle, pos);

		count--; 
		if (count <= 0) { break; };
	}
}



//=================================
//　パーティクル初期化
//=================================
void ParticleEmitterComponent::SetParticle(Particle& particle, Vector3 pos)
{
	particle.Alive = true;


	particle.Position.x = pos.x + RandomRange(m_Temper.MinPosition.x,m_Temper.MaxPosition.x);
	particle.Position.y = pos.y + RandomRange(m_Temper.MinPosition.y,m_Temper.MaxPosition.y);
	particle.Position.z = pos.z + RandomRange(m_Temper.MinPosition.z,m_Temper.MaxPosition.z);

	particle.Velocity.x = RandomRange(m_Temper.MinVelocity.x,m_Temper.MaxVelocity.x);
	particle.Velocity.y = RandomRange(m_Temper.MinVelocity.y,m_Temper.MaxVelocity.y);
	particle.Velocity.z = RandomRange(m_Temper.MinVelocity.z,m_Temper.MaxVelocity.z);

	particle.Acceleration = m_Temper.Acceleration;

	particle.Rotation = 0.0f;
	particle.RotationSpeed = RandomRange(-5, 5);

	particle.StartScale = RandomRange(m_Temper.MinStartScale, m_Temper.MaxStartScale);
	particle.EndScale = RandomRange(m_Temper.MinEndScale, m_Temper.MaxEndScale);
	particle.Scale = particle.StartScale;

	particle.Life = RandomRange(m_Temper.MinLife,m_Temper.MaxLife);
	particle.LifeLimit = particle.Life;

	/*if (m_Temper.TexturePath.empty()) { DebugLog("!!! ParticleEmitterComponent : TextyreePath Empty !!!"); return; }
	int index =	rand() % m_Temper.TexturePath.size();
	particle.Texture = TextureManager::Load( m_Temper.TexturePath[index] );*/
	if (!m_Textures.empty()) particle.Texture = m_Textures[rand() % m_Textures.size()];


}


//=================================
//　透過エミッターの登録・削除
//=================================
void ParticleEmitterComponent::RegisterTransparentEmitter()
{
	//Configure を2回呼ばれても二重に登録しない
	if (m_TransparentList)
		return;

	World* world = GetWorld();
	if (!world)
	{
		DebugLog("!!! ParticleEmitterComponent : World に属していないため描画できません !!!");
		return;
	}

	m_TransparentList = &world->GetTransparent();
	m_TransparentList->AddEmitter(this);
}

void ParticleEmitterComponent::UnregisterTransparentEmitter()
{
	if (m_TransparentList)
	{
		m_TransparentList->RemoveEmitter(this);
		m_TransparentList = nullptr;
	}
}