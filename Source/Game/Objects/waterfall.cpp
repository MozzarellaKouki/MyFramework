#include "Engine/Core/main.h"
#include "Game/Objects/waterfall.h"
#include "Engine/Components/particleEmitterComponent.h"
#include "Engine/Particle/particleTemper.h"

#include <utility>


namespace
{
    //1つの辺の情報
    //  along   : 辺に沿う向き（粒は辺の上のどこかから生まれる）
    //  outward : 地面の外へ向かう向き
    struct Edge
    {
        Vector3 Center;     //辺の真ん中（地面の中心から見た位置）
        Vector3 Along;      //辺の端から端までの半分（辺の長さの半分 × 向き）
        Vector3 Outward;    //外向き（長さ1）
    };

    //最小・最大を、成分ごとに小さい方・大きい方へ並べ直す（向きによって符号が入れ替わるため）
    void SortRange(Vector3& minValue, Vector3& maxValue)
    {
        if (minValue.x > maxValue.x) std::swap(minValue.x, maxValue.x);
        if (minValue.y > maxValue.y) std::swap(minValue.y, maxValue.y);
        if (minValue.z > maxValue.z) std::swap(minValue.z, maxValue.z);
    }
}


Waterfall::Waterfall(const Config& config)
    : m_Config(config)
{
}


void Waterfall::Init()
{
    const Config& c = m_Config;

    const Edge edges[EdgeCount] =
    {
        { {  c.HalfWidth, c.EdgeHeight, 0.0f }, { 0.0f, 0.0f, c.HalfDepth }, {  1.0f, 0.0f,  0.0f } },   //右
        { { -c.HalfWidth, c.EdgeHeight, 0.0f }, { 0.0f, 0.0f, c.HalfDepth }, { -1.0f, 0.0f,  0.0f } },   //左
        { { 0.0f, c.EdgeHeight,  c.HalfDepth }, { c.HalfWidth, 0.0f, 0.0f }, {  0.0f, 0.0f,  1.0f } },   //奥
        { { 0.0f, c.EdgeHeight, -c.HalfDepth }, { c.HalfWidth, 0.0f, 0.0f }, {  0.0f, 0.0f, -1.0f } },   //手前
    };

    for (int i = 0; i < EdgeCount; ++i)
    {
        const Edge& edge = edges[i];

        ParticleTemper temper;
        temper.TexturePath = { L"Asset/texture/Effect/WaterGlow.png" };

        //生まれる場所: 辺の上のどこか（辺に沿って端から端まで）
        temper.MinPosition = edge.Center - edge.Along;
        temper.MaxPosition = edge.Center + edge.Along;
        SortRange(temper.MinPosition, temper.MaxPosition);

        //速さ: 外へ少し + 下へ。辺に沿う向きにも少しばらつかせる
        const Vector3 sideways = { edge.Outward.z, 0.0f, -edge.Outward.x };   //外向きを 90 度回した向き
        temper.MinVelocity = edge.Outward * c.OutwardSpeedMin + sideways * -0.5f + Vector3(0.0f, -c.FallSpeedMax, 0.0f);
        temper.MaxVelocity = edge.Outward * c.OutwardSpeedMax + sideways *  0.5f + Vector3(0.0f, -c.FallSpeedMin, 0.0f);
        SortRange(temper.MinVelocity, temper.MaxVelocity);

        //加速度: 上向き。落ちる速さがだんだん弱まり、やがて昇っていく
        //  落ちる速さ v0 が 0 になるまで: v0 / a 秒、その間に落ちる深さ: v0² / (2a)
        //  例) v0 = 7, a = 3.5 → 2 秒で止まり、7 だけ落ちてから昇り始める
        temper.Acceleration = { 0.0f, c.RiseAcceleration, 0.0f };

        temper.MinLife = c.LifeMin;
        temper.MaxLife = c.LifeMax;
        temper.EmitRate = c.EmitRatePerEdge;

        //昇りながら小さくなって、消える瞬間がわからないようにする
        temper.MinStartScale = 0.9f;
        temper.MaxStartScale = 1.4f;
        temper.MinEndScale = 0.05f;
        temper.MaxEndScale = 0.2f;

        //同時に生きている数の上限 = 1秒に生まれる数 × 一番長い寿命（少し余裕を持たせる）
        temper.MaxParticles = static_cast<int>(c.EmitRatePerEdge * c.LifeMax) + 20;

        ParticleEmitterComponent* emitter = AddComponent<ParticleEmitterComponent>();
        emitter->Configure(temper);
        emitter->SetBillboardType(BillboardType::Full);
        emitter->Play();
        m_Emitters[i] = emitter;
    }
}


void Waterfall::Play()
{
    for (ParticleEmitterComponent* emitter : m_Emitters)
        if (emitter) emitter->Play();
}


void Waterfall::Stop()
{
    for (ParticleEmitterComponent* emitter : m_Emitters)
        if (emitter) emitter->Stop();
}


void Waterfall::Prewarm(float seconds)
{
    //見えないところで、いつもより粗い間隔で時間を進める（粒の動きは一定の加速度なので、粗くてもほぼ同じ軌道になる）
    constexpr float step = 1.0f / 30.0f;
    for (float t = 0.0f; t < seconds; t += step)
    {
        for (ParticleEmitterComponent* emitter : m_Emitters)
            if (emitter) emitter->Update(step);
    }
}
