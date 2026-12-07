#include "Engine/Core/engine.h"
#include "Engine/Core/platform.h"
#include "Engine/Core/manager.h"
#include "Engine/Input/keyboard.h"
#include "Engine/Scene/sceneBase.h"
#include "Engine/Debug/debugUI.h"


namespace
{
    const char* CLASS_NAME = "AppClass";

    EngineConfig s_Config;
    HWND s_Window = nullptr;

    bool IsKeyDownMessage(UINT message)
    {
        return message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
    }

    LRESULT CALLBACK WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        if (DebugUI::ProcessMessage(hWnd, uMsg, wParam, lParam))
            return true;

        //デバッグ窓で文字を打っている間は、押したキーをゲームに渡さない
        //（離したキーは渡す。渡さないと、押しっぱなしのまま残ってしまう）
        const bool keyForDebugUI = IsKeyDownMessage(uMsg) && DebugUI::WantsKeyboard();

        if (!keyForDebugUI)
            Keyboard_ProcessMessage(uMsg, wParam, lParam);

        switch (uMsg)
        {
        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        case WM_KEYDOWN:
            if (keyForDebugUI)
                break;

            switch (wParam)
            {
            case VK_ESCAPE:
                DestroyWindow(hWnd);
                break;
            }
            break;

        default:
            break;
        }

        return DefWindowProc(hWnd, uMsg, wParam, lParam);
    }
}


HWND GetWindow()
{
    return s_Window;
}

int Engine::GetScreenWidth()
{
    return s_Config.Width;
}

int Engine::GetScreenHeight()
{
    return s_Config.Height;
}

bool Engine::IsFullscreen()
{
    return s_Config.Fullscreen;
}


int Engine::Run(const EngineConfig& config, std::unique_ptr<Scene> firstScene)
{
    s_Config = config;

    HINSTANCE instance = Platform::GetInstance();

    WNDCLASSEX wcex;
    {
        wcex.cbSize = sizeof(WNDCLASSEX);
        wcex.style = 0;
        wcex.lpfnWndProc = WndProc;
        wcex.cbClsExtra = 0;
        wcex.cbWndExtra = 0;
        wcex.hInstance = instance;
        wcex.hIcon = nullptr;
        wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wcex.hbrBackground = nullptr;
        wcex.lpszMenuName = nullptr;
        wcex.lpszClassName = CLASS_NAME;
        wcex.hIconSm = nullptr;

        RegisterClassEx(&wcex);

        //フルスクリーンは枠なし（画面の切り替え自体はスワップチェーンが行う）
        const DWORD style = s_Config.Fullscreen ? WS_POPUP : WS_OVERLAPPEDWINDOW;

        RECT rc = { 0, 0, (LONG)s_Config.Width, (LONG)s_Config.Height };
        AdjustWindowRect(&rc, style, FALSE);

        s_Window = CreateWindowEx(0, CLASS_NAME, s_Config.Title.c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT,
            rc.right - rc.left, rc.bottom - rc.top, nullptr, nullptr, instance, nullptr);
    }

    CoInitializeEx(nullptr, COINITBASE_MULTITHREADED);


    if (!Manager::Init(std::move(firstScene)))
    {
        Manager::Uninit();
        CoUninitialize();
        UnregisterClass(CLASS_NAME, instance);
        return -1;
    }
    Keyboard_Init();


    ShowWindow(s_Window, Platform::GetShowCommand());
    UpdateWindow(s_Window);


    DWORD dwExecLastTime;
    DWORD dwCurrentTime;
    timeBeginPeriod(1);
    dwExecLastTime = timeGetTime();
    dwCurrentTime = 0;


    MSG msg;
    while (1)
    {
        if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                break;
            }
            else
            {
                TranslateMessage(&msg);
                DispatchMessage(&msg);
            }
        }
        else
        {
            dwCurrentTime = timeGetTime();

            if ((dwCurrentTime - dwExecLastTime) >= (1000 / 60))
            {
                dwExecLastTime = dwCurrentTime;

                Manager::Update();
                Manager::Draw();

                keycopy();
            }
        }
    }

    timeEndPeriod(1);

    UnregisterClass(CLASS_NAME, instance);

    Manager::Uninit();

    CoUninitialize();

    return (int)msg.wParam;
}
