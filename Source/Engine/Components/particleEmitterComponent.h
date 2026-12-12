#pragma once
#include "Engine/Core/mathUtils.h"
#include "Engine/Object/component.h"
#include "Engine/Particle/particle.h"
#include "Engine/Particle/particleTemper.h"
#include "Engine/Graphics/polygon3D.h"
#include "Engine/Components/sprite3DComponent.h"
#include "Engine/Object/transform.h"

#include <vector>

class TransparentRenderManager;

class ParticleEmitterComponent : public Component
{
private:

    //半透明の描画リスト（持ち主の World のもの）。登録中だけ値が入る
    TransparentRenderManager* m_TransparentList = nullptr;
    void RegisterTransparentEmitter();
    void UnregisterTransparentEmitter();

    Transform* m_Transform;
    std::vector<Particle> m_Particles;
    ParticleTemper m_Temper;
    BillboardType m_BillboardType = BillboardType::Full; 

    Polygon3D m_Quad;
    std::vector<Handle<Texture>> m_Textures;
    float m_EmitTimer = 0.0f;

    bool m_Playing = false;
    float m_PlayTimer = 0.0f;
    float m_Brightness = 1.0f;

    //光の粒のシェーダー（Temper.UseGlowShader の時だけ作る）
    ID3D11PixelShader* m_GlowPixelShader = nullptr;
    ID3D11Buffer* m_GlowBuffer = nullptr;   //glowParticlePS.hlsl の b12
    void CreateGlowResources();
    void ReleaseGlowResources();
    void BindGlow();

public:

    //動いている最中に調整する用（ImGui など）。色・速さなど「生まれる時に決まる値」は、次に生まれる粒から効く
    ParticleTemper& GetTemper() { return m_Temper; }

    //全体の明るさ（0〜1）。粒ひとつひとつの明滅とは別に、まとめて薄くする（演出で消していく時など）
    //0 の間は描かない（粒の動きは続く）
    void SetBrightness(float brightness) { m_Brightness = brightness; }
    float GetBrightness() const { return m_Brightness; }

    void SetBillboardType(BillboardType type)
    {
        m_BillboardType = type;
    }

    void Init() override;
    void Configure(const ParticleTemper& temper);
    void SetParticle(Particle& particle, Vector3 pos);

    void Uninit() override;

    void Update(float deltaTime) override;
    void UpdateMovement(Particle& particle, float deltaTime);
    void UpdateScale(Particle& particle, float deltaTime);
    void UpdateColor(Particle& particle, float deltaTime);
    void UpdateRotation(Particle& particle, float deltaTime);
    void UpdateLife(Particle& particle, float deltaTime);

    //生きている粒を、半透明の描画リストに渡す（TransparentRenderManager::Draw から呼ばれる）
    void SubmitParticles(TransparentRenderManager& list);
    void RenderParticle(Particle& p);

    void Emit(int count, Vector3 pos);

  
    void Play()            { m_Playing = true;  m_PlayTimer = -1.0f; }
    void Play(float timer) { m_Playing = true;  m_PlayTimer = timer; };
    void Stop() { m_Playing = false; }



};

