//--------------------------------------------------------------
// 水のシェーダーで共通に使うもの（waterVS / waterPS から include する）
//
// C++ 側の WaterConstants（waterMaterial.cpp）と、並び・大きさをそろえること。
// 16 バイト（float4）ごとに区切られるので、コメントの区切りもそれに合わせてある。
//--------------------------------------------------------------
#include "common.hlsl"

#define WATER_WAVE_COUNT 3

cbuffer WaterBuffer : register(b10)
{
    float  Time;                //水が生まれてからの秒数
    float3 CameraPos;           //反射の計算に使う（目 → 水面 の向き）

    float4 Waves[WATER_WAVE_COUNT];   //xy: 進む向き（長さ1）, z: 波長, w: 振幅
    float4 WaveSpeeds;          //xyz: 各波の進む速さ（1秒に何マス進むか）

    float2 RippleCenter;        //波紋の中心（ワールドの XZ）
    float  RippleStartTime;     //波紋が始まった時刻（Time と同じ時計）。マイナスなら波紋なし
    float  RippleStrength;      //波紋の高さ

    float  RippleSpeed;         //輪が広がる速さ
    float  RippleWavelength;    //輪と輪の間隔
    float  RippleFade;          //時間でどれだけ早く消えるか
    float  RippleTail;          //先頭から後ろへ、どれだけ早く弱くなるか

    float4 WaterColor;          //rgb: 水そのものの色, a: 真上から見た時の不透明度
    float4 SkyHorizon;          //rgb: 映り込む夜空の地平線の色, a: 真上から見た時の映り込みの強さ（フレネルの F0）
    float4 SkyZenith;           //rgb: 映り込む夜空の天頂の色,   a: 星の多さ（0〜1）
}


struct WATER_PS_IN
{
    float4 Position      : SV_POSITION;
    float3 WorldPosition : TEXCOORD0;
    float3 Normal        : TEXCOORD1;   //ワールド空間の面の向き
};
