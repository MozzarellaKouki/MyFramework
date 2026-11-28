#pragma once
#include "Engine/Object/spatialObject.h"
#include "Engine/Object/transform.h"
#include "Engine/Components/meshRendererComponent.h"
#include "Engine/Components/physicsComponent.h"
#include "Engine/Components/particleEmitterComponent.h"

#include "Engine/Audio/audio.h"

enum class Player3DState
{
	None = 0,

	Normal,


};


class Player3D : public SpatialObject
{
private:
	ID3D11Buffer* m_VertexBuffer;
	ID3D11InputLayout* m_VertexLayout;
	ID3D11VertexShader* m_VertexShader;
	ID3D11PixelShader* m_PixelShader;
	ID3D11ShaderResourceView* m_Texture;

	Transform* m_transform;
	PhysicsComponent* m_physics;
	MeshRendererComponent* m_renderer;

	Player3DState m_State;

	bool m_Boost = false;
	int m_BoostFrameCount = 0;
	ParticleEmitterComponent* m_SmokeEmitter = nullptr;
	ParticleEmitterComponent* m_BoostRingEmitter = nullptr; //ブースト開始の衝撃波（使い回す）
	ParticleEmitterComponent* m_LandingEmitter = nullptr;   //着地の輪（使い回す）

	//ジャンプ
	bool m_IsGrounded = false;
	float m_CrouchTimer = -1.0f; //0 以上の間は踏み込み中（この後に飛び上がる）

	//見た目の伸び縮み（ばねで元の形に戻る）。1 = 元の形、1 より大きいと縦に伸び、小さいと潰れる
	float m_Stretch = 1.0f;
	float m_StretchVelocity = 0.0f;

	void UpdateJump(float deltaTime);
	void UpdateGround();
	void UpdateStretch(float deltaTime);
	void UpdateSpeedEffect();
	void OnLanded(float impactSpeed);
	Vector3 GetFootPosition() const;


	//test
	//Audio m_TestSE;


public:
	void Init() override;
	void Update(float deltaTime) override;
	void Draw() override;
	void Uninit() override;


	void SetState(Player3DState state) { m_State = state; }
	void InputMove();

};
