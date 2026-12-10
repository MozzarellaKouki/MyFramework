#pragma once

#include "Engine/Object/spatialObject.h"
#include "Engine/Terrain/heightFieldData.h"
#include <memory>

class Mesh;
class MeshRendererComponent;
class HeightFieldSurfaceComponent;

class Field : public SpatialObject
{
private:
    HeightFieldData m_HeightField;
    std::unique_ptr<Mesh> m_Mesh;
    MeshRendererComponent* m_MeshRenderer = nullptr;
    HeightFieldSurfaceComponent* m_Surface = nullptr;
    bool m_Initialized = false;

public:
    explicit Field(const HeightFieldConfig& config = {});

    void Init() override;
    void Update(float dt) override;
    void Draw() override;
    void Uninit() override;

    HeightFieldData& GetHeightFieldData() { return m_HeightField; }
    const HeightFieldData& GetHeightFieldData() const { return m_HeightField; }
    bool RebuildMesh();

    //ワールドの (x, z) の真下の、地面の高さ（ワールドの y）。地面の外なら false
    //丸く曲げた地面（circular）にも対応。回転していない地面が前提
    bool TryGetWorldHeight(float worldX, float worldZ, float& outY) const;
};
