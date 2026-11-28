#include "Engine/Graphics/numberRenderer.h"
#include <string>
#include "Engine/Graphics/renderer.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/texture.h"

void NumberRenderer::Init()
{
    m_NumberSprite.Init();
    m_NumberSprite.SetTexture(ResourceManager::Load<Texture>(L"Asset/Texture/NumberSpriteSheet.png"));
}


void NumberRenderer::Uninit()
{
    m_NumberSprite.Uninit();
}


void NumberRenderer::Draw(int number, float x, float y)
{
    std::string str = std::to_string(number);

    const float size = 32.0f;

    for (int i = 0; i < str.size(); i++)
    {
        int digit = str[i] - '0';

        SPRITE_ANIMATION anim{};
        anim.Frame = digit;
        anim.Columns = 5;
        anim.Rows = 5;

        Renderer::SetSpriteAnimation(anim);

        m_NumberSprite.SetPosition
        (
            x + i * size,
            y
        );

        m_NumberSprite.SetSize
        (
            size,
            size
        );

        m_NumberSprite.Draw();
    }
}