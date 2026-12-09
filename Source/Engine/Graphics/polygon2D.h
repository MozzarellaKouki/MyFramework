#pragma once
#include "Engine/Core/main.h"
#include "Engine/Graphics/renderer.h"
#include "Engine/Resource/resourceHandle.h"
#include "Engine/Graphics/texture.h"

class Polygon2D
{

private:
	ID3D11Buffer* m_VertexBuffer;
	ID3D11InputLayout* m_VertexLayout;
	ID3D11VertexShader* m_VertexShader;
	ID3D11PixelShader* m_PixelShader;



	Handle<Texture> m_Texture;
	VERTEX_3D m_Vertex[4];
	BlendMode m_BlendMode = BlendMode::Alpha;


	float m_PosX = 0.0f;
	float m_PosY = 0.0f;

	float m_PivotX = 0.0f;
	float m_PivotY = 0.0f;

	float m_Width = 200.0f;
	float m_Height = 200.0f;

	float m_ScaleX = 1.0f;
	float m_ScaleY = 1.0f;


	float m_Alpha = 1.0f;
	DirectX::XMFLOAT4 m_Color = { 1.0f, 1.0f, 1.0f, 1.0f };




public:
	void Init(const char* pixelShaderFile = "Shader//unlitTexturePS.cso");
	void Uninit();
	void Update();
	void Draw();

	void SetTexture(Handle<Texture> texture) { m_Texture = texture; }

	void SetPosition(float x, float y) { m_PosX = x; m_PosY = y; }
	float GetPositionX() const { return m_PosX; }
	float GetPositionY() const { return m_PosY; }

	void SetPivot(float x, float y) { m_PivotX = x; m_PivotY = y; }
	void SetPivot(float n) { m_PivotX = n; m_PivotY = n; }


	void SetSize(float width, float height) { m_Width = width; m_Height = height; }
	void SetSizeFromTexture(float scale = 1.0f);

	void SetScale(float x, float y) { m_ScaleX = x; m_ScaleY = y; }
	void SetScale(float n) { m_ScaleX = n; m_ScaleY = n; }

	void SetAlpha(float alpha) { m_Alpha = alpha; };

	void SetColor(float r, float g, float b);

	void SetUV(float u0, float v0, float u1, float v1);

	void SetBlendMode(BlendMode mode) { m_BlendMode = mode; }


};
