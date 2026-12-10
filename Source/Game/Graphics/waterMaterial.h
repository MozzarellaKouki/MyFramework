#pragma once
#include "Engine/Core/main.h"
#include "Engine/Core/mathUtils.h"

//--------------------------------------------------------------
// WaterMaterial（水の見た目 = シェーダー + 定数バッファ + 設定値）
//
// 「どう描くか」だけを持ち、「何を描くか（メッシュ・位置）」は持たない。
// 描く側は、メッシュを描く直前に Bind を呼ぶ。
//
//   material.Init();
//   material.GetSettings().Waves[0].Amplitude = 0.5f;          //見た目の調整
//   ...
//   material.BindSurface(time, cameraPosition, ripples);       //水面（湖）を描く直前
//   lakeMesh->Draw();
//   material.BindBall(time, cameraPosition, ballShape);        //水の玉を描く直前
//   ballMesh->Draw();
//
// 水面と水の玉は、頂点シェーダー（形の作り方）だけが違い、
// ピクセルシェーダー（色・夜空の映り込み）と設定値は同じものを使う。だから見た目がそろう。
//
// 【Engine への引っ越しについて】
// このファイルは Engine のものしか include していないので、
// Engine/Graphics へそのまま移せる。Engine のマテリアルの仕組みができたら、
// 「シェーダーと定数バッファを持って Bind する」という形をそちらに合わせる。
//--------------------------------------------------------------

//進む波1本分
struct WaterWave
{
    float DirectionX = 1.0f;    //進む向き（長さは Bind で 1 にそろえるので、だいたいでよい）
    float DirectionZ = 0.0f;
    float Wavelength = 10.0f;   //山から山までの距離
    float Amplitude = 0.3f;     //高さ
    float Speed = 2.0f;         //1秒に進む距離
};

//波紋1つ分の状態（どこで、いつ始まったか）。持ち主はメッシュを持つ側
struct WaterRipple
{
    static constexpr int MaxCount = 4;   //同時に広がれる数。waterCommon.hlsl の WATER_RIPPLE_COUNT とそろえる

    float CenterX = 0.0f;
    float CenterZ = 0.0f;
    float StartTime = -1.0f;    //マイナスなら波紋なし
    float Strength = 1.0f;      //設定の「波紋の高さ」に掛ける倍率（小さな玉なら小さな波紋）
};

//水の玉の形（BindBall で渡す。玉ごとにちがう値）
struct WaterBallShape
{
    float MorphWeight = 0.0f;    //0: 球, 1: 立方体（1 を少し超えてもよい。行き過ぎて「ぷるん」）
    float WobbleAmount = 0.05f;  //表面のぷるぷるの強さ（玉の半径を 1 とした時の高さ）
    float WobblePhase = 0.0f;    //揺れのずらし（玉ごとに変えると、ばらばらに揺れる）
};

//見た目の調整値（ImGui で直接いじれるよう、ただの値の入れ物）
struct WaterSettings
{
    static constexpr int WaveCount = 3;   //waterCommon.hlsl の WATER_WAVE_COUNT とそろえる

    WaterWave Waves[WaveCount] =
    {
        { 1.0f,  0.3f, 14.0f, 0.35f, 2.5f },
        { -0.4f, 1.0f,  9.0f, 0.20f, 1.8f },
        { 0.7f, -0.8f,  5.0f, 0.08f, 3.0f },
    };

    //波紋の形
    float RippleStrength = 1.2f;
    float RippleSpeed = 14.0f;
    float RippleWavelength = 4.0f;
    float RippleFade = 0.5f;
    float RippleTail = 0.12f;

    //岸辺: 水の深さがこれより浅い所で波を弱める（ワールドの単位）
    //波の高さの合計（今は 0.35 + 0.20 + 0.08 + 波紋）より大きくしておくと、岸辺で地面が見える穴が開かない
    float ShoreFadeDepth = 2.0f;

    //水と地面の境目（深度を使う。SetSceneDepth で深度が渡された時だけ効く）
    float EdgeFadeDistance = 0.6f;   //境目からこの距離までを、だんだん透明にする（ふんわりした境目）
    float FoamWidth = 1.2f;          //境目からこの距離までに、泡（白っぽい帯）を出す
    float FoamStrength = 0.45f;      //泡の濃さ（0 で泡なし）

    //色
    DirectX::XMFLOAT3 WaterColor = { 0.02f, 0.10f, 0.16f };   //深い青緑
    float BaseAlpha = 0.65f;                                   //真上から見た時の不透明度
    DirectX::XMFLOAT3 SkyHorizon = { 0.20f, 0.08f, 0.30f };   //映り込む夜空の地平線（紫）
    float ReflectStrength = 0.45f;                             //真上から見た時の映り込み（フレネルの F0。本物の水は 0.02 だが、夜空を見せたいので強め）
    DirectX::XMFLOAT3 SkyZenith = { 0.01f, 0.01f, 0.05f };    //映り込む夜空の天頂（ほぼ黒）
    float StarDensity = 0.10f;                                 //星の多さ（0〜1）
};


class WaterMaterial
{
public:
    bool Init();     //失敗したら false（シェーダーが見つからない等）
    void Uninit();

    //シェーダーと定数バッファをセットする。ワールド行列は描く側が先にセットしておくこと

    //水面: 平らな板を、波と波紋で上下に動かす。ripples は WaterRipple::MaxCount 個の配列
    void BindSurface(float time, const Vector3& cameraPosition, const WaterRipple* ripples) const;

    //水の玉: 細かく分けた立方体（MeshBuilder::CreateSubdividedCube）を、球 ⇔ 立方体に変形する
    void BindBall(float time, const Vector3& cameraPosition, const WaterBallShape& shape) const;

    WaterSettings& GetSettings() { return m_Settings; }
    const WaterSettings& GetSettings() const { return m_Settings; }

    //水より先に描いたもの（地面など）の深度。毎フレーム、水を描く前に渡す（RenderTexture::CaptureDepth）
    //nullptr なら境目のなじませ・泡は使わない。持ち主は RenderTexture（ここでは Release しない）
    void SetSceneDepth(ID3D11ShaderResourceView* depth) { m_SceneDepth = depth; }

private:
    //水面と玉で共通の部分（b10 の中身・ピクセルシェーダー・半透明）
    void BindCommon(float time, const Vector3& cameraPosition, const WaterRipple* ripples) const;

    ID3D11VertexShader* m_SurfaceVertexShader = nullptr;
    ID3D11InputLayout* m_SurfaceInputLayout = nullptr;
    ID3D11VertexShader* m_BallVertexShader = nullptr;
    ID3D11InputLayout* m_BallInputLayout = nullptr;
    ID3D11PixelShader* m_PixelShader = nullptr;

    ID3D11Buffer* m_WaterBuffer = nullptr;   //b10: 時刻・波・波紋・色
    ID3D11Buffer* m_BallBuffer = nullptr;    //b11: 玉の形
    ID3D11ShaderResourceView* m_SceneDepth = nullptr;   //t1: 先に描いたものの深度（借りているだけ）

    WaterSettings m_Settings;
};
