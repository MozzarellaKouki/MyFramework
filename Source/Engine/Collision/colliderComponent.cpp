#include "Engine/Collision/colliderComponent.h"
#include "Engine/Collision/collisionManager.h"
#include "Engine/Object/spatialObject.h"
#include "Engine/Object/transform.h"
#include "Engine/Scene/world.h"
#include "Engine/Core/debugUtils.h"


ColliderComponent::~ColliderComponent()
{
    // Uninit を経由せずに破棄された場合の保険
    Uninit();
}

void ColliderComponent::Init()
{
    m_SpatialOwner = RequireSpatialOwner("ColliderComponent");
    m_Transform = m_SpatialOwner ? m_SpatialOwner->GetTransform() : nullptr;

    if (m_Registered)
        return;

    //持ち主の World の当たり判定に登録する
    World* world = GetWorld();
    if (world == nullptr)
    {
        DebugLog("!!! ColliderComponent : World に属していないオブジェクトには当たり判定を付けられません（World::Create で作ってください） !!!");
        return;
    }

    m_Collisions = &world->GetCollisions();
    m_Collisions->Register(this);
    m_Registered = true;
}

void ColliderComponent::Uninit()
{
    if (m_Registered && m_Collisions)
    {
        m_Collisions->Unregister(this);
    }

    m_Registered = false;
    m_Collisions = nullptr;
}

Vector3 ColliderComponent::GetWorldScale() const
{
    const Transform* transform = GetTransform();
    return transform ? transform->GetScale() : Vector3(1.0f, 1.0f, 1.0f);
}

Vector3 ColliderComponent::GetCenter() const
{
    const Transform* transform = GetTransform();
    if (transform == nullptr)
        return m_Offset;

    const Vector3 scale = transform->GetScale();
    const Vector3 offset(m_Offset.x * scale.x, m_Offset.y * scale.y, m_Offset.z * scale.z);
    return transform->GetPosition() + offset;
}
