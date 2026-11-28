#pragma once
#include "Engine/Core/main.h"
#include "Engine/Object/spatialObject.h"
#include "Engine/Core/mathUtils.h" 
#include "Engine/Object/transform.h"

class Camera : public SpatialObject
{
private:
    Vector3 m_Target;
    Vector3 m_Up;

    DirectX::XMMATRIX m_ViewMatrix{};
    DirectX::XMMATRIX m_ProjectionMatrix{};
    DirectX::XMMATRIX m_BillboardMatrix{};
    DirectX::XMMATRIX m_ViewProjectionMatrix{};

    float m_Speed = 0.1f;

    SpatialObject* m_FollowTarget{};

    float m_FovDegrees = 45.0f; //視野角（広げるとスピード感が出る）

    //揺れ
    float m_ShakeStrength = 0.0f;
    float m_ShakeDuration = 0.0f;
    float m_ShakeTimer = 0.0f;

public:
    void Init();
    void Update(float deltaTime = 1.0f / 60.0f);
    void Apply();   //Rendererに渡す用（ビュー行列とプロジェクション行列）

    //strength の大きさで揺れ始め、duration 秒かけて収まる。揺れている途中なら強い方を採用
    void Shake(float strength, float duration);

    void SetFov(float degrees) { m_FovDegrees = degrees; }
    float GetFov() const { return m_FovDegrees; }

    void UpdateFollowTarget();





    void SetTarget(SpatialObject* target){m_FollowTarget = target; }
    void SetView(Vector3 view) { m_Target = view; }

    const DirectX::XMMATRIX& GetViewMatrix() const { return m_ViewMatrix; }
    const DirectX::XMMATRIX& GetProjectionMatrix() const { return m_ProjectionMatrix; }
    const DirectX::XMMATRIX& GetViewProjectionMatrix() const { return m_ViewProjectionMatrix; }
    const DirectX::XMMATRIX& GetBillboardMatrix() const { return m_BillboardMatrix; }
    


    Vector3 GetForward() const;

  


};