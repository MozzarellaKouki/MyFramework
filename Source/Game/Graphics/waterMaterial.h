#pragma once
#include "Engine/Core/main.h"
#include "Engine/Core/mathUtils.h"

//--------------------------------------------------------------
// WaterMaterial（水面の見た目 = シェーダー + 定数バッファ + 設定値）
//
// 「どう描くか」だけを持ち、「何を描くか（メッシュ・位置）」は持たない。
// 描く側（Water オブジェクト）は、メッシュを描く直前に Bind() を呼ぶ。
//
//   material.Init();
//   material.GetSettings().Waves[0].Amplitude = 0.5f;   //見た目の調整
//   ...
//   material.Bind(time, cameraPosition, ripple);        //描く直前
//   mesh->Draw();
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
    float CenterX = 0.0f;
    float CenterZ = 0.0f;
    float StartTime = -1.0f;    //マイナスなら波紋なし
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
    void Bind(float time, const Vector3& cameraPosition, const WaterRipple& ripple) const;

    WaterSettings& GetSettings() { return m_Settings; }
    const WaterSettings& GetSettings() const { return m_Settings; }

private:
    ID3D11VertexShader* m_VertexShader = nullptr;
    ID3D11PixelShader* m_PixelShader = nullptr;
    ID3D11InputLayout* m_InputLayout = nullptr;
    ID3D11Buffer* m_ConstantBuffer = nullptr;

    WaterSettings m_Settings;
};
