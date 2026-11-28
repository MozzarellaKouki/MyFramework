#include "Engine/Components/physicsComponent.h"
#include "Engine/Object/gameObject.h"


void PhysicsComponent::Init()
{
	m_Transform = RequireTransform("PhysicsComponent");
}


void PhysicsComponent::Update(float deltaTime)
{
	if (!m_Transform) return;


	//重力
	if (m_UseGravity)
	{
		m_Velocity.y -= m_Gravity * deltaTime;
	}

	//速度の更新
	m_Velocity += m_Acceleration * deltaTime;

	//減衰
	m_Velocity.x *= m_Damping;
	m_Velocity.z *= m_Damping;

	//位置の更新 
	m_Transform->AddPosition(m_Velocity * deltaTime);


	//加速度のリセット
	m_Acceleration = { 0, 0, 0 };
}
