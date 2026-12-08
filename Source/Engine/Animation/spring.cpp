#include "Engine/Animation/spring.h"

float Spring::Update(float deltaTime)
{

	const float accel = -Stiffness * (CurrentValue - TargetValue) - Damping * Velocity;
	Velocity += accel * deltaTime;
	CurrentValue += Velocity * deltaTime;

	return CurrentValue;
}