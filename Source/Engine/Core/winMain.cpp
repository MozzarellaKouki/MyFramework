#include "Engine/Core/platform.h"
#include "Engine/Core/engine.h"

//--------------------------------------------------------------
// Windows の入口
//
// Windows から受け取った情報を保存して、ゲーム側の GameMain() に渡すだけ。
// 別のプラットフォームに対応する時は、この入口ファイルを増やす。
//--------------------------------------------------------------

namespace
{
    HINSTANCE s_Instance = nullptr;
    int s_ShowCommand = SW_SHOWDEFAULT;
}

void Platform::SetInstance(HINSTANCE instance, int showCommand)  
{
    s_Instance = instance;
    s_ShowCommand = showCommand;
}

HINSTANCE Platform::GetInstance()
{
    return s_Instance;
}

int Platform::GetShowCommand()
{
    return s_ShowCommand;
}


int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    Platform::SetInstance(hInstance, nCmdShow);
    return GameMain();
}
