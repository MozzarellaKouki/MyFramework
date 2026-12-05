#pragma once
#include "Engine/Animation/curve.h"

class Camera;

//--------------------------------------------------------------
// CameraPath
//
// カメラの「位置」と「見る先」を、それぞれ曲線（Curve）でなぞらせる。
// 位置と見る先は必ずペアで追加するので、2本の曲線の点の数は常にそろう。
//
//   CameraPath path;
//   path.AddPoint({ 100, 50, 80 }, { 0, 0, 0 });   //位置, 見る先
//   path.AddPoint({  0, 14,-55 }, { 0, 6, 0 });
//
//   path.Apply(*camera, t);   //t = 0〜1。Timeline の区間の t をそのまま渡せる
//
// 曲線の形（折れ線か、なめらかか）は Curve が決める。CameraPath は知らなくてよい。
//--------------------------------------------------------------
class CameraPath
{
public:
    void AddPoint(const Vector3& position, const Vector3& target);

    Vector3 GetPosition(float t) const { return m_Positions.Evaluate(t); }
    Vector3 GetTarget(float t) const { return m_Targets.Evaluate(t); }

    //カメラを t の位置に置き、t の見る先に向ける
    void Apply(Camera& camera, float t) const;

private:
    Curve m_Positions;
    Curve m_Targets;
};
