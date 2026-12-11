#pragma once
#include "Engine/Object/spatialObject.h"
#include <memory>

class Field;
class Mesh;
class MeshRendererComponent;
struct MeshData;

//--------------------------------------------------------------
// IslandUnderside（浮島の下側）
//
// 地面（Field）の縁から下へ、岩の側面を垂らして、下に行くほど細く尖る「浮島」の形にする。
// 地面が厚みのない紙のように見えるのを防ぐ。
//
//   上から見ると:  一番上の段は地面の縁とぴったり同じ（四角）→ 下るにつれて丸くなり、細くなる
//   横から見ると:    ＿＿＿＿＿＿＿
//                  ＼        ／
//                    ＼    ／
//                      ＼／   ← 一番下は1点に尖る
//
//   Field* field = GameObjectFactory::CreateField(world, config);
//   world.Create<IslandUnderside>(field);   //地面の位置・大きさに自動で合わせる
//
// Field そのものは変えない（ゲーム本編でも同じ地面を使うため）。
//--------------------------------------------------------------
class IslandUnderside : public SpatialObject
{
public:
    //値は地面（Field）の中の単位。地面と同じ拡大がかかる（今は 横 50 倍、縦 10 倍）
    struct Config
    {
        float Depth = 3.5f;            //地面の縁から、島の一番下までの深さ（ワールドでは約 35）
        int Rings = 16;                //縦に何段に分けるか
        float Taper = 2.0f;            //細くなり方。大きいほど上は垂直な崖のまま、下で急に尖る（1 だと円すい）
        float Roundness = 0.35f;       //上から何割下るまでに「四角 → 丸」に変わりきるか
        float Bumpiness = 0.10f;       //岩肌のでこぼこ（半径に対する割合）
        float TextureRepeatU = 16.0f;  //画像を一周で何回くり返すか
        float TextureRepeatV = 4.0f;   //画像を上から下までで何回くり返すか

        //頂点カラーに焼き込む明暗（起動時に1回だけ計算する。毎フレームの負担はない）
        DirectX::XMFLOAT3 TopColor = { 1.0f, 1.0f, 1.0f };         //一番上（地面の縁）の色
        DirectX::XMFLOAT3 BottomColor = { 0.16f, 0.12f, 0.28f };   //一番下の色（暗い紫。空の底へ沈んでいく感じ）
        float DarkenCurve = 0.8f;      //暗くなり方。1 より小さいと、上のほうから早めに暗くなり始める
        DirectX::XMFLOAT3 LightDirection = { 0.5f, -0.6f, 0.6f };  //光の進む向き（上から、奥・右へ）
        float Ambient = 0.55f;         //光が当たらない面の明るさ（0: 真っ暗, 1: 光の向きを無視）
    };

    explicit IslandUnderside(const Field* field, const Config& config = {});
    ~IslandUnderside() override;

    void Init() override;
    void Draw() override;
    void Uninit() override;

private:
    bool BuildMesh(MeshData& output) const;

    const Field* m_Field = nullptr;   //持ち主は World。縁の高さと位置・大きさを借りる
    Config m_Config;
    std::unique_ptr<Mesh> m_Mesh;
    MeshRendererComponent* m_MeshRenderer = nullptr;
    bool m_Initialized = false;
};
