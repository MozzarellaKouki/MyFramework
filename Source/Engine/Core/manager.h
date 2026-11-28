#pragma once

#include "Engine/Graphics/renderTexture.h"

class Bloom;
class GrayScale;

class Manager
{
private:
    static inline RenderTexture m_RenderTexture;

    static void RegisterDebugCommands();

public:
    static void Init();
    static void Uninit();
    static void Update();
    static void Draw();
};