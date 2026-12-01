#include "Engine/Core/engine.h"
#include "Game/Scenes/titleScene.h"

//--------------------------------------------------------------
// ゲームの入口
//
// ウィンドウの設定と最初のシーンを決めて、Engine に渡す。
// Windows の入口（WinMain）は Engine 側にあり、そこからこの関数が呼ばれる。
//--------------------------------------------------------------
int GameMain()
{
    EngineConfig config;
    config.Title = "DX11ゲーム";
    config.Width = 1280;
    config.Height = 720;
    config.Fullscreen = false;

    return Engine::Run(config, std::make_unique<TitleScene>());
}
