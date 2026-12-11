#include "Engine/Core/main.h"
#include "Game/Objects/islandUnderside.h"
#include "Game/Objects/field.h"
#include "Engine/Graphics/mesh.h"
#include "Engine/Components/meshRendererComponent.h"
#include "Engine/Resource/resourceManager.h"
#include "Engine/Graphics/texture.h"
#include "Engine/Terrain/squareToDisc.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>


namespace
{
    float Smoothstep(float edge0, float edge1, float x)
    {
        const float t = std::clamp((x - edge0) / (edge1 - edge0), 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }

    //画像を「行って戻る」でくり返す座標（0 → 1 → 0 → 1 …）
    //地面の画像はつなぎ目を考えて描かれていないので、普通にくり返す（0→1, 0→1）と、
    //1 から 0 へ戻る所で絵が急に切り替わり、縦の線が見える。
    //1 回ごとに左右反転させると、つなぎ目の両側が同じ絵になるので線が消える。
    //  f = 0.0 → 0,  0.5 → 0.5,  1.0 → 1,  1.5 → 0.5,  2.0 → 0 ...
    float MirrorRepeat(float f)
    {
        const float m = std::fmod(f, 2.0f);   //0〜2 にする
        return (m <= 1.0f) ? m : 2.0f - m;    //1 を超えたら折り返す
    }

    //岩肌のでこぼこ（-1〜1 くらい）
    //angle: 島の中心から見た向き, t: 上(0)〜下(1)
    //sin の周期を整数倍（7, 13, 23）にしているので、一周してもつなぎ目で値が飛ばない
    float Bump(float angle, float t)
    {
        return 0.5f * std::sin(angle * 7.0f + t * 9.0f)
             + 0.3f * std::sin(angle * 13.0f - t * 17.0f + 1.3f)
             + 0.2f * std::sin(angle * 23.0f + t * 29.0f + 2.1f);
    }

    DirectX::XMFLOAT3 Sub(const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b)
    {
        return { a.x - b.x, a.y - b.y, a.z - b.z };
    }

    DirectX::XMFLOAT3 Cross(const DirectX::XMFLOAT3& a, const DirectX::XMFLOAT3& b)
    {
        return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
    }
}


IslandUnderside::IslandUnderside(const Field* field, const Config& config)
    : m_Field(field)
    , m_Config(config)
{
}

IslandUnderside::~IslandUnderside() = default;   //Mesh の中身はここで分かる（ヘッダーでは前方宣言だけ）


void IslandUnderside::Init()
{
    if (m_Initialized || !m_Field)
        return;

    MeshData meshData;
    if (!BuildMesh(meshData))
    {
        MessageBox(nullptr, "IslandUnderside mesh generation failed.", "Error", MB_OK);
        return;
    }

    m_Mesh = std::make_unique<Mesh>();
    if (!m_Mesh->Create(meshData.vertices, meshData.indices))
    {
        MessageBox(nullptr, "IslandUnderside mesh creation failed.", "Error", MB_OK);
        m_Mesh.reset();
        return;
    }

    //地面と同じ位置・回転・大きさにする（地面の中の単位で作ったので、これでぴったり重なる）
    const Transform* fieldTransform = m_Field->GetTransform();
    GetTransform()->SetPosition(fieldTransform->GetPosition());
    GetTransform()->SetRotation(fieldTransform->GetRotation());
    GetTransform()->SetScale(fieldTransform->GetScale());

    m_MeshRenderer = AddComponent<MeshRendererComponent>();
    m_MeshRenderer->SetMesh(m_Mesh.get());

    MaterialData material{};
    material.color = DirectX::XMFLOAT4(0.75f, 0.72f, 0.82f, 1.0f);   //地面より少し暗く、紫がかった岩
    material.texture = ResourceManager::Load<Texture>(L"Asset/texture/MoonSurface.png");
    m_MeshRenderer->SetMaterial(material);

    m_Initialized = true;
}


void IslandUnderside::Draw()
{
    if (m_Initialized)
        GameObject::Draw();
}


void IslandUnderside::Uninit()
{
    GameObject::Uninit();
    m_MeshRenderer = nullptr;
    m_Mesh.reset();
    m_Initialized = false;
}


bool IslandUnderside::BuildMesh(MeshData& output) const
{
    const Config& c = m_Config;

    //高さによる色: 上（t = 0）は TopColor、下（t = 1）へ行くほど BottomColor に近づく
    //  混ぜ具合 = t^DarkenCurve。DarkenCurve < 1 だと、上のほうから早めに暗くなり始める
    //  （例 0.8: t = 0.25 → 0.33, 0.5 → 0.57。真っすぐ混ぜるより少し早い）
    auto HeightColor = [&c](float t)
    {
        const float k = std::pow(t, c.DarkenCurve);
        return DirectX::XMFLOAT4(
            c.TopColor.x + (c.BottomColor.x - c.TopColor.x) * k,
            c.TopColor.y + (c.BottomColor.y - c.TopColor.y) * k,
            c.TopColor.z + (c.BottomColor.z - c.TopColor.z) * k,
            1.0f);
    };

    const HeightFieldData& heightField = m_Field->GetHeightFieldData();
    const HeightFieldConfig& fc = heightField.GetConfig();
    const std::vector<float>& heights = heightField.GetHeights();

    if (c.Rings < 2 || fc.segmentsX <= 0 || fc.segmentsZ <= 0)
        return false;

    const int countX = fc.segmentsX + 1;

    //--- 1. 地面の縁を一周する頂点（マス目の番号）を、順番に並べる -----------
    //  奥の辺（左→右） → 右の辺（奥→手前） → 手前の辺（右→左） → 左の辺（手前→奥）
    //  角は次の辺の最初に含めるので、同じ頂点が2回入らない
    std::vector<std::pair<int, int>> loop;
    for (int x = 0; x < fc.segmentsX; ++x)  loop.emplace_back(x, 0);
    for (int z = 0; z < fc.segmentsZ; ++z)  loop.emplace_back(fc.segmentsX, z);
    for (int x = fc.segmentsX; x > 0; --x)  loop.emplace_back(x, fc.segmentsZ);
    for (int z = fc.segmentsZ; z > 0; --z)  loop.emplace_back(0, z);

    const int loopCount = static_cast<int>(loop.size());
    const int ringVertexCount = loopCount + 1;   //最後に先頭と同じ位置をもう1つ（画像のつなぎ目用。u が 1 → 0 に戻らないように）

    //丸くなった時の半径（地面の短い方の辺の半分 = 四角に内接する円）
    const float circleRadius = 0.5f * std::min(fc.width, fc.depth);

    MeshData generated;
    generated.vertices.reserve(static_cast<size_t>(c.Rings) * ringVertexCount + 1);

    //--- 2. 段ごとに、一周分の頂点を作る -----------------------------------
    //  t = 段の位置（0: 地面の縁, 1: 一番下の尖り）
    //  横の位置 = lerp(四角の縁の点, 同じ向きの円の上の点, 丸さ) × 細さ × (1 + でこぼこ)
    //  高さ     = lerp(縁の高さ, -Depth, t)
    for (int ring = 0; ring < c.Rings; ++ring)
    {
        const float t = static_cast<float>(ring) / c.Rings;   //一番下（t = 1）は、後で1点の頂点として作る

        //細さ: 1 - t^Taper。t = 0 で 1（元の大きさ）、t = 1 で 0（尖る）
        //  例 Taper = 2:  t = 0.25 → 0.94,  0.5 → 0.75,  0.75 → 0.44,  1 → 0
        //  上のほうはほとんど細くならない（垂直な崖）→ 下で急に細くなる（尖った島の底）
        //  （t^2 は t が小さいとほぼ 0 なので、上では 1 からほとんど減らない）
        const float shrink = 1.0f - std::pow(t, c.Taper);

        //丸さ: 上から Roundness 割下ったところで、完全に円になる
        const float roundness = Smoothstep(0.0f, c.Roundness, t);

        //でこぼこは一番上の段では 0（地面の縁とぴったり合わせるため）、少し下ると最大になる
        const float bumpStrength = c.Bumpiness * std::min(1.0f, t * 4.0f);

        for (int i = 0; i < ringVertexCount; ++i)
        {
            const auto [gridX, gridZ] = loop[i % loopCount];

            //地面のマス目の番号 → 地面の中の位置（CreateHeightField と同じ式）
            float edgeX = -fc.width * 0.5f + fc.width * gridX / fc.segmentsX;
            float edgeZ = fc.depth * 0.5f - fc.depth * gridZ / fc.segmentsZ;
            const float edgeY = heights[static_cast<size_t>(gridZ) * countX + gridX];

            //地面が丸く曲げてあるなら、同じ式で曲げる（縁がぴったり重なる）
            if (fc.circular)
                SquareToDisc(edgeX, edgeZ, fc.width * 0.5f, fc.depth * 0.5f);

            //中心から見た向き（長さ 1）と角度
            const float length = std::sqrt(edgeX * edgeX + edgeZ * edgeZ);
            const float dirX = edgeX / length;
            const float dirZ = edgeZ / length;
            const float angle = std::atan2(edgeZ, edgeX);

            const float horizontalX = edgeX + (dirX * circleRadius - edgeX) * roundness;
            const float horizontalZ = edgeZ + (dirZ * circleRadius - edgeZ) * roundness;
            const float scale = shrink * (1.0f + bumpStrength * Bump(angle, t));

            VERTEX_3D vertex{};
            vertex.Position = DirectX::XMFLOAT3(
                horizontalX * scale,
                edgeY + (-c.Depth - edgeY) * t,
                horizontalZ * scale);
            vertex.Normal = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
            vertex.Diffuse = HeightColor(t);
            vertex.TexCoord = DirectX::XMFLOAT2(
                MirrorRepeat(c.TextureRepeatU * i / loopCount),
                MirrorRepeat(c.TextureRepeatV * t));
            generated.vertices.push_back(vertex);
        }
    }

    //一番下の尖り（1点）
    const UINT apex = static_cast<UINT>(generated.vertices.size());
    {
        VERTEX_3D vertex{};
        vertex.Position = DirectX::XMFLOAT3(0.0f, -c.Depth, 0.0f);
        vertex.Normal = DirectX::XMFLOAT3(0.0f, -1.0f, 0.0f);
        vertex.Diffuse = HeightColor(1.0f);
        vertex.TexCoord = DirectX::XMFLOAT2(0.5f, MirrorRepeat(c.TextureRepeatV));
        generated.vertices.push_back(vertex);
    }

    //--- 3. 三角形をつなぐ ---------------------------------------------------
    //  表（外側）から見て時計回りにしないと、裏向き扱いで消える（裏面カリング）。
    //  並べ方で決めるのは間違えやすいので、1枚ずつ確かめて、内向きなら2点を入れ替える:
    //    面の向き  n = cross(b - a, c - a)
    //    外向き    o = 三角形の真ん中の、中心軸から離れる向き（高さは 0）
    //    n・o < 0 なら内向き → b と c を入れ替えて、外向きにする
    auto addTriangle = [&](UINT a, UINT b, UINT cIndex)
    {
        const DirectX::XMFLOAT3& pa = generated.vertices[a].Position;
        const DirectX::XMFLOAT3& pb = generated.vertices[b].Position;
        const DirectX::XMFLOAT3& pc = generated.vertices[cIndex].Position;

        const DirectX::XMFLOAT3 n = Cross(Sub(pb, pa), Sub(pc, pa));
        const float outwardX = pa.x + pb.x + pc.x;   //真ん中の位置の3倍（向きだけ分かればいいので 3 で割らない）
        const float outwardZ = pa.z + pb.z + pc.z;
        if (n.x * outwardX + n.z * outwardZ < 0.0f)
            std::swap(b, cIndex);

        generated.indices.push_back(a);
        generated.indices.push_back(b);
        generated.indices.push_back(cIndex);
    };

    auto vertexIndex = [&](int ring, int i) { return static_cast<UINT>(ring * ringVertexCount + i); };

    for (int ring = 0; ring < c.Rings - 1; ++ring)
    {
        for (int i = 0; i < loopCount; ++i)
        {
            const UINT topLeft = vertexIndex(ring, i);
            const UINT topRight = vertexIndex(ring, i + 1);
            const UINT bottomLeft = vertexIndex(ring + 1, i);
            const UINT bottomRight = vertexIndex(ring + 1, i + 1);

            addTriangle(topLeft, topRight, bottomLeft);
            addTriangle(bottomLeft, topRight, bottomRight);
        }
    }

    //一番下の段 → 尖り
    for (int i = 0; i < loopCount; ++i)
        addTriangle(vertexIndex(c.Rings - 1, i), vertexIndex(c.Rings - 1, i + 1), apex);

    //--- 4. 法線（まわりの面の向きを足して、長さ 1 にする） -------------------
    for (size_t i = 0; i < generated.indices.size(); i += 3)
    {
        VERTEX_3D& a = generated.vertices[generated.indices[i]];
        VERTEX_3D& b = generated.vertices[generated.indices[i + 1]];
        VERTEX_3D& cVertex = generated.vertices[generated.indices[i + 2]];

        const DirectX::XMFLOAT3 n = Cross(Sub(b.Position, a.Position), Sub(cVertex.Position, a.Position));
        for (VERTEX_3D* v : { &a, &b, &cVertex })
        {
            v->Normal.x += n.x;
            v->Normal.y += n.y;
            v->Normal.z += n.z;
        }
    }

    //つなぎ目（先頭と最後）は同じ位置なので、法線も足し合わせてそろえる（そろえないと縦に線が見える）
    for (int ring = 0; ring < c.Rings; ++ring)
    {
        VERTEX_3D& first = generated.vertices[vertexIndex(ring, 0)];
        VERTEX_3D& last = generated.vertices[vertexIndex(ring, loopCount)];
        const DirectX::XMFLOAT3 sum(
            first.Normal.x + last.Normal.x,
            first.Normal.y + last.Normal.y,
            first.Normal.z + last.Normal.z);
        first.Normal = sum;
        last.Normal = sum;
    }

    for (size_t i = 0; i < generated.vertices.size(); ++i)
    {
        DirectX::XMFLOAT3& n = generated.vertices[i].Normal;
        const float length = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        if (i == apex || length <= 0.0f)
            n = DirectX::XMFLOAT3(0.0f, -1.0f, 0.0f);
        else
            n = DirectX::XMFLOAT3(n.x / length, n.y / length, n.z / length);
    }

    //--- 5. 光の当たり方を、頂点カラーに焼き込む ---------------------------
    //  地面のシェーダー（unlitTexture）は光を計算しないので、ここで1回だけ計算して色に掛けておく。
    //  明るさ = Ambient + (1 - Ambient) · max(0, N・(-L))
    //    N・(-L) = 面の向きと「光が来る向き」の内積。正面から光を受けると 1、横だと 0、裏だとマイナス
    //    マイナス（光の裏）は 0 にして、Ambient の明るさだけ残す（真っ黒にはしない）
    const DirectX::XMVECTOR toLight = DirectX::XMVector3Normalize(
        DirectX::XMVectorNegate(DirectX::XMLoadFloat3(&c.LightDirection)));

    for (VERTEX_3D& vertex : generated.vertices)
    {
        const float facing = DirectX::XMVectorGetX(DirectX::XMVector3Dot(DirectX::XMLoadFloat3(&vertex.Normal), toLight));
        const float light = c.Ambient + (1.0f - c.Ambient) * std::max(facing, 0.0f);
        vertex.Diffuse.x *= light;
        vertex.Diffuse.y *= light;
        vertex.Diffuse.z *= light;
    }

    output = std::move(generated);
    return true;
}
