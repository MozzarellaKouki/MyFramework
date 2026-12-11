//--------------------------------------------------------------
// 光の粒のピクセルシェーダー（蛍の光など）
//
// 画像を使わず、板の中心からの距離だけで明るさを計算する。
//   ・芯（core）: 中心の小さく鋭い光。色を白に寄せる（本物の光は、明るい所ほど白く見える）
//   ・輪（halo）: 芯の周りに広がる、ぼんやりした色の光
// 計算なので、どれだけ大きくしても荒れない。
//
// 加算合成（BlendMode::Additive: 出力の rgb をそのまま足す）で使う前提。
// なので rgb には、あらかじめ明るさ（不透明度）を掛けておく。
//--------------------------------------------------------------
#include "common.hlsl"

cbuffer GlowBuffer : register(b12)
{
    float CoreRadius;      //芯の大きさ（板の半径を 1 とした割合）
    float CoreWhiteness;   //芯をどれだけ白くするか
    float HaloFalloff;     //輪の消え方（大きいほど小さくまとまる）
    float HaloStrength;    //輪の明るさ
}


void main(in PS_IN In, out float4 outColor : SV_Target)
{
    //--- 中心からの距離 r（中心 0、板の辺の真ん中で 1） ----------------
    // TexCoord は 0〜1。中心 (0.5, 0.5) を引くと -0.5〜0.5、2 倍して -1〜1
    const float2 fromCenter = (In.TexCoord - 0.5f) * 2.0f;
    const float r = length(fromCenter);

    //--- 芯と輪（どちらもガウス関数 exp(-x²) の形） ---------------------
    // exp(-x²) は x = 0 で 1、x が大きくなるとなめらかに 0 へ近づく「釣り鐘」の形
    //   芯: x = r / CoreRadius → r = CoreRadius で exp(-1) ≈ 0.37 まで落ちる（小さく鋭い）
    //   輪: x² = HaloFalloff · r² → 例 5 なら、r = 0.5 で exp(-1.25) ≈ 0.29、r = 1 で exp(-5) ≈ 0.007
    const float coreX = r / CoreRadius;
    const float core = exp(-coreX * coreX);
    const float halo = exp(-HaloFalloff * r * r) * HaloStrength;

    //板の縁ではぴったり 0 にする（四角い板の形が見えないように。r ≥ 1 の角も 0）
    const float edge = 1.0f - smoothstep(0.85f, 1.0f, r);

    const float intensity = (core + halo) * edge * In.Diffuse.a;   //a には明滅・フェードが入っている

    //芯ほど白く: 色 → 白 を、芯の強さで混ぜる
    const float3 color = lerp(In.Diffuse.rgb, float3(1.0f, 1.0f, 1.0f), saturate(core * CoreWhiteness));

    outColor = float4(color * intensity, intensity);
}
