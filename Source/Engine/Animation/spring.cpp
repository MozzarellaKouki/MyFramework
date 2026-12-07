#include "Engine/Animation/spring.h"

void Spring::Update(float deltaTime)
{

	const float accel = -Stiffness * (CurrentValue - TargetValue) - Damping * Velocity;
	Velocity += accel * deltaTime;
	CurrentValue += Velocity * deltaTime;


}