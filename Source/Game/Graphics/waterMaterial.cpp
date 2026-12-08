#include "Game/Graphics/waterMaterial.h"
#include "Engine/Graphics/renderer.h"

#include <cmath>


namespace
{
    constexpr UINT WaterBufferSlot = 10;   //waterCommon.hlsl の register(b10)

    //シェーダーの cbuffer WaterBuffer と、並び・大きさを1バイトもずらさずにそろえる
    //（GPU は 16 バイト単位で読むので、float4 1つ分ずつ区切って並べる）
    struct WaterConstants
    {
        float Time;
        DirectX::XMFLOAT3 CameraPosition;

        DirectX::XMFLOAT4 Waves[WaterSettings::WaveCount];   //向きx, 向きz, 波長, 振幅
        DirectX::XMFLOAT4 WaveSpeeds;

        DirectX::XMFLOAT2 RippleCenter;
        float RippleStartTime;
        float RippleStrength;

        float RippleSpeed;
        float RippleWavelength;
        float RippleFade;
        float RippleTail;

        DirectX::XMFLOAT4 WaterColor;    //rgb + 不透明度
        DirectX::XMFLOAT4 SkyHorizon;    //rgb + 映り込みの強さ
        DirectX::XMFLOAT4 SkyZenith;     //rgb + 星の多さ
    };
    static_assert(sizeof(WaterConstants) % 16 == 0, "定数バッファは 16 バイトの倍数にすること");
    static_assert(WaterSettings::WaveCount == 3, "waterCommon.hlsl の WATER_WAVE_COUNT も変えること");
}


bool WaterMaterial::Init()
{
    Renderer::CreateVertexShader(&m_VertexShader, &m_InputLayout, "Shader//waterVS.cso");
    Renderer::CreatePixelShader(&m_PixelShader, "Shader//waterPS.cso");

    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = sizeof(WaterConstants);
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    Renderer::GetDevice()->CreateBuffer(&desc, nullptr, &m_ConstantBuffer);

    return m_VertexShader && m_PixelShader && m_InputLayout && m_ConstantBuffer;
}


void WaterMaterial::Uninit()
{
    if (m_ConstantBuffer) { m_ConstantBuffer->Release(); m_ConstantBuffer = nullptr; }
    if (m_InputLayout)    { m_InputLayout->Release();    m_InputLayout = nullptr; }
    if (m_PixelShader)    { m_PixelShader->Release();    m_PixelShader = nullptr; }
    if (m_VertexShader)   { m_VertexShader->Release();   m_VertexShader = nullptr; }
}


void WaterMaterial::Bind(float time, const Vector3& cameraPosition, const WaterRipple& ripple) const
{
    if (!m_ConstantBuffer)
        return;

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

    constants.RippleCenter = { ripple.CenterX, ripple.CenterZ };
    constants.RippleStartTime = ripple.StartTime;
    constants.RippleStrength = s.RippleStrength;
    constants.RippleSpeed = s.RippleSpeed;
    constants.RippleWavelength = (s.RippleWavelength > 0.1f) ? s.RippleWavelength : 0.1f;
    constants.RippleFade = s.RippleFade;
    constants.RippleTail = s.RippleTail;

    constants.WaterColor = { s.WaterColor.x, s.WaterColor.y, s.WaterColor.z, s.BaseAlpha };
    constants.SkyHorizon = { s.SkyHorizon.x, s.SkyHorizon.y, s.SkyHorizon.z, s.ReflectStrength };
    constants.SkyZenith = { s.SkyZenith.x, s.SkyZenith.y, s.SkyZenith.z, s.StarDensity };

    ID3D11DeviceContext* context = Renderer::GetDeviceContext();
    context->UpdateSubresource(m_ConstantBuffer, 0, nullptr, &constants, 0, 0);

    context->IASetInputLayout(m_InputLayout);
    context->VSSetShader(m_VertexShader, nullptr, 0);
    context->PSSetShader(m_PixelShader, nullptr, 0);
    context->VSSetConstantBuffers(WaterBufferSlot, 1, &m_ConstantBuffer);
    context->PSSetConstantBuffers(WaterBufferSlot, 1, &m_ConstantBuffer);

    Renderer::SetBlendMode(BlendMode::Alpha);
}
