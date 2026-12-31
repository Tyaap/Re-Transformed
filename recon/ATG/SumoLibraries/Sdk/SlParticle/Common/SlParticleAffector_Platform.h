#pragma once
#include "SlMaths/Common/SlVector4.h"

namespace SLP
{
	unsigned int AffectorUpdate_Basic_ThreadFunc_Platform(void* data);  // 0x0061EE10
	unsigned int AffectorUpdate_Collision_ThreadFunc_Platform(void* data);  // 0x0061FD50
	unsigned int AffectorUpdate_Turbulance_ThreadFunc_Platform(void* data);  // 0x00620890
}

class SlParticlePlane
{
public:
	void FromPoints(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x0061EC50
	void Distance(const SlSimdMath::SlVector4&, SlSimdMath::SlVector4*) const;  // 0x0061ED10
	int RayIntersect(float*, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&) const;  // 0x0061ED50

	SlSimdMath::SlVector4 m_plane; // +0x0
};
