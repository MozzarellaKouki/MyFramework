//--------------------------------------------------------------
// 水面のピクセルシェーダー
//
// ・水面には「本当の空」ではなく「夜空」を映す（奇妙な演出）
//   夜空は画像を使わず、ここで計算して描く（グラデーション + 星雲 + またたく星）
// ・フレネル: 浅い角度で見るほど、よく映り込む（真上からだと水の色が見える）
// ・境目（Depth Fade）: 水の後ろにある地面までの距離が近い所ほど透明にし、泡を足す
//--------------------------------------------------------------
#include "waterCommon.hlsl"

//水より先に描いたもの（地面など）の深度（0〜1）。RenderTexture::CaptureDepth の写し
Texture2D<float> SceneDepth : register(t1);


//--- 深度（0〜1）→ カメラからの距離 ---------------------------------
// 深度バッファの値は距離そのものではなく、近くほど細かく記録された 0〜1 の値。
// 透視投影（XMMatrixPerspectiveFovLH）では、カメラからの奥行き z に対して
//   深度 d = P33 + P43 / z          （P33, P43 はプロジェクション行列の成分）
// なので、z について解くと
//   d - P33 = P43 / z   →   z = P43 / (d - P33)
// （Projection はシェーダーに渡す前に転置されているので、._33 / ._43 が数学の P33 / P43 と同じ）
float DepthToViewZ(float depth)
{
    return Projection._43 / (depth - Projection._33);
}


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

    //--- 境目（Depth Fade） -------------------------------------------
    // 同じピクセルの「水までの距離」と「その奥の地面までの距離」を比べる。
    //   厚み = 地面までの距離 - 水までの距離    （視線の方向に見た、水の厚み）
    // 厚みが小さい所 = 地面のすぐ上 = 境目。そこだけ透明にし、白っぽい泡を足す
    if (EdgeFade.w > 0.5f)
    {
        //In.Position.xy はこのピクセルの画面上の位置（ピクセル単位）、z はこのピクセルの深度
        const float groundZ = DepthToViewZ(SceneDepth.Load(int3(In.Position.xy, 0)));
        const float waterZ = DepthToViewZ(In.Position.z);
        const float thickness = max(groundZ - waterZ, 0.0f);

        //泡: 境目で 1、FoamWidth 離れると 0。ゆっくり揺らして、止まった線に見えないようにする
        const float foamBase = 1.0f - saturate(thickness / EdgeFade.y);
        const float foamWave = 0.7f + 0.3f * sin(Time * 1.7f + In.WorldPosition.x * 1.3f + In.WorldPosition.z * 1.1f);
        const float foam = foamBase * foamBase * foamWave * EdgeFade.z;   //2乗して、境目の近くだけ濃くする
        outColor.rgb = lerp(outColor.rgb, float3(0.85f, 0.88f, 1.0f), foam);
        outColor.a = max(outColor.a, foam);

        //透明に: 境目で 0、EdgeFadeDistance 離れると 1
        outColor.a *= saturate(thickness / EdgeFade.x);
    }
}
