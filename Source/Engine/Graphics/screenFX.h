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
// 見た目の強さはゲームごとに Settings で変える（変えたい項目だけ書き換えればよい）。
//
//   ScreenFX::Settings settings;   //初期値 = 標準の演出
//   settings.SpeedFov = 20.0f;
//   ScreenFX::SetSettings(settings);
//
// 視野角とブルームは「基準値 + 演出分」で毎フレーム決める。
// 普段の値を変えたい時は、カメラやブルームを直接触らず BaseFov / BaseBloom を変えること
// （直接触っても、次のフレームで ScreenFX が上書きする）。
//
// 前提: Bloom / RadialBlur が PostEffectManager に登録されていること。
//       登録されていないエフェクトは何もせず飛ばす。
//--------------------------------------------------------------
class ScreenFX
{
public:
    struct Settings
    {
        float ImpactFadeSpeed = 3.5f;   //衝撃が収まる速さ（1/秒）。大きいほど一瞬で消える
        float SpeedFollowSpeed = 4.0f;  //スピード感が目標に追いつく速さ

        float BaseFov = 45.0f;          //普段の視野角
        float SpeedFov = 12.0f;         //スピード最大で視野角をこれだけ広げる
        float ImpactFov = -4.0f;        //衝撃の瞬間に少しズームイン（ぐっと寄る）

        float ShakeBase = 0.15f;        //衝撃の揺れ = Base + strength * Scale
        float ShakeScale = 0.45f;
        float ShakeDuration = 0.35f;

        float BaseBloom = 0.0f;         //普段のブルームの強さ
        float ImpactBloom = 1.5f;       //衝撃の瞬間にブルームで画面を光らせる

        float SpeedBlur = 0.3f;         //放射ブラー
        float ImpactBlur = 0.5f;
        float SpeedChromatic = 0.4f;    //色収差
        float ImpactChromatic = 1.0f;
        float SpeedVignette = 0.5f;     //周辺減光
        float ImpactVignette = 0.3f;
    };

    static void SetSettings(const Settings& settings);
    static const Settings& GetSettings();

    static void Impact(float strength);
    static void SetSpeed(float speed);

    static void Update(float deltaTime); //Manager が毎フレーム呼ぶ
    static void Reset();                 //シーン切り替え時に SceneManager が呼ぶ
};
