#pragma once

class SlCollisionPoint;
namespace SlSimdMath { class SlVector4; }
// Hand-written. The collision point's local points: a header function; out of line
// on the PC at 0x008A61F0, with its first user RacerCollisionResponseCar.cpp.

inline void SlCollisionPoint::SetLocalPoints(const SlSimdMath::SlVector4& localA, const SlSimdMath::SlVector4& localB, unsigned int updateNormal)
{
	m_localA = localA;
	m_localB = localB;
	UpdatePoint(updateNormal, 0);
}
