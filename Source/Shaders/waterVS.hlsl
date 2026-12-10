//--------------------------------------------------------------
// 水面の頂点シェーダー
//
// 平らなマス目の板の頂点を、波の分だけ上下に動かす。
// 同時に「その点での面の向き（法線）」も計算して、ピクセルシェーダーに渡す（反射に使う）。
//
// 高さ h(x, z) を決めれば、法線は h の傾き（微分）から出せる:
//   傾き  ∂h/∂x, ∂h/∂z
//   法線  N = normalize( -∂h/∂x, 1, -∂h/∂z )
//   （x 方向に登り坂なら、面は -x 側に傾く。だからマイナスが付く）
//--------------------------------------------------------------
#include "waterCommon.hlsl"

static const float PI = 3.14159265f;


//--- 進む波（いくつか重ねる） -------------------------------------
//
// 1本の波:  h = A · sin( k·(D・p) + ω·t )
//   A : 振幅（高さ）
//   D : 進む向き（長さ1の2Dベクトル）。D・p は「波の進む方向に、どれだけ進んだ位置か」
//   k : 波数 = 2π / 波長   （1 進むと位相が何ラジアン回るか）
//   ω : 角速度 = k · 速さ  （1 秒で位相が何ラジアン回るか）
//
// 微分（連鎖律: sin(f) を x で微分すると cos(f) · ∂f/∂x）
//   ∂h/∂x = A · cos(...) · k · D.x
//   ∂h/∂z = A · cos(...) · k · D.y
//
void AddWave(float4 wave, float speed, float2 p, inout float height, inout float2 slope)
{
    const float2 direction = wave.xy;
    const float k = 2.0f * PI / wave.z;
    const float amplitude = wave.w;
    const float omega = k * speed;

    const float phase = k * dot(direction, p) + omega * Time;

    height += amplitude * sin(phase);
    slope  += amplitude * cos(phase) * k * direction;
}


//--- 波紋（中心から広がる輪） ---------------------------------------
//
// r     = 中心からの距離
// age   = 波紋が始まってからの秒数
// front = 輪の先頭の位置 = 速さ · age   （先頭より外はまだ揺れていない）
//
// 先頭より内側 (r <= front) だけ:
//   h = E(r) · sin( k·(r - front) )
//   E(r) = 強さ · e^(-Fade·age) · e^(-Tail·(front - r))
//          ~~~~   ~~~~~~~~~~~~~   ~~~~~~~~~~~~~~~~~~~~~
//          高さ   時間で消える     先頭から離れるほど弱い
//
//   r = front で sin(0) = 0 になるので、先頭の外（h = 0）となめらかにつながる。
//
// 微分（積の微分: (E·S)' = E'·S + E·S'）
//   dE/dr = Tail · E      （e^(Tail·r) の微分は Tail · e^(Tail·r)）
//   dh/dr = E · ( Tail·sin(...) + k·cos(...) )
//
// r = |p - c| を x で微分すると (p.x - c.x) / r なので:
//   ∂h/∂x = dh/dr · (p.x - c.x) / r
//   ∂h/∂z = dh/dr · (p.y - c.y) / r
//
void AddRipple(float4 ripple, float2 p, inout float height, inout float2 slope)
{
    const float2 center = ripple.xy;
    const float startTime = ripple.z;
    const float strength = RippleStrength * ripple.w;

    if (startTime < 0.0f)
        return;

    const float age = Time - startTime;
    const float front = RippleSpeed * age;

    const float2 toPoint = p - center;
    const float r = length(toPoint) + 0.0001f;   //中心で 0 で割らないように
    if (r > front)
        return;

    const float k = 2.0f * PI / RippleWavelength;
    const float envelope = strength * exp(-RippleFade * age) * exp(-RippleTail * (front - r));
    const float phase = k * (r - front);

    height += envelope * sin(phase);

    const float dhdr = envelope * (RippleTail * sin(phase) + k * cos(phase));
    slope += dhdr * (toPoint / r);
}


void main(in VS_IN In, out WATER_PS_IN Out)
{
    //板の上の位置（ワールド座標）。波はワールドの XZ で計算する（板を動かしても波が一緒に動かない）
    float4 worldPosition = mul(float4(In.Position.xyz, 1.0f), World);

    float height = 0.0f;
    float2 slope = float2(0.0f, 0.0f);   //(∂h/∂x, ∂h/∂z)

    [unroll]
    for (int i = 0; i < WATER_WAVE_COUNT; ++i)
        AddWave(Waves[i], WaveSpeeds[i], worldPosition.xz, height, slope);

    //波紋は足し算で重ねる（輪同士がぶつかると、山と山は高く、山と谷は打ち消し合う）
    [unroll]
    for (int j = 0; j < WATER_RIPPLE_COUNT; ++j)
        AddRipple(Ripples[j], worldPosition.xz, height, slope);

    //--- 岸辺で波を弱める -------------------------------------------
    // 頂点カラーの r に「真下の地面の高さ」が入っている（Water::BakeGroundHeights）
    //   深さ   d = 静かな水面の高さ - 地面の高さ
    //   弱め方 s = saturate(d / ShoreFadeDepth)   （深い所で 1、岸に近づくと 0 へ、陸の上はずっと 0）
    // 波の高さと傾きに s を掛ける。
    //
    // 谷が地面より下に出ないか（地面が見えないか）の確かめ:
    //   谷の一番低い所 = 水面 - (波の高さの合計 A) · s = 水面 - A · d / F
    //   これが地面（= 水面 - d）より上にあればよい:  A · d / F < d  →  A < F
    //   つまり ShoreFadeDepth を「波の高さの合計」より大きくしておけば、岸辺で穴が開かない
    //
    // 本当は s も場所で変わるので、傾きには h · ∂s/∂x の分も足すべきだが、
    // s はゆっくり変わるので省いている（見た目ではほぼ分からない）
    const float groundY = In.Diffuse.x;
    const float depth = worldPosition.y - groundY;
    const float shore = saturate(depth / ShoreFadeDepth);
    height *= shore;
    slope *= shore;

    worldPosition.y += height;

    Out.WorldPosition = worldPosition.xyz;
    Out.Normal = normalize(float3(-slope.x, 1.0f, -slope.y));

    matrix viewProjection = mul(View, Projection);
    Out.Position = mul(worldPosition, viewProjection);
}
