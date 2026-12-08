//--------------------------------------------------------------
// 水面のピクセルシェーダー
//
// ・水面には「本当の空」ではなく「夜空」を映す（奇妙な演出）
//   夜空は画像を使わず、ここで計算して描く（グラデーション + 星雲 + またたく星）
// ・フレネル: 浅い角度で見るほど、よく映り込む（真上からだと水の色が見える）
//--------------------------------------------------------------
#include "waterCommon.hlsl"


//--- 乱数（同じ入力なら、いつも同じ 0〜1 を返す） ------------------
// 細かい数字に意味はない。「入力が少し変わると、結果がばらばらに変わる」ことだけが大事
float Hash31(float3 p)
{
    p = frac(p * 0.1031f);
    p += dot(p, p.zyx + 31.32f);
    return frac((p.x + p.y) * p.z);
}

float3 Hash33(float3 p)
{
    p = frac(p * float3(0.1031f, 0.1030f, 0.0973f));
    p += dot(p, p.yxz + 33.33f);
    return frac((p.xxy + p.yxx) * p.zyx);
}


//--- 星 ------------------------------------------------------------
// 向き dir を大きくして、空間を 1x1x1 の小部屋に区切る。
// 部屋ごとに乱数を引き、当たりの部屋にだけ星を1つ置く。
// 星は部屋の中央寄り（0.25〜0.75）に置くので、隣の部屋をはみ出さない。
float Stars(float3 dir)
{
    const float scale = 40.0f;           //大きいほど星が細かく、たくさんの部屋に分かれる
    const float3 p = dir * scale;
    const float3 cell = floor(p);
    const float3 local = frac(p);

    const float chance = Hash31(cell);
    const float isStar = step(chance, SkyZenith.a);   //当たり（chance <= 星の多さ）なら 1、外れなら 0

    const float3 starPosition = 0.25f + 0.5f * Hash33(cell + 17.0f);
    const float toStar = length(local - starPosition);
    const float shape = smoothstep(0.2f, 0.0f, toStar);      //中心ほど明るい点

    //星ごとにちがう速さ・タイミングで、またたく
    const float twinkle = 0.55f + 0.45f * sin(Time * (1.5f + chance * 40.0f) + chance * 300.0f);

    return isStar * shape * twinkle;
}


//--- 夜空の色（向き dir の先に見える色） ---------------------------
float3 NightSky(float3 dir)
{
    //水面で跳ね返った向きが下を向くこともある（波が急な所）。その時は上下を折り返す
    dir.y = abs(dir.y);

    //地平線 → 天頂のグラデーション
    const float up = saturate(dir.y);
    float3 color = lerp(SkyHorizon.rgb, SkyZenith.rgb, sqrt(up));

    //ゆっくり流れる星雲（sin を掛け合わせただけの、ぼんやりした模様）
    const float nebula =
        sin(dir.x * 3.1f + Time * 0.07f) *
        sin(dir.z * 2.3f - Time * 0.05f + 1.7f) *
        sin(dir.y * 4.0f + 0.5f);
    color += saturate(nebula) * float3(0.35f, 0.12f, 0.45f);    //紫
    color += saturate(-nebula) * float3(0.05f, 0.25f, 0.30f);   //青緑

    //星（少し黄色みのある白）
    color += Stars(dir) * float3(1.0f, 0.95f, 0.8f) * 3.0f;   //明るめにして、ブルームでにじませる

    return color;
}


void main(in WATER_PS_IN In, out float4 outColor : SV_Target)
{
    const float3 normal = normalize(In.Normal);
    const float3 view = normalize(In.WorldPosition - CameraPos);   //目 → 水面

    //水面で跳ね返った視線の向き。この先にあるものが水面に映る
    const float3 reflected = reflect(view, normal);
    const float3 sky = NightSky(reflected);

    //フレネル（Schlick の近似）
    //  cosθ = 視線と法線の角度。真上から見ると 1、水面すれすれだと 0
    //  F = F0 + (1 - F0) · (1 - cosθ)^5
    //  真上 (cosθ = 1) → F = F0（少しだけ映る）、すれすれ (cosθ = 0) → F = 1（全部映る）
    const float f0 = SkyHorizon.a;
    const float cosTheta = saturate(dot(-view, normal));
    const float fresnel = f0 + (1.0f - f0) * pow(1.0f - cosTheta, 5.0f);

    //映り込みが強い所ほど、色は夜空に、不透明度は 1 に近づく
    outColor.rgb = lerp(WaterColor.rgb, sky, fresnel);
    outColor.a = lerp(WaterColor.a, 1.0f, fresnel);
}
