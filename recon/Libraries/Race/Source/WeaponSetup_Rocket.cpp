// The rocket weapon's tuning (one record per surface: land, water, air, held by
// WeaponSetup_RocketGroup under "Rocket" / "LandWaterAir"): the common weapon object setup
// (WeaponObjectSetup), hit radius, model scale, speeds, homing and chase parameters, multi shot,
// surface offsets, auto aim, launch vectors, flippy animation, chase mode, match speed and the driver
// status animation.
// The generated classes have no member names for these values, so they are reached by offset (At);
// the XML names are the original strings.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponLaunchSetupData.h"
#include "WeaponObjectSetup.h"
#include "Libraries/Race/Source/RacingGame/WeaponHomingChaseMode.h"
#include "WeaponSetup_Rocket.h"
#include "Libraries/Race/Source/WeaponSetup_AllStar.h"
#include "SlMaths/Common/SlMathsConstants.h"

class SlXMLAttribute;

void WeaponSetup_Rocket::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	m_objectSetup.Serialise(group, flags);
	if (flags == 0)
	{
		SlXML::AccessGap(group, "Debug", 0);
		SlXML::AccessBool(group, "RenderDebug", &m_renderDebug, 0);
	}
	SlXML::AccessGap(group, "Misc", flags);
	SlXML::AccessF32(group, "Time", &m_time, flags, 0.0f, 60.0f, 0.001f);
	SlXML::AccessF32(group, "Hit_Radius", &m_hitRadius, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Model_Scale", &m_modelScale, flags, 0.1f, 10.0f, 0.001f);
	SlXML::AccessF32(group, "Model_ScaleMax", &m_modelScaleMax, flags, 0.1f, 10.0f, 0.001f);
	SlXML::AccessF32(group, "Model_ScaleTime", &m_modelScaleTime, flags, 0.0f, 5.0f, 0.001f);
	SlXML::AccessF32(group, "Init_Speed", &m_initSpeed, flags, 0.0f, 10000.0f, 0.25f);
	SlXML::AccessF32(group, "Owner_Velocity_Fade_Time", &m_ownerVelocityFadeTime, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "Change_Direction_Rate", &m_changeDirectionRate, flags, 0.0f, 5.0f, 1e-05f);
	SlXML::AccessF32(group, "Turn_to_Target_Threshold", &m_turnToTargetThreshold, flags, 0.0f, 500.0f, 0.01f);
	SlXML::AccessF32(group, "Pass_target_distance", &m_passTargetDistance, flags, 0.0f, 500.0f, 0.01f);
	SlXML::AccessF32(group, "1stplace_follow_target_duration", &m_firstPlaceFollowTargetDuration, flags, 0.0f, 30.0f, 0.01f);
	SlXML::AccessF32(group, "Lerp_to_target_offset_delay", &m_lerpToTargetOffsetDelay, flags, 0.0f, 20.0f, 0.01f);
	SlXML::AccessF32(group, "Lerp_to_target_offset_Rate", &m_lerpToTargetOffsetRate, flags, 0.0f, 60.0f, 0.01f);
	SlXML::AccessF32(group, "TargetOffsetRandMin", &m_targetOffsetRandMin, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "TargetOffsetRandMax", &m_targetOffsetRandMax, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "Start_Homing_Time", &m_startHomingTime, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "Acceleration", &m_acceleration, flags, 0.0f, 1000.0f, 0.1f);
	SlXML::AccessF32(group, "Max_Speed", &m_maxSpeed, flags, 0.0f, 1000.0f, 0.001f);
	SlXML::AccessF32(group, "Max_Speed_Air", &m_maxSpeedAir, flags, 0.0f, 1000.0f, 0.001f);
	SlXML::AccessF32(group, "Warning_Duration", &m_warningDuration, flags, 0.1f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "Gravity", &m_gravity, flags, 0.0f, 100.0f, 0.001f);
	SlXML::AccessF32(group, "CatchUp_Trigger_Dist", &m_catchUpTriggerDist, flags, 0.0f, 1000.0f, 0.001f);
	SlXML::AccessF32(group, "CatchUp_Leave_Time", &m_catchUpLeaveTime, flags, 0.0f, 20.0f, 0.001f);
	SlXML::AccessF32(group, "CatchUp_Arrive_Offset", &m_catchUpArriveOffset, flags, -1000.0f, 0.0f, 0.001f);
	SlXML::AccessF32(group, "CatchUp_Fly_Up_Rate", &m_catchUpFlyUpRate, flags, 0.0f, 50.0f, 0.001f);
	SlXML::AccessF32(group, "CatchUp_Start_Move_Up_Time", &m_catchUpStartMoveUpTime, flags, 0.0f, 50.0f, 0.001f);
	SlXML::AccessGap(group, "Chase", flags);
	SlXML::AccessF32(group, "Chase_Min_Speed", &m_chaseMinSpeed, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "Chase_Min_Speed_Air", &m_chaseMinSpeedAir, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "Chase_Accn", &m_chaseAccn, flags, 0.0f, 10000.0f, 0.001f);
	SlXML::AccessF32(group, "Chase_Duration", &m_chaseDuration, flags, 0.0f, 30.0f, 0.001f);
	SlXML::AccessF32(group, "Chase_OffsetZ", &m_chaseOffsetZ, flags, -100.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "Chase_OffsetY", &m_chaseOffsetY, flags, -100.0f, 100.0f, 0.01f);
	SlXML::AccessF32(group, "Chase_Snaking_Speed", &m_chaseSnakingSpeed, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "Chase_Snaking_MaxOffsetX", &m_chaseSnakingMaxOffsetX, flags, 0.0f, 10.0f, 0.001f);
	SlXML::AccessF32(group, "Chase_Snaking_BreakLockonLimit", &m_chaseSnakingBreakLockonLimit, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "Chase_Approach_Speed", &m_chaseApproachSpeed, flags, 0.0f, 10000.0f, 0.01f);
	SlXML::AccessF32(group, "Stop_Homing_Distance_to_Target", &m_stopHomingDistanceToTarget, flags, 0.0f, 100.0f, 0.001f);
	SlXML::AccessF32(group, "Maximum_Homing_Time", &m_maximumHomingTime, flags, 0.0f, 60.0f, 0.1f);
	SlXML::AccessGap(group, "Multi_Shot", flags);
	SlXML::AccessS32(group, "Default_num_shots", &m_defaultNumShots, flags, -1, 1000);
	SlXML::AccessS32(group, "Max_concurrent_shots", &m_maxConcurrentShots, flags, -1, 1000);
	SlXML::AccessS32(group, "Min_concurrent_shots", &m_minConcurrentShots, flags, 1, 1000);
	SlXML::AccessF32(group, "Mult_Shot_Delay", &m_multShotDelay, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Reload_Time", &m_reloadTime, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Charge_Up_Duration", &m_chargeUpDuration, flags, 0.0f, 10.0f, 0.001f);
	SlXML::AccessF32(group, "Charge_Up_Offset_Distance", &m_chargeUpOffsetDistance, flags, -10.0f, 10.0f, 0.001f);
	SlXML::AccessGap(group, "", flags);
	SlXML::AccessF32(group, "Surface_Offset", &m_surfaceOffset, flags, -10.0f, 10.0f, 0.001f);
	SlXML::AccessF32(group, "Surface_Offset_Min", &m_surfaceOffsetMin, flags, -10.0f, 10.0f, 0.001f);
	SlXML::AccessF32(group, "ChaseSurfaceOffsetModThreshold", &m_chaseSurfaceOffsetModThreshold, flags, 0.0f, 50.0f, 0.001f);
	SlXML::AccessF32(group, "Boost_Block_Threshold", &m_boostBlockThreshold, flags, 0.0f, 200.0f, 0.001f);
	SlXML::AccessF32(group, "Expire_Dist_From_Track", &m_expireDistFromTrack, flags, 0.0f, 10.0f, 0.001f);
	SlXML::AccessF32(group, "Rotations_Per_Second", &m_rotationsPerSecond, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessBool(group, "Home_onto_target", &m_homeOntoTarget, flags);
	SlXML::AccessBool(group, "Target_first_place", &m_targetFirstPlace, flags);
	SlXML::AccessBool(group, "Follow_Spline", &m_followSpline, flags);
	SlXML::AccessBool(group, "Follow_Spline_Undulations_Only", &m_followSplineUndulationsOnly, flags);
	SlXML::AccessBool(group, "Detect_Water_Surface", &m_detectWaterSurface, flags);
	SlXML::AccessBool(group, "Animated_Warning", &m_animatedWarning, flags);
	SlXML::AccessBool(group, "Fire_Backwards", &m_fireBackwards, flags);
	SlXML::AccessBool(group, "Default_Fire_FWD", &m_defaultFireFWD, flags);
	SlXML::AccessBool(group, "Use_Chase_Mode", &m_useChaseMode, flags);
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
	m_launchVectors.Serialise(group, flags, "LaunchVectors");
	SlXML::AccessGap(group, "Flippy", flags);
	SlXML::AccessBool(group, "Flippy_Enabled", &m_flippyEnabled, flags);
	SlXML::AccessF32(group, "Flippy_TransitionInLiftTime", &m_flippyTransitionInLiftTime, flags, 0.1f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flippy_TransitionInHoldTime", &m_flippyTransitionInHoldTime, flags, 0.1f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flippy_TransitionInDropTime", &m_flippyTransitionInDropTime, flags, 0.1f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flippy_TransitionInSpinsX", &m_flippyTransitionInSpinsX, flags, -10.0f, 10.0f, 0.5f);
	SlXML::AccessF32(group, "Flippy_TransitionInSpinsY", &m_flippyTransitionInSpinsY, flags, -10.0f, 10.0f, 0.5f);
	SlXML::AccessF32(group, "Flippy_TransitionInSpinsZ", &m_flippyTransitionInSpinsZ, flags, -10.0f, 10.0f, 0.5f);
	SlXML::AccessF32(group, "Flippy_TransitionInOffset", &m_flippyTransitionInOffset, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flippy_TransitionOutTime", &m_flippyTransitionOutTime, flags, 0.1f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "Flippy_TransitionOutSpins", &m_flippyTransitionOutSpins, flags, -10.0f, 10.0f, 0.5f);
	SlXML::AccessF32(group, "Flippy_MaxTime", &m_flippyMaxTime, flags, 1.0f, 50.0f, 1.0f);
	SlXML::AccessF32(group, "Flippy_Land_MinSpeed", &m_flippyLandMinSpeed, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "Flippy_Sea_MinSpeed", &m_flippySeaMinSpeed, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessF32(group, "Flippy_Air_MinSpeed", &m_flippyAirMinSpeed, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessBool(group, "Flippy_Air_FlipX", &m_flippyAirFlipX, flags);
	SlXML::AccessBool(group, "Flippy_Air_FlipY", &m_flippyAirFlipY, flags);
	SlXML::AccessBool(group, "Flippy_EndOnCollision", &m_flippyEndOnCollision, flags);
	SlXML::AccessGap(group, "ChaseMode", flags);
	m_chaseMode.Serialise("ChaseMode", group, flags);
	SlXML::AccessGap(group, "MatchSpeed", flags);
	SlXML::AccessF32(group, "MatchSpeedMin", &m_matchSpeedMin, flags, 0.0f, 300.0f, 0.01f);
	SlXML::AccessF32(group, "MatchSpeedDuration", &m_matchSpeedDuration, flags, -1.0f, 60.0f, 0.01f);
	SlXML::AccessF32(group, "MatchSpeedMod", &m_matchSpeedMod, flags, 0.0f, 10.0f, 0.001f);
	SlXML::AccessGap(group, "DriverStatusAnim", flags);
	SlXML::AccessS32(group, "Driver_Status_Effect", &m_driverStatusEffect, flags, 0, 5);
	SlXML::AccessF32(group, "Driver_Status_Duration", &m_driverStatusDuration, flags, 0.0f, 5.0f, 0.01f);
}

void WeaponSetup_RocketGroup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Rocket", flags, 1);
	m_landWaterAir.Serialise(group, "LandWaterAir", flags);
}

// A rocket's default setup: the object, chase mode, auto-aim and launch vector parts constructed,
// the debug name "unknown", and the tuning values the XML may override.
WeaponSetup_Rocket::WeaponSetup_Rocket()
{
	m_pDebugName = "unknown";
	m_renderDebug = 0;
	m_time = 20.0f;
	m_initSpeed = 0.5f;
	m_ownerVelocityFadeTime = 0.0f;
	m_acceleration = 1.0f;
	m_turnToTargetThreshold = 55.0f;
	m_changeDirectionRate = 0.07f;
	m_startHomingTime = 0.5f;
	m_maxSpeed = 3.0f;
	m_maxSpeedAir = 3.0f;
	m_warningDuration = 2.0f;
	m_maximumHomingTime = 15.0f;
	m_homeOntoTarget = 1;
	m_followSpline = 1;
	m_animatedWarning = 1;
	m_fireBackwards = 0;
	m_useChaseMode = 1;
	m_chaseOffsetZ = -3.0f;
	m_chaseOffsetY = 1.0f;
	m_chaseSnakingSpeed = 0.1f;
	m_chaseSnakingMaxOffsetX = 1.0f;
	m_chaseSnakingBreakLockonLimit = 0.9f;
	m_chaseApproachSpeed = 20.0f;
	m_defaultNumShots = 1;
	m_maxConcurrentShots = 3;
	m_minConcurrentShots = 1;
	m_multShotDelay = 0.0f;
	m_reloadTime = 1.0f;
	m_stopHomingDistanceToTarget = 2.1f;
	m_chargeUpDuration = 0.2f;
	m_chargeUpOffsetDistance = 3.0f;
	m_chaseAccn = 30.0f;
	m_chaseDuration = 4.0f;
	m_chaseMinSpeed = 3.0f;
	m_chaseMinSpeedAir = 3.0f;
	m_boostBlockThreshold = 1.0f;
	m_surfaceOffset = 1.5f;
	m_surfaceOffsetMin = 0.5f;
	m_followSplineUndulationsOnly = 0;
	m_hitRadius = 2.0f;
	m_defaultFireFWD = 1;
	m_targetFirstPlace = 0;
	m_passTargetDistance = 0.0f;
	m_lerpToTargetOffsetDelay = 1.0f;
	m_lerpToTargetOffsetRate = 0.75f;
	m_targetOffsetRandMin = 0.0f;
	m_targetOffsetRandMax = 0.0f;
	m_firstPlaceFollowTargetDuration = 3.0f;
	m_modelScale = 1.0f;
	m_modelScaleMax = 1.0f;
	m_modelScaleTime = 0.0f;
	m_detectWaterSurface = 0;
	m_expireDistFromTrack = 1.0f;
	m_rotationsPerSecond = kTwoPi;
	m_flippyEnabled = 0;
	m_flippyTransitionInLiftTime = 0.75f;
	m_flippyTransitionInHoldTime = 2.0f;
	m_flippyTransitionInDropTime = 0.225f;
	m_flippyTransitionInSpinsX = 1.0f;
	m_flippyTransitionInSpinsY = 2.5f;
	m_flippyTransitionInSpinsZ = 1.0f;
	m_flippyTransitionInOffset = 1.0f;
	m_flippyTransitionOutTime = 0.5f;
	m_flippyTransitionOutSpins = 0.5f;
	m_flippyMaxTime = 10.0f;
	m_flippyLandMinSpeed = 0.0f;
	m_flippySeaMinSpeed = 0.0f;
	m_flippyAirMinSpeed = 0.0f;
	m_flippyAirFlipX = 1;
	m_flippyAirFlipY = 1;
	m_flippyEndOnCollision = 1;
	m_gravity = 0.0f;
	m_catchUpTriggerDist = 100.0f;
	m_catchUpLeaveTime = 1.8f;
	m_catchUpStartMoveUpTime = 0.5f;
	m_catchUpArriveOffset = -20.0f;
	m_catchUpFlyUpRate = 30.0f;
	m_chaseSurfaceOffsetModThreshold = 10.0f;
	m_matchSpeedMin = 50.0f;
	m_matchSpeedDuration = -1.0f;
	m_matchSpeedMod = 1.3f;
	m_driverStatusEffect = 0;
	m_driverStatusDuration = 0.0f;
}
