#pragma once
#include "Engine/Scene/sceneManager.h"
#include "Engine/Object/gameObject.h"
#include <vector>
#include <memory>
#include "Engine/Graphics/numberRenderer.h"
#include "Engine/Audio/audio.h"
#include "Game/Objects/skyPlate.h"
#include "Game/Objects/player3D.h"


#include "Engine/Components/audioComponent.h"

class Polygon2D;
class Camera;

class GameScene : public Scene
{

private:

    Camera* m_Camera = nullptr;
    SkyPlate m_Skyplate;

    //Test
    int m_NextEnemyScore = 2000;

    NumberRenderer m_NumberRenderer;
    Player3D* m_Player = nullptr;

    void RegisterDebugCommands();

public:

    void Init() override;

    void Update() override;

    void Draw() override;

    void Uninit() override;

};
