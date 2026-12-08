#pragma once
//--------------------------------------------------------------
// Spring：値を目標へ、バネのように近づける
// 
// Damping を小さくすると、行き過ぎて「ぷるん」と揺れる
//--------------------------------------------------------------
struct Spring
{
public:

	float Update(float deltaTime);

	float SetStiffness(float stiffness) { Stiffness = stiffness; return Stiffness; }
	float GetStiffness() const { return Stiffness; }

	float SetDamping(float damping) { Damping = damping; return Damping; }
	float GetDamping() const { return Damping; }

	float SetVelocity(float velocity) { Velocity = velocity; return Velocity; }
	float GetVelocity() const { return Velocity; }

	float SetTarget(float target) { TargetValue = target; return TargetValue; }
	float GetTarget() const { return TargetValue; }

	float SetCurrent(float current) { CurrentValue = current; return CurrentValue; }
	float GetCurrent() const { return CurrentValue; }

private:

	float CurrentValue = 0.0f; //今の値
	float TargetValue = 0.0f;  //目指す値

	float Velocity = 0.0f;    //今の速さ
	float Stiffness = 300.0f; //戻ろうとする強さ
	float Damping = 12.0f;    //ブレーキの強さ
};
