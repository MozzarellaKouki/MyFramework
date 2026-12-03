#include "Engine/Core/main.h"
#include "Engine/Input/keyboard.h"
#include "Game/Scenes/titleScene.h"
#include "Game/Scenes/gameScene.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Graphics/texture.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Object/transform.h"
#include "Game/Systems/gameObjectFactory.h"

#include <cmath>


namespace
{
    //--- 導入のカメラ（仮: 直線。Curve ができたら CameraPath に差し替える） ---
    const Vector3 IntroStartPosition = { -90.0f, 45.0f, -140.0f };
    const Vector3 IntroEndPosition = { 0.0f, 14.0f, -55.0f };
    const Vector3 IntroStartTarget = { 0.0f, 0.0f, 0.0f };
    const Vector3 IntroEndTarget = { 0.0f, 6.0f, 0.0f };

    constexpr float IntroDuration = 8.0f;
    constexpr float LogoDuration = 3.0f;
    constexpr float IdleDuration = 20.0f;   //操作がなければ、この後に最初へ戻る

    constexpr float LogoMaxAlpha = 0.9f;    //仮ロゴは画面全体を覆うので、背景が少し透けるように

    //仮のイージング（Easing ができたら差し替える）
    float SmoothStep(float t) { return t * t * (3.0f - 2.0f * t); }

    Vector3 Lerp(const Vector3& a, const Vector3& b, float t) { return a + (b - a) * t; }
}


void TitleScene::Init()
{
    m_Camera = m_World.CreateCamera();
    SetCamera(IntroStartPosition, IntroStartTarget);

    m_Skyplate.Init();
    m_Skyplate.SetCamera(m_Camera);

    GameObjectFactory::CreateField(m_World);

    m_Logo.Init();
    m_Logo.SetTexture(ResourceManager::Load<Texture>(L"Asset/texture/Title.png"));
    m_Logo.SetPosition(0.0f, 0.0f);
    m_Logo.SetSize(static_cast<float>(Engine::GetScreenWidth()), static_cast<float>(Engine::GetScreenHeight()));
    m_Logo.SetAlpha(0.0f);

    BuildTimeline();
}


void TitleScene::BuildTimeline()
{
    //① 導入: カメラが世界の上を飛んで、終点に近づく
    m_Timeline.Add("導入", IntroDuration, [this](float t)
    {
        const float s = SmoothStep(t);
        SetCamera(Lerp(IntroStartPosition, IntroEndPosition, s), Lerp(IntroStartTarget, IntroEndTarget, s));
    });

    //② ロゴ: フェードで出てくる（後でバネで弾ませる）
    //   導入を飛ばして来ることもあるので、カメラはこの区間が自分で置く
    m_Timeline.Add("ロゴ", LogoDuration, [this](float t)
    {
        UpdateIdleCamera();
        m_Logo.SetAlpha(LogoMaxAlpha * SmoothStep(t));
    });

    //③ 待機: 背景は動き続ける
    m_Timeline.Add("待機", IdleDuration, [this](float t)
    {
        UpdateIdleCamera();
        m_Logo.SetAlpha(LogoMaxAlpha);
    });

    //④ 最初に戻る: シーンごと作り直す（状態のリセット漏れが起きない）
    m_Timeline.OnFinished([this]
    {
        m_Leaving = true;
        SceneManager::ChangeScene(std::make_unique<TitleScene>());
    });
}


void TitleScene::SetCamera(const Vector3& position, const Vector3& target)
{
    m_Camera->GetTransform()->SetPosition(position);
    m_Camera->SetView(target);
}


void TitleScene::UpdateIdleCamera()
{
    //終点の周りを、ゆっくり左右に揺れる（止まった絵にしない）
    const float sway = std::sin(m_Elapsed * 0.3f) * 12.0f;
    const float bob = std::sin(m_Elapsed * 0.5f) * 2.0f;
    SetCamera(IntroEndPosition + Vector3(sway, bob, 0.0f), IntroEndTarget);
}


void TitleScene::Uninit()
{
    m_Logo.Uninit();
    m_Skyplate.Uninit();
}


void TitleScene::Update()
{
    if (m_Leaving)
        return;

    constexpr float dt = 1.0f / 60.0f;
    m_Elapsed += dt;

    //台本 → World の順（台本が動かしたカメラを、同じフレームで World が反映する）
    m_Timeline.Update(dt);
    if (m_Leaving)
        return;

    m_World.Update(dt);

    m_Skyplate.SetCamera(m_World.GetActiveCamera());
    m_Skyplate.Update(dt);

    if (Keyboard_IsKeyDownTrigger(KK_ENTER) || Keyboard_IsKeyDownTrigger(KK_SPACE))
    {
        const Timeline::Section* section = m_Timeline.GetCurrentSection();

        if (section != nullptr && section->Name == "導入")
        {
            m_Timeline.SkipTo("ロゴ");
        }
        else
        {
            m_Leaving = true;
            SceneManager::ChangeScene(std::make_unique<GameScene>());
        }
    }
}


void TitleScene::Draw()
{
    m_World.ApplyCamera();

    m_Skyplate.Draw();
    m_World.Draw();

    Renderer::Set2D();
    m_Logo.Draw();
}
