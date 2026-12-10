#include "Game/Graphics/waterMaterial.h"
#include "Engine/Graphics/renderer.h"

#include <cmath>


namespace
{
    constexpr UINT WaterBufferSlot = 10;   //waterCommon.hlsl の register(b10)
    constexpr UINT BallBufferSlot = 11;    //waterBallVS.hlsl の register(b11)
    constexpr UINT SceneDepthSlot = 1;     //waterPS.hlsl の register(t1)

    //シェーダーの cbuffer WaterBuffer と、並び・大きさを1バイトもずらさずにそろえる
    //（GPU は 16 バイト単位で読むので、float4 1つ分ずつ区切って並べる）
    struct WaterConstants
    {
        float Time;
        DirectX::XMFLOAT3 CameraPosition;

        DirectX::XMFLOAT4 Waves[WaterSettings::WaveCount];   //向きx, 向きz, 波長, 振幅
        DirectX::XMFLOAT4 WaveSpeeds;

        float RippleStrength;
        float RippleSpeed;
        float RippleWavelength;
        float RippleFade;

        float RippleTail;
        float ShoreFadeDepth;
        DirectX::XMFLOAT2 RipplePadding;

        DirectX::XMFLOAT4 Ripples[WaterRipple::MaxCount];   //中心x, 中心z, 始まった時刻, 強さの倍率

        DirectX::XMFLOAT4 WaterColor;    //rgb + 不透明度
        DirectX::XMFLOAT4 SkyHorizon;    //rgb + 映り込みの強さ
        DirectX::XMFLOAT4 SkyZenith;     //rgb + 星の多さ
        DirectX::XMFLOAT4 EdgeFade;      //境目を透明にする距離, 泡の幅, 泡の濃さ, 深度があるか（1 / 0）
    };
    static_assert(sizeof(WaterConstants) % 16 == 0, "定数バッファは 16 バイトの倍数にすること");
    static_assert(WaterSettings::WaveCount == 3, "waterCommon.hlsl の WATER_WAVE_COUNT も変えること");
    static_assert(WaterRipple::MaxCount == 4, "waterCommon.hlsl の WATER_RIPPLE_COUNT も変えること");

    //waterBallVS.hlsl の cbuffer WaterBallBuffer とそろえる
    struct WaterBallConstants
    {
        float MorphWeight;
        float WobbleAmount;
        float WobblePhase;
        float Padding;
    };
    static_assert(sizeof(WaterBallConstants) % 16 == 0, "定数バッファは 16 バイトの倍数にすること");


    ID3D11Buffer* CreateConstantBuffer(UINT byteWidth)
    {
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = byteWidth;
        desc.Usage = D3D11_USAGE_DEFAULT;
        desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;

        ID3D11Buffer* buffer = nullptr;
        Renderer::GetDevice()->CreateBuffer(&desc, nullptr, &buffer);
        return buffer;
    }

    template<typename T>
    void SafeRelease(T*& resource)
    {
        if (resource)
        {
            resource->Release();
            resource = nullptr;
        }
    }
}


bool WaterMaterial::Init()
{
    Renderer::CreateVertexShader(&m_SurfaceVertexShader, &m_SurfaceInputLayout, "Shader//waterVS.cso");
    Renderer::CreateVertexShader(&m_BallVertexShader, &m_BallInputLayout, "Shader//waterBallVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "Shader//waterPS.cso");

    m_WaterBuffer = CreateConstantBuffer(sizeof(WaterConstants));
    m_BallBuffer = CreateConstantBuffer(sizeof(WaterBallConstants));

    return m_SurfaceVertexShader && m_SurfaceInputLayout &&
        m_BallVertexShader && m_BallInputLayout &&
        m_PixelShader && m_WaterBuffer && m_BallBuffer;
}


void WaterMaterial::Uninit()
{
    SafeRelease(m_BallBuffer);
    SafeRelease(m_WaterBuffer);
    SafeRelease(m_PixelShader);
    SafeRelease(m_BallInputLayout);
    SafeRelease(m_BallVertexShader);
    SafeRelease(m_SurfaceInputLayout);
    SafeRelease(m_SurfaceVertexShader);
}


void WaterMaterial::BindSurface(float time, const Vector3& cameraPosition, const WaterRipple* ripples) const
{
    if (!m_WaterBuffer)
        return;

    BindCommon(time, cameraPosition, ripples);

    ID3D11DeviceContext* context = Renderer::GetDeviceContext();
    context->IASetInputLayout(m_SurfaceInputLayout);
    context->VSSetShader(m_SurfaceVertexShader, nullptr, 0);
}


void WaterMaterial::BindBall(float time, const Vector3& cameraPosition, const WaterBallShape& shape) const
{
    if (!m_WaterBuffer || !m_BallBuffer)
        return;

    BindCommon(time, cameraPosition, nullptr);   //玉は波紋を使わない

    WaterBallConstants constants{};
    constants.MorphWeight = shape.MorphWeight;
    constants.WobbleAmount = shape.WobbleAmount;
    constants.WobblePhase = shape.WobblePhase;

    ID3D11DeviceContext* context = Renderer::GetDeviceContext();
    context->UpdateSubresource(m_BallBuffer, 0, nullptr, &constants, 0, 0);

    context->IASetInputLayout(m_BallInputLayout);
    context->VSSetShader(m_BallVertexShader, nullptr, 0);
    context->VSSetConstantBuffers(BallBufferSlot, 1, &m_BallBuffer);
}


void WaterMaterial::BindCommon(float time, const Vector3& cameraPosition, const WaterRipple* ripples) const
{
    const WaterSettings& s = m_Settings;

    WaterConstants constants{};
    constants.Time = time;
    constants.CameraPosition = { cameraPosition.x, cameraPosition.y, cameraPosition.z };

    float speeds[WaterSettings::WaveCount]{};
    for (int i = 0; i < WaterSettings::WaveCount; ++i)
    {
        const WaterWave& wave = s.Waves[i];

        //向きを長さ 1 にそろえる（シェーダーは長さ 1 の前提で計算している）
        float length = std::sqrt(wave.DirectionX * wave.DirectionX + wave.DirectionZ * wave.DirectionZ);
        if (length < 0.0001f)
            length = 1.0f;

        //波長 0 だと 0 で割るので、小さい値で止める
        const float wavelength = (wave.Wavelength > 0.1f) ? wave.Wavelength : 0.1f;

        constants.Waves[i] = { wave.DirectionX / length, wave.DirectionZ / length, wavelength, wave.Amplitude };
        speeds[i] = wave.Speed;
    }
    constants.WaveSpeeds = { speeds[0], speeds[1], speeds[2], 0.0f };

    constants.RippleStrength = s.RippleStrength;
    constants.RippleSpeed = s.RippleSpeed;
    constants.RippleWavelength = (s.RippleWavelength > 0.1f) ? s.RippleWavelength : 0.1f;
    constants.RippleFade = s.RippleFade;
    constants.RippleTail = s.RippleTail;
    constants.ShoreFadeDepth = (s.ShoreFadeDepth > 0.01f) ? s.ShoreFadeDepth : 0.01f;   //0 で割らないように

    for (int i = 0; i < WaterRipple::MaxCount; ++i)
    {
        //波紋が渡されなければ、全部「無し」（始まった時刻がマイナス）
        const WaterRipple ripple = ripples ? ripples[i] : WaterRipple{};
        constants.Ripples[i] = { ripple.CenterX, ripple.CenterZ, ripple.StartTime, ripple.Strength };
    }

    constants.WaterColor = { s.WaterColor.x, s.WaterColor.y, s.WaterColor.z, s.BaseAlpha };
    constants.SkyHorizon = { s.SkyHorizon.x, s.SkyHorizon.y, s.SkyHorizon.z, s.ReflectStrength };
    constants.SkyZenith = { s.SkyZenith.x, s.SkyZenith.y, s.SkyZenith.z, s.StarDensity };
    constants.EdgeFade = {
        (s.EdgeFadeDistance > 0.01f) ? s.EdgeFadeDistance : 0.01f,   //0 で割らないように
        (s.FoamWidth > 0.01f) ? s.FoamWidth : 0.01f,
        s.FoamStrength,
        m_SceneDepth ? 1.0f : 0.0f };

    ID3D11DeviceContext* context = Renderer::GetDeviceContext();
    context->UpdateSubresource(m_WaterBuffer, 0, nullptr, &constants, 0, 0);

    context->PSSetShader(m_PixelShader, nullptr, 0);
    context->VSSetConstantBuffers(WaterBufferSlot, 1, &m_WaterBuffer);
    context->PSSetConstantBuffers(WaterBufferSlot, 1, &m_WaterBuffer);
    context->PSSetShaderResources(SceneDepthSlot, 1, &m_SceneDepth);

    Renderer::SetBlendMode(BlendMode::Alpha);
}
