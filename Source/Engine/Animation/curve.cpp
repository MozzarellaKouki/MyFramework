//curve.cpp
#include <algorithm>
#include "Engine/Animation/curve.h"


Vector3 Curve::Evaluate(float t) const
{
	t = std::clamp(t, 0.0f, 1.0f);

	// 点の数 n を数える
	//（点が1個以下なら、計算できないので 最初の点 or (0,0,0) を返す）
	if (m_Points.size() <= 0) return { 0,0,0 };
	if (m_Points.size() == 1) return m_Points[0];


	// 区間の数 = n - 1
	int segmentCount = static_cast<int>(m_Points.size()) - 1;

	// f = t * 区間の数
	float f = t * segmentCount;

	// i = f の整数部分。　iは最後の区間（n - 2）より大きくしない
	int i = static_cast<int>(f);
	if (i >= segmentCount) i = segmentCount - 1;


	const Vector3& p0 = m_Points[std::max((i - 1), 0)]; //1つ前の点。0より小さくしない
	const Vector3& p1 = m_Points[i]; //区間の始点(u=0時の位置)。
	const Vector3& p2 = m_Points[i + 1]; //区間の終点(u=1時の位置)。
	const Vector3& p3 = m_Points[std::min((i + 2), segmentCount)]; //1つ先の点。最後の点の番号より大きくしない

	// u = 0〜1 の区間内の位置
	float u = f - i;	

	Vector3 point = (p1 * 2.0f 
		          + (-p0 + p2) * u
		          + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * (u * u)
		          + (-p0 + p1 * 3.0f - p2 * 3.0f + p3) * (u * u *u) ) * 0.5f;

	return point;
}