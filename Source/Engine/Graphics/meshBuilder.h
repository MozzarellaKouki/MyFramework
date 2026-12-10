#pragma once

#include "Engine/Graphics/mesh.h"
#include <memory>
#include <vector>

class MeshBuilder
{
public:
    static std::unique_ptr<Mesh> CreateCube();
    static bool CreateHeightField(
        int segmentsX,
        int segmentsZ,
        float width,
        float depth,
        const std::vector<float>& heights,
        MeshData& output);

    //細かく分けた立方体（1辺 2、中心が原点。各面を segments x segments のマスに分ける）
    //頂点の位置は立方体の表面（-1〜1）、法線は面の向き。
    //頂点が多いので、シェーダーで normalize(位置) すれば球にもなる（水の玉のモーフィングに使う）
    static bool CreateSubdividedCube(int segments, MeshData& output);

    //法線を、今の頂点の位置から計算し直す（頂点を動かした後に呼ぶ。三角形の並びは変えない）
    static void RecalculateNormals(MeshData& mesh);
};