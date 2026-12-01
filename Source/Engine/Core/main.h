#pragma once

#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>

#define NOMINMAX
#include <windows.h>
#include <assert.h>
#include <functional>

#include <d3d11.h>
#pragma comment (lib, "d3d11.lib")


#include <DirectXMath.h>
//using namespace DirectX;

#include "ThirdParty/DirectXTex/DirectXTex.h"

#if _DEBUG
#pragma comment(lib, "DirectXTex_Debug.lib")

#else 
#pragma comment(lib, "DirectXTex_Release.lib")

#endif


#include <direct.h>





#pragma comment (lib, "winmm.lib")


#include "Engine/Core/engine.h" //画面サイズは Engine::GetScreenWidth() / GetScreenHeight()


HWND GetWindow();

void Invoke(std::function<void()> Function, int Time);

