#pragma once
#include "Engine/Scene/sceneBase.h"
#include "Engine/Scene/fadeObject.h"
#include <memory>


//暗くなっていく（フェードアウト）間、今のシーンを動かし続けるか
enum class FadeUpdate
{
    Freeze,         //止める（今まで通り。ゲーム中など、切り替え中に操作されると困る時）
    KeepUpdating,   //動かし続ける（タイトルなど、背景が動いたまま暗くなってほしい時）
                    //→ シーンは「切り替えを頼んだ後も Update が呼ばれる」ことに対応しておくこと
};


class SceneManager
{
private:

    static std::unique_ptr<Scene> currentScene;
    static std::unique_ptr<Scene> nextScene;

    static FadeObject fadeObject;
    static bool m_SceneChanging;
    static bool m_QuitWithFade;
    static FadeUpdate m_FadeUpdate;   //今の切り替えで、暗くなる間に今のシーンを動かすか

    static bool BeginChange(std::unique_ptr<Scene> scene, FadeUpdate update);


public:


    static void Init(std::unique_ptr<Scene> scene);

    //切り替えの途中でもう一度呼ばれた時は、後から来た方を無視する（二重に切り替えない）
    static void ChangeScene(std::unique_ptr<Scene> scene, FadeUpdate update = FadeUpdate::Freeze);
    static void ChangeSceneWhite(std::unique_ptr<Scene> scene, FadeUpdate update = FadeUpdate::Freeze);
    static void ChangeSceneRed(std::unique_ptr<Scene> scene, FadeUpdate update = FadeUpdate::Freeze);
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