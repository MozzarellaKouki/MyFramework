#pragma once

struct HeightFieldConfig;
class Player3D;
class Enemy3D;
class Field;
class GameObject;
class ScoreObjectSpawner;
class World;

class GameObjectFactory
{
public:
    static Player3D* CreatePlayer(World& world);
    static Enemy3D* CreateEnemy(World& world, Player3D* player);
    static Field* CreateField(World& world);
    static Field* CreateField(World& world, const HeightFieldConfig& config);
    static ScoreObjectSpawner* CreateScoreObjectSpawner(World& world, Player3D* player);
    static GameObject* CreateBGM(World& world);
};