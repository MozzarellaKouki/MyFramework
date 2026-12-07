#pragma once
#include <windows.h>
#include <string>

struct ID3D11Device;
struct ID3D11DeviceContext;

//--------------------------------------------------------------
// DebugUI（Dear ImGui の窓口）
//
// ImGui の準備・入力・描画の後片付けは、全部ここが引き受ける。
// ゲーム側は Scene::DrawDebugUI() の中で ImGui:: を呼ぶだけでよい。
//
//   void TitleScene::DrawDebugUI()
//   {
//       ImGui::Begin(U8("タイトル"));
//       ImGui::DragFloat("Damping", &m_LogoScale.Damping);
//       ImGui::End();
//   }
//
// ・Debug ビルドでのみ動く。Release では全部何もしない（窓が映り込まない）
// ・F4 で表示/非表示を切り替える
// ・ImGui に日本語を渡すときは U8("...") で囲む
//   （このプロジェクトの文字列はそのままだと Shift-JIS になるが、ImGui は UTF-8 しか読めない）
//--------------------------------------------------------------
namespace DebugUI
{
    void Init(HWND window, ID3D11Device* device, ID3D11DeviceContext* context);
    void Uninit();

    //WndProc から呼ぶ。ImGui がメッセージを使い切ったら true
    bool ProcessMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

    //文字入力中など、ImGui がキーボードを使っている間は true（ゲームはキー入力を無視する）
    bool WantsKeyboard();

    //フレームの始まり。窓を描くなら true（false の時は EndFrame まで何もしない）
    bool BeginFrame();
    //作った窓を画面に描く（Present の直前に呼ぶ）
    void EndFrame();

    bool IsVisible();
    void ToggleVisible();

    //プログラム中の普通の文字列（Shift-JIS）を、ImGui が読める UTF-8 に直す
    //Timeline の区間名など、変数に入っている文字列を表示する時に使う
    std::string ToUTF8(const std::string& text);
}

//ImGui に渡す日本語の文字列用（u8"..." を ImGui が受け取れる const char* にする）
#define U8(text) reinterpret_cast<const char*>(u8##text)
