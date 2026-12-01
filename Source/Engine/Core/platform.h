#pragma once
#include "Engine/Core/main.h"

//--------------------------------------------------------------
// Platform（Engine の内部用。Gameからはincludeしない）
//
// プラットフォームの入口（WinMain）が受け取った情報を、Engine::Run に渡すための置き場。
//--------------------------------------------------------------
namespace Platform
{
    void SetInstance(HINSTANCE instance, int showCommand);
    HINSTANCE GetInstance();
    int GetShowCommand();
}
