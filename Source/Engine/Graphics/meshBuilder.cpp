#include "Engine/Graphics/meshBuilder.h"

#include <cmath>
#include <limits>
#include <utility>

std::unique_ptr<Mesh> MeshBuilder::CreateCube()
{
    std::vector<VERTEX_3D> vertices;
    std::vector<UINT> indices;

    auto mesh = std::make_unique<Mesh>();
    if (!mesh->Create(vertices, indices))
        return nullptr;

    return mesh;
}

bool MeshBuilder::CreateHeightField(
    int segmentsX,
    int segmentsZ,
    float width,
    float depth,
    const std::vector<float>& heights,
    MeshData& output)
{
    if (segmentsX <= 0 || segmentsZ <= 0 ||
        !std::isfinite(width) || !std::isfinite(depth) ||
        width <= 0.0f || depth <= 0.0f)
    {
        return false;
    }

    const size_t countX = static_cast<size_t>(segmentsX) + 1;
    const size_t countZ = static_cast<size_t>(segmentsZ) + 1;
    if (countX > std::numeric_limits<size_t>::max() / countZ)
        return false;

    const size_t vertexCount = countX * countZ;
    const size_t cellCount = static_cast<size_t>(segmentsX) *
        static_cast<size_t>(segmentsZ);
    if (vertexCount != heights.size() ||
        vertexCount > std::numeric_limits<UINT>::max() ||
        cellCount > std::numeric_limits<UINT>::max() / 6)
    {
        return false;
    }

    MeshData generated;
    generated.vertices.resize(vertexCount);
    generated.indices.reserve(cellCount * 6);

    for (int z = 0; z <= segmentsZ; ++z)
    {
        for (int x = 0; x <= segmentsX; ++x)
        {
            const size_t index = static_cast<size_t>(z) * countX + x;
            const float u = static_cast<float>(x) / segmentsX;
            const float v = static_cast<float>(z) / segmentsZ;

            VERTEX_3D& vertex = generated.vertices[index];
            vertex.Position = DirectX::XMFLOAT3(
                -width * 0.5f + width * u,
                heights[index],
                depth * 0.5f - depth * v);
            vertex.Normal = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);
            vertex.Diffuse = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
            vertex.TexCoord = DirectX::XMFLOAT2(u, v);
        }
    }

    for (int z = 0; z < segmentsZ; ++z)
    {
        for (int x = 0; x < segmentsX; ++x)
        {
            const UINT topLeft = static_cast<UINT>(
                static_cast<size_t>(z) * countX + x);
            const UINT topRight = topLeft + 1;
            const UINT bottomLeft = static_cast<UINT>(
                static_cast<size_t>(z + 1) * countX + x);
            const UINT bottomRight = bottomLeft + 1;

            generated.indices.push_back(topLeft);
            generated.indices.push_back(topRight);
            generated.indices.push_back(bottomLeft);

            generated.indices.push_back(bottomLeft);
            generated.indices.push_back(topRight);
            generated.indices.push_back(bottomRight);
        }
    }

    RecalculateNormals(generated);

    output = std::move(generated);
    return true;
}

bool MeshBuilder::CreateSubdividedCube(int segments, MeshData& output)
{
    if (segments <= 0 || segments > 256)
        return false;

    //面1枚の作り方:
    //  N = 面の向き（外向き）, U = 面の上で「右」へ進む向き, D = 「下」へ進む向き
    //  点 = N + U·(2u - 1) + D·(2v - 1)     （u, v は 0〜1。面の中心 N から ±1 まで広がる）
    //
    //  三角形は 左上 → 右上 → 左下 の順（CreateHeightField と同じ）。
    //  この順だと面の向きは cross(U, D) になるので、cross(U, D) = N（外向き）になるよう D を決める:
    //  D = cross(N, U)   （N, U が直角で長さ 1 なら、cross(U, cross(N, U)) = N になる）
    struct Face { DirectX::XMFLOAT3 Normal; DirectX::XMFLOAT3 Right; };
    const Face faces[6] =
    {
        { {  1.0f,  0.0f,  0.0f }, {  0.0f, 0.0f,  1.0f } },   //+X
        { { -1.0f,  0.0f,  0.0f }, {  0.0f, 0.0f, -1.0f } },   //-X
        { {  0.0f,  1.0f,  0.0f }, {  1.0f, 0.0f,  0.0f } },   //+Y
        { {  0.0f, -1.0f,  0.0f }, {  1.0f, 0.0f,  0.0f } },   //-Y
        { {  0.0f,  0.0f,  1.0f }, { -1.0f, 0.0f,  0.0f } },   //+Z
        { {  0.0f,  0.0f, -1.0f }, {  1.0f, 0.0f,  0.0f } },   //-Z
    };

    const int countPerSide = segments + 1;
    const int verticesPerFace = countPerSide * countPerSide;

    MeshData generated;
    generated.vertices.reserve(static_cast<size_t>(verticesPerFace) * 6);
    generated.indices.reserve(static_cast<size_t>(segments) * segments * 6 * 6);

    for (int f = 0; f < 6; ++f)
    {
        const DirectX::XMFLOAT3& n = faces[f].Normal;
        const DirectX::XMFLOAT3& r = faces[f].Right;

        //D = cross(N, U)
        const DirectX::XMFLOAT3 d(
            n.y * r.z - n.z * r.y,
            n.z * r.x - n.x * r.z,
            n.x * r.y - n.y * r.x);

        const UINT base = static_cast<UINT>(generated.vertices.size());

        for (int v = 0; v <= segments; ++v)
        {
            for (int u = 0; u <= segments; ++u)
            {
                const float su = 2.0f * u / segments - 1.0f;   //-1〜1
                const float sv = 2.0f * v / segments - 1.0f;

                VERTEX_3D vertex{};
                vertex.Position = DirectX::XMFLOAT3(
                    n.x + r.x * su + d.x * sv,
                    n.y + r.y * su + d.y * sv,
                    n.z + r.z * su + d.z * sv);
                vertex.Normal = n;
                vertex.Diffuse = DirectX::XMFLOAT4(1.0f, 1.0f, 1.0f, 1.0f);
                vertex.TexCoord = DirectX::XMFLOAT2(
                    static_cast<float>(u) / segments,
                    static_cast<float>(v) / segments);
                generated.vertices.push_back(vertex);
            }
        }

        for (int v = 0; v < segments; ++v)
        {
            for (int u = 0; u < segments; ++u)
            {
                const UINT topLeft = base + static_cast<UINT>(v * countPerSide + u);
                const UINT topRight = topLeft + 1;
                const UINT bottomLeft = topLeft + static_cast<UINT>(countPerSide);
                const UINT bottomRight = bottomLeft + 1;

                generated.indices.push_back(topLeft);
                generated.indices.push_back(topRight);
                generated.indices.push_back(bottomLeft);

                generated.indices.push_back(bottomLeft);
                generated.indices.push_back(topRight);
                generated.indices.push_back(bottomRight);
            }
        }
    }

    output = std::move(generated);
    return true;
}


void MeshBuilder::RecalculateNormals(MeshData& mesh)
{
    for (VERTEX_3D& vertex : mesh.vertices)
        vertex.Normal = DirectX::XMFLOAT3(0.0f, 0.0f, 0.0f);

    //三角形ごとの面の向き cross(b - a, c - a) を、3つの頂点に足していく
    //（長さ = 三角形の面積の2倍なので、大きい三角形ほど強く効く）
    for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3)
    {
        VERTEX_3D& a = mesh.vertices[mesh.indices[i]];
        VERTEX_3D& b = mesh.vertices[mesh.indices[i + 1]];
        VERTEX_3D& c = mesh.vertices[mesh.indices[i + 2]];

        const float abX = b.Position.x - a.Position.x;
        const float abY = b.Position.y - a.Position.y;
        const float abZ = b.Position.z - a.Position.z;
        const float acX = c.Position.x - a.Position.x;
        const float acY = c.Position.y - a.Position.y;
        const float acZ = c.Position.z - a.Position.z;

        const float normalX = abY * acZ - abZ * acY;
        const float normalY = abZ * acX - abX * acZ;
        const float normalZ = abX * acY - abY * acX;

        for (size_t corner = 0; corner < 3; ++corner)
        {
            VERTEX_3D& vertex = mesh.vertices[mesh.indices[i + corner]];
            vertex.Normal.x += normalX;
            vertex.Normal.y += normalY;
            vertex.Normal.z += normalZ;
        }
    }

    for (VERTEX_3D& vertex : mesh.vertices)
    {
        const float length = std::sqrt(
            vertex.Normal.x * vertex.Normal.x +
            vertex.Normal.y * vertex.Normal.y +
            vertex.Normal.z * vertex.Normal.z);

        if (length > 0.0f)
        {
            vertex.Normal.x /= length;
            vertex.Normal.y /= length;
            vertex.Normal.z /= length;
        }
        else
        {
            vertex.Normal = DirectX::XMFLOAT3(0.0f, 1.0f, 0.0f);
        }
    }
}
