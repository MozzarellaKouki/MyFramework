#include "Engine/Graphics/camera.h"
#include "Engine/Input/keyboard.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Object/transform.h"

#include <algorithm>


void Camera::Init()
{
    GetTransform()->SetPosition({ 0,1,-5 });
    m_Target = { 0.0f, 2.0f,  0.0f };
    m_Up = { 0.0f, 1.0f,  0.0f };

    m_ProjectionMatrix = DirectX::XMMatrixPerspectiveFovLH(DirectX::XMConvertToRadians(45.0f), (float)Engine::GetScreenWidth() / Engine::GetScreenHeight(), 0.1f, 1000.0f);

    m_Speed = 0.1f;

}


void Camera::Update(float deltaTime)
{
    UpdateFollowTarget();

    //揺れ：視点と注視点を同じだけずらす（向きは変えずに画面全体がガタッと動く）
    //Transform の位置は書き換えないので、揺れが積み重なってずれていくことはない
    Vector3 shake = { 0.0f, 0.0f, 0.0f };
    if (m_ShakeTimer > 0.0f)
    {
        m_ShakeTimer -= deltaTime;
        const float fade = std::max(m_ShakeTimer, 0.0f) / m_ShakeDuration; //だんだん弱く
        const float power = m_ShakeStrength * fade * fade;
        shake = { RandomRange(-1.0f, 1.0f) * power, RandomRange(-1.0f, 1.0f) * power, 0.0f };
    }

    Vector3 eyePos = GetTransform()->GetPosition() + shake;
    Vector3 targetPos = m_Target + shake;
    DirectX::XMVECTOR eye = DirectX::XMVectorSet(eyePos.x, eyePos.y, eyePos.z, 1.0f);
    DirectX::XMVECTOR target = DirectX::XMVectorSet(targetPos.x, targetPos.y, targetPos.z, 1.0f);
    DirectX::XMVECTOR up = DirectX::XMVectorSet(m_Up.x, m_Up.y, m_Up.z, 0.0f);

    m_ViewMatrix = DirectX::XMMatrixLookAtLH(eye, target, up);
    m_ProjectionMatrix = DirectX::XMMatrixPerspectiveFovLH(
        DirectX::XMConvertToRadians(m_FovDegrees), (float)Engine::GetScreenWidth() / Engine::GetScreenHeight(), 0.1f, 1000.0f);
    m_ViewProjectionMatrix = m_ViewMatrix * m_ProjectionMatrix;
    m_BillboardMatrix = XMMatrixInverse(nullptr, m_ViewMatrix);
    m_BillboardMatrix.r[3] = DirectX::XMVectorSet(0, 0, 0, 1);

}


void Camera::Apply()
{
    Renderer::SetViewMatrix(m_ViewMatrix);
    Renderer::SetProjectionMatrix(m_ProjectionMatrix); //視野角の変化を反映するため、自分の行列を使う
}


void Camera::Shake(float strength, float duration)
{
    if (duration <= 0.0f)
        return;

    //今の揺れの方が強ければ、そちらを残す
    const float current = (m_ShakeTimer > 0.0f) ? m_ShakeStrength * (m_ShakeTimer / m_ShakeDuration) : 0.0f;
    if (strength < current)
        return;

    m_ShakeStrength = strength;
    m_ShakeDuration = duration;
    m_ShakeTimer = duration;
}




void Camera::UpdateFollowTarget()
{
    if (m_FollowTarget)
    {
        auto transform = m_FollowTarget->GetTransform();

        if (transform)
        {
            Vector3 pos = transform->GetPosition();
            Vector3 rot = transform->GetRotation();

            float yaw = rot.y;

            Vector3 forward;

            forward.x = sinf(yaw);
            forward.y = 0.0f;
            forward.z = cosf(yaw);

            GetTransform()->SetPosition(
                {
                    pos.x - forward.x * 10.0f,
                    pos.y + 2.0f,
                    pos.z - forward.z * 10.0f
                });



            m_Target = { pos.x,  pos.y + 2.0f, pos.z };
        }
    }

}


Vector3 Camera::GetForward() const
{
    Vector3 eyePos = GetTransform()->GetPosition();

    Vector3 forward;
    forward.x = m_Target.x - eyePos.x;
    forward.y = m_Target.y - eyePos.y;
    forward.z = m_Target.z - eyePos.z;

    float length = sqrtf(
        forward.x * forward.x +
        forward.y * forward.y +
        forward.z * forward.z
    );

    if (length > 0.0f)
    {
        forward.x /= length;
        forward.y /= length;
        forward.z /= length;
    }

    return forward;
}
