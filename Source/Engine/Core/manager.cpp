#include "Engine/Core/main.h"
#include "Engine/Core/manager.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Scene/sceneManager.h"
#include "Engine/Audio/audioManager.h"
#include "Engine/Audio/audio.h"
#include "Engine/Input/keyboard.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/PostEffect/postEffectManager.h"
#include "Engine/Graphics/PostEffect/bloom.h"
#include "Engine/Graphics/PostEffect/grayScale.h"
#include "Engine/Graphics/PostEffect/posterize.h"
#include "Engine/Graphics/PostEffect/radialBlur.h"
#include "Engine/Graphics/screenFX.h"
#include "Engine/Core/debugCommands.h"
#include "Engine/Collision/collisionManager.h"
#include "Engine/Debug/debugUI.h"
#include <memory>



bool Manager::Init(std::unique_ptr<Scene> firstScene)
{
    Renderer::Init();

    if (!m_RenderTexture.Init(Engine::GetScreenWidth(), Engine::GetScreenHeight()))
    {
        MessageBox(nullptr, "Scene render texture initialization failed.", "Error", MB_OK);
        m_RenderTexture.Uninit();
        Renderer::Uninit();
        return false;
    }

    DebugUI::Init(GetWindow(), Renderer::GetDevice(), Renderer::GetDeviceContext());

    Audio::InitMaster();
    AudioManager::Init();
    SceneManager::Init(std::move(firstScene));
  

    //PostEffect Test
    PostEffectManager::AddEffect(std::make_unique<GrayScale>());
    PostEffectManager::AddEffect(std::make_unique<Bloom>());
    PostEffectManager::AddEffect(std::make_unique<Posterize>());
    PostEffectManager::AddEffect(std::make_unique<RadialBlur>()); //ScreenFX が必要な時だけ有効にする

    
    auto* grayscale = PostEffectManager::GetEffect<GrayScale>();
    grayscale->SetEnabled(true);
    grayscale->SetIntensity(0.0f);

    auto* bloom = PostEffectManager::GetEffect<Bloom>();
    bloom->SetEnabled(true);

    auto* posterize = PostEffectManager::GetEffect<Posterize>();
    posterize->SetEnabled(false);
    posterize->SetLevels(3);


  

    // エフェクトの初期化
    PostEffectManager::Init();

    RegisterDebugCommands();

    return true;
}

void Manager::Uninit()
{
    SceneManager::Uninit();
    AudioManager::Uninit();
    Audio::UninitMaster();
    ResourceManager::ReleaseAll(); //Renderer（デバイス）より先に解放する

    PostEffectManager::Uninit();
    m_RenderTexture.Uninit();
    DebugUI::Uninit();  //デバイスを使っているので Renderer より先に
    Renderer::Uninit();
}

void Manager::Update()
{
    SceneManager::Update();
    ScreenFX::Update(1.0f / 60.0f); //シーンの更新で起きた衝撃などを、カメラとポストエフェクトに反映
    AudioManager::Update();
    PostEffectManager::Update();

    DebugCommands::Update();
}

void Manager::RegisterDebugCommands()
{
    DebugCommands::AddHold(KK_P, "グレースケールを強くする", []
    {
        auto* grayscale = PostEffectManager::GetEffect<GrayScale>();
        grayscale->SetIntensity(std::min(grayscale->GetIntensity() + 0.01f, 1.0f));
    }, DebugScope::Global);

    DebugCommands::AddHold(KK_O, "グレースケールを弱くする", []
    {
        auto* grayscale = PostEffectManager::GetEffect<GrayScale>();
        grayscale->SetIntensity(std::max(grayscale->GetIntensity() - 0.01f, 0.0f));
    }, DebugScope::Global);

    DebugCommands::AddTrigger(KK_F2, "当たり判定の状態を表示", []
    {
        if (World* world = SceneManager::GetCurrentWorld())
            world->GetCollisions().PrintDebugInfo();
    }, DebugScope::Global);

    DebugCommands::AddTrigger(KK_F3, "読み込み中のリソースを表示", []
    {
        ResourceManager::PrintDebugInfo();
    }, DebugScope::Global);

    DebugCommands::AddTrigger(KK_F4, "デバッグ窓（ImGui）の表示を切り替え", []
    {
        DebugUI::ToggleVisible();
    }, DebugScope::Global);
}

void Manager::Draw()
{
    Renderer::Begin();

    auto* context = Renderer::GetDeviceContext();
    ID3D11ShaderResourceView* nullSRV = nullptr;
    context->PSSetShaderResources(0, 1, &nullSRV);

    m_RenderTexture.SetRenderTarget();
    SceneManager::DrawScene();

    SPRITE_ANIMATION animation{};
    animation.Frame = 0;
    animation.Columns = 1;
    animation.Rows = 1;
    Renderer::SetSpriteAnimation(animation);

    PostEffectManager::Draw(m_RenderTexture.GetShaderResourceView());
    SceneManager::DrawFade();

    //デバッグ窓はポストエフェクトもフェードもかからない一番手前に描く
    if (DebugUI::BeginFrame())
    {
        SceneManager::DrawDebugUI();
        DebugUI::EndFrame();
    }

    Renderer::End();
}
