#pragma once

#include "Engine/Core/mathUtils.h"
#include <vector>

class Sprite3DComponent;
class ParticleEmitterComponent;
class Camera;
struct Particle;

//--------------------------------------------------------------
// TransparentRenderManager
//
// World が1つ持つ、半透明の描画リスト。
// 半透明は「奥から順に」描かないと後ろの物が透けて見えないので、
// 登録されたスプライトとパーティクルをカメラからの距離で並べ替えてから描く。
//
// ・Sprite3DComponent（SetSortByDistance(true)）と ParticleEmitterComponent が自動で登録・解除する
// ・Draw は World::Draw が呼ぶ
//--------------------------------------------------------------
class TransparentRenderManager
{
public:

    void AddSprite(Sprite3DComponent* sprite);
    void RemoveSprite(Sprite3DComponent* sprite);

    void AddEmitter(ParticleEmitterComponent* emitter);
    void RemoveEmitter(ParticleEmitterComponent* emitter);

    //エミッターが、生きている粒を1つずつ渡す（Draw の中から呼ばれる）
    void SubmitParticle(ParticleEmitterComponent* emitter, Particle* particle);

    //登録された全部を、camera から遠い順に描く
    void Draw(const Camera* camera);

private:

    enum class DrawType
    {
        Sprite,
        Particle
    };

    struct DrawItem
    {
        DrawType type;

        Sprite3DComponent* sprite = nullptr;
        ParticleEmitterComponent* emitter = nullptr;
        Particle* particle = nullptr;

        float distanceSquared = 0.0f;
    };

    float DistanceSquared(const Vector3& position) const;

    std::vector<Sprite3DComponent*> m_Sprites;
    std::vector<ParticleEmitterComponent*> m_Emitters;

    std::vector<DrawItem> m_DrawItems; //毎フレーム作り直す
    Vector3 m_CameraPosition;
};
