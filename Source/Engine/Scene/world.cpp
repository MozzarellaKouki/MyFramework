#include "Engine/Scene/world.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Core/debugUtils.h"

#include <algorithm>

World::~World()
{
    //片付けの最中に OnCollisionExit が飛ぶと、ゲームの処理（スコア加算や生成）が動いてしまう。
    //先に衝突状態を消して通知を止めてから、オブジェクトを破棄する
    m_Collisions.Clear();
    m_Objects.Clear();

    m_ActiveCamera = nullptr;
    m_Cameras.clear();
}


void World::Update(float deltaTime)
{
    //カメラは追従対象の「前のフレームの位置」を見る（今までのシーンと同じ順番）
    for (auto& camera : m_Cameras)
    {
        camera->Update(deltaTime);
    }

    m_Objects.Update(deltaTime);

    //当たり判定（Destroy 予約されたオブジェクトはここで Exit が通知される）
    m_Collisions.Update();

    m_Objects.Refresh();
}


void World::Draw()
{
    //通常描画
    m_Objects.Draw();

    //半透明描画（アクティブなカメラから遠い順に描く）
    Renderer::SetATCEnable(true);
    Renderer::SetDepthWriteEnable(false);

    m_Transparent.Draw(m_ActiveCamera);

    Renderer::SetDepthWriteEnable(true);
    Renderer::SetATCEnable(false);
}


Camera* World::CreateCamera()
{
    auto camera = std::make_unique<Camera>();
    Camera* ptr = camera.get();
    ptr->m_World = this;
    ptr->Init();
    m_Cameras.push_back(std::move(camera));

    if (m_ActiveCamera == nullptr)
        m_ActiveCamera = ptr;

    return ptr;
}


void World::SetActiveCamera(Camera* camera)
{
    const bool owned = std::any_of(m_Cameras.begin(), m_Cameras.end(),
        [camera](const std::unique_ptr<Camera>& c) { return c.get() == camera; });

    if (!owned)
    {
        DebugLog("!!! World::SetActiveCamera : この World のカメラではありません（CreateCamera で作ってください） !!!");
        return;
    }

    m_ActiveCamera = camera;
}


void World::ApplyCamera()
{
    if (m_ActiveCamera)
        m_ActiveCamera->Apply();
}
