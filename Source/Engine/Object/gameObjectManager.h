#pragma once
#include "Engine/Object/gameObject.h"
#include <memory>
#include <vector>

class Enemy3D;

//--------------------------------------------------------------
// GameObjectManager
//
// World の中のオブジェクトの一覧。World が持ち、World が更新・描画の順番を決める。
// オブジェクトを作る時は World::Create を使う（ここに直接 Add しない）
//--------------------------------------------------------------
class GameObjectManager
{
private:

    std::vector<std::unique_ptr<GameObject>> m_GameObjects;
    std::vector<std::unique_ptr<GameObject>> m_PendingObjects; //次の Refresh で一覧に加わる

public:

    //World::Create が呼ぶ。Update 中に作られても安全なように、一旦予約に入れる
    void Add(std::unique_ptr<GameObject> obj);

    void Update(float dt);
    void Draw();

    //生成予約を一覧に加え、削除予約されたオブジェクトを破棄する
    void Refresh();

    //全オブジェクトを破棄する（World の破棄時）
    void Clear();

    bool TryGetGroundHeight(float worldX, float worldZ, float& worldHeight) const;

    std::vector<Enemy3D*> GetEnemies();
    int GetScoreObjectCount();
};
