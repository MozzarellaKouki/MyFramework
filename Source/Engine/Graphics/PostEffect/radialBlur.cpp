#include "Engine/Graphics/PostEffect/radialBlur.h"
#include "Engine/Graphics/renderer.h"

void RadialBlur::Init()
{
    if (m_Initialized) return;

    m_Quad.Init("Shader//radialBlurPS.cso");
    m_Initialized = true;
}

void RadialBlur::Uninit()
{
    if (!m_Initialized) return;

    m_Quad.Uninit();
    m_Initialized = false;
}

void RadialBlur::Draw(ID3D11ShaderResourceView* source, RenderTexture& destination)
{
    if (!m_Initialized || !source) return;

    RADIAL_BLUR params{};
    params.Strength = m_Intensity;
    params.Chromatic = m_Chromatic;
    params.Vignette = m_Vignette;
    Renderer::SetRadialBlur(params);

    destination.SetRenderTarget();
    m_Quad.Draw(source);
}
