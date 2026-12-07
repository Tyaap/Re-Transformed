// The mine weapon's tuning (WeaponSetup_Mine; WeaponSetup_MineGroup holds one per surface):
// the saved XML values are listed in order below.
// The generated classes have no member names for these
// values, so they are reached by offset (At); the XML names are the original strings.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponLaunchSetupData.h"
#include "WeaponObjectSetup.h"
#include "WeaponSetup_Mine.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

void WeaponSetup_Mine::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	if (group != 0)
	{
		m_objectSetup.Serialise(group, flags);
		SlXML::AccessGap(group, "General", flags);
		SlXML::AccessF32(group, "Time", &m_time, flags, 0.0f, 360.0f, 0.25f);
		SlXML::AccessBool(group, "ForwardStick_Fire_Forwards", &m_forwardStickFireForwards, flags);
		SlXML::AccessBool(group, "BackStick_Fire_Forwards", &m_backStickFireForwards, flags);
		SlXML::AccessBool(group, "Default_As_ForwardStick", &m_defaultAsForwardStick, flags);
		SlXML::AccessBool(group, "Rear_Fire_Projectiles", &m_rearFireProjectiles, flags);
		SlXML::AccessGap(group, "Mines", flags);
		SlXML::AccessF32(group, "Rear_Fire_Time_to_primed", &m_rearFireTimeToPrimed, flags, 0.0f, 60.0f, 0.25f);
		SlXML::AccessF32(group, "Hit_Radius", &m_hitRadius, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Model_Scale", &m_modelScale, flags, 0.1f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Start_Scale", &m_startScale, flags, 0.1f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "ScaleUp_Time", &m_scaleUpTime, flags, 0.01f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Rear_Fire_Charge_Up_Duration", &m_rearFireChargeUpDuration, flags, 0.0f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Rear_Fire_Charge_Up_Offset_Distance", &m_rearFireChargeUpOffsetDistance, flags, -10.0f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Inner_Tracking_Radius", &m_innerTrackingRadius, flags, 1.0f, 100.0f, 1.0f);
		SlXML::AccessF32(group, "Outer_Tracking_Radius", &m_outerTrackingRadius, flags, 10.0f, 1000.0f, 10.0f);
		SlXML::AccessF32(group, "Reevaluate_Target_Time", &m_reevaluateTargetTime, flags, 0.0f, 10.0f, 0.05f);
		SlXML::AccessF32(group, "Rear_Initial_Offset", &m_rearInitialOffset, flags, -10.0f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Rear_Final_Offset", &m_rearFinalOffset, flags, -10.0f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Rear_Offset_Time", &m_rearOffsetTime, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Homing_StartDelay", &m_homingStartDelay, flags, 0.0f, 60.0f, 0.1f);
		SlXML::AccessF32(group, "Homing_Acceleration", &m_homingAcceleration, flags, 0.01f, 300.0f, 0.01f);
		SlXML::AccessF32(group, "Homing_MaxSpeed", &m_homingMaxSpeed, flags, 0.1f, 300.0f, 0.1f);
		SlXML::AccessF32(group, "Homing_Deceleration", &m_homingDeceleration, flags, 0.01f, 300.0f, 0.01f);
		SlXML::AccessF32(group, "Arena_Target_Max_Y_Diff", &m_arenaTargetMaxYDiff, flags, 0.1f, 10.0f, 0.01f);
		SlXML::AccessGap(group, "Projectiles", flags);
		SlXML::AccessF32(group, "Fwd_Fire_Time_to_primed", &m_fwdFireTimeToPrimed, flags, 0.0f, 60.0f, 0.25f);
		SlXML::AccessF32(group, "Max_Range", &m_maxRange, flags, 1.01f, 10000.0f, 1.0f);
		SlXML::AccessF32(group, "Proj_Hit_Radius", &m_projHitRadius, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Proj_Model_Scale", &m_projModelScale, flags, 0.1f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Proj_Start_Scale", &m_projStartScale, flags, 0.1f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Proj_ScaleUp_Time", &m_projScaleUpTime, flags, 0.01f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Fwd_Fire_Charge_Up_Duration", &m_fwdFireChargeUpDuration, flags, 0.0f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Fwd_Fire_Charge_Up_Offset_Distance", &m_fwdFireChargeUpOffsetDistance, flags, -10.0f, 10.0f, 0.001f);
		SlXML::AccessF32(group, "Proj_Launch_Speed", &m_projLaunchSpeed, flags, 0.0f, 300.0f, 0.01f);
		SlXML::AccessF32(group, "Proj_Acceleration", &m_projAcceleration, flags, 0.0f, 300.0f, 0.01f);
		SlXML::AccessF32(group, "Proj_MaxSpeed", &m_projMaxSpeed, flags, 0.0f, 300.0f, 0.01f);
		SlXML::AccessBool(group, "Reflect_On_Collision", &m_reflectOnCollision, flags);
		SlXML::AccessF32(group, "Reflect_Restitution", &m_reflectRestitution, flags, 0.01f, 1.0f, 0.01f);
		SlXML::AccessS32(group, "Reflect_MaxBounces", &m_reflectMaxBounces, flags, -1, 10);
		SlXML::AccessF32(group, "Launch_Y_Offset", &m_launchYOffset, flags, -10.0f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Launch_Y_BlendTime", &m_launchYBlendTime, flags, -10.0f, 10.0f, 0.01f);
		SlXML::AccessS32(group, "MaxRacerCollisions", &m_maxRacerCollisions, flags, -1, 20);
		SlXML::AccessBool(group, "HomingEnabled", &m_homingEnabled, flags);
		SlXML::AccessF32(group, "HomingMaxRange", &m_homingMaxRange, flags, 0.0f, 500.0f, 0.01f);
		SlXML::AccessF32(group, "HomingDirBlendRate", &m_homingDirBlendRate, flags, 0.0f, 60.0f, 0.001f);
		SlXML::AccessGap(group, "Multi_Shot", flags);
		SlXML::AccessS32(group, "Default_num_shots", &m_defaultNumShots, flags, -1, 10);
		SlXML::AccessS32(group, "Max_concurrent_shots", &m_maxConcurrentShots, flags, -1, 10);
		SlXML::AccessS32(group, "Min_concurrent_shots", &m_minConcurrentShots, flags, 1, 10);
		SlXML::AccessU32(group, "Num_Launch_Vectors", &m_numLaunchVectors, flags, 1, 10);
		SlXML::AccessF32(group, "Mult_Shot_Delay", &m_multShotDelay, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessF32(group, "Reload_Time", &m_reloadTime, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessGap(group, "DriverStatusAnim", flags);
		SlXML::AccessS32(group, "Driver_Status_Effect", &m_driverStatusEffect, flags, 0, 5);
		SlXML::AccessF32(group, "Driver_Status_Duration", &m_driverStatusDuration, flags, 0.0f, 5.0f, 0.01f);
		m_launchVectorsFront.Serialise(group, flags, "LaunchVectors_Front");
		m_launchVectorsRear.Serialise(group, flags, "LaunchVectors_Rear");
		SlXML::AccessGap(group, "AutoAim", flags);
		SlXML::AccessBool(group, "AutoAim_Enabled", &m_autoAim.m_enabled, flags);
		SlXML::AccessF32(group, "AutoAim_FOV", &m_autoAim.m_fov, flags, 0.0f, kHalfPi, 0.001f);
		SlXML::AccessF32(group, "AutoAim_FOVTop", &m_autoAim.m_fovTop, flags, 0.0f, kHalfPi, 0.001f);
		SlXML::AccessF32(group, "AutoAim_FOVBottom", &m_autoAim.m_fovBottom, flags, 0.0f, kHalfPi, 0.001f);
		SlXML::AccessF32(group, "AutoAim_Max_Distance", &m_autoAim.m_maxDistance, flags, 0.0f, 3000.0f, 0.01f);
		SlXML::AccessF32(group, "AutoAim_Min_Distance", &m_autoAim.m_minDistance, flags, 0.0f, 300.0f, 0.01f);
		SlXML::AccessF32(group, "AutoAim_FOVStartOffsetY", &m_autoAim.m_fovStartOffsetY, flags, 0.0f, 30.0f, 0.01f);
		SlXML::AccessF32(group, "AutoAim_FOVStartOffsetX", &m_autoAim.m_fovStartOffsetX, flags, 0.0f, 30.0f, 0.01f);
		SlXML::AccessF32(group, "AutoAim_TargetMoveRate", &m_autoAim.m_targetMoveRate, flags, 0.0f, 1.0f, 0.01f);
		SlXML::AccessF32(group, "AutoAim_MinTimeOnTarget", &m_autoAim.m_minTimeOnTarget, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessBool(group, "AutoAim_System_Debug_Render", &m_autoAim.m_systemDebugRender, flags);
		SlXML::AccessU32(group, "AutoAim_MaxNumTargets", &m_autoAim.m_maxNumTargets, flags, 1, 4);
		SlXML::AccessCurve(group, "AutoAim_World_dist_to_selection_dist", &m_autoAim.m_worldDistToSelectionDist, flags, 0.0f, 1.0f, 1.0f);
	}
}

void WeaponSetup_MineGroup::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	(&m_land)->Serialise(group, "Land", flags);
	(&m_water)->Serialise(group, "Water", flags);
	(&m_air)->Serialise(group, "Air", flags);
}

// One surface's mine defaults (debug name "unknown"), including the sine motion of its object
// setup; the XML may override them.
WeaponSetup_Mine::WeaponSetup_Mine()
{
	m_pDebugName = "unknown";
	m_time = 180.0f;
	m_rearFireTimeToPrimed = 1.5f;
	m_fwdFireTimeToPrimed = 1.5f;
	m_hitRadius = 0.66f;
	m_projHitRadius = 0.66f;
	m_rearFireChargeUpDuration = 0.3f;
	m_rearFireChargeUpOffsetDistance = -1.5f;
	m_fwdFireChargeUpOffsetDistance = -1.5f;
	m_fwdFireChargeUpDuration = 0.3f;
	m_unknown3C = 0.0f;
	m_unknown40 = 1.0f;
	m_reevaluateTargetTime = 1.5f;
	m_innerTrackingRadius = 10.0f;
	m_outerTrackingRadius = 100.0f;
	m_unknown28 = 0.0f;
	m_unknown2C = 0.0f;
	m_modelScale = 1.0f;
	m_startScale = 0.325f;
	m_scaleUpTime = 0.1f;
	m_projScaleUpTime = 0.1f;
	m_projModelScale = 1.0f;
	m_objectSetup.m_sinUp.m_baseOffset = 1.0f;
	m_projStartScale = 0.325f;
	m_launchYOffset = 0.0f;
	m_defaultAsForwardStick = 0;
	m_forwardStickFireForwards = 1;
	m_backStickFireForwards = 0;
	m_unknown44 = 0;
	m_launchYBlendTime = 0.0f;
	m_objectSetup.m_sinUp.m_waveLength = 4.0f;
	m_objectSetup.m_sinUp.m_abSin = 0;
	m_objectSetup.m_sinUp.m_minAmplitude = 1.0f;
	m_objectSetup.m_sinUp.m_maxAmplitude = 1.0f;
	m_objectSetup.m_sinRight.m_baseOffset = 0.0f;
	m_objectSetup.m_sinRight.m_waveLength = 4.0f;
	m_objectSetup.m_sinRight.m_abSin = 0;
	m_objectSetup.m_sinRight.m_minAmplitude = 1.0f;
	m_objectSetup.m_sinRight.m_maxAmplitude = 1.0f;
	m_rearInitialOffset = 0.5f;
	m_rearFinalOffset = 1.0f;
	m_rearOffsetTime = 1.0f;
	m_projLaunchSpeed = 20.0f;
	m_projAcceleration = 10.0f;
	m_projMaxSpeed = 100.0f;
	m_homingStartDelay = 5.0f;
	m_homingDeceleration = 5.0f;
	m_homingAcceleration = 10.0f;
	m_homingMaxSpeed = 10.0f;
	m_arenaTargetMaxYDiff = 2.0f;
	m_maxRange = 1000.0f;
	m_reflectRestitution = 0.75f;
	m_multShotDelay = 0.0f;
	m_reflectOnCollision = 0;
	m_reloadTime = 1.0f;
	m_reflectMaxBounces = 3;
	m_defaultNumShots = 1;
	m_maxConcurrentShots = 3;
	m_minConcurrentShots = 1;
	m_numLaunchVectors = 1;
	m_driverStatusDuration = 0.0f;
	m_homingMaxRange = 200.0f;
	m_rearFireProjectiles = 0;
	m_driverStatusEffect = 0;
	m_homingEnabled = 0;
	m_homingDirBlendRate = 15.0f;
	m_maxRacerCollisions = 0;
}
