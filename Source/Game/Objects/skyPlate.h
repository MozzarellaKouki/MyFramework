#pragma once

#include "Engine/Object/spatialObject.h"
#include "Engine/Object/transform.h"
#include "Engine/Graphics/polygon3D.h"

class Camera;

class SkyPlate : public SpatialObject
{
private:
    Camera* m_Camera = nullptr;

    Polygon3D m_Polygon;

public:
    void Init() override;
    void Update(float deltaTime) override;
    void Draw() override;
    void Uninit() override;

    void SetCamera(Camera* camera);

    //空の画像に掛ける色（夜は暗い青を掛けて、昼の空を夜空っぽくする）
    void SetColor(const DirectX::XMFLOAT4& color) { m_Polygon.SetColor(color); }
};
