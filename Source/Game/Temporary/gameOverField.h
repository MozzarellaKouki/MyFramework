#pragma once
#include "Engine/Object/spatialObject.h"


class Field4 : public SpatialObject
{
private:
	ID3D11Buffer* m_VertexBuffer;

	ID3D11InputLayout* m_VertexLayout;
	ID3D11VertexShader* m_VertexShader;
	ID3D11PixelShader* m_PixelShader;

	ID3D11ShaderResourceView* m_Texture;


public:
	void Init() override;
	void Update(float deltaTime) override;
	void Draw() override;
	void Uninit() override;

};

