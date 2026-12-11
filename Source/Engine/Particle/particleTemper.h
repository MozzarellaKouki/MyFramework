#pragma once
#include "Engine/Core/mathUtils.h"
#include <string>
#include <vector>

struct ParticleTemper
{
    std::vector<std::wstring> TexturePath = { L"Asset/Texture/Effect/BlueDonut.png" };

    float MinLife = 1.0f;
    float MaxLife = 2.5f;

    float EmitRate = 10.0f;

    Vector3 MinPosition = { 0,0,0 };
    Vector3 MaxPosition = { 1,1,1 };

    Vector3 MinVelocity = { -2, 4, -2 };
    Vector3 MaxVelocity = { 2, 6, 2 };

    Vector3 Acceleration = { 0,-9.8f,0 };

    float MinStartScale = 1.0f;
    float MaxStartScale = 1.2f;
    float MinEndScale = 2.0f;
    float MaxEndScale = 2.5f;

    Color StartColor = {1,1,1,1};
    Color EndColor = { 1,1,1,1 };

    int MaxParticles = 1000;

    //--- 色を乱数で決める（HSV） -------------------------------------
    //  色相 H を 0〜360° からランダムに選び、彩度 S・明度 V は範囲の中から選ぶ。
    //  S を低め・V を高めにすると、どの色相が出ても「淡い」色でそろう
    bool RandomHue = false;           //false なら BaseColor は白（Start/End 色だけで決まる）
    float MinSaturation = 0.3f;
    float MaxSaturation = 0.5f;
    float MinValue = 0.9f;
    float MaxValue = 1.0f;

    //--- 明るさの変化 ------------------------------------------------
    float FadeInTime = 0.0f;          //生まれてから、この秒数かけて明るくなる（0 ならすぐ）
    float FadeOutTime = 0.0f;         //消える前の、この秒数で暗くなる（0 ならすぐ）
    float FlickerAmount = 0.0f;       //明滅の深さ（0: しない, 1: 真っ暗まで落ちる）
    float MinFlickerSpeed = 1.0f;     //明滅の速さ（ラジアン / 秒。2π で 1 秒に 1 回）
    float MaxFlickerSpeed = 2.0f;

    //--- ゆらゆら（sin 波の重ね合わせ） -------------------------------
    Vector3 WanderAmplitude = { 0, 0, 0 };   //振れ幅。0 ならゆれない（今までどおりの動き）
    float MinWanderSpeed = 0.3f;             //波の速さ（ラジアン / 秒）
    float MaxWanderSpeed = 1.2f;

    //--- 描き方 ------------------------------------------------------
    bool Additive = false;            //加算合成（重なるほど明るくなる。光の表現向き。並べる順番を気にしなくてよい）
    bool UseGlowShader = false;       //画像を使わず、シェーダーで光の粒を描く（加算合成と一緒に使う）
    float GlowCoreRadius = 0.12f;     //芯の大きさ（板の半径を 1 とした割合）
    float GlowCoreWhiteness = 0.8f;   //芯をどれだけ白くするか（0: 色のまま, 1: 真っ白）
    float GlowHaloFalloff = 5.0f;     //光の輪の消え方。大きいほど輪が小さくまとまる
    float GlowHaloStrength = 0.6f;    //光の輪の明るさ
};
