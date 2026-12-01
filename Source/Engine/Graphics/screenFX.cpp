#include "Engine/Graphics/screenFX.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Scene/sceneManager.h"
#include "Engine/Scene/world.h"
#include "Engine/Graphics/PostEffect/postEffectManager.h"
#include "Engine/Graphics/PostEffect/bloom.h"
#include "Engine/Graphics/PostEffect/radialBlur.h"

#include <algorithm>

namespace
{
    //--- 状態 -----------------------------------------------------

    ScreenFX::Settings s_Settings;

    float s_Impact = 0.0f;       //1 → 0 に減っていく
    float s_SpeedTarget = 0.0f;
    float s_Speed = 0.0f;        //s_SpeedTarget に滑らかに近づく

    float Saturate(float v) { return std::clamp(v, 0.0f, 1.0f); }

    //ScreenFX はどのオブジェクトにも属さないアプリ全体の処理なので、今のシーンの World のカメラを使う
    Camera* ActiveCamera()
    {
        World* world = SceneManager::GetCurrentWorld();
        return world ? world->GetActiveCamera() : nullptr;
    }
}


void ScreenFX::SetSettings(const Settings& settings)
{
    s_Settings = settings;
}


const ScreenFX::Settings& ScreenFX::GetSettings()
{
    return s_Settings;
}


void ScreenFX::Impact(float strength)
{
    strength = Saturate(strength);
    s_Impact = std::max(s_Impact, strength);

    if (Camera* camera = ActiveCamera())
        camera->Shake(s_Settings.ShakeBase + strength * s_Settings.ShakeScale, s_Settings.ShakeDuration);
}


void ScreenFX::SetSpeed(float speed)
{
    s_SpeedTarget = Saturate(speed);
}


void ScreenFX::Update(float deltaTime)
{
    const Settings& s = s_Settings;

    s_Impact = std::max(s_Impact - s.ImpactFadeSpeed * deltaTime, 0.0f);
    s_Speed += (s_SpeedTarget - s_Speed) * std::min(s.SpeedFollowSpeed * deltaTime, 1.0f);

    //衝撃は最初が強く、後は素早く消える方が気持ちいいので2乗にする
    const float impact = s_Impact * s_Impact;

    if (Camera* camera = ActiveCamera())
        camera->SetFov(s.BaseFov + s.SpeedFov * s_Speed + s.ImpactFov * impact);

    if (auto* bloom = PostEffectManager::GetEffect<Bloom>())
        bloom->SetIntensity(s.BaseBloom + s.ImpactBloom * impact);

    if (auto* blur = PostEffectManager::GetEffect<RadialBlur>())
    {
        blur->SetIntensity(s.SpeedBlur * s_Speed + s.ImpactBlur * impact);
        blur->SetChromatic(s.SpeedChromatic * s_Speed + s.ImpactChromatic * impact);
        blur->SetVignette(s.SpeedVignette * s_Speed + s.ImpactVignette * impact);

        //何も起きていない時はパス自体を省く
        blur->SetEnabled(s_Speed > 0.001f || impact > 0.001f);
    }
}


void ScreenFX::Reset()
{
    s_Impact = 0.0f;
    s_SpeedTarget = 0.0f;
    s_Speed = 0.0f;
    Update(0.0f);
}
