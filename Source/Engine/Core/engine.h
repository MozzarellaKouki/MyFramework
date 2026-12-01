#pragma once
#include <memory>
#include <string>

class Scene;

//--------------------------------------------------------------
// Engine
//
// ゲームの起動口。プラットフォームの入口（Windows なら winMain.cpp の WinMain）が
// GameMain() を呼び、ゲーム側はそこで設定と最初のシーンを Engine::Run に渡す。
//
//   int GameMain()
//   {
//       EngineConfig config;
//       config.Title = "My Game";
//       return Engine::Run(config, std::make_unique<TitleScene>());
//   }
//
// ゲーム側はこのヘッダーだけで起動でき、<windows.h> を知らなくてよい。
//--------------------------------------------------------------
struct EngineConfig
{
    std::string Title = "DX11ゲーム";
    int Width = 1280;
    int Height = 720;
    bool Fullscreen = false;
};

namespace Engine
{
    //ウィンドウを作り、ゲームループを回す。ウィンドウが閉じられたら戻る（戻り値は終了コード）
    int Run(const EngineConfig& config, std::unique_ptr<Scene> firstScene);

    //Run に渡された画面サイズ
    int GetScreenWidth();
    int GetScreenHeight();
    bool IsFullscreen();
}


//ゲーム側が1つだけ定義する。プラットフォームの入口から呼ばれる
int GameMain();
