// The shield weapon's tuning (WeaponSetup_Shield): duration, number of shields, minimum shield
// time, model scales per surface, the end timings and the scale modifiers; and the boost
// weapon's multi shot delay (WeaponSetup_Boost, saved in a "Boost" group).
// The XML names are the original strings. m_multiShotDelay is a descriptive name.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/WeaponSetup.h"

class SlXMLAttribute;

WeaponSetup_Shield::WeaponSetup_Shield()
{
	m_time = 10.0f;
	m_numShields = 1;
	m_minShieldTime = 3.0f;
	m_modelScaleLand = 1.0f;
	m_modelScaleSea = 1.0f;
	m_modelScaleAir = 1.0f;
	m_minScale = 1.0f;
	m_minDist = 12.0f;
	m_maxScale = 1.5f;
	m_maxDist = 30.0f;
	m_nearlyOffTimeRemaining = 2.0f;
	m_offTimeRemaining = 1.0f;
}

void WeaponSetup_Shield::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	if (group != 0)
	{
		SlXML::AccessF32(group, "Time", &m_time, flags, 0.0f, 60.0f, 0.25f);
		SlXML::AccessS32(group, "Num_Shields", &m_numShields, flags, 1, 100);
		SlXML::AccessF32(group, "Min_Shield_Time", &m_minShieldTime, flags, 0.0f, 10.0f, 0.1f);
		SlXML::AccessF32(group, "Model_Scale_Land", &m_modelScaleLand, flags, 0.1f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Model_Scale_Sea", &m_modelScaleSea, flags, 0.1f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Model_Scale_Air", &m_modelScaleAir, flags, 0.1f, 10.0f, 0.01f);
		SlXML::AccessGap(group, "End_Timings", flags);
		SlXML::AccessF32(group, "Nearly_Off_Time_Remaining", &m_nearlyOffTimeRemaining, flags, 0.01f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Off_Time_Remaining", &m_offTimeRemaining, flags, 0.01f, 10.0f, 0.01f);
		SlXML::AccessGap(group, "Scale_Modifiers", flags);
		SlXML::AccessF32(group, "Min_Scale", &m_minScale, flags, 0.1f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Min_Dist", &m_minDist, flags, 0.1f, 500.0f, 1.0f);
		SlXML::AccessF32(group, "Max_Scale", &m_maxScale, flags, 0.1f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Max_Dist", &m_maxDist, flags, 0.1f, 500.0f, 1.0f);
	}
}

WeaponSetup_Boost::WeaponSetup_Boost()
{
	m_multiShotDelay = 0.25f;
}

void WeaponSetup_Boost::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Boost", flags, 1);
	if (group != 0)
	{
		SlXML::AccessF32(group, "Multi_Shot_Delay", &m_multiShotDelay, flags, 0.0f, 2.0f, 0.01f);
	}
}
