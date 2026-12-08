#pragma once

class SlCollisionPoint;
namespace SlSimdMath { class SlVector4; }

inline void SlCollisionPoint::SetLocalPoints(const SlSimdMath::SlVector4& localA, const SlSimdMath::SlVector4& localB, unsigned int updateNormal)
{
	m_localA = localA;
	m_localB = localB;
	UpdatePoint(updateNormal, 0);
}
