//--------------------------------------------------------------
// 水の玉の頂点シェーダー（球 ⇔ 立方体 のモーフィング）
//
// メッシュは「細かく分けた立方体」（MeshBuilder::CreateSubdividedCube）。
// 各頂点は立方体の表面の点 p（-1〜1）で、法線は面の向き。
//
// 同じ頂点から、2つの形の位置を作る:
//   球の上の点      sphere = normalize(p)        （中心からの向きだけ残すと、半径1の球に乗る）
//   立方体の上の点  cube   = p · CubeScale
//
// その2つを MorphWeight で混ぜる（モーフィング）:
//   position = lerp(sphere, cube, w) = sphere + (cube - sphere) · w
//   w = 0 で球、w = 1 で立方体。Spring で動かすので 1 を少し超えることもある（行き過ぎて「ぷるん」）
//
// ピクセルシェーダーは湖と同じ waterPS（夜空の映り込み + フレネル）を使うので、見た目がそろう。
//--------------------------------------------------------------
#include "waterCommon.hlsl"

cbuffer WaterBallBuffer : register(b11)
{
    float MorphWeight;    //0: 球, 1: 立方体
    float WobbleAmount;   //表面のぷるぷるの強さ
    float WobblePhase;    //玉ごとにずらす（全部の玉が同じ揺れ方にならないように）
    float BallPadding;    //16 バイトにそろえるための詰め物（使わない）
}


//--- 立方体の大きさ（体積を球とそろえる） -------------------------
// 球（半径 1）の体積:        4π/3 ≒ 4.19
// 立方体（1辺 2s）の体積:    (2s)³ = 8s³
// 同じにする: 8s³ = 4π/3  →  s³ = π/6  →  s = (π/6)^(1/3) ≒ 0.806
// （s = 1 のままだと、立方体になった時に急に大きく見える）
static const float CubeScale = 0.806f;


//--- ぷるぷる（表面を少しだけ、法線の向きに出し入れする） ---------
// f(dir) = sin( K・dir + 速さ·t + phase )     （dir = 中心からの向き。K は適当なベクトル。向きによって山と谷ができる）
// 表面を、法線の向きに  f · Wobble  だけずらす（f が正なら外へ、負なら内へ）
//
// 傾き（勾配）: ∇f = cos(...) · K
// 面の向きの変化は、勾配のうち「表面に沿った成分」だけ:
//   tangent = ∇f - (∇f・n) · n          （n 方向の成分を引く）
//   n' = normalize( n - Wobble · tangent )   （高くなる方へ、面は反対側に傾く。水面の -∂h/∂x と同じ理由）
//
static const float3 WobbleK = float3(3.1f, 2.3f, 1.7f);
static const float WobbleSpeed = 3.0f;

float3 ApplyWobble(float3 position, float3 direction, inout float3 normal)
{
    const float phase = dot(WobbleK, direction) + WobbleSpeed * Time + WobblePhase;
    const float f = sin(phase);

    const float3 gradient = cos(phase) * WobbleK;
    const float3 tangent = gradient - dot(gradient, normal) * normal;

    normal = normalize(normal - WobbleAmount * tangent);
    return position + normal * (f * WobbleAmount);
}


void main(in VS_IN In, out WATER_PS_IN Out)
{
    const float3 p = In.Position.xyz;
    const float w = MorphWeight;

    //位置: 球の点と立方体の点を混ぜる
    const float3 sphere = normalize(p);
    const float3 cube = p * CubeScale;
    float3 position = lerp(sphere, cube, w);

    //法線: 球の法線（= 中心からの向き）と、立方体の面の向きを混ぜる
    //（混ぜた形の本当の法線とは少しずれるが、見た目ではほとんど分からない）
    float3 normal = normalize(lerp(sphere, In.Normal, w));

    position = ApplyWobble(position, sphere, normal);   //揺れの模様は「中心からの向き」で決める（立方体の面でも場所ごとに揺れる）

    //ワールドへ（拡大は縦横奥で同じ前提。違うと法線が歪む）
    const float4 worldPosition = mul(float4(position, 1.0f), World);
    Out.WorldPosition = worldPosition.xyz;
    Out.Normal = normalize(mul(float4(normal, 0.0f), World).xyz);

    matrix viewProjection = mul(View, Projection);
    Out.Position = mul(worldPosition, viewProjection);
}
