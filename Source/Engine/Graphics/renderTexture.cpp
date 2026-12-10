
#include "Engine/Core/main.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Graphics/renderTexture.h"

bool RenderTexture::Init(int width, int height)
{
    m_Width = width;
    m_Height = height;

    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = static_cast<UINT>(width);
    desc.Height = static_cast<UINT>(height);
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags =
        D3D11_BIND_RENDER_TARGET |
        D3D11_BIND_SHADER_RESOURCE;

    ID3D11Device* device = Renderer::GetDevice();

    HRESULT hr = device->CreateTexture2D(
        &desc, nullptr, &m_Texture);

    if (FAILED(hr))
        return false;

    hr = device->CreateRenderTargetView(
        m_Texture, nullptr, &m_RenderTargetView);

    if (FAILED(hr))
    {
        Uninit();
        return false;
    }

    // 深度バッファ用テクスチャを作成
    D3D11_TEXTURE2D_DESC depthDesc{};
    depthDesc.Width = static_cast<UINT>(m_Width);
    depthDesc.Height = static_cast<UINT>(m_Height);
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    //24bit 深度（16bit だと遠くで水面と地面がちらつく）+ 8bit ステンシル
    //TYPELESS（「中身の読み方を決めていない」形）で作っておくと、
    //深度バッファとしても（D24_UNORM_S8_UINT）、写しをシェーダーで読む時にも（R24_UNORM_X8_TYPELESS）使える
    depthDesc.Format = DXGI_FORMAT_R24G8_TYPELESS;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;


    hr = device->CreateTexture2D
    (
        &depthDesc,
        nullptr,
        &m_DepthTexture
    );

    if (FAILED(hr))
    {
        Uninit();
        return false;
    }


    //TYPELESS で作ったので、深度バッファとしての読み方をここで指定する
    D3D11_DEPTH_STENCIL_VIEW_DESC dsvDesc{};
    dsvDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    dsvDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;

    hr = device->CreateDepthStencilView
    (
        m_DepthTexture,
        &dsvDesc,
        &m_DepthStencilView
    );

    if (FAILED(hr))
    {
        Uninit();
        return false;
    }

    hr = device->CreateShaderResourceView( m_Texture, nullptr, &m_ShaderResourceView);

    if (FAILED(hr))
    {
        Uninit();
        return false;
    }

    return true;
}

void RenderTexture::Uninit()
{
    if (s_Active == this)
        s_Active = nullptr;

    if (m_DepthCopySRV)
    {
        m_DepthCopySRV->Release();
        m_DepthCopySRV = nullptr;
    }

    if (m_DepthCopy)
    {
        m_DepthCopy->Release();
        m_DepthCopy = nullptr;
    }

    if (m_ShaderResourceView)
    {
        m_ShaderResourceView->Release();
        m_ShaderResourceView = nullptr;
    }

    if (m_DepthStencilView)
    {
        m_DepthStencilView->Release();
        m_DepthStencilView = nullptr;
    }

    if (m_DepthTexture)
    {
        m_DepthTexture->Release();
        m_DepthTexture = nullptr;
    }

    if (m_RenderTargetView)
    {
        m_RenderTargetView->Release();
        m_RenderTargetView = nullptr;
    }

    if (m_Texture)
    {
        m_Texture->Release();
        m_Texture = nullptr;
    }

    m_Width = 0;
    m_Height = 0;
}

void RenderTexture::SetRenderTarget()
{
    ID3D11DeviceContext* context = Renderer::GetDeviceContext();

    s_Active = this;

    // RenderTextureを描画先に設定
    context->OMSetRenderTargets(
        1,
        &m_RenderTargetView,
        m_DepthStencilView
    );

    // ビューポートを設定
    D3D11_VIEWPORT viewport{};
    viewport.TopLeftX = 0.0f;
    viewport.TopLeftY = 0.0f;
    viewport.Width = static_cast<float>(m_Width);
    viewport.Height = static_cast<float>(m_Height);
    viewport.MinDepth = 0.0f;
    viewport.MaxDepth = 1.0f;

    context->RSSetViewports(1, &viewport);

    // RenderTextureをクリア
    float clearColor[4] = {
        0.2196f, 0.9137f, 0.5216f, 1.0f
    };

    context->ClearRenderTargetView(
        m_RenderTargetView,
        clearColor
    );

    // RenderTexture用の深度バッファをクリア
    context->ClearDepthStencilView(
        m_DepthStencilView,
        D3D11_CLEAR_DEPTH,
        1.0f,
        0
    );
}

bool RenderTexture::CreateDepthCopy()
{
    if (!m_DepthTexture)
        return false;

    //深度バッファと同じ大きさ・同じ形（TYPELESS）で、シェーダーから読むためのテクスチャ
    D3D11_TEXTURE2D_DESC desc{};
    m_DepthTexture->GetDesc(&desc);
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    ID3D11Device* device = Renderer::GetDevice();
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &m_DepthCopy)))
        return false;

    //読む時は「24bit を 0〜1 の深度として読み、残り 8bit（ステンシル）は使わない」
    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    if (FAILED(device->CreateShaderResourceView(m_DepthCopy, &srvDesc, &m_DepthCopySRV)))
    {
        m_DepthCopy->Release();
        m_DepthCopy = nullptr;
        return false;
    }
    return true;
}


ID3D11ShaderResourceView* RenderTexture::CaptureDepth()
{
    if (!m_DepthCopy && !CreateDepthCopy())
        return nullptr;

    //GPU の中でまるごと写す（CPU を通らないので速い）
    Renderer::GetDeviceContext()->CopyResource(m_DepthCopy, m_DepthTexture);
    return m_DepthCopySRV;
}
