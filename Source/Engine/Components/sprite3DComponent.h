#pragma once

#include "Engine/Object/component.h"
#include "Engine/Graphics/polygon3D.h"
#include "Engine/Object/transform.h"
#include "Engine/Components/spriteAnimationComponent.h"

#include <vector>
#include <memory>

class TransparentRenderManager;

enum class BillboardType
{
    None,
    Full,
    Horizontal,
    YAxis
};

class Sprite3DComponent : public Component
{
private:
    std::unique_ptr<Polygon3D> m_Sprite{};
    Transform* m_Transform{};

    BillboardType m_BillboardType = BillboardType::None;

    bool m_SortByDistance = false;
    bool m_Visible = true;

    //半透明の描画リスト（持ち主の World のもの）。登録中だけ値が入る
    TransparentRenderManager* m_TransparentList = nullptr;

    void RegisterTransparentSprite();
    void UnregisterTransparentSprite();

public:

    ~Sprite3DComponent() override
    {
        SetSortByDistance(false);
    }

    void Init() override;
    void Draw() override;

    void ApplyAnimation();
    void ApplyBillboard(Transform* transform);

    void SetSprite(const wchar_t* path);
    void SetBillboard(BillboardType type);
    void SetSortByDistance(bool enable);
    void SetVisible(bool visible) {  m_Visible = visible; }
    bool IsVisible() const { return m_Visible; }

  

    void RenderTransparent();

    Vector3 GetPosition() const;
    Polygon3D* GetPolygon();
    BillboardType GetBillboard() const;
};