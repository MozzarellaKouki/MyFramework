#include "Engine/Debug/debugUI.h"


std::string DebugUI::ToUTF8(const std::string& text)
{
    if (text.empty())
        return text;

    //Shift-JIS → UTF-16 → UTF-8（Windows には直接変換する関数がないので、2段階）
    const int wideLength = MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring wide(wideLength, L'\0');
    MultiByteToWideChar(CP_ACP, 0, text.data(), static_cast<int>(text.size()), wide.data(), wideLength);

    const int utf8Length = WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLength, nullptr, 0, nullptr, nullptr);
    std::string utf8(utf8Length, '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), wideLength, utf8.data(), utf8Length, nullptr, nullptr);

    return utf8;
}


#ifdef _DEBUG

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

//imgui_impl_win32.h では、windows.h との兼ね合いでコメントアウトされているので自分で宣言する
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


namespace
{
    bool s_Initialized = false;
    bool s_Visible = true;
    bool s_InFrame = false;     //BeginFrame で窓を描き始めたか

    constexpr const char* JapaneseFont = "C:\\Windows\\Fonts\\meiryo.ttc";
    constexpr float FontSize = 18.0f;
}


void DebugUI::Init(HWND window, ID3D11Device* device, ID3D11DeviceContext* context)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;   //窓の位置を imgui.ini に保存しない（プロジェクトにファイルが増えないように）

    ImGui::StyleColorsDark();

    //日本語が出るフォント（Debug 専用なので、Windows に入っているものを借りる）
    //見つからなければ ImGui の内蔵フォント（英数字のみ）になる
    if (GetFileAttributesA(JapaneseFont) != INVALID_FILE_ATTRIBUTES)
        io.Fonts->AddFontFromFileTTF(JapaneseFont, FontSize);

    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX11_Init(device, context);

    s_Initialized = true;
}


void DebugUI::Uninit()
{
    if (!s_Initialized)
        return;

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    s_Initialized = false;
}


bool DebugUI::ProcessMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (!s_Initialized || !s_Visible)
        return false;

    return ImGui_ImplWin32_WndProcHandler(window, message, wParam, lParam) != 0;
}


bool DebugUI::WantsKeyboard()
{
    if (!s_Initialized || !s_Visible)
        return false;

    return ImGui::GetIO().WantCaptureKeyboard;
}


bool DebugUI::BeginFrame()
{
    if (!s_Initialized || !s_Visible)
        return false;

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    s_InFrame = true;
    return true;
}


void DebugUI::EndFrame()
{
    if (!s_InFrame)
        return;

    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    s_InFrame = false;
}


bool DebugUI::IsVisible()
{
    return s_Visible;
}


void DebugUI::ToggleVisible()
{
    s_Visible = !s_Visible;
}


#else   //Release: 何もしない（窓は一切出ない）

void DebugUI::Init(HWND, ID3D11Device*, ID3D11DeviceContext*) {}
void DebugUI::Uninit() {}
bool DebugUI::ProcessMessage(HWND, UINT, WPARAM, LPARAM) { return false; }
bool DebugUI::WantsKeyboard() { return false; }
bool DebugUI::BeginFrame() { return false; }
void DebugUI::EndFrame() {}
bool DebugUI::IsVisible() { return false; }
void DebugUI::ToggleVisible() {}

#endif
