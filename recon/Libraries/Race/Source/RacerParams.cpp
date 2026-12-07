// The racer parameter tree saved to the XML: WallParams (the per vehicle wall collision
// block), AirShield, Stunts, TransformGate, BumpySurfaces (one sBumpDef each for Light,
// Medium, Heavy), HandOfGod, the per class settings and RacerParams::Serialise which
// writes them in this order after the "Collision" block and before the all-star, jump assist,
// near miss and novice pilot setups.
//
// RacerParamsCollision and RacerParamsBumpySurfaces have nested types, so they are declared in the
// hand header RacerParamsClasses.h.
//
// The member names follow the XML names (the original
// strings).
#include "SlMemory/Common/SlMemory.h"
#include "AllStar_functions.h"
#include "GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/JumpAssist.h"
#include "NearMissPlane.h"
#include "NovicePilotDetector.h"
#include "Libraries/Race/Source/RacingGame/NovicePilotsAid.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "RacerParams.h"

#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/RacerParamsClasses.h"
#include <stdio.h>
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/WeaponFx.h"

void RacerParamsCollision::WallParams::Serialise(const char* name, SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "WallCollision", flags, 1);
	SlXMLAttribute* const group2 = SlXML::AccessAttribute(group, name, flags, 1);
	SlXML::AccessGap(group2, "Toggles", flags);
	SlXML::AccessBool(group2, "enable", &m_enable, flags);
	SlXML::AccessBool(group2, "extra_turn", &m_extraTurn, flags);
	SlXML::AccessBool(group2, "scrape_slowdown", &m_scrapeSlowdown, flags);
	SlXML::AccessBool(group2, "impact_slowdown", &m_impactSlowdown, flags);
	SlXML::AccessBool(group2, "impact_post_slowdown", &m_impactPostSlowdown, flags);
	SlXML::AccessBool(group2, "impact_slide", &m_impactSlide, flags);
	SlXML::AccessGap(group2, "ExtraTurn", flags);
	SlXML::AccessF32(group2, "turn_rate_at_min", &m_turnRateAtMin, flags, 0.0f, 720.0f, 1.0f);
	SlXML::AccessF32(group2, "turn_rate_at_max", &m_turnRateAtMax, flags, 0.0f, 720.0f, 1.0f);
	SlXML::AccessF32(group2, "min_speed_mph_", &m_minSpeedMph, flags, 1.0f, 150.0f, 1.0f);
	SlXML::AccessF32(group2, "max_speed_mph_", &m_maxSpeedMph, flags, 1.0f, 150.0f, 1.0f);
	SlXML::AccessF32(group2, "turn_fade_in_time", &m_turnFadeInTime, flags, 1.0f, 150.0f, 1.0f);
	SlXML::AccessGap(group2, "Scrape", flags);
	SlXML::AccessF32(group2, "scrape_min_time", &m_scrapeMinTime, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group2, "scrape_max_time", &m_scrapeMaxTime, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group2, "scrape_friction_mul", &m_scrapeFrictionMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group2, "scrape_min_speed", &m_scrapeMinSpeed, flags, 0.0f, 150.0f, 1.0f);
	SlXML::AccessF32(group2, "scrape_min_angle_degs", &m_scrapeMinAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group2, "scrape_max_angle_degs", &m_scrapeMaxAngleDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessGap(group2, "Impact", flags);
	SlXML::AccessF32(group2, "impact_angle_for_max_slow_degs", &m_impactAngleForMaxSlowDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group2, "impact_angle_for_min_slow_degs", &m_impactAngleForMinSlowDegs, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(group2, "impact_slowdown_mul", &m_impactSlowdownMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group2, "impact_slide_time", &m_impactSlideTime, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group2, "impact_post_slide_speed_loss_time", &m_impactPostSlideSpeedLossTime, flags, 0.0f, 10.0f, 0.01f);
}

void RacerParamsCollision::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	char key[256];
	SlXMLAttribute* const collision = SlXML::AccessAttribute(parent, "Collision", flags, 1);
	m_car.Serialise("Car", collision, flags);
	m_boat.Serialise("Boat", collision, flags);
	m_plane.Serialise("Plane", collision, flags);
	m_hoverPlane.Serialise("HoverPlane", collision, flags);
	SlXMLAttribute* const vehicles = SlXML::AccessAttribute(collision, "VehicleVehicle", flags, 0);
	if (vehicles != 0)
	{
		// each racer's weight class, stored in its setup overrides
		SlXMLAttribute* const characters = SlXML::AccessAttribute(vehicles, "Characters", flags, 0);
		const unsigned int numRacers = GameDatabase::m_uNumRacers;
		for (unsigned int i = 0; i < numRacers; ++i)
		{
			RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
			if (racer != 0 && IsValidXmlName(racer->m_pName))
			{
				sprintf_s(key, 0x100, "%s_weight", racer->m_pName);
				SlXML::AccessU32(characters, key, &racer->m_pSetupOverrides->m_weightClass, flags, 0, 2);
			}
		}
		SlXMLAttribute* const weight = SlXML::AccessAttribute(vehicles, "Weight", flags, 1);
		SlXML::AccessGap(weight, "WeightMultipliers", flags);
		const char* names[3] = { "0_Light", "1_Medium", "2_Heavy" };
		for (unsigned int i = 0; i < 3; ++i)
		{
			sprintf_s(key, 0x100, "%s_WeightMul", names[i]);
			SlXML::AccessF32(weight, key, &m_weight.m_weightMul[i], flags, 0.0f, 5.0f, 0.01f);
		}
		SlXML::AccessGap(weight, "SlowdownWeightMultipliers", flags);
		names[0] = "Slowdown_0_Light";
		names[1] = "Slowdown_1_Medium";
		names[2] = "Slowdown_2_Heavy";
		for (unsigned int i = 0; i < 3; ++i)
		{
			sprintf_s(key, 0x100, "%s_WeightMul", names[i]);
			SlXML::AccessF32(weight, key, &m_weight.m_slowdownWeightMul[i], flags, 0.0f, 5.0f, 0.01f);
		}
		SlXML::AccessF32(weight, "SlowdownWeightTimer", &m_slowdownWeightTimer, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessGap(weight, "AllStarPowerWeightMultiplier", flags);
		sprintf_s(key, 0x100, "%s_WeightMul", "AllStarPower");
		SlXML::AccessF32(weight, key, &m_weight.m_allStarPowerWeightMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessGap(weight, "AIWeightMultipliers", flags);
		SlXML::AccessF32(weight, "AIWeightMul", &m_aiWeightMul, flags, 0.0f, 1.0f, 0.01f);
		SlXML::AccessGap(vehicles, "GeneralSpeedPreserve", flags);
		SlXML::AccessF32(vehicles, "ImpactSpeedPreserve", &m_impactSpeedPreserve, flags, 0.25f, 1.0f, 0.01f);
		SlXML::AccessGap(vehicles, "SidePush", flags);
		SlXML::AccessF32(vehicles, "SidePushForceMul", &m_sidePushForceMul, flags, 0.0f, 1.0f, 0.01f);
		SlXML::AccessF32(vehicles, "SidePushMaxSideSpeedMPH", &m_sidePushMaxSideSpeedMph, flags, 0.0f, 100.0f, 0.01f);
		SlXML::AccessF32(vehicles, "SidePushRelVelScale", &m_sidePushRelVelScale, flags, 0.0f, 1.0f, 0.01f);
	}
	if (flags == 0)
	{
		SlXML::AccessBool(collision, "DebugInfo", &m_debugInfo, 0);
	}
	SlXMLAttribute* group;
	SlXML::AccessGap(collision, "Vehicle_Wall", flags);
	SlXML::AccessF32(collision, "ImpactAngleForceOutOfDrift", &m_impactAngleForceOutOfDrift, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(collision, "ScrapeTimeLoseDrift", &m_scrapeTimeLoseDrift, flags, 0.0f, 5.0f, 0.01f);
	group = SlXML::AccessAttribute(collision, "PlaneAvoid", flags, 1);
	SlXML::AccessBool(group, "Enable", &m_planeAvoid.m_enable, flags);
	SlXML::AccessF32(group, "LookaheadTimeToAvoid", &m_planeAvoid.m_lookaheadTimeToAvoid, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "MaxSteerAmount", &m_planeAvoid.m_maxSteerAmount, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "SteerPowerForAngle", &m_planeAvoid.m_steerPowerForAngle, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "SteerAccelRate", &m_planeAvoid.m_steerAccelRate, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(group, "MaxSphereSize", &m_planeAvoid.m_maxSphereSize, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "MinSphereSize", &m_planeAvoid.m_minSphereSize, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "PenetrationAccel", &m_planeAvoid.m_penetrationAccel, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(group, "VelocityAccel", &m_planeAvoid.m_velocityAccel, flags, 0.0f, 30.0f, 0.1f);
	group = SlXML::AccessAttribute(collision, "BoatAvoid", flags, 1);
	SlXML::AccessBool(group, "Enable", &m_boatAvoid.m_enable, flags);
	SlXML::AccessF32(group, "LookaheadTimeToAvoid", &m_boatAvoid.m_lookaheadTimeToAvoid, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "MaxSteerAmount", &m_boatAvoid.m_maxSteerAmount, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessF32(group, "SteerPowerForAngle", &m_boatAvoid.m_steerPowerForAngle, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "SteerAccelRate", &m_boatAvoid.m_steerAccelRate, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(group, "MaxSphereSize", &m_boatAvoid.m_maxSphereSize, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "MinSphereSize", &m_boatAvoid.m_minSphereSize, flags, 0.0f, 20.0f, 0.1f);
	SlXML::AccessF32(group, "PenetrationAccel", &m_boatAvoid.m_penetrationAccel, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(group, "VelocityAccel", &m_boatAvoid.m_velocityAccel, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessGap(collision, "Other", flags);
	SlXML::AccessF32(collision, "MaxSpeedForSoftCollisionMPH", &m_maxSpeedForSoftCollisionMph, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessF32(collision, "MaxSpeedForMedCollisionMPH", &m_maxSpeedForMedCollisionMph, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessGap(collision, "BoatJumps", flags);
	SlXML::AccessF32(collision, "BoatJumpMaxAngImpulse", &m_boatJumpMaxAngImpulse, flags, 0.0f, 20.0f, 0.01f);
	SlXML::AccessF32(collision, "BoatJumpMaxSpeedForMaxAngReactionMPH", &m_boatJumpMaxSpeedForMaxAngReactionMph, flags, 0.0f, 100.0f, 1.0f);
}

RacerParamsAirShield::RacerParamsAirShield()
{
	m_regenPointsPerSec = 50.0f;
	m_regenDelaySeconds = 1.0f;
}

void RacerParamsAirShield::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "AirShield", flags, 1);
	SlXML::AccessF32(group, "Regen_Points_PerSec", &m_regenPointsPerSec, flags, 0.0f, 1000.0f, 0.001f);
	SlXML::AccessF32(group, "Regen_Delay_Seconds", &m_regenDelaySeconds, flags, 0.0f, 10.0f, 0.001f);
}

RacerParamsStunt::RacerParamsStunt()
{
	m_stuntLengthCar = 0.6f;
	m_stuntLengthBoat = 0.6f;
	m_stuntLengthPlane = 0.85f;
	m_maxCompletionHeavySlowdown = 0.0f;
	m_maxCompletionMediumSlowdown = 0.65f;
	m_stuntRatioForOKTrigger = 0.4f;
	m_stuntRatioForNext = 0.55f;
}

void RacerParamsStunt::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Stunts", flags, 1);
	SlXML::AccessF32(group, "Stunt_Length_Car", &m_stuntLengthCar, flags, 0.1f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Stunt_Length_Boat", &m_stuntLengthBoat, flags, 0.1f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Stunt_Length_Plane", &m_stuntLengthPlane, flags, 0.1f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Stunt_Ratio_For_Next", &m_stuntRatioForNext, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Stunt_Ratio_For_OK_Trigger", &m_stuntRatioForOKTrigger, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Max_Completion_Heavy_Slowdown", &m_maxCompletionHeavySlowdown, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Max_Completion_Medium_Slowdown", &m_maxCompletionMediumSlowdown, flags, 0.0f, 1.0f, 0.01f);
}

RacerParamsTransformGate::RacerParamsTransformGate()
{
	m_totalTime = 2.5f;
	m_slowAfterBoost = 1;
	m_startBoostSec = 0.2f;
	m_respotOnFail = 1;
	m_endBoostSec = 0.8f;
}

// the air dust effect: enabled, offset 75
// the "Effects" block, written from RacerParams::Serialise.
void RacerParamsEffects::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const dust = SlXML::AccessAttribute(SlXML::AccessAttribute(parent, "Effects", flags, 1), "AirDust", flags, 1);
	SlXML::AccessF32(dust, "OffsetZ", &m_airDustOffsetZ, flags, 0.0f, 200.0f, 1.0f);
	SlXML::AccessBool(dust, "Enable", &m_airDustEnable, flags);
}

void RacerParamsTransformGate::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "TransformGate", flags, 1);
	SlXML::AccessF32(group, "Total_Time", &m_totalTime, flags, 0.0f, 4.0f, 0.01f);
	SlXML::AccessF32(group, "Start_Boost_Sec", &m_startBoostSec, flags, 0.0f, 4.0f, 0.01f);
	SlXML::AccessF32(group, "End_Boost_Sec", &m_endBoostSec, flags, 0.0f, 4.0f, 0.01f);
	SlXML::AccessBool(group, "Slow_after_Boost", &m_slowAfterBoost, flags);
	SlXML::AccessBool(group, "Respot_On_Fail", &m_respotOnFail, flags);
}

void RacerParamsBumpySurfaces::sBumpDef::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	SlXML::AccessF32(group, "Amplitude", &m_amplitude, flags, 0.0f, 0.3f, 0.001f);
	SlXML::AccessF32(group, "WaveLength", &m_waveLength, flags, 0.0f, 30.0f, 0.001f);
	SlXML::AccessF32(group, "HeightAdjust", &m_heightAdjust, flags, -0.3f, 0.3f, 0.001f);
	SlXML::AccessF32(group, "MaxTimePerCycle", &m_maxTimePerCycle, flags, 0.001f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "Body_Visual_Mul", &m_bodyVisualMul, flags, 0.001f, 1.0f, 0.001f);
	SlXML::AccessF32(group, "Wheel_Visual_Mul", &m_wheelVisualMul, flags, 0.001f, 1.0f, 0.001f);
	if (flags == 0)
	{
		SlXML::AccessBool(group, "Force", &m_force, 0);
	}
}

RacerParamsEffects::RacerParamsEffects()
{
	m_airDustOffsetZ = 75.0f;
	m_airDustEnable = 1;
}

// three sBumpDef blocks (Light, Medium, Heavy) of seven values each (their constructors inlined)
RacerParamsBumpySurfaces::RacerParamsBumpySurfaces()
{
}

RacerParamsHandOfGod::RacerParamsHandOfGod()
{
	m_maxTimeWrongWay = 6.0f;
	m_minTimeWrongWay = 1.0f;
	m_maxTimeGrounded = 6.0f;
	m_maxTimeInverted = 6.0f;
	m_wrongWayTolerance = 0.1f;
	m_respotSpeedMph = 30.0f;
	m_respotArenaMinDistFromRacer = 100.0f;
	m_fArenaImmunityRespot = 3.0f;
	m_fRaceImmunityRespot = 3.0f;
	m_maxDistAwayFromTrackAir = 100.0f;
	m_maxDistAwayFromTrackLand = 40.0f;
	m_maxDistAwayFromTrackWater = 75.0f;
	m_fArenaMaxTimeInAir = 6.0f;
}

void RacerParamsHandOfGod::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "HandOfGod", flags, 1);
	SlXML::AccessF32(group, "Min_Time_Wrong_Way", &m_minTimeWrongWay, flags, 0.1f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Max_Time_Wrong_Way", &m_maxTimeWrongWay, flags, 0.1f, 15.0f, 0.05f);
	SlXML::AccessF32(group, "Max_Time_Grounded", &m_maxTimeGrounded, flags, 0.1f, 5.0f, 0.05f);
	SlXML::AccessF32(group, "Max_Time_Inverted", &m_maxTimeInverted, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Wrong_Way_Tolerance", &m_wrongWayTolerance, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Respot_Speed_Mph", &m_respotSpeedMph, flags, 0.0f, 150.0f, 1.0f);
	SlXML::AccessF32(group, "Respot_Arena_MinDistFromRacer", &m_respotArenaMinDistFromRacer, flags, 0.0f, 1000.0f, 10.0f);
	SlXML::AccessF32(group, "fArenaImmunityRespot", &m_fArenaImmunityRespot, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fArenaMaxTimeInAir", &m_fArenaMaxTimeInAir, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "fRaceImmunityRespot", &m_fRaceImmunityRespot, flags, 0.0f, 10.0f, 0.1f);
	SlXML::AccessF32(group, "MaxDistAwayFromTrackAir", &m_maxDistAwayFromTrackAir, flags, 0.0f, 10000.0f, 1.0f);
	SlXML::AccessF32(group, "MaxDistAwayFromTrackLand", &m_maxDistAwayFromTrackLand, flags, 0.0f, 10000.0f, 1.0f);
	SlXML::AccessF32(group, "MaxDistAwayFromTrackWater", &m_maxDistAwayFromTrackWater, flags, 0.0f, 10000.0f, 1.0f);
}

RacerParamsClassSettings::RacerParamsClassSettings()
{
	m_carClass[0] = 0.7f;
	m_forceClassAllStar = 0;
	m_carClass[1] = 0.81f;
	m_forceClassA = 0;
	m_forceClassB = 0;
	m_carClass[2] = 0.92f;
	m_forceClassC = 0;
	m_forceArena = 0;
	m_carClass[3] = 1.0f;
	m_carClass[4] = 0.6f;
	m_boatClass[4] = 0.6f;
	m_planeClass[4] = 0.6f;
	m_boatClass[0] = 0.7f;
	m_planeClass[0] = 0.7f;
	m_boatClass[1] = 0.81f;
	m_planeClass[1] = 0.81f;
	m_boatClass[2] = 0.92f;
	m_planeClass[2] = 0.92f;
	m_boatClass[3] = 1.0f;
	m_planeClass[3] = 1.0f;
	m_ghostSpeedMul = 1.15f;
	m_ghostDragMul = 0.25f;
}

void RacerParamsClassSettings::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "VehicleClass", flags, 1);
	if (flags == 0)
	{
		SlXML::AccessBool(group, "Force_Class_AllStar", &m_forceClassAllStar, 0);
		SlXML::AccessBool(group, "Force_Class_A", &m_forceClassA, 0);
		SlXML::AccessBool(group, "Force_Class_B", &m_forceClassB, 0);
		SlXML::AccessBool(group, "Force_Class_C", &m_forceClassC, 0);
		SlXML::AccessBool(group, "Force_Arena", &m_forceArena, 0);
	}
	SlXML::AccessGap(group, "Car", flags);
	SlXML::AccessF32(group, "CarClass_AllStar", &m_carClass[3], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "CarClass_A", &m_carClass[2], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "CarClass_B", &m_carClass[1], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "CarClass_C", &m_carClass[0], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "CarClass_Arena", &m_carClass[4], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessGap(group, "Boat", flags);
	SlXML::AccessF32(group, "BoatClass_AllStar", &m_boatClass[3], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "BoatClass_A", &m_boatClass[2], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "BoatClass_B", &m_boatClass[1], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "BoatClass_C", &m_boatClass[0], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "BoatClass_Arena", &m_boatClass[4], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessGap(group, "Plane", flags);
	SlXML::AccessF32(group, "PlaneClass_AllStar", &m_planeClass[3], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "PlaneClass_A", &m_planeClass[2], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "PlaneClass_B", &m_planeClass[1], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "PlaneClass_C", &m_planeClass[0], flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(group, "PlaneClass_Arena", &m_planeClass[4], flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group2 = SlXML::AccessAttribute(parent, "Ghost", flags, 1);
	SlXML::AccessF32(group2, "GhostDragMul", &m_ghostDragMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group2, "GhostSpeedMul", &m_ghostSpeedMul, flags, 1.0f, 2.0f, 0.01f);
}

RacerParamsRacerStatOverride::RacerParamsRacerStatOverride()
{
	m_noSetupCurves = 0;
	m_overrideStats = 0;
	m_handling = 3;
	m_acceleration = 3;
	m_speed = 3;
	m_boost = 3;
	m_allStar = 3;
}

void RacerParams::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	m_collision.Serialise(parent, flags);
	m_airShield.Serialise(parent, flags);
	m_stunt.Serialise(parent, flags);
	m_transformGate.Serialise(parent, flags);
	m_effects.Serialise(parent, flags);
	SlXMLAttribute* const bumpy = SlXML::AccessAttribute(parent, "BumpySurfaces", flags, 1);
	m_bumpySurfaces.m_light.Serialise(bumpy, "Light", flags);
	m_bumpySurfaces.m_medium.Serialise(bumpy, "Medium", flags);
	m_bumpySurfaces.m_heavy.Serialise(bumpy, "Heavy", flags);
	m_handOfGod.Serialise(parent, flags);
	m_classSettings.Serialise(parent, flags);
	AllStar::SerialiseSetup(parent, flags);
	JumpAssist::Serialise(parent, flags);
	NearMissPlane::Serialise(parent, flags);
	NovicePilotsAid::Serialise(parent, flags);
	NovicePilotDetector::SerialiseSetup(parent, flags);
}

// The defaults.
RacerParamsCollision::WallParams::WallParams()
{
	m_turnRateAtMin = 30.0f;
	m_enable = 1;
	m_turnRateAtMax = 90.0f;
	m_extraTurn = 1;
	m_scrapeSlowdown = 1;
	m_minSpeedMph = 20.0f;
	m_impactPostSlowdown = 1;
	m_impactSlide = 1;
	m_maxSpeedMph = 80.0f;
	m_impactSlowdown = 1;
	m_turnFadeInTime = 0.25f;
	m_scrapeMinTime = 0.0f;
	m_scrapeMaxTime = 0.2f;
	m_scrapeFrictionMul = 0.45f;
	m_scrapeMinSpeed = 50.0f;
	m_scrapeMinAngleDegs = 10.0f;
	m_scrapeMaxAngleDegs = 40.0f;
	m_impactAngleForMaxSlowDegs = 85.0f;
	m_impactAngleForMinSlowDegs = 15.0f;
	m_impactSlowdownMul = 0.6f;
	m_impactSlideTime = 0.25f;
	m_impactPostSlideSpeedLossTime = 0.75f;
}

// the four wall blocks (car, boat, plane, hover plane), the vehicle weights (all 1.0 from their own
// constructor and then set again) and the rest of the collision values
RacerParamsCollision::RacerParamsCollision()
{
	m_debugInfo = 0;
	m_sidePushForceMul = 40.0f;
	m_planeAvoid.m_enable = 1;
	m_boatAvoid.m_enable = 1;
	m_sidePushMaxSideSpeedMph = 25.0f;
	m_sidePushRelVelScale = 0.6f;
	m_impactSpeedPreserve = 0.7f;
	m_maxSpeedForSoftCollisionMph = 45.0f;
	m_maxSpeedForMedCollisionMph = 65.0f;
	m_boatJumpMaxAngImpulse = 0.8f;
	m_boatJumpMaxSpeedForMaxAngReactionMph = 30.0f;
	m_planeAvoid.m_lookaheadTimeToAvoid = 0.35f;
	m_planeAvoid.m_maxSteerAmount = 1.5f;
	m_planeAvoid.m_steerPowerForAngle = 2.0f;
	m_planeAvoid.m_steerAccelRate = 8.0f;
	m_planeAvoid.m_minSphereSize = 2.0f;
	m_planeAvoid.m_maxSphereSize = 5.0f;
	m_planeAvoid.m_penetrationAccel = 1.5f;
	m_planeAvoid.m_velocityAccel = 10.0f;
	m_boatAvoid.m_lookaheadTimeToAvoid = 0.85f;
	m_boatAvoid.m_maxSteerAmount = 0.75f;
	m_boatAvoid.m_steerPowerForAngle = 2.0f;
	m_boatAvoid.m_steerAccelRate = 28.0f;
	m_boatAvoid.m_minSphereSize = 2.0f;
	m_boatAvoid.m_maxSphereSize = 4.0f;
	m_boatAvoid.m_penetrationAccel = 1.5f;
	m_boatAvoid.m_velocityAccel = 10.0f;
	m_plane.m_minSpeedMph = 10.0f;
	m_plane.m_maxSpeedMph = 50.0f;
	m_plane.m_turnFadeInTime = 0.05f;
	m_impactAngleForceOutOfDrift = 45.0f;
	m_scrapeTimeLoseDrift = 1.0f;
	m_weight.m_weightMul[1] = 1.0f;
	m_weight.m_weightMul[0] = 0.75f;
	m_weight.m_weightMul[2] = 1.25f;
	m_weight.m_slowdownWeightMul[0] = 0.75f;
	m_weight.m_slowdownWeightMul[1] = 0.5f;
	m_weight.m_slowdownWeightMul[2] = 0.25f;
	m_slowdownWeightTimer = 0.25f;
	m_weight.m_allStarPowerWeightMul = 1.5f;
	m_aiWeightMul = 0.35f;
}

// 0x334 bytes: the collision block and the other parameter blocks at their offsets
RacerParams::RacerParams()
{
}
