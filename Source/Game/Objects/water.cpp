#include "Engine/Core/main.h"
#include "Game/Objects/water.h"
#include "Engine/Graphics/mesh.h"
#include "Engine/Graphics/meshBuilder.h"
#include "Engine/Graphics/camera.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Graphics/renderTexture.h"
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

    MeshData meshData;
    if (!BuildMeshData(meshData))
    {
        MessageBox(nullptr, "Water mesh generation failed.", "Error", MB_OK);
        return;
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

    //水を描く直前に、ここまでに描いた地面などの深度を写し取る（境目をなじませるのに使う）
    //水の玉も同じ材質を使うので、この写しを使い回す
    RenderTexture* target = RenderTexture::GetActive();
    m_Material.SetSceneDepth(target ? target->CaptureDepth() : nullptr);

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


namespace
{
    //地面の高さが分からない頂点に入れる値（「とても深い」= 波を弱めない）
    constexpr float NoGround = -10000.0f;
}


bool Water::BuildMeshData(MeshData& output) const
{
    //高さが全部 0 のマス目 = 平らな板（地形と同じ作り方を借りる）
    const int segments = m_Config.Segments;
    const std::vector<float> flat((segments + 1) * (segments + 1), 0.0f);

    if (!MeshBuilder::CreateHeightField(segments, segments, m_Config.Width, m_Config.Depth, flat, output))
        return false;

    for (VERTEX_3D& vertex : output.vertices)
    {
        //丸い水面: 地面と同じ式で、マス目を円の中へ寄せる
        //（法線は頂点シェーダーが波から計算するので、ここでは直さなくてよい）
        if (m_Config.Circular)
            SquareToDisc(vertex.Position.x, vertex.Position.z, m_Config.Width * 0.5f, m_Config.Depth * 0.5f);

        //頂点カラーの r を「真下の地面の高さ（ワールドの y）」として使う（水面は色を頂点から取らないので空いている）
        vertex.Diffuse.x = NoGround;
    }
    return true;
}


void Water::BakeGroundHeights(const GroundHeightFunction& groundHeight)
{
    if (!m_Initialized || !groundHeight)
        return;

    MeshData meshData;
    if (!BuildMeshData(meshData))
        return;

    //板の上の位置 → ワールドの位置（水面の行列をかける）
    const DirectX::XMMATRIX world = GetTransform()->GetWorldMatrix();

    for (VERTEX_3D& vertex : meshData.vertices)
    {
        const DirectX::XMVECTOR local = DirectX::XMLoadFloat3(&vertex.Position);
        DirectX::XMFLOAT3 worldPosition;
        DirectX::XMStoreFloat3(&worldPosition, DirectX::XMVector3TransformCoord(local, world));

        float groundY = 0.0f;
        if (groundHeight(worldPosition.x, worldPosition.z, groundY))
            vertex.Diffuse.x = groundY;
    }

    //頂点が変わったので、GPU の板を作り直す（起動時に1回だけなので、作り直しでも重くない）
    if (!m_Mesh->Create(meshData.vertices, meshData.indices))
        MessageBox(nullptr, "Water mesh re-creation failed.", "Error", MB_OK);
}
