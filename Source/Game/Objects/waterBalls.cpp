#include "Engine/Core/main.h"
#include "Game/Objects/waterBalls.h"
#include "Game/Objects/water.h"
#include "Engine/Graphics/mesh.h"
#include "Engine/Graphics/meshBuilder.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Scene/world.h"

#include <algorithm>
#include <cmath>


namespace
{
    constexpr float TwoPi = 6.2831853f;

    constexpr float ScaleStiffness = 120.0f;   //大きさのバネ
    constexpr float ScaleDamping = 7.0f;
    constexpr float BreachKick = 2.5f;         //水面を抜けた時、大きさに与える勢い（ぷるんと膨らむ）
    constexpr float SwayAmount = 0.6f;         //横にふらふらする幅

    //DropAll（落とす演出）
    //  一番高い玉（水面から約 16）が落ちきるまで: 16 = ½·g·t² → t = √(2·16 / 30) ≈ 1.03 秒
    constexpr float DropGravity = 30.0f;       //落ちる加速度（1秒ごとに、落ちる速さがこれだけ増える）
    constexpr float DropStaggerMax = 0.15f;    //落ち始めのずらしの最大（秒）
    constexpr float DropRippleScale = 2.5f;    //落ちて入る時の波紋（昇って出る時の何倍か）
}


WaterBalls::WaterBalls(Water* water, const Config& config)
    : m_Config(config)
    , m_Water(water)
{
}

WaterBalls::~WaterBalls() = default;   //Mesh の中身はここで分かる（ヘッダーでは前方宣言だけ）


void WaterBalls::Init()
{
    if (m_Initialized || !m_Water)
        return;

    MeshData meshData;
    if (!MeshBuilder::CreateSubdividedCube(m_Config.MeshSegments, meshData))
    {
        MessageBox(nullptr, "WaterBalls mesh generation failed.", "Error", MB_OK);
        return;
    }

    m_Mesh = std::make_unique<Mesh>();
    if (!m_Mesh->Create(meshData.vertices, meshData.indices))
    {
        MessageBox(nullptr, "WaterBalls mesh creation failed.", "Error", MB_OK);
        m_Mesh.reset();
        return;
    }

    //玉を並べるのは、最初の Update で（Create の中で Init が呼ばれる時は、まだ位置が決まっていないため）
    m_Initialized = true;
}


void WaterBalls::Respawn(Ball& ball, float waitTime, float startHeight)
{
    const Config& c = m_Config;
    const Vector3 center = GetTransform()->GetPosition();

    //円の中に、まんべんなく散らばる位置
    //（半径を一様に選ぶと中心に集まるので、sqrt を取る。円の面積は半径の2乗に比例するため）
    const float angle = RandomRange(0.0f, TwoPi);
    const float distance = c.SpawnRadius * std::sqrt(RandomRange(0.0f, 1.0f));

    ball.Radius = RandomRange(c.RadiusMin, c.RadiusMax);
    ball.RiseSpeed = RandomRange(c.RiseSpeedMin, c.RiseSpeedMax);

    //水の中で生まれる時は、玉がまるごと沈む深さから
    const float height = (startHeight < 0.0f) ? -ball.Radius * 1.2f : startHeight;
    ball.Position = Vector3(
        center.x + std::cos(angle) * distance,
        GetSurfaceHeight() + height,
        center.z + std::sin(angle) * distance);

    ball.Scale.SetStiffness(ScaleStiffness);
    ball.Scale.SetDamping(ScaleDamping);
    ball.Scale.SetCurrent(1.0f);
    ball.Scale.SetTarget(1.0f);
    ball.Scale.SetVelocity(0.0f);

    //半分くらいは立方体から始める
    const float shape = (RandomRange(0.0f, 1.0f) < 0.5f) ? 0.0f : 1.0f;
    ball.Morph.SetCurrent(shape);
    ball.Morph.SetTarget(shape);
    ball.Morph.SetVelocity(0.0f);
    ball.MorphTimer = RandomRange(c.MorphIntervalMin, c.MorphIntervalMax);

    ball.SpinX = RandomRange(0.0f, TwoPi);
    ball.SpinY = RandomRange(0.0f, TwoPi);
    ball.SpinSpeedX = RandomRange(-0.4f, 0.4f);
    ball.SpinSpeedY = RandomRange(-0.6f, 0.6f);

    ball.SwayPhase = RandomRange(0.0f, TwoPi);
    ball.WobblePhase = RandomRange(0.0f, TwoPi);

    ball.WaitTime = waitTime;
    ball.Breached = (ball.Position.y > GetSurfaceHeight());   //最初から空にいる玉は、もう波紋を出さない
    ball.Leaving = false;
}


float WaterBalls::GetSurfaceHeight() const
{
    return m_Water ? m_Water->GetTransform()->GetPosition().y : 0.0f;
}


void WaterBalls::Update(float dt)
{
    GameObject::Update(dt);
    if (!m_Initialized)
        return;

    const Config& c = m_Config;
    const float surface = GetSurfaceHeight();

    //最初の1回: 始まった瞬間から空に玉が散らばっているように、昇る途中のあちこちに置く
    if (m_Balls.empty())
    {
        m_Balls.resize(c.Count);
        for (Ball& ball : m_Balls)
            Respawn(ball, 0.0f, RandomRange(-c.RadiusMax, c.RiseHeight * 0.9f));
    }

    for (Ball& ball : m_Balls)
    {
        //落とす演出の最中は、昇る代わりに落ちる
        if (m_Dropping)
        {
            UpdateDropping(ball, dt, surface);
            continue;
        }

        if (ball.WaitTime > 0.0f)
        {
            ball.WaitTime -= dt;
            continue;
        }

        //昇る（横にも少しふらふら。sin の微分は cos なので、速さに cos を足すと位置が sin で揺れる）
        ball.SwayPhase += dt * 0.8f;
        ball.Position.y += ball.RiseSpeed * dt;
        ball.Position.x += std::cos(ball.SwayPhase) * SwayAmount * 0.8f * dt;

        ball.SpinX += ball.SpinSpeedX * dt;
        ball.SpinY += ball.SpinSpeedY * dt;

        //玉の真ん中が水面を抜けた瞬間: 波紋を起こして、ぷるんと膨らむ
        if (!ball.Breached && ball.Position.y > surface)
        {
            ball.Breached = true;
            m_Water->StartRipple(ball.Position.x, ball.Position.z, c.RippleStrength * ball.Radius);
            ball.Scale.SetVelocity(BreachKick);
        }

        //一定の間隔で、球 ⇔ 立方体 を切り替える
        ball.MorphTimer -= dt;
        if (ball.MorphTimer <= 0.0f)
        {
            ball.Morph.SetTarget(1.0f - ball.Morph.GetTarget());
            ball.MorphTimer = RandomRange(c.MorphIntervalMin, c.MorphIntervalMax);
        }
        ball.Morph.SetStiffness(m_Tuning.MorphStiffness);
        ball.Morph.SetDamping(m_Tuning.MorphDamping);
        ball.Morph.Update(dt);

        //高く昇ったら、しぼんで消える
        if (!ball.Leaving && ball.Position.y > surface + c.RiseHeight)
        {
            ball.Leaving = true;
            ball.Scale.SetTarget(0.0f);
        }
        ball.Scale.Update(dt);

        //消えきったら、少し待ってから水の中に生まれ直す
        if (ball.Leaving && ball.Scale.GetCurrent() < 0.02f)
            Respawn(ball, RandomRange(0.0f, 2.0f), -1.0f);
    }
}


void WaterBalls::DropAll()
{
    if (m_Dropping)
        return;
    m_Dropping = true;

    for (Ball& ball : m_Balls)
    {
        //まだ生まれていない玉は、もう出てこない
        if (ball.WaitTime > 0.0f)
        {
            ball.Sunk = true;
            continue;
        }

        ball.FallDelay = RandomRange(0.0f, DropStaggerMax);
        ball.FallSpeed = 0.0f;
    }
}


void WaterBalls::UpdateDropping(Ball& ball, float dt, float surface)
{
    if (ball.Sunk)
        return;

    //回転と変形は、落ちている間も続ける（止まると急に固まって見える）
    ball.SpinX += ball.SpinSpeedX * dt;
    ball.SpinY += ball.SpinSpeedY * dt;
    ball.Morph.Update(dt);
    ball.Scale.Update(dt);

    if (ball.FallDelay > 0.0f)
    {
        ball.FallDelay -= dt;
        return;
    }

    //等加速度で落ちる: 速さ += g·dt、位置 -= 速さ·dt
    ball.FallSpeed += DropGravity * dt;
    ball.Position.y -= ball.FallSpeed * dt;

    //空から落ちてきて、玉の真ん中が水面に入った瞬間: 強めの波紋を立て、ぷるんと縮ませる
    //（水面より下で生まれたばかりの玉は Breached が false。波紋は出さずに、そのまま沈む）
    if (ball.Breached && !ball.Splashed && ball.Position.y < surface)
    {
        ball.Splashed = true;
        m_Water->StartRipple(ball.Position.x, ball.Position.z, m_Config.RippleStrength * DropRippleScale * ball.Radius);
        ball.Scale.SetVelocity(-BreachKick);
    }

    //玉がまるごと水面より下に沈んだら、もう描かない（水面で隠れて見えないので）
    if (ball.Position.y < surface - ball.Radius * 2.0f)
        ball.Sunk = true;
}


void WaterBalls::Draw()
{
    if (!m_Initialized)
        return;

    World* world = GetWorld();
    Camera* camera = world ? world->GetActiveCamera() : nullptr;
    if (!camera)
        return;

    const Vector3 cameraPosition = camera->GetTransform()->GetPosition();

    //半透明なので、遠い玉から順に描く（近い玉を先に描くと、後ろの玉が深度で消されて透けて見えない）
    std::vector<const Ball*> order;
    order.reserve(m_Balls.size());
    for (const Ball& ball : m_Balls)
    {
        if (ball.WaitTime <= 0.0f && !ball.Sunk)
            order.push_back(&ball);
    }

    auto distanceSq = [&](const Ball* ball)
    {
        const Vector3 d = ball->Position - cameraPosition;
        return d.x * d.x + d.y * d.y + d.z * d.z;
    };
    std::sort(order.begin(), order.end(), [&](const Ball* a, const Ball* b)
    {
        return distanceSq(a) > distanceSq(b);
    });

    const WaterMaterial& material = m_Water->GetMaterial();
    const float time = m_Water->GetTime();

    for (const Ball* ball : order)
    {
        //Spring は行き過ぎてマイナスになることがある。マイナスの大きさは裏返しになるので 0 で止める
        const float scale = ball->Radius * std::max(ball->Scale.GetCurrent(), 0.0f);
        if (scale <= 0.0001f)
            continue;

        //拡大 → 回転 → 移動 の順（行ベクトルなので左から順に掛かる）
        const DirectX::XMMATRIX worldMatrix =
            DirectX::XMMatrixScaling(scale, scale, scale) *
            DirectX::XMMatrixRotationRollPitchYaw(ball->SpinX, ball->SpinY, 0.0f) *
            DirectX::XMMatrixTranslation(ball->Position.x, ball->Position.y, ball->Position.z);
        Renderer::SetWorldMatrix(worldMatrix);

        WaterBallShape shape;
        shape.MorphWeight = ball->Morph.GetCurrent();
        shape.WobbleAmount = m_Tuning.Wobble;
        shape.WobblePhase = ball->WobblePhase;
        material.BindBall(time, cameraPosition, shape);

        m_Mesh->Draw();
    }
}


void WaterBalls::Uninit()
{
    GameObject::Uninit();
    m_Balls.clear();
    m_Mesh.reset();
    m_Initialized = false;
}


void WaterBalls::ToggleAllShapes()
{
    for (Ball& ball : m_Balls)
    {
        ball.Morph.SetTarget(1.0f - ball.Morph.GetTarget());
        ball.MorphTimer = RandomRange(m_Config.MorphIntervalMin, m_Config.MorphIntervalMax);
    }
}
