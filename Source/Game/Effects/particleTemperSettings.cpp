#include "Game/Effects/particleTemperSettings.h"

ParticleTemper ParticleTemperSettings::Smoke()
{
    ParticleTemper t;

    t.TexturePath = { L"Asset/Texture/Effect/Smoke_1.png", 
                      L"Asset/Texture/Effect/Smoke_2.png", };

    t.MinLife = 1.5f;
    t.MaxLife = 2.5f;

    t.EmitRate = 60.0f;

    t.MinVelocity = { -0.5f, 1.0f, -0.5f };
    t.MaxVelocity = { 0.5f, 3.0f,  0.5f };

    t.Acceleration = { 0.0f, 1.5f, 0.0f };   //少し上昇


    t.MinStartScale = 0.3f;
    t.MaxStartScale = 0.4f;
    t.MinEndScale = 2.2f;
    t.MaxEndScale = 3.0f;
   

    return t;
}

ParticleTemper ParticleTemperSettings::Rain()
{
    ParticleTemper t{};

    t.TexturePath = { L"Asset/Texture/Effect/furit_1.png",
                      L"Asset/Texture/Effect/furit_2.png", 
                      L"Asset/Texture/Effect/furit_3.png", 
                      L"Asset/Texture/Effect/furit_4.png", 
                      L"Asset/Texture/Effect/furit_5.png", 
                      L"Asset/Texture/Effect/furit_6.png", 
                      L"Asset/Texture/Effect/furit_7.png", 
                      L"Asset/Texture/Effect/furit_8.png", 
                      L"Asset/Texture/Effect/furit_9.png", 
                      L"Asset/Texture/Effect/furit_10.png", 
                      L"Asset/Texture/Effect/furit_11.png", 
                      L"Asset/Texture/Effect/furit_12.png", 
                      L"Asset/Texture/Effect/furit_13.png", };

    t.MinPosition = { -80,50,-80 };
    t.MaxPosition = { 80,50, 80 };

    t.MaxParticles = 2000;
    t.EmitRate = 500.0f;


    t.MinVelocity = { -0.2f,-10.0f, -0.2f };
    t.MaxVelocity = { 0.2f, -15.0f,  0.2f };


    t.Acceleration = { 0.0f, -2.0f,  0.0f };


    t.MinLife = 3.5f;
    t.MaxLife = 3.6f;



    t.MinStartScale = 1;
    t.MaxStartScale = 1.8f;

    t.MinEndScale = 1;
    t.MaxEndScale = 1.8f;


    return t;
}

ParticleTemper ParticleTemperSettings::ShockWave()
{
    ParticleTemper t{};

    t.TexturePath =
    {
        L"Asset/Texture/Effect/ring_1.png",
        L"Asset/Texture/Effect/ring_2.png",
        L"Asset/Texture/Effect/ring_3.png",
    };


    t.MaxParticles = 1;
    t.EmitRate = 1;


    t.MinPosition = { 0,0,0 };
    t.MaxPosition = { 0,0,0 };


    t.MinVelocity = { 0,0,0 };
    t.MaxVelocity = { 0,0,0 };


    t.Acceleration = { 0,0,0 };


    t.MinLife = 3.0f;
    t.MaxLife = 3.0f;


    //最初小さい
    t.MinStartScale = 1.0f;
    t.MaxStartScale = 1.0f;


    //最後巨大
    t.MinEndScale = 50.0f;
    t.MaxEndScale = 50.0f;


    return t;
}

ParticleTemper ParticleTemperSettings::LandingRing()
{
    ParticleTemper t{};

    t.TexturePath =
    {
        L"Asset/Texture/Effect/ring_1.png",
        L"Asset/Texture/Effect/ring_2.png",
        L"Asset/Texture/Effect/ring_3.png",
    };

    //連続で着地しても重ねて出せるように少し余裕を持たせる
    t.MaxParticles = 4;
    t.EmitRate = 1.0f; //Emit で出すので使わない（0 だと警告が出るため 1）

    t.MinPosition = { 0,0,0 };
    t.MaxPosition = { 0,0,0 };
    t.MinVelocity = { 0,0,0 };
    t.MaxVelocity = { 0,0,0 };
    t.Acceleration = { 0,0,0 };

    //短く、一気に広がる
    t.MinLife = 0.45f;
    t.MaxLife = 0.45f;

    t.MinStartScale = 0.5f;
    t.MaxStartScale = 0.5f;
    t.MinEndScale = 10.0f;
    t.MaxEndScale = 10.0f;

    return t;
}


//蛍の光: 島の上にまばらに漂う、淡いカラフルな光の粒
ParticleTemper ParticleTemperSettings::Fireflies()
{
    ParticleTemper t{};

    t.TexturePath = {};   //画像は使わない（光はシェーダーで描く）

    //数: 寿命の平均（約 9.5 秒）× 1秒に出す数（7）≒ 66 匹が、いつも漂っている
    t.MinLife = 7.0f;
    t.MaxLife = 12.0f;
    t.EmitRate = 7.0f;
    t.MaxParticles = 80;

    //島（直径 100）の上の空間に散らばる。外側は崖の外の空中まで少しはみ出す
    t.MinPosition = { -55.0f,  3.0f, -55.0f };
    t.MaxPosition = {  55.0f, 22.0f,  55.0f };

    //ほとんど流されない。少しだけ上へ昇る
    t.MinVelocity = { -0.3f, -0.1f, -0.3f };
    t.MaxVelocity = {  0.3f,  0.4f,  0.3f };
    t.Acceleration = { 0.0f, 0.0f, 0.0f };

    t.MinStartScale = 3.0f;
    t.MaxStartScale = 4.5f;
    t.MinEndScale = 2.2f;
    t.MaxEndScale = 3.2f;

    //淡いカラフル: 色相はランダム、彩度は低め、明度は高め
    t.RandomHue = true;
    t.MinSaturation = 0.4f;
    t.MaxSaturation = 0.7f;
    t.MinValue = 0.95f;
    t.MaxValue = 1.0f;

    //ふわっと現れて、ゆっくり明滅し、ふわっと消える
    t.FadeInTime = 1.5f;
    t.FadeOutTime = 2.0f;
    t.FlickerAmount = 0.85f;
    t.MinFlickerSpeed = 1.2f;
    t.MaxFlickerSpeed = 2.5f;

    //ゆらゆら（横に大きく、縦は小さめ）
    t.WanderAmplitude = { 1.5f, 0.8f, 1.5f };
    t.MinWanderSpeed = 0.3f;
    t.MaxWanderSpeed = 1.0f;

    t.Additive = true;
    t.UseGlowShader = true;
    t.GlowCoreWhiteness = 0.5f;   //空が明るいので、芯の白さは控えめにして色を残す
    t.GlowHaloStrength = 1.0f;

    return t;
}
