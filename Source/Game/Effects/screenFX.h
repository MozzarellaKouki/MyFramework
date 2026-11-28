#pragma once

//--------------------------------------------------------------
// ScreenFX
//
// 画面演出の窓口。ゲーム側は「何が起きたか」だけを伝え、
// カメラの揺れ・ブルーム・放射ブラー・視野角をどう組み合わせるかはここで決める。
//
//   ScreenFX::Impact(0.8f);   //着地などの衝撃（0〜1）。一瞬強く出て、すぐ収まる
//   ScreenFX::SetSpeed(1.0f); //スピード感（0〜1）。毎フレーム設定し、滑らかに追従する
//
// 演出の見た目を調整したい時は screenFX.cpp の定数だけを触ればよい。
// 呼ぶ側（Player など）を書き換える必要はない。
//--------------------------------------------------------------
class ScreenFX
{
public:
    static void Impact(float strength);
    static void SetSpeed(float speed);

    static void Update(float deltaTime); //Manager が毎フレーム呼ぶ
    static void Reset();                 //シーン切り替え時に SceneManager が呼ぶ
};
