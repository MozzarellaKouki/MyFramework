#pragma once
#include <d3d11.h>
#include <wrl/client.h>

//--------------------------------------------------------------
// Texture
//
// シェーダーリソースビューを持つだけのリソース。
// ComPtr が持っているので、Texture が破棄されると自動で Release される。
//--------------------------------------------------------------
class Texture
{
public:

    Texture(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv, UINT width, UINT height)
        : m_SRV(std::move(srv))
        , m_Width(width)
        , m_Height(height)
    {}

    ID3D11ShaderResourceView* GetSRV() const { return m_SRV.Get(); }
    UINT GetWidth() const { return m_Width; }
    UINT GetHeight() const { return m_Height; }

private:

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_SRV;

	float m_Width = 0.0f;
	float m_Height = 0.0f;
};
