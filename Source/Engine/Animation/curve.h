//curve.h
#pragma once
#include <vector>
#include "Engine/Core/mathUtils.h"

class Curve
{
public:

	inline void AddPoint(Vector3 point) { m_Points.push_back(point); }
	
	Vector3 Evaluate(float t) const;


private:
	std::vector<Vector3> m_Points;
};
