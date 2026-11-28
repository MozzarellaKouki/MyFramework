#pragma once
#include "Engine/Object/gameObjectManager.h"
#include "Engine/Collision/collisionManager.h"
#include "Engine/Graphics/transparentRenderManager.h"
#include "Engine/Graphics/camera.h"

#include <memory>
#include <utility>

//--------------------------------------------------------------
// World
//
// ゲームオブジェクトが「住む場所」と、そこで働く仕組みをまとめた入れ物。
// Scene が1つずつ持ち、Scene と一緒に作られ、一緒に破棄される。
// （シーン切り替えのたびに手で片付ける必要がない）
//
//   Player3D* player = m_World.Create<Player3D>();   //シーンから作る
//   GetWorld()->Create<Bullet>();                      //オブジェクトやコンポーネントから作る
//
// ・オブジェクトやコンポーネントは GetWorld() で「自分が住んでいる World」をたどる
// ・SceneManager::GetCurrentWorld() は、どのオブジェクトにも属さない
//   アプリ全体の処理（ScreenFX、AudioManager、デバッグ表示）専用
//--------------------------------------------------------------
class World
{
public:

    World() = default;
    ~World();

    //コピー禁止（中のオブジェクトが World のアドレスを覚えているため）
    World(const World&) = delete;
    World& operator=(const World&) = delete;

    //オブジェクトを作る窓口。World を教えてから Init するので、
    //Init の中で AddComponent したコンポーネントもすぐに World を使える
    template<typename T, typename... Args> T* Create(Args&&... args)
    {
        auto obj = std::make_unique<T>(std::forward<Args>(args)...);
        T* ptr = obj.get();
        ptr->m_World = this;
        ptr->Init();
        m_Objects.Add(std::move(obj));
        return ptr;
    }

    //カメラの更新 → オブジェクトの更新 → 当たり判定 → 生成・削除の反映
    void Update(float deltaTime);

    //通常の描画 → 半透明の描画
    void Draw();

    GameObjectManager&        GetObjects()     { return m_Objects; }
    CollisionManager&         GetCollisions()  { return m_Collisions; }
    TransparentRenderManager& GetTransparent() { return m_Transparent; }

    //---------------- カメラ ----------------
    //World はカメラを何台でも持てる。描画に使うのはアクティブな1台だけ
    //（アクティブでないカメラも毎フレーム更新するので、切り替えた瞬間に位置が飛ばない）

    //カメラを作る。最初に作ったカメラが自動でアクティブになる
    Camera* CreateCamera();

    //描画に使うカメラを切り替える（この World のカメラであること）
    void SetActiveCamera(Camera* camera);
    Camera* GetActiveCamera() const { return m_ActiveCamera; }

    //アクティブなカメラのビュー・プロジェクション行列を Renderer に設定する（3D を描く前に呼ぶ）
    void ApplyCamera();

private:

    //メンバーは宣言の逆順に破棄される。
    //オブジェクトは当たり判定や描画リストに自分を登録しているので、一番先に消えるよう最後に宣言する
    CollisionManager          m_Collisions;
    TransparentRenderManager  m_Transparent;
    std::vector<std::unique_ptr<Camera>> m_Cameras;
    Camera*                   m_ActiveCamera = nullptr;
    GameObjectManager         m_Objects;
};
