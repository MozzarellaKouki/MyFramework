#pragma once
//--------------------------------------------------------------
// Spring：値を目標へ、バネのように近づける
// 
// Damping を小さくすると、行き過ぎて「ぷるん」と揺れる
//--------------------------------------------------------------
struct Spring
{
    float CurrentValue = 0.0f; //今の値
    float TargetValue = 0.0f;  //目指す値

    float Velocity = 0.0f;    //今の速さ
    float Stiffness = 300.0f; //戻ろうとする強さ
    float Damping = 12.0f;    //ブレーキの強さ

    void Update(float deltaTime);
};
