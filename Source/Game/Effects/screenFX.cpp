#include "Game/Effects/screenFX.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Scene/sceneManager.h"
#include "Engine/Scene/world.h"
#include "Engine/Graphics/PostEffect/postEffectManager.h"
#include "Engine/Graphics/PostEffect/bloom.h"
#include "Engine/Graphics/PostEffect/radialBlur.h"

#include <algorithm>

namespace
{
    //--- 調整用の定数 ---------------------------------------------

    constexpr float ImpactFadeSpeed = 3.5f;   //衝撃が収まる速さ（1/秒）。大きいほど一瞬で消える
    constexpr float SpeedFollowSpeed = 4.0f;  //スピード感が目標に追いつく速さ

    constexpr float BaseFov = 45.0f;
    constexpr float SpeedFov = 12.0f;         //スピード最大で視野角をこれだけ広げる
    constexpr float ImpactFov = -4.0f;        //衝撃の瞬間に少しズームイン（ぐっと寄る）

    constexpr float ShakeBase = 0.15f;        //衝撃の揺れ = Base + strength * Scale
    constexpr float ShakeScale = 0.45f;
    constexpr float ShakeDuration = 0.35f;

    constexpr float ImpactBloom = 1.5f;       //衝撃の瞬間にブルームで画面を光らせる

    constexpr float SpeedBlur = 0.3f;         //放射ブラー
    constexpr float ImpactBlur = 0.5f;
    constexpr float SpeedChromatic = 0.4f;    //色収差
    constexpr float ImpactChromatic = 1.0f;
    constexpr float SpeedVignette = 0.5f;     //周辺減光
    constexpr float ImpactVignette = 0.3f;

    //--- 状態 -----------------------------------------------------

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


void ScreenFX::Impact(float strength)
{
    strength = Saturate(strength);
    s_Impact = std::max(s_Impact, strength);

    if (Camera* camera = ActiveCamera())
        camera->Shake(ShakeBase + strength * ShakeScale, ShakeDuration);
}


void ScreenFX::SetSpeed(float speed)
{
    s_SpeedTarget = Saturate(speed);
}


void ScreenFX::Update(float deltaTime)
{
    s_Impact = std::max(s_Impact - ImpactFadeSpeed * deltaTime, 0.0f);
    s_Speed += (s_SpeedTarget - s_Speed) * std::min(SpeedFollowSpeed * deltaTime, 1.0f);

    //衝撃は最初が強く、後は素早く消える方が気持ちいいので2乗にする
    const float impact = s_Impact * s_Impact;

    if (Camera* camera = ActiveCamera())
        camera->SetFov(BaseFov + SpeedFov * s_Speed + ImpactFov * impact);

    if (auto* bloom = PostEffectManager::GetEffect<Bloom>())
        bloom->SetIntensity(ImpactBloom * impact);

    if (auto* blur = PostEffectManager::GetEffect<RadialBlur>())
    {
        blur->SetIntensity(SpeedBlur * s_Speed + ImpactBlur * impact);
        blur->SetChromatic(SpeedChromatic * s_Speed + ImpactChromatic * impact);
        blur->SetVignette(SpeedVignette * s_Speed + ImpactVignette * impact);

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
