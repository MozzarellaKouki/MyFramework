#pragma once

#include <memory>
#include <vector>
#include "Engine/Graphics/PostEffect/postEffect.h"
#include "Engine/Graphics/renderTexture.h"
#include "Engine/Graphics/PostEffect/fullscreenQuad.h"

class PostEffectManager
{
private:
    static std::vector<std::unique_ptr<PostEffect>> m_Effects;
    static RenderTexture m_Ping;
    static RenderTexture m_Pong;
    static FullscreenQuad m_Display;
    static bool m_Initialized;
    static bool m_DisplayInitialized;

public:
    static void Init();
    static void Uninit();
    static void Update();
    static void Draw(ID3D11ShaderResourceView* source);

    //エフェクト登録・取得
    inline static void AddEffect(std::unique_ptr<PostEffect> effect)
    {
        if (!effect) return;

        //同じ型がすでに登録されていないか確認
        for (auto& existing : m_Effects)
        {
            if (typeid(*existing) == typeid(*effect))
            {
                return;
            }
        }

        if (m_Initialized)
        {
            effect->Init();
        }

        m_Effects.push_back(std::move(effect));
    }


    template<typename T> inline static T* GetEffect()
    {
        for (auto& effect : m_Effects)
        {
            if (T* result = dynamic_cast<T*>(effect.get()))
            {
                return result;
            }
        }

        return nullptr;
    }



};
