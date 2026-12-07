// The remote controlled homing missile weapon: debug flag, lifetime, collision radius, drift launch
// angle and wall explosion flag, then one block of 0xC8 bytes per vehicle class (car, boat, plane)
// with speeds, avoidance, steering, target search, chase mode and launch vectors (each saved as
// "<Class>_<Name>"; the roll and pitch limits only exist for the boat and plane), and finally the
// auto aim settings and its distance curve.
// The XML names are the original strings.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponLaunchSetupData.h"
#include "Libraries/Race/Source/RacingGame/WeaponHomingChaseMode.h"
#include "WeaponSetup_RCHomingMissile.h"
#include <stdio.h>
#include "SlMaths/Common/SlMathsConstants.h"

class SlXMLAttribute;

namespace
{
	const int kLastVehicleClass = 2;    // car, boat, plane
}

// The setup's defaults: no debug rendering, 10 s lifetime, collision radius 0.6, drift launch angle
// 0.7, no wall explosion; the three vehicle blocks and the auto aim construct themselves.
WeaponSetup_RCHomingMissile::WeaponSetup_RCHomingMissile()
{
	m_renderDebug = 0;
	m_time = 10.0f;
	m_collisionRadius = 0.6f;
	m_driftLaunchAngle = 0.7f;
	m_explodeOnWallCollsion = 0;
}

void WeaponSetup_RCHomingMissile::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	WeaponSetup_RCHomingMissile* const self = const_cast<WeaponSetup_RCHomingMissile*>(this);
	if (flags == 0)
	{
		SlXML::AccessGap(parent, "Debug", 0);
		SlXML::AccessBool(parent, "RenderDebug", &self->m_renderDebug, 0);
	}
	SlXML::AccessGap(parent, "Misc", flags);
	SlXML::AccessF32(parent, "Time", &self->m_time, flags, 0.0f, 120.0f, 0.001f);
	SlXML::AccessF32(parent, "CollisionRadius", &self->m_collisionRadius, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "DriftLaunchAngle", &self->m_driftLaunchAngle, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(parent, "ExplodeOnWallCollsion", &self->m_explodeOnWallCollsion, flags);

	for (int index = 0; index <= kLastVehicleClass; ++index)
	{
		char prefix[32];
		char key[256];
		RCHomingVehicleSetup* block = 0;

		if (index == 0)
		{
			SlXML::AccessGap(parent, "Car", flags);
			sprintf_s(prefix, sizeof(prefix), "%s", "Car");
			block = &self->m_car;
		}
		else if (index == 2)
		{
			SlXML::AccessGap(parent, "Boat", flags);
			sprintf_s(prefix, sizeof(prefix), "%s", "Boat");
			block = &self->m_boat;
		}
		else if (index == 1)
		{
			SlXML::AccessGap(parent, "Plane", flags);
			sprintf_s(prefix, sizeof(prefix), "%s", "Plane");
			block = &self->m_plane;
		}

		if (block != 0)
		{
			sprintf_s(key, sizeof(key), "%s_ModelScale", prefix);
			SlXML::AccessF32(parent, key, &block->m_modelScale, flags, 0.1f, 3.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_MatchSpeedDuration", prefix);
			SlXML::AccessF32(parent, key, &block->m_matchSpeedDuration, flags, 0.0f, 20.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_MatchSpeedMin", prefix);
			SlXML::AccessF32(parent, key, &block->m_matchSpeedMin, flags, 0.0f, 200.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_MatchSpeedMod", prefix);
			SlXML::AccessF32(parent, key, &block->m_matchSpeedMod, flags, 0.0f, 5.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_AltInitialSpeedMPH", prefix);
			SlXML::AccessF32(parent, key, &block->m_altInitialSpeedMPH, flags, 0.0f, 500.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_Acceleration", prefix);
			SlXML::AccessF32(parent, key, &block->m_acceleration, flags, 0.0f, 15000.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_AvoidDccn", prefix);
			SlXML::AccessF32(parent, key, &block->m_avoidDccn, flags, 0.0f, 50000.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_MaxAvoidLookAhead", prefix);
			SlXML::AccessF32(parent, key, &block->m_maxAvoidLookAhead, flags, 0.0f, 1000.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_AvoidVolumWidthHieght", prefix);
			SlXML::AccessF32(parent, key, &block->m_avoidVolumWidthHieght, flags, 0.0f, 10.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_MaxSpeedMPH", prefix);
			SlXML::AccessF32(parent, key, &block->m_maxSpeedMPH, flags, 0.0f, 500.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_SteeringYawRate", prefix);
			SlXML::AccessF32(parent, key, &block->m_steeringYawRate, flags, 0.0f, kTwoPi, 0.001f);
			sprintf_s(key, sizeof(key), "%s_ReloadTime", prefix);
			SlXML::AccessF32(parent, key, &block->m_reloadTime, flags, 0.0f, 10.0f, 0.01f);
			if (index == 1)
			{
				sprintf_s(key, sizeof(key), "%s_MaxPitch", prefix);
				SlXML::AccessF32(parent, key, &block->m_maxPitch, flags, 0.0f, kTwoPi, 0.001f);
			}
			if (index != 0)
			{
				sprintf_s(key, sizeof(key), "%s_MaxRoll", prefix);
				SlXML::AccessF32(parent, key, &block->m_maxRoll, flags, 0.0f, kTwoPi, 0.001f);
			}
			if (index == 2)
			{
				sprintf_s(key, sizeof(key), "%s_RollRateRPS", prefix);
				SlXML::AccessF32(parent, key, &block->m_rollRateRPS, flags, 0.0f, kTwoPi, 0.001f);
			}
			sprintf_s(key, sizeof(key), "%s_TurnToTargetThreshold", prefix);
			SlXML::AccessF32(parent, key, &block->m_turnToTargetThreshold, flags, 0.0f, 500.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_TurnToRacingLineDelay", prefix);
			SlXML::AccessF32(parent, key, &block->m_turnToRacingLineDelay, flags, 0.0f, 100.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_TravelForwardsDuration", prefix);
			SlXML::AccessF32(parent, key, &block->m_travelForwardsDuration, flags, 0.0f, 10.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_MaxTargetSearchDist", prefix);
			SlXML::AccessF32(parent, key, &block->m_maxTargetSearchDist, flags, 0.0f, 1000.0f, 0.01f);
			sprintf_s(key, sizeof(key), "%s_BoostBreakLockOnDist", prefix);
			SlXML::AccessF32(parent, key, &block->m_boostBreakLockOnDist, flags, 0.0f, 100.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_ForceChaseModeActiveDistance", prefix);
			SlXML::AccessF32(parent, key, &block->m_forceChaseModeActiveDistance, flags, 0.0f, 2000.0f, 0.01f);
			sprintf_s(key, sizeof(key), "%s_AimDistanceMultiplier", prefix);
			SlXML::AccessF32(parent, key, &block->m_aimDistanceMultiplier, flags, 0.0f, 20.0f, 0.001f);
			sprintf_s(key, sizeof(key), "%s_ChaseMode", prefix);
			SlXML::AccessGap(parent, key, flags);
			block->m_chaseMode.Serialise(prefix, parent, flags);
			sprintf_s(key, sizeof(key), "%s_LaunchVectors", prefix);
			block->m_launchVectors.Serialise(parent, flags, key);
		}
	}

	SlXML::AccessGap(parent, "AutoAim", flags);
	SlXML::AccessBool(parent, "AutoAim_Enabled", &self->m_autoAim.m_enabled, flags);
	SlXML::AccessF32(parent, "AutoAim_FOV", &self->m_autoAim.m_fov, flags, 0.0f, kHalfPi, 0.001f);
	SlXML::AccessF32(parent, "AutoAim_FOVTop", &self->m_autoAim.m_fovTop, flags, 0.0f, kHalfPi, 0.001f);
	SlXML::AccessF32(parent, "AutoAim_FOVBottom", &self->m_autoAim.m_fovBottom, flags, 0.0f, kHalfPi, 0.001f);
	SlXML::AccessF32(parent, "AutoAim_Max_Distance", &self->m_autoAim.m_maxDistance, flags, 0.0f, 3000.0f, 0.01f);
	SlXML::AccessF32(parent, "AutoAim_Min_Distance", &self->m_autoAim.m_minDistance, flags, 0.0f, 300.0f, 0.01f);
	SlXML::AccessF32(parent, "AutoAim_FOVStartOffsetY", &self->m_autoAim.m_fovStartOffsetY, flags, 0.0f, 30.0f, 0.01f);
	SlXML::AccessF32(parent, "AutoAim_FOVStartOffsetX", &self->m_autoAim.m_fovStartOffsetX, flags, 0.0f, 30.0f, 0.01f);
	SlXML::AccessF32(parent, "AutoAim_TargetMoveRate", &self->m_autoAim.m_targetMoveRate, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "AutoAim_MinTimeOnTarget", &self->m_autoAim.m_minTimeOnTarget, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessBool(parent, "AutoAim_System_Debug_Render", &self->m_autoAim.m_systemDebugRender, flags);
	SlXML::AccessU32(parent, "AutoAim_MaxNumTargets", &self->m_autoAim.m_maxNumTargets, flags, 1, 4);
	SlXML::AccessCurve(parent, "AutoAim_World_dist_to_selection_dist", &self->m_autoAim.m_worldDistToSelectionDist, flags, 0.0f, 1.0f, 1.0f);
}
