// The collision tuning values (SlPhysics/Common/Shared/SlCollisionGlobalsClass.h) and their defaults, the same
// in both builds.
#include "SlPhysics/Common/Shared/SlCollisionGlobalsClass.h"

SlCollisionGlobals g_CollisionGlobals;                                      // 0x00EBEEF0

SlCollisionGlobals::SlCollisionGlobals()
{
	m_gjkMaxIterations = 0xFF;
	m_mergeDistance = 0.05f;
	m_epaMaxIterations = 0x80;
	m_penetrationCorrection = 0.2f;
	m_normalWarmStart = 0.4f;
	m_frictionWarmStart = 0.0f;
	m_allowedPenetration = 0.05f;
	m_gjkTolerance = 0.0001f;
	m_epaTolerance = 0.0001f;
}
