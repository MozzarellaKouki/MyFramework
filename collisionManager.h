#pragma once
#include <set>
#include <utility>
#include <vector>

class ColliderComponent;

//--------------------------------------------------------------
// 当たり判定マネージャー
//
// World が1つ持つ。その World に登録された全コライダーを毎フレーム総当たりで判定し、
// 衝突の開始 / 継続 / 終了を各 GameObject と Component に通知する。
//
//   OnCollisionEnter : 衝突し始めたフレーム
//   OnCollisionStay  : 衝突し続けている間（毎フレーム）
//   OnCollisionExit  : 離れたフレーム（片方が Destroy された時も呼ばれる）
//
// 現状は判定のみで、押し戻しなどの物理応答は行わない。
// 総当たり O(n^2) なので、数百個規模になったら空間分割を検討する。
//--------------------------------------------------------------
class CollisionManager
{
public:

    // ColliderComponent が自動で呼ぶ
    void Register(ColliderComponent* collider);
    void Unregister(ColliderComponent* collider);

    // 判定と通知（World::Update から呼ばれる）
    void Update();

    // 全登録と衝突状態をリセット（ここで消したペアには Exit を通知しない）
    void Clear();

    // 2つのコライダーが重なっているか（レイヤーは見ない）
    static bool Intersects(const ColliderComponent& a, const ColliderComponent& b);

    // 登録数・衝突中のペア数を出力ウィンドウに表示
    void PrintDebugInfo() const;

private:

    using ColliderPair = std::pair<ColliderComponent*, ColliderComponent*>;

    std::vector<ColliderComponent*> m_Colliders;
    std::set<ColliderPair> m_ContactPairs; // 前フレームで衝突していたペア
};
