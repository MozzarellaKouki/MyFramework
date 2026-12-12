#include "Engine/Scene/sceneManager.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Core/debugCommands.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/screenFX.h"


std::unique_ptr<Scene> SceneManager::currentScene = nullptr;
std::unique_ptr<Scene> SceneManager::nextScene = nullptr;
FadeObject SceneManager::fadeObject;
bool SceneManager::m_SceneChanging = false;
bool SceneManager::m_QuitWithFade = false;
FadeUpdate SceneManager::m_FadeUpdate = FadeUpdate::Freeze;

void SceneManager::Init(std::unique_ptr<Scene> scene)
{
    fadeObject.Init();
    currentScene = std::move(scene);
    currentScene->Init();
}


//切り替えの受け付け（3つの ChangeScene で共通）。受け付けたら true
bool SceneManager::BeginChange(std::unique_ptr<Scene> scene, FadeUpdate update)
{
    //切り替えの途中なら無視する。
    //（動き続けるシーンが何度も頼んだり、1フレームに2か所から頼まれた時に、行き先が途中で変わらないように）
    if (m_SceneChanging)
        return false;

    nextScene = std::move(scene);
    m_SceneChanging = true;
    m_FadeUpdate = update;
    return true;
}

void SceneManager::ChangeScene(std::unique_ptr<Scene> scene, FadeUpdate update)
{
    if (BeginChange(std::move(scene), update))
        fadeObject.FadeOut();
}

void SceneManager::ChangeSceneWhite(std::unique_ptr<Scene> scene, FadeUpdate update)
{
    if (BeginChange(std::move(scene), update))
        fadeObject.FadeOutWhite();
}

void SceneManager::ChangeSceneRed(std::unique_ptr<Scene> scene, FadeUpdate update)
{
    if (BeginChange(std::move(scene), update))
        fadeObject.FadeOutRed();
}

void SceneManager::QuitWithFade(float speed)
{
    if (m_QuitWithFade)
        return;

    m_QuitWithFade = true;
    fadeObject.FadeOut(speed);
}

void SceneManager::Update()
{

    //ふだんは動かす。切り替え中（暗くなっていく間）は、KeepUpdating の時だけ動かす
    const bool keepUpdating = !m_SceneChanging || m_FadeUpdate == FadeUpdate::KeepUpdating;
    if (currentScene && keepUpdating)
    {
        currentScene->Update();
    }

    fadeObject.Update(1.0f / 60.0f);

    if (m_SceneChanging &&
        !fadeObject.IsFading() &&
        !fadeObject.IsFadeIn())
    {
        if (currentScene)
        {
            currentScene->Uninit();
            currentScene.reset(); //旧シーンのメンバーも含めて完全に破棄してから
        }

        DebugCommands::ClearScene();
        ScreenFX::Reset(); //前のシーンの揺れやスピード感を持ち越さない

        //旧シーンで読み込んだリソースを解放（オブジェクトを全部消した後に行うこと）
        ResourceManager::ReleaseScope(ResourceScope::Scene);

        currentScene = std::move(nextScene);
        currentScene->Init();

        fadeObject.FadeIn();

        m_SceneChanging = false;
    }

    if (m_QuitWithFade &&
        !fadeObject.IsFading() &&
        !fadeObject.IsFadeIn())
    {
        PostQuitMessage(0);
        return;
    }

}

World* SceneManager::GetCurrentWorld()
{
    return currentScene ? &currentScene->GetWorld() : nullptr;
}

void SceneManager::DrawScene()
{
    if (currentScene)
        currentScene->Draw();
}

void SceneManager::DrawFade()
{
    Renderer::Set2D();
    fadeObject.Draw();
}

void SceneManager::DrawDebugUI()
{
    if (currentScene)
        currentScene->DrawDebugUI();
}

void SceneManager::Draw()
{
    DrawScene();
    DrawFade();
}


void SceneManager::Uninit()
{
    DebugCommands::Clear();
    fadeObject.Uninit();

    if (currentScene)
    {
        currentScene->Uninit();
        currentScene = nullptr;
    }

    ResourceManager::ReleaseScope(ResourceScope::Scene);
}