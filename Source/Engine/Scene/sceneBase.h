#pragma once
#include "Engine/Scene/world.h"

//--------------------------------------------------------------
// Scene
//
// ゲームの流れ（タイトル → ゲーム → リザルト）の1場面。
// 場面ごとに World を1つ持ち、オブジェクトはその World に作る。
// シーンが破棄されると World も破棄され、中のオブジェクトはすべて片付く。
//--------------------------------------------------------------
class Scene
{

public:
    virtual ~Scene() {}

    virtual void Init() = 0;
    virtual void Update() = 0;
    virtual void Draw() = 0;
    virtual void Uninit() = 0;

    World& GetWorld() { return m_World; }

protected:

    World m_World;
};
