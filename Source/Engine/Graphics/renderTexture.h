
#pragma once

#include <d3d11.h>

class RenderTexture
{
private:
    ID3D11Texture2D* m_Texture = nullptr;
    ID3D11RenderTargetView* m_RenderTargetView = nullptr;
    ID3D11ShaderResourceView* m_ShaderResourceView = nullptr;
    ID3D11Texture2D* m_DepthTexture = nullptr;
    ID3D11DepthStencilView* m_DepthStencilView = nullptr;

    //深度の写し（CaptureDepth で初めて使う時に作る）
    ID3D11Texture2D* m_DepthCopy = nullptr;
    ID3D11ShaderResourceView* m_DepthCopySRV = nullptr;

    int m_Width = 0;
    int m_Height = 0;

    inline static RenderTexture* s_Active = nullptr;   //今の描画先（SetRenderTarget した RenderTexture）

    bool CreateDepthCopy();

public:
    bool Init(int width, int height);
    void Uninit();

    void SetRenderTarget();

    ID3D11ShaderResourceView* GetShaderResourceView() const
    {
        return m_ShaderResourceView;
    }

    //今までに描いた分の深度を写し取って、シェーダーで読める形で返す（失敗したら nullptr）
    //描画中の深度バッファは「書き込み先」なので、そのままでは読めない。写しなら読める。
    //写すのは呼んだ瞬間の深度なので、それより後に描いたものは入らない
    //  例: 水を描く直前に呼ぶ → 地面までの深度が手に入る（水自身は入らない）
    ID3D11ShaderResourceView* CaptureDepth();

    //今の描画先の RenderTexture（画面に直接描いている時は nullptr）
    static RenderTexture* GetActive() { return s_Active; }
    static void ClearActive() { s_Active = nullptr; }
};
