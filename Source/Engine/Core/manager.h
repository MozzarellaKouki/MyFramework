#pragma once

#include "Engine/Graphics/renderTexture.h"
#include <memory>

class Scene;

class Manager
{
private:
    static inline RenderTexture m_RenderTexture;

    static void RegisterDebugCommands();

public:
    static bool Init(std::unique_ptr<Scene> firstScene); //失敗したら作った分を片付けて false
    static void Uninit();
    static void Update();
    static void Draw();
};