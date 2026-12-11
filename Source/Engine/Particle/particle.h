#pragma once
#include "Engine/Core/mathUtils.h"
#include "Engine/Resource/resourceHandle.h"
#include "Engine/Graphics/texture.h"


struct Particle
{
    bool Alive = false;

    Handle<Texture> Texture;

    Vector3 Position;
    Vector3 Velocity;
    Vector3 Acceleration;

    float Rotation;
    float RotationSpeed;

    float Life;
    float LifeLimit;

    float Scale;
    float StartScale;
    float EndScale;
    float MinStartScale;
    float MaxStartScale;
    float MinEndScale;
    float MaxEndScale;

    //--- 色・明るさ ---
    Color BaseColor = { 1, 1, 1, 1 };   //生まれた時に決まる色（乱数の色相など）。Temper の Start/End 色に掛ける
    Color CurrentColor = { 1, 1, 1, 1 };  //今の色（a に明るさ＝出入りのフェード・明滅も入っている）
    float FlickerSpeed = 0.0f;          //明滅の速さ（ラジアン / 秒）
    float FlickerPhase = 0.0f;          //明滅のずれ（全部が同時に光らないように）

    //--- ゆらゆら（sin 波の重ね合わせ） ---
    //  Position = Origin + ゆれ。Origin は今までどおり速度・加速度で動く
    Vector3 Origin;
    Vector3 WaveAmplitude;              //1本目の波の振れ幅（2本目はこの半分）
    Vector3 WaveSpeedA, WaveSpeedB;     //2本の波の速さ（ラジアン / 秒）。軸ごと・粒ごとにばらばら
    Vector3 WavePhaseA, WavePhaseB;     //2本の波のずれ
};
