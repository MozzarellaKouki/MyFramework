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


	// u = f - i          （1.5 - 1 → 0.5）
	float u = f - i;

	// m_Points[i] と m_Points[i + 1] を u で Lerp して返す
	return m_Points[i] + (m_Points[i + 1] - m_Points[i]) * u;
}