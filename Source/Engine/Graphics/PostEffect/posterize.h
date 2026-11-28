#pragma once

#include "Engine/Graphics/PostEffect/postEffect.h"
#include "Engine/Graphics/PostEffect/fullscreenQuad.h"

class Posterize : public PostEffect
{
private:
    FullscreenQuad m_Display;
    float m_Levels = 16.0f;

public:
    void Init() override;
    void Uninit() override;
    void Draw( ID3D11ShaderResourceView* source, RenderTexture& destination) override;

    void SetLevels(float levels);
    float GetLevels() const;
};
