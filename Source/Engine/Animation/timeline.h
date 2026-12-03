#pragma once
#include <functional>
#include <string>
#include <vector>

//--------------------------------------------------------------
// Timeline
// 「何秒間、何をするか」を順番に並べた台本。演出（タイトル、カットシーンなど）用。
//
//   timeline.Add("導入", 8.0f, [&](float t) { ... });   //t = 区間の中の進み具合 0〜1
//   timeline.Add("ロゴ", 3.0f, [&](float t) { ... }, [&] { 効果音など、区間に入った瞬間に1回 });
//   timeline.OnFinished([] { ... });                    //最後の区間が終わった時に1回
//
//   毎フレーム timeline.Update(deltaTime);
//
// ・区間をまたぐ時は、前の区間に t = 1 を必ず1回渡してから次へ進む
//   （フレームの切れ目に関係なく、各区間は最後の状態で終わる）
// ・Seek / SkipTo で飛ばした区間は呼ばれない（飛び先の区間が自分で状態を作ること）
// ・時刻と区間の一覧を外から読めるので、後でデバッグ用の窓（シークバー等）を付けられる
//--------------------------------------------------------------
class Timeline
{
public:
    using UpdateFunc = std::function<void(float t)>;
    using EventFunc = std::function<void()>;

    struct Section
    {
        std::string Name;
        float Start = 0.0f;     //台本全体の中での開始時刻（Add が計算する）
        float Duration = 0.0f;
        UpdateFunc OnUpdate;
        EventFunc OnEnter;
    };

    //区間を末尾に足す。onEnter は省略可
    void Add(const std::string& name, float duration, UpdateFunc onUpdate, EventFunc onEnter = nullptr);
    void OnFinished(EventFunc onFinished) { m_OnFinished = std::move(onFinished); }

    void Update(float deltaTime);

    //時刻を直接動かす（台本全体の秒数）。次の Update から、その位置の区間が呼ばれる
    void Seek(float time);
    //名前の区間の先頭へ飛ぶ。見つからなければ何もしない
    void SkipTo(const std::string& name);

    float GetTime() const { return m_Time; }
    float GetTotalDuration() const;
    bool IsFinished() const { return m_Finished; }

    //今の区間（終わっていたら最後の区間）。区間が1つもなければ nullptr
    const Section* GetCurrentSection() const;
    const std::vector<Section>& GetSections() const { return m_Sections; }

private:
    std::vector<Section> m_Sections;
    EventFunc m_OnFinished;

    float m_Time = 0.0f;
    int m_Current = 0;          //今の区間の番号
    bool m_Entered = false;     //今の区間の OnEnter を呼んだか
    bool m_Finished = false;

    float LocalT(const Section& section) const;
};
