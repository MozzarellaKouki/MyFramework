#pragma once

#include "Engine/Object/component.h"
#include "Engine/Graphics/mesh.h"
#include "Engine/Graphics/material.h"
#include "Engine/Resource/resourceHandle.h"
#include "Engine/Core/mathUtils.h"

class Transform;

class MeshRendererComponent : public Component
{
private:
    static ID3D11InputLayout* s_VertexLayout;
    static ID3D11VertexShader* s_VertexShader;
    static ID3D11PixelShader* s_PixelShader;
    static unsigned int s_ReferenceCount;

    Handle<Mesh> m_MeshHandle;  //共有メッシュ
    Mesh* m_Mesh = nullptr;       //借りている専用メッシュ（ハンドルとどちらか一方）
    MaterialData m_Material;
    bool m_Initialized = false;
    Transform* m_Transform = nullptr;

public:
    void Init() override;
    void Uninit() override;
    void Draw() override;

    void SetMaterial(const MaterialData& material)
    {
        m_Material = material;
    }

    //共有メッシュ（ResourceManager が持ち主）を使う
    void SetMesh(Handle<Mesh> mesh)
    {
        m_MeshHandle = mesh;
        m_Mesh = nullptr;
    }

    //持ち主が自分で管理しているメッシュ（Field の地形など）を借りる
    //持ち主はこのコンポーネントより長生きすること
    void SetMesh(Mesh* mesh)
    {
        m_Mesh = mesh;
        m_MeshHandle = {};
    }

    MaterialData& GetMaterial()
    {
        return m_Material;
    }

    //見た目だけの拡大縮小（Transform は変えないので、当たり判定には影響しない）
    //pivot はメッシュのローカル座標での拡縮の中心。足元を指定すれば足元を固定したまま伸び縮みする
    void SetVisualScale(const Vector3& scale, const Vector3& pivot = { 0.0f, 0.0f, 0.0f })
    {
        m_VisualScale = scale;
        m_VisualPivot = pivot;
    }

private:
    Vector3 m_VisualScale = { 1.0f, 1.0f, 1.0f };
    Vector3 m_VisualPivot = { 0.0f, 0.0f, 0.0f };
};