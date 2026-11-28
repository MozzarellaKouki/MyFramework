#pragma once
#include "Engine/Scene/sceneManager.h"
#include "Engine/Object/gameObject.h"
#include <vector>
#include <memory>


class Polygon2D;
class Camera;

class GameOverScene : public Scene
{

private:

    Polygon2D* m_Polygon;
    Camera* m_Camera;

public:



    void Init() override;

    void Update() override;

    void Draw() override;

    void Uninit() override;

};

