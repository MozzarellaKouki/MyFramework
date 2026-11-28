#include "Engine/Components/meshRendererComponent.h"
#include "Engine/Object/transform.h"
#include "Engine/Object/gameObject.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/texture.h"

ID3D11InputLayout* MeshRendererComponent::s_VertexLayout = nullptr;
ID3D11VertexShader* MeshRendererComponent::s_VertexShader = nullptr;
ID3D11PixelShader* MeshRendererComponent::s_PixelShader = nullptr;
unsigned int MeshRendererComponent::s_ReferenceCount = 0;

void MeshRendererComponent::Init()
{
    m_Transform = RequireTransform("MeshRendererComponent");

    if (m_Initialized)
        return;

    if (s_ReferenceCount == 0)
    {
        Renderer::CreateVertexShader(
            &s_VertexShader,
            &s_VertexLayout,
            "Shader//unlitTextureVS.cso");
        Renderer::CreatePixelShader(
            &s_PixelShader,
            "Shader//unlitTexturePS.cso");
    }

    ++s_ReferenceCount;
    m_Initialized = true;
}

void MeshRendererComponent::Uninit()
{
    if (!m_Initialized)
        return;

    m_Initialized = false;
    if (s_ReferenceCount > 0)
        --s_ReferenceCount;

    if (s_ReferenceCount == 0)
    {
        if (s_PixelShader)
        {
            s_PixelShader->Release();
            s_PixelShader = nullptr;
        }
        if (s_VertexShader)
        {
            s_VertexShader->Release();
            s_VertexShader = nullptr;
        }
        if (s_VertexLayout)
        {
            s_VertexLayout->Release();
            s_VertexLayout = nullptr;
        }
    }
}

void MeshRendererComponent::Draw()
{
    if (!m_Initialized || !GetOwner())
        return;

    //共有メッシュならハンドルから取り出す（シーン切替などで解放済みなら nullptr）
    const Mesh* mesh = m_MeshHandle.IsValid() ? ResourceManager::Get(m_MeshHandle) : m_Mesh;
    if (!mesh)
        return;

    Transform* transform = m_Transform;
    if (!transform)
        return;

    ID3D11DeviceContext* context = Renderer::GetDeviceContext();
    context->IASetInputLayout(s_VertexLayout);
    context->VSSetShader(s_VertexShader, nullptr, 0);
    context->PSSetShader(s_PixelShader, nullptr, 0);

    SPRITE_ANIMATION animation{};
    animation.Frame = 0;
    animation.Columns = 1;
    animation.Rows = 1;
    Renderer::SetSpriteAnimation(animation);
    //見た目だけの拡縮：pivot を原点に移す → 拡縮 → 戻す → いつものワールド行列
    const DirectX::XMMATRIX visual =
        DirectX::XMMatrixTranslation(-m_VisualPivot.x, -m_VisualPivot.y, -m_VisualPivot.z) *
        DirectX::XMMatrixScaling(m_VisualScale.x, m_VisualScale.y, m_VisualScale.z) *
        DirectX::XMMatrixTranslation(m_VisualPivot.x, m_VisualPivot.y, m_VisualPivot.z);
    Renderer::SetWorldMatrix(visual * transform->GetWorldMatrix());

    MATERIAL material{};
    material.Diffuse = m_Material.color;
    const Texture* texture = ResourceManager::Get(m_Material.texture);
    ID3D11ShaderResourceView* srv = texture ? texture->GetSRV() : nullptr;
    material.TextureEnable = (srv != nullptr);
    Renderer::SetMaterial(material);
    context->PSSetShaderResources(0, 1, &srv);

    mesh->Draw();
}