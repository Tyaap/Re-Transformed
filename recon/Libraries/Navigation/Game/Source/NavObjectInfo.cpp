#include "SlMemory/Common/SlMemory.h"
#include "NavObjectInfo.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

void NavObjectInfo::Setup(::eNavObjectType type, float a, float b, float c, unsigned int flags, float d)
{
	m_radius = a;
	m_type = static_cast<int>(type);
	m_distanceBehind = b;
	m_flags = flags;
	m_cluster14 = 0;
	m_distanceAhead = c;
	m_priority = d;
	m_cluster18 = 0;
	m_cluster1C = 0;
	m_lookRange = 40.0f;
}

// a copy of everything but the padding: the velocity and the object mask too
NavObjectInfo::NavObjectInfo(const NavObjectInfo& other)
{
	m_type = other.m_type;
	m_radius = other.m_radius;
	m_distanceBehind = other.m_distanceBehind;
	m_distanceAhead = other.m_distanceAhead;
	m_flags = other.m_flags;
	m_priority = other.m_priority;
	m_cluster14 = other.m_cluster14;
	m_cluster18 = other.m_cluster18;
	m_cluster1C = other.m_cluster1C;
	m_lookRange = other.m_lookRange;
	m_velocity = other.m_velocity;
	m_objectMask = other.m_objectMask;
}
