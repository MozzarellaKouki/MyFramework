#pragma once
#include "Engine/Object/spatialObject.h"

class ParticleEmitterComponent;

//--------------------------------------------------------------
// Waterfall（浮いた地面の端からこぼれ落ちて、途中で空へ昇っていく水）
//
// 地面の4辺それぞれに、パーティクルの発生源を1つずつ置く。
// 粒は「下向きの速さ」と「上向きの加速度」で生まれるので、
//   最初は落ちる → だんだん落ちる速さが弱まる → 止まる → 空へ昇っていく
// という、重力が逆さまになったような動きになる（加速度は一定のまま）。
//
//   Waterfall* fall = world.Create<Waterfall>();
//   fall->GetTransform()->SetPosition(地面の中心);
//
// 位置は地面の中心に置く。辺の位置は Config の大きさから決まる。
//--------------------------------------------------------------
class Waterfall : public SpatialObject
{
public:
    struct Config
    {
        float HalfWidth = 50.0f;      //地面の中心から、左右の辺までの距離
        float HalfDepth = 50.0f;      //地面の中心から、手前・奥の辺までの距離
        float EdgeHeight = -0.2f;     //粒が生まれる高さ（地面の縁の、少し下）

        float EmitRatePerEdge = 35.0f;  //1辺につき、1秒に生まれる粒の数
        float FallSpeedMin = 5.0f;      //生まれた時の、下向きの速さ
        float FallSpeedMax = 9.0f;
        float OutwardSpeedMin = 1.0f;   //地面から離れていく速さ
        float OutwardSpeedMax = 3.0f;
        float RiseAcceleration = 3.5f;  //上向きの加速度（落ちる速さを打ち消して、やがて昇らせる）
        float LifeMin = 6.0f;
        float LifeMax = 9.0f;
    };

    explicit Waterfall(const Config& config = {});

    void Init() override;

    //全部の辺で、こぼれるのを始める / 止める（止めても、もう出ている粒は最後まで動く）
    void Play();
    void Stop();

    //seconds 秒ぶん先に動かしておく（始まった瞬間から、粒が空まで出そろった状態にする）
    //位置を決めた後に呼ぶこと（粒は今の位置から生まれるため）
    void Prewarm(float seconds);

private:
    static constexpr int EdgeCount = 4;

    Config m_Config;
    ParticleEmitterComponent* m_Emitters[EdgeCount] = {};
};
