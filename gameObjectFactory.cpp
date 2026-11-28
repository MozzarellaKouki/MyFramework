#include "gameObjectFactory.h"

#include "world.h"
#include "player3D.h"
#include "enemy3D.h"
#include "field.h"
#include "scoreObjectSpawner.h"
#include "audioComponent.h"

Player3D* GameObjectFactory::CreatePlayer(World& world)
{
    return world.Create<Player3D>();
}

Enemy3D* GameObjectFactory::CreateEnemy(World& world, Player3D* player)
{
    auto* enemy = world.Create<Enemy3D>();
    enemy->SetPlayer(player);
    return enemy;
}

Field* GameObjectFactory::CreateField(World& world)
{
    return world.Create<Field>();
}

Field* GameObjectFactory::CreateField(World& world, const HeightFieldConfig& config)
{
    return world.Create<Field>(config);
}

ScoreObjectSpawner* GameObjectFactory::CreateScoreObjectSpawner(World& world, Player3D* player)
{
    auto* spawner = world.Create<ScoreObjectSpawner>();
    spawner->SetPlayer(player);
    return spawner;
}

GameObject* GameObjectFactory::CreateBGM(World& world)
{
    return world.Create<GameObject>();
}