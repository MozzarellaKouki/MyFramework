#include "Engine/Object/gameObjectManager.h"

#include "Game/Objects/enemy3D.h"
#include "Game/Objects/scoreObject3D.h"
#include "Engine/Terrain/heightFieldSurfaceComponent.h"


void GameObjectManager::Add(std::unique_ptr<GameObject> obj)
{
    if (obj)
        m_PendingObjects.push_back(std::move(obj));
}


void GameObjectManager::Clear()
{
    for (auto& obj : m_GameObjects)
    {
        obj->Uninit();
    }

    // まだ Update に乗っていない生成予約分も破棄する（シーン切替時の取り残し防止）
    for (auto& obj : m_PendingObjects)
    {
        obj->Uninit();
    }

    m_GameObjects.clear();
    m_PendingObjects.clear();
}


void GameObjectManager::Update(float dt)
{
    for (auto& obj : m_GameObjects)
    {
        obj->Update(dt);
    }
}


void GameObjectManager::Refresh()
{
    //生成予約されたオブジェクトの処理
    for (auto& obj : m_PendingObjects)
    {
        m_GameObjects.push_back(std::move(obj));
    }

    m_PendingObjects.clear();

    //削除予約されたオブジェクトの処理
    for (auto it = m_GameObjects.begin(); it != m_GameObjects.end();)
    {
        if ((*it)->IsDestroy())
        {
            (*it)->Uninit();
            it = m_GameObjects.erase(it);
        }
        else
        {
            ++it;
        }
    }
}


void GameObjectManager::Draw()
{
    for (auto& obj : m_GameObjects)
    {
        obj->Draw();
    }
}


std::vector<Enemy3D*> GameObjectManager::GetEnemies()
{
    std::vector<Enemy3D*> enemies;

    for (auto& obj : m_GameObjects)
    {
        Enemy3D* enemy =
            dynamic_cast<Enemy3D*>(obj.get());

        if (enemy != nullptr)
        {
            enemies.push_back(enemy);
        }
    }

    return enemies;
}

int GameObjectManager::GetScoreObjectCount()
{
    int count = 0;

    for (auto& obj : m_GameObjects)
    {
        if (dynamic_cast<ScoreObject3D*>(obj.get()) != nullptr)
        {
            count++;
        }
    }

    return count;
}


bool GameObjectManager::TryGetGroundHeight(
    float worldX,
    float worldZ,
    float& worldHeight) const
{
    for (const auto& obj : m_GameObjects)
    {
        if (!obj || obj->IsDestroy())
            continue;

        const auto* surface = obj->GetComponent<HeightFieldSurfaceComponent>();
        if (surface && surface->TryGetHeight(worldX, worldZ, worldHeight))
            return true;
    }

    return false;
}
