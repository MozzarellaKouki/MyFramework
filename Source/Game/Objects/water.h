#pragma once
#include "Engine/Object/spatialObject.h"
#include "Game/Graphics/waterMaterial.h"
#include <functional>
#include <memory>

class Mesh;
struct MeshData;

//--------------------------------------------------------------
// Water（揺れる水面）
//
// 細かいマス目の平らな板を持ち、WaterMaterial で描く。
// 波の上下は GPU（waterVS.hlsl）が毎フレーム計算するので、板の頂点は平らなまま動かさない。
//
//   Water* water = world.Create<Water>();
//   water->GetTransform()->SetPosition({ 0, -1.5f, 5 });   //水位
//   water->StartRipple(x, z);                              //波紋を起こす
//
// 地面より後に Create すること（地面の上に半透明で重ねて描くため）
//--------------------------------------------------------------
class Water : public SpatialObject
{
public:
    struct Config
    {
        float Width = 100.0f;      //板の大きさ（ワールドの単位）
        float Depth = 100.0f;
        int Segments = 160;        //1辺のマスの数。多いほど波がなめらか（頂点は (Segments+1)^2 個）
        bool Circular = false;     //true なら丸い水面（丸い地面に合わせる時に使う。Width/Depth が直径になる）
    };

    explicit Water(const Config& config = {});
    ~Water() override;

    void Init() override;
    void Update(float dt) override;
    void Draw() override;
    void Uninit() override;

    //(x, z) から波紋を広げる。strength は「波紋の高さ」の設定に掛ける倍率
    //同時に WaterRipple::MaxCount 個まで重なる。それより多いと、いちばん古い波紋が消える
    void StartRipple(float worldX, float worldZ, float strength = 1.0f);

    //水面の各頂点の真下にある地面の高さを調べて、頂点に覚えさせる（岸辺で波を弱めるのに使う）
    //groundHeight(worldX, worldZ, outY): 地面の高さを outY に入れて true。地面が無ければ false
    //位置を決めた後に1回呼ぶ（水位＝高さだけなら、後で変えても大丈夫。横に動かしたら呼び直す）
    using GroundHeightFunction = std::function<bool(float worldX, float worldZ, float& outY)>;
    void BakeGroundHeights(const GroundHeightFunction& groundHeight);

    WaterSettings& GetSettings() { return m_Material.GetSettings(); }

    //水の玉など、同じ見た目で描きたいもの向け（色・夜空・時刻をそろえる）
    const WaterMaterial& GetMaterial() const { return m_Material; }
    float GetTime() const { return m_Time; }

private:
    //マス目の板を作る（丸い水面なら曲げる。地面の高さは「とても深い」で埋めておく）
    bool BuildMeshData(MeshData& output) const;

    Config m_Config;
    std::unique_ptr<Mesh> m_Mesh;
    WaterMaterial m_Material;
    WaterRipple m_Ripples[WaterRipple::MaxCount];
    int m_NextRipple = 0;   //次に上書きする場所（ぐるぐる回して使う）
    float m_Time = 0.0f;
    bool m_Initialized = false;
};
