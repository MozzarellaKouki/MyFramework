#include "Engine/Core/main.h"
#include "Game/Objects/water.h"
#include "Engine/Graphics/mesh.h"
#include "Engine/Graphics/meshBuilder.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Scene/world.h"
#include "Engine/Terrain/squareToDisc.h"

#include <vector>


Water::Water(const Config& config)
    : m_Config(config)
{
}

Water::~Water() = default;   //Mesh の中身はここで分かる（ヘッダーでは前方宣言だけ）


void Water::Init()
{
    if (m_Initialized)
        return;

    //高さが全部 0 のマス目 = 平らな板（地形と同じ作り方を借りる）
    const int segments = m_Config.Segments;
    const std::vector<float> flat((segments + 1) * (segments + 1), 0.0f);

    MeshData meshData;
    if (!MeshBuilder::CreateHeightField(segments, segments, m_Config.Width, m_Config.Depth, flat, meshData))
    {
        MessageBox(nullptr, "Water mesh generation failed.", "Error", MB_OK);
        return;
    }

    //丸い水面: 地面と同じ式で、マス目を円の中へ寄せる
    //（法線は頂点シェーダーが波から計算するので、ここでは直さなくてよい）
    if (m_Config.Circular)
    {
        for (VERTEX_3D& vertex : meshData.vertices)
            SquareToDisc(vertex.Position.x, vertex.Position.z, m_Config.Width * 0.5f, m_Config.Depth * 0.5f);
    }

    m_Mesh = std::make_unique<Mesh>();
    if (!m_Mesh->Create(meshData.vertices, meshData.indices))
    {
        MessageBox(nullptr, "Water mesh creation failed.", "Error", MB_OK);
        m_Mesh.reset();
        return;
    }

    if (!m_Material.Init())
    {
        MessageBox(nullptr, "Water shader initialization failed.", "Error", MB_OK);
        m_Material.Uninit();
        m_Mesh.reset();
        return;
    }

    m_Initialized = true;
}


void Water::Update(float dt)
{
    m_Time += dt;
    GameObject::Update(dt);
}


void Water::Draw()
{
    if (!m_Initialized)
        return;

    World* world = GetWorld();
    Camera* camera = world ? world->GetActiveCamera() : nullptr;
    if (!camera)
        return;

    Renderer::SetWorldMatrix(GetTransform()->GetWorldMatrix());
    m_Material.BindSurface(m_Time, camera->GetTransform()->GetPosition(), m_Ripples);
    m_Mesh->Draw();
}


void Water::Uninit()
{
    GameObject::Uninit();
    m_Material.Uninit();
    m_Mesh.reset();
    m_Initialized = false;
}


void Water::StartRipple(float worldX, float worldZ, float strength)
{
    //いちばん古い場所に書き込んで、次の場所へ進む（最後まで行ったら先頭に戻る）
    WaterRipple& ripple = m_Ripples[m_NextRipple];
    ripple.CenterX = worldX;
    ripple.CenterZ = worldZ;
    ripple.StartTime = m_Time;
    ripple.Strength = strength;

    m_NextRipple = (m_NextRipple + 1) % WaterRipple::MaxCount;
}
