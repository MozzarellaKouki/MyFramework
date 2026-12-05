#include "Engine/Animation/cameraPath.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Object/transform.h"


void CameraPath::AddPoint(const Vector3& position, const Vector3& target)
{
    m_Positions.AddPoint(position);
    m_Targets.AddPoint(target);
}


void CameraPath::Apply(Camera& camera, float t) const
{
    camera.GetTransform()->SetPosition(GetPosition(t));
    camera.SetView(GetTarget(t));
}
