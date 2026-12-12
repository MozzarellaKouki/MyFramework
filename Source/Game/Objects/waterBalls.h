#pragma once
#include "Engine/Object/spatialObject.h"
#include "Engine/Animation/spring.h"
#include "Game/Graphics/waterMaterial.h"
#include <memory>
#include <vector>

class Mesh;
class Water;

//--------------------------------------------------------------
// WaterBalls（湖から浮かび上がる、水の玉）
//
// 湖と同じ見た目（WaterMaterial）で描くので、湖の水がそのまま玉になって浮かんだように見える。
// 玉は 球 ⇔ 立方体 にゆっくり形を変える（モーフィング）。変わり方は Spring なので、
// 行き過ぎて「ぷるん」と揺れてから落ち着く。
//
// 1つの玉の一生:
//   水の中で生まれる → 浮かぶ → 水面を抜ける瞬間に波紋 → 空へ昇る → しぼんで消える → また水の中で生まれる
//
//   WaterBalls* balls = world.Create<WaterBalls>(water);
//   balls->GetTransform()->SetPosition(湖の中心);   //玉は、この XZ の周りに生まれる（高さは水面に合わせる）
//
// 水（Water）の後に Create すること（水面の下にある部分を、水面で隠すため）
//--------------------------------------------------------------
class WaterBalls : public SpatialObject
{
public:
    struct Config
    {
        int Count = 6;                  //玉の数
        float SpawnRadius = 9.0f;       //湖の中心から、この半径の中に生まれる
        float RadiusMin = 0.9f;         //玉の大きさ（半径）
        float RadiusMax = 1.6f;
        float RiseSpeedMin = 0.9f;      //1秒に昇る高さ
        float RiseSpeedMax = 1.5f;
        float RiseHeight = 16.0f;       //水面からこの高さまで昇ったら、しぼんで消える
        float MorphIntervalMin = 2.0f;  //形を切り替える間隔（秒）
        float MorphIntervalMax = 3.5f;
        float RippleStrength = 0.35f;   //水面を抜ける時の波紋（湖の「波紋の高さ」に掛ける倍率）
        int MeshSegments = 12;          //立方体の1面を何マスに分けるか（多いほど丸くなめらか）
    };

    explicit WaterBalls(Water* water, const Config& config = {});
    ~WaterBalls() override;

    void Init() override;
    void Update(float dt) override;
    void Draw() override;
    void Uninit() override;

    //ImGui で調整する値（Spring の硬さ・ブレーキと、ぷるぷる）
    struct Tuning
    {
        float MorphStiffness = 60.0f;   //形を変える速さ
        float MorphDamping = 5.0f;      //小さいほど「ぷるん」と行き過ぎる
        float Wobble = 0.05f;           //表面のぷるぷる
    };
    Tuning& GetTuning() { return m_Tuning; }

    //全部の玉の形を、今すぐ切り替える（確認用）
    void ToggleAllShapes();

    //全部の玉を、重力で湖へ落とす（ゲームスタートの演出）。水面に入る時に波紋を立てて、沈んで消える
    //一度呼ぶと元には戻らない（シーンを作り直すまで）
    void DropAll();

private:
    struct Ball
    {
        Vector3 Position;
        float Radius = 1.0f;
        float RiseSpeed = 1.0f;

        Spring Scale;              //大きさの倍率（水面を抜けた時に弾ませる・消える時にしぼむ）
        Spring Morph;              //0: 球, 1: 立方体
        float MorphTimer = 0.0f;   //次に形を切り替えるまでの秒数

        float SpinX = 0.0f;        //回転（立方体の時に、角が見えるように）
        float SpinY = 0.0f;
        float SpinSpeedX = 0.0f;
        float SpinSpeedY = 0.0f;

        float SwayPhase = 0.0f;    //横にふらふらする揺れのずらし
        float WobblePhase = 0.0f;  //表面のぷるぷるのずらし

        float WaitTime = 0.0f;     //0 より大きい間は、まだ生まれていない（待っている）
        bool Breached = false;     //水面を抜けたか（波紋を出したか）
        bool Leaving = false;      //しぼんで消えている途中か

        //DropAll の後: 重力で湖へ落ちる
        float FallDelay = 0.0f;    //落ち始めるまでの秒数（玉ごとにずらして、パラパラッと落とす）
        float FallSpeed = 0.0f;    //下向きの速さ
        bool Splashed = false;     //落ちて水面に入ったか（波紋を出したか）
        bool Sunk = false;         //沈みきって、もう描かない
    };

    void UpdateDropping(Ball& ball, float dt, float surface);

    //玉を生まれ直させる。startHeight は水面からの高さ（マイナスなら、玉がまるごと沈む深さ）
    //最初だけ startHeight をプラスにして、空のあちこちに散らばらせる
    void Respawn(Ball& ball, float waitTime, float startHeight);
    float GetSurfaceHeight() const;

    Config m_Config;
    Tuning m_Tuning;
    Water* m_Water = nullptr;   //見た目（WaterMaterial）と時刻を借りる。波紋も起こす
    std::unique_ptr<Mesh> m_Mesh;
    std::vector<Ball> m_Balls;
    bool m_Initialized = false;
    bool m_Dropping = false;    //DropAll の後（もう昇らない・生まれ直さない）
};
