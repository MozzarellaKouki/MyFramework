#pragma once
#include "Engine/Core/main.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Resource/resourceHandle.h"
#include "Engine/Graphics/texture.h"

class Polygon3D
{

private:
	ID3D11Buffer* m_VertexBuffer;
	ID3D11InputLayout* m_VertexLayout;
	ID3D11VertexShader* m_VertexShader;
	ID3D11PixelShader* m_PixelShader;

	Handle<Texture> m_Texture;

	VERTEX_3D m_Vertices[4];

	DirectX::XMFLOAT4 m_Color = { 1.0f, 1.0f, 1.0f, 1.0f };   //画像に掛ける色（マテリアルの Diffuse）
	ID3D11PixelShader* m_PixelShaderOverride = nullptr;       //借り物。nullptr なら自分のシェーダーで描く


public:
	void Init();
	void Uninit();
	void Draw();


	void SetTexture(Handle<Texture> texture) { m_Texture = texture; }
	void SetColor(const DirectX::XMFLOAT4& color) { m_Color = color; }

	//別のピクセルシェーダーで描く（パーティクルの光など）。持ち主は呼んだ側。nullptr で元に戻る
	void SetPixelShaderOverride(ID3D11PixelShader* shader) { m_PixelShaderOverride = shader; }
	void SetUV(float u0, float v0, float u1, float v1);


};
