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
//   横から見ると:  ＿＿＿＿＿＿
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
