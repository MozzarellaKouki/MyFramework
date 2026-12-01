#pragma once
#include "Engine/Object/gameObject.h"
#include <memory>
#include <vector>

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

    //--- 型で探す ------------------------------------------------
    // 型は呼び出し側が渡す（例: FindAll<Enemy3D>()）。マネージャー自身はゲームの型を知らない。
    // 返すのは借りたポインタなので、その場で使うだけにして保存しないこと。
    // 全オブジェクトを dynamic_cast で調べるので、毎フレーム大量に呼ぶ場合は注意。

    template<typename T>
    std::vector<T*> FindAll() const
    {
        std::vector<T*> result;
        for (const auto& obj : m_GameObjects)
        {
            if (obj->IsDestroy())
                continue;
            if (T* found = dynamic_cast<T*>(obj.get()))
                result.push_back(found);
        }
        return result;
    }

    //最初に見つかった1つ。なければ nullptr
    template<typename T>
    T* Find() const
    {
        for (const auto& obj : m_GameObjects)
        {
            if (obj->IsDestroy())
                continue;
            if (T* found = dynamic_cast<T*>(obj.get()))
                return found;
        }
        return nullptr;
    }

    template<typename T>
    int Count() const
    {
        int count = 0;
        for (const auto& obj : m_GameObjects)
        {
            if (!obj->IsDestroy() && dynamic_cast<T*>(obj.get()) != nullptr)
                count++;
        }
        return count;
    }
};
