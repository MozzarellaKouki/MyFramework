#include "Engine/Components/sprite3DComponent.h"
#include "Engine/Object/gameObject.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Resource/textureManager.h"
#include "Engine/Graphics/camera.h"

#include "Engine/Object/transform.h"
#include "Engine/Components/spriteAnimationComponent.h"
#include "Engine/Graphics/transparentRenderManager.h"

#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/texture.h"

#include "Engine/Core/debugUtils.h"
#include "Engine/Scene/world.h"


void Sprite3DComponent::Init()
{
    m_Transform = RequireTransform("Sprite3DComponent");
}


void Sprite3DComponent::Draw()
{
    //通常描画用。距離ソート対象ならここでは描画しない
    if (m_SortByDistance)
        return;

    if (!m_Transform)
        return;

    ApplyBillboard(m_Transform);
    ApplyAnimation();

    m_Sprite->Draw();
}

//============================
//透過Render関数
//============================

void Sprite3DComponent::RenderTransparent()
{
    //透過スプライト用の描画処理。透明描画マネージャーから呼ばれる。
    if (!m_Transform)
        return;

    ApplyBillboard(m_Transform);
    ApplyAnimation();

    m_Sprite->Draw();
}

//============================
//Apply関数
//============================

void Sprite3DComponent::ApplyAnimation()
{

    // デフォルト値
    SPRITE_ANIMATION data{};
    data.Frame = 0;
    data.Columns = 1;
    data.Rows = 1;

   
 
    auto* anim = GetOwner()->GetComponent<SpriteAnimationComponent>();
    if(anim)
    {
        data.Frame = anim->GetCurrentFrame();
        data.Columns = anim->GetColumns();
        data.Rows = anim->GetRows();
    }

    Renderer::SetSpriteAnimation(data);
}



void Sprite3DComponent::ApplyBillboard(Transform* transform)
{
    switch (m_BillboardType)
    {
    case BillboardType::None:
    {
        Renderer::SetWorldMatrix(transform->GetWorldMatrix());
        break;
    }

    case BillboardType::Full:
    {

        World* ownerWorld = GetWorld();
        Camera* cam = ownerWorld ? ownerWorld->GetActiveCamera() : nullptr;
        if (!cam)
        {
            Renderer::SetWorldMatrix(transform->GetWorldMatrix());
            return;
        }

        DirectX::XMMATRIX view = cam->GetViewMatrix();


        DirectX::XMMATRIX invView = XMMatrixInverse(nullptr, view);
        Vector3 pos = transform->GetPosition();
        Vector3 scale = transform->GetScale();


        //スケール
        DirectX::XMMATRIX s = DirectX::XMMatrixScaling(scale.x, scale.y, scale.z);

        //回転行列
        DirectX::XMMATRIX rot = invView;
        rot.r[3] = DirectX::XMVectorSet(0, 0, 0, 1); //平行移動を消す

        //平行移動
        DirectX::XMMATRIX t = DirectX::XMMatrixTranslation(pos.x, pos.y, pos.z);

        //S → R → T
        DirectX::XMMATRIX world = s * rot * t;

        Renderer::SetWorldMatrix(world);
        break;
    }


    case BillboardType::Horizontal:
    {
        Vector3 pos = transform->GetPosition();
        Vector3 scale = transform->GetScale();

        //スケール
        DirectX::XMMATRIX s = DirectX::XMMatrixScaling(
            scale.x,
            scale.y,
            scale.z
        );


        //地面に寝かせる回転
        DirectX::XMMATRIX rot =
            DirectX::XMMatrixRotationX(DirectX::XMConvertToRadians(90.0f));


        //座標
        DirectX::XMMATRIX t =
            DirectX::XMMatrixTranslation(
                pos.x,
                pos.y,
                pos.z
            );


        Renderer::SetWorldMatrix(
            s * rot * t
        );

        break;
    }
     
    }
}



//Setter
void Sprite3DComponent::SetSprite(const wchar_t* path)
{
    m_Sprite = std::make_unique<Polygon3D>();
    m_Sprite->Init();
    auto tex = ResourceManager::Load<Texture>(path);
    m_Sprite->SetTexture(tex);
}

void  Sprite3DComponent::SetBillboard(BillboardType type)
{
    m_BillboardType = type;
}

void Sprite3DComponent::SetSortByDistance(bool enable)
{
    if (m_SortByDistance == enable)
        return;

    m_SortByDistance = enable;

    if (enable)
    {
        RegisterTransparentSprite();
    }
    else
    {
        UnregisterTransparentSprite();
    }
}


Vector3  Sprite3DComponent::GetPosition() const
{
    if (!m_Transform)
    {
        return Vector3(0, 0, 0);
    }

    return m_Transform->GetPosition();
}



Polygon3D* Sprite3DComponent::GetPolygon()
{
    return m_Sprite.get();
}

BillboardType  Sprite3DComponent::GetBillboard() const
{
    return m_BillboardType;
}


//=================================
//　透過スプライトの登録・削除・描写
//=================================

void Sprite3DComponent::RegisterTransparentSprite()
{
    if (m_TransparentList)
        return;

    World* world = GetWorld();
    if (!world)
    {
        DebugLog("!!! Sprite3DComponent : World に属していないため半透明の描画リストに登録できません !!!");
        return;
    }

    m_TransparentList = &world->GetTransparent();
    m_TransparentList->AddSprite(this);
}



void Sprite3DComponent::UnregisterTransparentSprite()
{
    if (m_TransparentList)
    {
        m_TransparentList->RemoveSprite(this);
        m_TransparentList = nullptr;
    }
}
