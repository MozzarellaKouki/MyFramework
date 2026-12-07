#pragma once
#include "Engine/Scene/sceneBase.h"
#include "Engine/Scene/fadeObject.h"
#include <memory>


class SceneManager
{
private:

    static std::unique_ptr<Scene> currentScene;
    static std::unique_ptr<Scene> nextScene;

    static FadeObject fadeObject;
    static bool m_SceneChanging;
    static bool m_QuitWithFade;
   

public:

  
    static void Init(std::unique_ptr<Scene> scene);

    static void ChangeScene(std::unique_ptr<Scene> scene);
    static void ChangeSceneWhite(std::unique_ptr<Scene> scene);
    static void ChangeSceneRed(std::unique_ptr<Scene> scene);
    static void QuitWithFade(float speed);

    static void Update();
    static void Draw();
    static void Uninit();

    static void DrawScene();
    static void DrawFade();
    static void DrawDebugUI();   //今のシーンのデバッグ窓（Manager が DebugUI のフレームの中で呼ぶ）

    //今のシーンの World（シーン切り替えの途中など、シーンがない時は nullptr）
    //アプリ全体の処理（ScreenFX、AudioManager、デバッグ表示）専用。
    //ゲームオブジェクトとコンポーネントは、自分の GetWorld() を使うこと
    static World* GetCurrentWorld();

};