#include "Engine/Animation/spring.h"
#include "Engine/Graphics/renderer.h"
#include <algorithm>
#include <cmath>

void Spring::Update(float deltaTime)
{

	const float accel = -Stiffness * (CurrentValue - TargetValue) - Damping * Velocity;
	Velocity += accel * deltaTime;
	CurrentValue += Velocity * deltaTime;


}