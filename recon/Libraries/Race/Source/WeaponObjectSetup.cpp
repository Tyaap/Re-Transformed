#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponObjectSetup.h"

class SlXMLAttribute;

// The defaults: both sine movements default constructed, drift launch angle 0.7, no debug
// render, collide with track edges.

WeaponObjectSetup::WeaponObjectSetup()
{
	m_driftLaunchAngle = 0.7f;
	m_renderDebug = 0;
	m_collideWithTrackEdges = 1;
}

void WeaponObjectSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const base = SlXML::AccessAttribute(parent, "BaseSetup", flags, 1);

	if (flags == 0)
	{
		SlXML::AccessGap(base, "Debug", 0);
		SlXML::AccessBool(base, "RenderDebug", &m_renderDebug, 0);
	}

	SlXML::AccessGap(base, "Misc", flags);
	SlXML::AccessF32(base, "DriftLaunchAngle", &m_driftLaunchAngle, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(base, "CollideWithTrackEdges", &m_collideWithTrackEdges, flags);

	SlXML::AccessGap(base, "SineUpMovement", flags);
	SlXML::AccessBool(base, "SinUp_Enabled", &m_sinUp.m_enabled, flags);
	SlXML::AccessF32(base, "SinUp_InitialDelay", &m_sinUp.m_initialDelay, flags, 0.0f, 30.0f, 0.01f);
	SlXML::AccessF32(base, "SinUp_BaseOffset", &m_sinUp.m_baseOffset, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(base, "SinUp_WaveLength", &m_sinUp.m_waveLength, flags, 0.01f, 20.0f, 0.01f);
	SlXML::AccessBool(base, "SinUp_AbSin", &m_sinUp.m_abSin, flags);
	SlXML::AccessF32(base, "SinUp_MinAmplitude", &m_sinUp.m_minAmplitude, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(base, "SinUp_MaxAmplitude", &m_sinUp.m_maxAmplitude, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessBool(base, "SinUp_RandomiseInitialAmp", &m_sinUp.m_randomiseInitialAmp, flags);
	SlXML::AccessBool(base, "SinUp_FadeInAmplitude", &m_sinUp.m_fadeInAmplitude, flags);

	SlXML::AccessGap(base, "SineRightMovement", flags);
	SlXML::AccessBool(base, "SinRight_Enabled", &m_sinRight.m_enabled, flags);
	SlXML::AccessF32(base, "SinRight_InitialDelay", &m_sinRight.m_initialDelay, flags, 0.0f, 30.0f, 0.01f);
	SlXML::AccessF32(base, "SinRight_BaseOffset", &m_sinRight.m_baseOffset, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(base, "SinRight_WaveLength", &m_sinRight.m_waveLength, flags, 0.01f, 20.0f, 0.01f);
	SlXML::AccessBool(base, "SinRight_AbSin", &m_sinRight.m_abSin, flags);
	SlXML::AccessF32(base, "SinRight_MinAmplitude", &m_sinRight.m_minAmplitude, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(base, "SinRight_MaxAmplitude", &m_sinRight.m_maxAmplitude, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessBool(base, "SinRight_RandomiseInitialAmp", &m_sinRight.m_randomiseInitialAmp, flags);
	SlXML::AccessBool(base, "SinRight_FadeInAmplitude", &m_sinRight.m_fadeInAmplitude, flags);
}
