// Guessed: the member names (from the XML names), the
#include "SlMemory/Common/SlMemory.h"
#include "BoostLevelSetup.h"
#include "Libraries/Race/Source/BoostSetup.h"
#include "SlPhysics/Common/SlXML.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include <stdio.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kNumLevels = 6;
}

BoostLevelSetup::BoostLevelSetup()
{
	m_carTorque = 5.0f;
	m_carTopSpeedMul = 1.0f;
	m_carDrag = 0.0f;
	m_carGrip = 2.0f;
	m_boatPropForce = 5.0f;
	m_boatTopSpeedMul = 1.0f;
	m_boatDrag = 0.0f;
	m_planeForce = 1.0f;
	m_planeTopSpeedMul = 1.0f;
	m_duration = 0.0f;
}

// the destructor: only the ten boost type members' destructors (each leaves its base vtable)
BoostSystemSetup::~BoostSystemSetup()
{
}

void BoostSystemSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "Common", flags);
	if (flags == 0)
	{
		SlXML::AccessBool(parent, "DebugRender", &m_debugRender, flags);
		SlXML::AccessBool(parent, "DebugRenderDriftAbuse", &m_debugRenderDriftAbuse, flags);
		SlXML::AccessU32(parent, "OverrideLevel", &m_overrideLevel, flags, 0, 6);
	}
	SlXML::AccessF32(parent, "HighestSpeedRatioForMaxThrottle", &m_assistCutOff, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(parent, "SpeedEffect", flags);
	SlXML::AccessBool(parent, "ApplyOnBoostOnly", &m_boostWhileBoosting, flags);
	SlXML::AccessF32(parent, "HudEffectMul", &m_hudEffectMul, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "SlipStreamEffectMul", &m_slipStreamEffectMul, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "SlipStreamMaxAlpha", &m_scale, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "SlipStreamFadeSpeed", &m_rate, flags, 0.0f, 60.0f, 0.01f);
	SlXML::AccessF32(parent, "Boat_SpeedMul", &m_boatScale, flags, 0.0f, 60.0f, 0.01f);
	SlXML::AccessF32(parent, "Plane_SpeedMul", &m_planeScale, flags, 0.0f, 60.0f, 0.01f);
	SlXML::AccessF32(parent, "Car_SpeedMul", &m_carScale, flags, 0.0f, 60.0f, 0.01f);
	SlXMLAttribute* const levels = SlXML::AccessAttribute(parent, "Levels", flags, 0);
	for (unsigned int i = 0; i < kNumLevels; ++i)
	{
		char name[256];
		sprintf_s(name, sizeof(name), "Level_%i", i + 1);
		m_levels[i].Serialise(levels, name, flags);
	}
	SlXMLAttribute* const types = SlXML::AccessAttribute(parent, "Types", flags, 0);
	m_pickUp.Serialise(types, "PickUp", flags);
	m_pad.Serialise(types, "Pad", flags);
	m_airRing.Serialise(types, "AirRing", flags);
	m_drift.Serialise(types, "Drift", flags);
	m_startLine.Serialise(types, "StartLine", flags);
	m_stunts.Serialise(types, "Stunt", flags);
	m_boatGate.Serialise(types, "BoatGate", flags);
	m_transform.Serialise(types, "Transform", flags);
	m_tntBlast.Serialise(types, "TntBlast", flags);
	m_nightsRing.Serialise(types, "NightsRing", flags);
}

int BoostSystemSetup::GetDefaultLevel(BoostType type) const
{
	switch (type)
	{
	case BoostType_StartLine:
		return static_cast<int>(m_startLine.m_triggers[0].m_boostLevel);
	case BoostType_Drift:
		return static_cast<int>(m_drift.m_levels[0].m_boostLevel);
	case BoostType_PickUp:
		return static_cast<int>(m_pickUp.m_boostLevel);
	case BoostType_Pad:
		return static_cast<int>(m_pad.GetLevel());
	case BoostType_AirRing:
		return static_cast<int>(m_airRing.m_boostLevel);
	case BoostType_Stunt:
		return static_cast<int>(m_stunts.m_single);
	case BoostType_BoatGate:
		return static_cast<int>(m_boatGate.m_boostLevel);
	case BoostType_Transform:
		return static_cast<int>(m_transform.m_boostLevel);
	case BoostType_TntBlast:
		return static_cast<int>(m_tntBlast.m_boostLevel);
	case BoostType_NightsRing:
		return static_cast<int>(m_nightsRing.m_boostLevel);
	}
	return 0;
}

float BoostSystemSetup::GetTimeOverride(BoostType type) const
{
	switch (type)
	{
	case BoostType_PickUp:
		return m_pickUp.m_durationOverride;
	case BoostType_AirRing:
		return m_airRing.m_durationOverride;
	case BoostType_BoatGate:
		return m_boatGate.m_durationOverride;
	case BoostType_Transform:
		return m_transform.m_durationOverride;
	case BoostType_TntBlast:
		return m_tntBlast.m_durationOverride;
	case BoostType_NightsRing:
		return m_nightsRing.m_durationOverride;
	}
	return 0.0f;
}

int BoostSystemSetup::GetUseCameraEffects(BoostType type) const
{
	switch (type)
	{
	case BoostType_PickUp:
		return static_cast<int>(m_pickUp.m_useCameraEffects);
	case BoostType_AirRing:
		return static_cast<int>(m_airRing.m_useCameraEffects);
	case BoostType_BoatGate:
		return static_cast<int>(m_boatGate.m_useCameraEffects);
	case BoostType_Transform:
		return static_cast<int>(m_transform.m_useCameraEffects);
	case BoostType_TntBlast:
		return static_cast<int>(m_tntBlast.m_useCameraEffects);
	case BoostType_NightsRing:
		return static_cast<int>(m_nightsRing.m_useCameraEffects);
	}
	return 1;
}

// Counts the levels from the first that have a duration and whose top speed multipliers keep rising.
void BoostSystemSetup::ValidateSetup()
{
	float car = 0.0f;
	m_numLevels = 0;
	float boat = 0.0f;
	float plane = 0.0f;
	const BoostLevelSetup* level = m_levels;
	for (unsigned int i = 1; i <= kNumLevels; ++i, ++level)
	{
		if (!(level->m_duration > 0.0f))
		{
			return;
		}
		if (!(level->m_carTopSpeedMul >= car) || !(level->m_boatTopSpeedMul >= boat) ||
			!(level->m_planeTopSpeedMul >= plane))
		{
			return;
		}
		car = level->m_carTopSpeedMul;
		boat = level->m_boatTopSpeedMul;
		plane = level->m_planeTopSpeedMul;
		m_numLevels = i;
	}
}

BoostSystemSetup::BoostSystemSetup()
	: m_pickUp(BoostType_PickUp, 4, "Pickup", 0.0f, 1),
	m_pad(BoostType_Pad, "Pad"),
	m_airRing(BoostType_AirRing, 2, "AirRing", 0.0f, 1),
	m_boatGate(BoostType_BoatGate, 2, "BoatGate", 0.0f, 1),
	m_transform(BoostType_Transform, 1, "Transform", 0.75f, 1),
	m_drift(BoostType_Drift, "Drift"),
	m_startLine(BoostType_StartLine, "Startline"),
	m_stunts(BoostType_Stunt, "Stunts"),
	m_tntBlast(BoostType_TntBlast, 1, "TntBlast", 0.0f, 1),
	m_nightsRing(BoostType_NightsRing, 1, "NightsRing", 3.0f, 0)
{
	for (unsigned int i = 0; i < kNumLevels; ++i)
	{
		switch (i)
		{
		case 0:
			m_levels[0].m_carTopSpeedMul = 1.05f;
			m_levels[0].m_boatTopSpeedMul = 1.05f;
			m_levels[0].m_planeTopSpeedMul = 1.05f;
			m_levels[0].m_planeForce = 2.2f;
			m_levels[0].m_duration = 1.5f;
			break;
		case 1:
			m_levels[1].m_carTopSpeedMul = 1.1f;
			m_levels[1].m_boatTopSpeedMul = 1.1f;
			m_levels[1].m_planeTopSpeedMul = 1.1f;
			m_levels[1].m_planeForce = 3.2f;
			m_levels[1].m_duration = 1.5f;
			break;
		case 2:
			m_levels[2].m_carTopSpeedMul = 1.15f;
			m_levels[2].m_boatTopSpeedMul = 1.15f;
			m_levels[2].m_planeTopSpeedMul = 1.15f;
			m_levels[2].m_planeForce = 4.2f;
			m_levels[2].m_duration = 1.5f;
			break;
		case 3:
			m_levels[3].m_carTopSpeedMul = 1.2f;
			m_levels[3].m_boatTopSpeedMul = 1.2f;
			m_levels[3].m_planeTopSpeedMul = 1.2f;
			m_levels[3].m_planeForce = 4.2f;
			m_levels[3].m_duration = 1.5f;
			break;
		case 4:
			m_levels[4].m_carTopSpeedMul = 1.25f;
			m_levels[4].m_boatTopSpeedMul = 1.25f;
			m_levels[4].m_planeTopSpeedMul = 1.25f;
			m_levels[4].m_planeForce = 4.2f;
			m_levels[4].m_duration = 1.5f;
			break;
		case 5:
			m_levels[5].m_carTopSpeedMul = 1.3f;
			m_levels[5].m_boatTopSpeedMul = 1.3f;
			m_levels[5].m_planeTopSpeedMul = 1.3f;
			m_levels[5].m_planeForce = 4.2f;
			m_levels[5].m_duration = 1.5f;
			break;
		default:
			m_levels[i].m_duration = 0.0f;
			break;
		}
	}
	m_overrideLevel = 0;
	m_debugRender = 0;
	m_debugRenderDriftAbuse = 0;
	m_boostWhileBoosting = 0;
	// the neutral seventh level
	BoostLevelSetup& neutral = m_levels[kNumLevels];
	neutral.m_carDrag = 1.0f;
	neutral.m_carGrip = 1.0f;
	neutral.m_carTorque = 1.0f;
	neutral.m_carTopSpeedMul = 1.0f;
	neutral.m_boatDrag = 1.0f;
	neutral.m_boatPropForce = 1.0f;
	neutral.m_boatTopSpeedMul = 1.0f;
	neutral.m_planeForce = 1.0f;
	neutral.m_planeTopSpeedMul = 1.0f;
	m_hudEffectMul = 1.5f;
	m_slipStreamEffectMul = 0.5f;
	m_scale = 0.5f;
	m_rate = 5.0f;
	m_boatScale = 0.9f;
	m_planeScale = 0.9f;
	m_carScale = 0.9f;
	m_assistCutOff = 0.65f;
	ValidateSetup();
}
