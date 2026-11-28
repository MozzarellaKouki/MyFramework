#include "common.hlsl"

Texture2D g_Texture : register(t0);
SamplerState g_SamplerState : register(s0);

//renderer.h の RADIAL_BLUR と同じ並び
cbuffer RadialBlurBuffer : register(b9)
{
    float g_Strength;   //中心から外へ流れるブラーの強さ
    float g_Chromatic;  //色収差（赤と青のずれ）の強さ
    float g_Vignette;   //画面の端を暗くする強さ
    float g_Dummy;
};

static const int SampleCount = 12;

//ブラーの中心。プレイヤーが画面のやや下にいるので、少し下げている
static const float2 Center = float2(0.5f, 0.55f);


void main(in PS_IN In, out float4 outDiffuse : SV_Target)
{
    float2 uv = In.TexCoord;

    //中心から外向きのベクトル。中心から遠いピクセルほど長くなる
    float2 dir = uv - Center;
    float dist = length(dir);

    //ブラーで1回にずらす量と、色収差で赤と青をずらす量
    float2 blurStep = dir * (g_Strength * 0.12f) / SampleCount;
    float2 chroma = dir * (g_Chromatic * 0.025f);

    //中心に向かって少しずつずらしながら色を集めて平均する（＝外へ流れて見える）
    //赤は外側、青は内側から取ると、端の方で色がずれる
    float3 sum = 0.0f;
    for (int i = 0; i < SampleCount; i++)
    {
        float2 sampleUV = uv - blurStep * i;
        sum.r += g_Texture.Sample(g_SamplerState, sampleUV + chroma).r;
        sum.g += g_Texture.Sample(g_SamplerState, sampleUV).g;
        sum.b += g_Texture.Sample(g_SamplerState, sampleUV - chroma).b;
    }
    float3 color = sum / SampleCount;

    //画面の端を暗くする
    color *= saturate(1.0f - g_Vignette * dist * dist * 2.0f);

    outDiffuse = float4(color, 1.0f);
}
