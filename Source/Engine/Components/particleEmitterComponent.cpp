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

#include <algorithm>
#include <cmath>


//ここら辺の受け渡し口って別別でわけたほうがいいのかな...別途構造相談
namespace
{
	constexpr UINT GlowBufferSlot = 12;   //glowParticlePS.hlsl の register(b12)

	//glowParticlePS.hlsl の GlowBuffer と同じ並び
	struct GlowConstants
	{
		float CoreRadius;
		float CoreWhiteness;
		float HaloFalloff;
		float HaloStrength;
	};


	//--- HSV → RGB --------------------------------------------------
	//  H: 色相（0〜360°。0 赤 → 120 緑 → 240 青 → 360 で赤に戻る）
	//  S: 彩度（0: 白っぽい 〜 1: 鮮やか）
	//  V: 明度（0: 黒 〜 1: 明るい）
	//
	//  色相の円を 60° ずつ 6 つに分けると、各区間では RGB のうち
	//    1つが一番大きい（= V）、1つが一番小さい（= V - C）、残り1つが間を直線で動く
	//  C = V · S          （一番大きい値と一番小さい値の差）
	//  X = C · (1 - |(H / 60) mod 2 - 1|)   （間を動く値。区間の端で 0 か C になる三角波）
	//  m = V - C          （全部に足して、一番小さい値を V - C に持ち上げる）
	//
	//  検算: H = 0（赤）, S = 1, V = 1 → C = 1, X = 0, m = 0 → (1, 0, 0)
	//        H = 60（黄）            → X = 1·(1 - |1 - 1|) = 1 → (1, 1, 0)
	Color HsvToRgb(float h, float s, float v)
	{
		const float c = v * s;
		const float hPrime = std::fmod(h, 360.0f) / 60.0f;
		const float x = c * (1.0f - std::fabs(std::fmod(hPrime, 2.0f) - 1.0f));
		const float m = v - c;

		float r = 0.0f, g = 0.0f, b = 0.0f;
		switch (static_cast<int>(hPrime))
		{
		case 0:  r = c; g = x; b = 0; break;   //赤 → 黄
		case 1:  r = x; g = c; b = 0; break;   //黄 → 緑
		case 2:  r = 0; g = c; b = x; break;   //緑 → 水色
		case 3:  r = 0; g = x; b = c; break;   //水色 → 青
		case 4:  r = x; g = 0; b = c; break;   //青 → 紫
		default: r = c; g = 0; b = x; break;   //紫 → 赤
		}
		return { r + m, g + m, b + m, 1.0f };
	}


	//なめらかに 0 → 1（端で速さが 0 になる。t·t·(3 - 2t)）
	float SmoothStep01(float t)
	{
		t = std::clamp(t, 0.0f, 1.0f);
		return t * t * (3.0f - 2.0f * t);
	}


	//--- ゆらゆら: 2本の sin 波の重ね合わせ ---------------------------
	//  ゆれ = A · ( sin(速さA · 年齢 + ずれA) + ½ · sin(速さB · 年齢 + ずれB) )
	//  速さのちがう波を重ねると、ぴったり同じ動きを繰り返すまでがとても長くなり、気まぐれに見える。
	//  振れ幅は最大でも A · 1.5 なので、Origin から遠くへ飛んで行ってしまうことはない
	float Wave(float amplitude, float speedA, float phaseA, float speedB, float phaseB, float age)
	{
		return amplitude * (std::sin(speedA * age + phaseA) + 0.5f * std::sin(speedB * age + phaseB));
	}

	void ApplyWander(Particle& p)
	{
		const float age = p.LifeLimit - p.Life;
		p.Position = p.Origin + Vector3(
			Wave(p.WaveAmplitude.x, p.WaveSpeedA.x, p.WavePhaseA.x, p.WaveSpeedB.x, p.WavePhaseB.x, age),
			Wave(p.WaveAmplitude.y, p.WaveSpeedA.y, p.WavePhaseA.y, p.WaveSpeedB.y, p.WavePhaseB.y, age),
			Wave(p.WaveAmplitude.z, p.WaveSpeedA.z, p.WavePhaseA.z, p.WaveSpeedB.z, p.WavePhaseB.z, age));
	}
}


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

	if (m_Temper.UseGlowShader)
		CreateGlowResources();

	RegisterTransparentEmitter();
}


//==============================
//   Uninit
//==============================

void ParticleEmitterComponent::Uninit()
{
	UnregisterTransparentEmitter();
	ReleaseGlowResources();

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
	//Origin（ゆれの中心）は、今までどおり速度・加速度で動く。ゆれが 0 なら Position = Origin
	particle.Velocity += particle.Acceleration * dt;
	particle.Origin += particle.Velocity * dt;
	ApplyWander(particle);
}


void ParticleEmitterComponent::UpdateScale(Particle& particle, float dt)
{
	float t = 1.0f - particle.Life / particle.LifeLimit;
	particle.Scale = Lerp(particle.StartScale, particle.EndScale, t);
}


void ParticleEmitterComponent::UpdateColor(Particle& particle, float dt)
{
	const float age = particle.LifeLimit - particle.Life;
	const float t = 1.0f - particle.Life / particle.LifeLimit;   //0: 生まれた時 → 1: 消える時

	//色 = 生まれた時の色 × （Start → End の色）
	const Color lifeColor = Lerp(m_Temper.StartColor, m_Temper.EndColor, t);
	Color color = {
		particle.BaseColor.r * lifeColor.r,
		particle.BaseColor.g * lifeColor.g,
		particle.BaseColor.b * lifeColor.b,
		particle.BaseColor.a * lifeColor.a };

	//明るさ = 出てくるフェード × 消えるフェード × 明滅
	float brightness = 1.0f;
	if (m_Temper.FadeInTime > 0.0f)
		brightness *= SmoothStep01(age / m_Temper.FadeInTime);
	if (m_Temper.FadeOutTime > 0.0f)
		brightness *= SmoothStep01(particle.Life / m_Temper.FadeOutTime);

	if (m_Temper.FlickerAmount > 0.0f)
	{
		//sin を 0〜1 に直して（0.5 + 0.5·sin）、2乗する。
		//2乗すると暗い時間が長く、明るい時間が短くなる（「ふわっと光って、すっと消える」蛍っぽさ）
		float pulse = 0.5f + 0.5f * std::sin(particle.FlickerSpeed * age + particle.FlickerPhase);
		pulse *= pulse;
		//Amount = 1 なら pulse そのまま（0〜1）、Amount = 0 なら常に 1
		brightness *= 1.0f - m_Temper.FlickerAmount * (1.0f - pulse);
	}

	color.a *= brightness;
	particle.CurrentColor = color;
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
	//全体が真っ暗なら、描く物はない
	if (m_Brightness <= 0.0f)
		return;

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
	m_Quad.SetColor({ p.CurrentColor.r, p.CurrentColor.g, p.CurrentColor.b, p.CurrentColor.a * m_Brightness });

	if (m_GlowPixelShader)
	{
		BindGlow();
		m_Quad.SetPixelShaderOverride(m_GlowPixelShader);
	}
	else
	{
		m_Quad.SetPixelShaderOverride(nullptr);
	}

	//加算合成は、この粒を描く間だけ。半透明のリストには他の物も混ざるので、描いたら元（アルファ）に戻す
	if (m_Temper.Additive)
		Renderer::SetBlendMode(BlendMode::Additive);

	m_Quad.Draw();

	if (m_Temper.Additive)
		Renderer::SetBlendMode(BlendMode::Alpha);
}


//=================================
//　光の粒のシェーダー
//=================================
void ParticleEmitterComponent::CreateGlowResources()
{
	if (!m_GlowPixelShader)
		Renderer::CreatePixelShader(&m_GlowPixelShader, "Shader//glowParticlePS.cso");

	if (!m_GlowBuffer)
	{
		D3D11_BUFFER_DESC desc{};
		desc.ByteWidth = sizeof(GlowConstants);
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		Renderer::GetDevice()->CreateBuffer(&desc, nullptr, &m_GlowBuffer);
	}
}

void ParticleEmitterComponent::ReleaseGlowResources()
{
	if (m_GlowPixelShader) { m_GlowPixelShader->Release(); m_GlowPixelShader = nullptr; }
	if (m_GlowBuffer)      { m_GlowBuffer->Release();      m_GlowBuffer = nullptr; }
}

void ParticleEmitterComponent::BindGlow()
{
	if (!m_GlowBuffer)
		return;

	GlowConstants constants{};
	constants.CoreRadius = std::max(m_Temper.GlowCoreRadius, 0.01f);   //シェーダーで割るので 0 にしない
	constants.CoreWhiteness = m_Temper.GlowCoreWhiteness;
	constants.HaloFalloff = m_Temper.GlowHaloFalloff;
	constants.HaloStrength = m_Temper.GlowHaloStrength;

	ID3D11DeviceContext* context = Renderer::GetDeviceContext();
	context->UpdateSubresource(m_GlowBuffer, 0, nullptr, &constants, 0, 0);
	context->PSSetConstantBuffers(GlowBufferSlot, 1, &m_GlowBuffer);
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

	//色: 色相を乱数で選ぶ（淡くするかどうかは、彩度・明度の範囲で決まる）
	particle.BaseColor = m_Temper.RandomHue
		? HsvToRgb(RandomRange(0.0f, 360.0f),
			RandomRange(m_Temper.MinSaturation, m_Temper.MaxSaturation),
			RandomRange(m_Temper.MinValue, m_Temper.MaxValue))
		: Color{ 1.0f, 1.0f, 1.0f, 1.0f };

	//明滅: 速さとずれを粒ごとに変えて、全部が同時に光らないようにする
	particle.FlickerSpeed = RandomRange(m_Temper.MinFlickerSpeed, m_Temper.MaxFlickerSpeed);
	particle.FlickerPhase = RandomRange(0.0f, 2.0f * PI);

	//ゆらゆら: 軸ごと・波ごとに、速さとずれをばらばらにする。振れ幅も 6〜10 割でばらつかせる
	auto randomSpeed = [this] { return RandomRange(m_Temper.MinWanderSpeed, m_Temper.MaxWanderSpeed); };
	auto randomPhase = [] { return RandomRange(0.0f, 2.0f * PI); };
	particle.WaveAmplitude = Vector3(
		m_Temper.WanderAmplitude.x * RandomRange(0.6f, 1.0f),
		m_Temper.WanderAmplitude.y * RandomRange(0.6f, 1.0f),
		m_Temper.WanderAmplitude.z * RandomRange(0.6f, 1.0f));
	particle.WaveSpeedA = Vector3(randomSpeed(), randomSpeed(), randomSpeed());
	particle.WaveSpeedB = Vector3(randomSpeed(), randomSpeed(), randomSpeed());
	particle.WavePhaseA = Vector3(randomPhase(), randomPhase(), randomPhase());
	particle.WavePhaseB = Vector3(randomPhase(), randomPhase(), randomPhase());

	//ゆれの中心 = 生まれた位置。最初の1フレームから、ゆれを足した位置に置く
	particle.Origin = particle.Position;
	ApplyWander(particle);
	UpdateColor(particle, 0.0f);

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