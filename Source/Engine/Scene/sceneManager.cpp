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

void SceneManager::Init(std::unique_ptr<Scene> scene)
{
    fadeObject.Init();
    currentScene = std::move(scene);
    currentScene->Init();
}


void SceneManager::ChangeScene(std::unique_ptr<Scene> scene)
{
    nextScene = std::move(scene);
    m_SceneChanging = true;
    fadeObject.FadeOut();
}

void SceneManager::ChangeSceneWhite(std::unique_ptr<Scene> scene)
{
    nextScene = std::move(scene);
    m_SceneChanging = true;
    fadeObject.FadeOutWhite();
}

void SceneManager::ChangeSceneRed(std::unique_ptr<Scene> scene)
{
    nextScene = std::move(scene);
    m_SceneChanging = true;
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

    if (currentScene && !m_SceneChanging)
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