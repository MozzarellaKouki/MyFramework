//--------------------------------------------------------------
// 水のシェーダーで共通に使うもの（waterVS / waterBallVS / waterPS から include する）
//
// C++ 側の WaterConstants（waterMaterial.cpp）と、並び・大きさをそろえること。
// 16 バイト（float4）ごとに区切られるので、コメントの区切りもそれに合わせてある。
//--------------------------------------------------------------
#include "common.hlsl"

#define WATER_WAVE_COUNT 3
#define WATER_RIPPLE_COUNT 4   //同時に広がれる波紋の数（足りなくなったら、古いものから上書き）

cbuffer WaterBuffer : register(b10)
{
    float  Time;                //水が生まれてからの秒数
    float3 CameraPos;           //反射の計算に使う（目 → 水面 の向き）

    float4 Waves[WATER_WAVE_COUNT];   //xy: 進む向き（長さ1）, z: 波長, w: 振幅
    float4 WaveSpeeds;          //xyz: 各波の進む速さ（1秒に何マス進むか）

    float  RippleStrength;      //波紋の高さ（1つ1つの波紋は、これに倍率を掛ける）
    float  RippleSpeed;         //輪が広がる速さ
    float  RippleWavelength;    //輪と輪の間隔
    float  RippleFade;          //時間でどれだけ早く消えるか

    float  RippleTail;          //先頭から後ろへ、どれだけ早く弱くなるか
    float  ShoreFadeDepth;      //水の深さがこれより浅い所では、波を弱める（岸辺で地面にめり込まないように）
    float2 RipplePadding;       //16 バイトにそろえるための詰め物（使わない）

    //1つ1つの波紋。xy: 中心（ワールドの XZ）, z: 始まった時刻（Time と同じ時計。マイナスなら無し）, w: 強さの倍率
    float4 Ripples[WATER_RIPPLE_COUNT];

    float4 WaterColor;          //rgb: 水そのものの色, a: 真上から見た時の不透明度
    float4 SkyHorizon;          //rgb: 映り込む夜空の地平線の色, a: 真上から見た時の映り込みの強さ（フレネルの F0）
    float4 SkyZenith;           //rgb: 映り込む夜空の天頂の色,   a: 星の多さ（0〜1）
    float4 EdgeFade;            //x: 境目を透明にする距離, y: 泡の幅, z: 泡の濃さ, w: 深度があるか（1 / 0）
}


struct WATER_PS_IN
{
    float4 Position      : SV_POSITION;
    float3 WorldPosition : TEXCOORD0;
    float3 Normal        : TEXCOORD1;   //ワールド空間の面の向き
};
