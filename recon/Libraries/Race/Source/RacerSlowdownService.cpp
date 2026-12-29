#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "BoostService.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "DriftBoostService.h"
#include "GameDatabase.h"
#include "GameInfo.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "RacerSlowdownSetup.h"
#include "RacerSlowdownService.h"
#include "CarRaceStats.h"
#include "ServiceList.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/SlXML.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "SlPhysics/Common/Shared/SlSlowDown.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <new>

class Message;

RacerSlowdownSetup RacerSlowdownService::defaultSetup;  // 0x00C4BEF0  RacerSlowdownService::defaultSetup
extern const char* const g_RacerSlowdownSetup_severityNames[3] = { "Light", "Medium", "Heavy" }; // 0x00A23BC4  "Light", "Medium", "Heavy"

RacerSlowdownProfile::Params::Params()
{
	m_decelRate = 10.0f;
	m_blendRate = 0.5f;
	m_duration = 1.0f;
	m_minSpeedMPH = 20.0f;
}

void RacerSlowdownService::InitialiseService()
{
	if (m_initialised == 0)
	{
		m_pSetup = &RacerSlowdownService::defaultSetup;
		m_initialised = 1;
	}
	m_lastSeverity = SlowdownSeverity::kSeverity_None;
	m_timeSinceSlowdown = 0.0f;
	Reset();
}

void RacerSlowdownService::Reset()
{
	m_activeSeverity = SlowdownSeverity::kSeverity_None;
	m_timeLeft = 0.0f;
	m_surfaceKind = SlowdownSeverity::kSeverity_None;
	if (m_pRacer != 0)
	{
		static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pSlowDown->Reset();
		static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_slowDown.Reset();
		static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pSlowDown->Reset();
	}
}

// The modifier blends from the first place value to the last place value by the racer's position
// (not for AI racers unless the setup says so).
float RacerSlowdownService::GetPositionModifier(const RacerSlowdownSetup::SlowdownModifier* modifier) const
{
	const Racer* const racer = m_pRacer;
	const int control = racer->m_control;
	if ((control != EControlType_AI && control != EControlType_RemoteAI) || m_pSetup->m_applyModifiersToAI != 0)
	{
		const int mode = racer->m_driveMode;
		const int racers = RaceHandler::m_iNumActiveRacers;
		if (mode < eDriveMode_Any && racers > 1)
		{
			const float first = modifier->m_vehicles[mode].m_first;
			const float last = modifier->m_vehicles[mode].m_last;
			const float step = (last - first) / static_cast<float>(racers);
			return step * static_cast<float>(racer->m_pRacerStats->m_position) + first;
		}
	}
	return 1.0f;
}

// How long a racer is immune after a hit, by who the racer and the attacker are (the default
// setup is read directly).
float RacerSlowdownService::GetImmunityDuration(unsigned int byHuman)
{
	const Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return 0.0f;
	}
	const int control = racer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI)
	{
		return byHuman != 0 ? defaultSetup.m_humanOnHumanDuration
			: defaultSetup.m_aIOnHumanDuration;
	}
	return byHuman != 0 ? defaultSetup.m_humanOnAIDuration
		: defaultSetup.m_aIOnAIDuration;
}

void RacerSlowdownProfile::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "Car", flags);
	RacerSlowdownProfile::Params& car = m_params[0];
	SlXML::AccessF32(parent, "decelRate_Car", &car.m_decelRate, flags, 0.0f, 300.0f, 0.1f);
	SlXML::AccessF32(parent, "duration_Car", &car.m_duration, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(parent, "minSpeedMPH_Car", &car.m_minSpeedMPH, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessGap(parent, "Boat", flags);
	RacerSlowdownProfile::Params& boat = m_params[2];
	SlXML::AccessF32(parent, "decelRate_Boat", &boat.m_decelRate, flags, 0.0f, 300.0f, 0.1f);
	SlXML::AccessF32(parent, "duration_Boat", &boat.m_duration, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(parent, "minSpeedMPH_Boat", &boat.m_minSpeedMPH, flags, 0.0f, 100.0f, 1.0f);
	SlXML::AccessGap(parent, "Plane", flags);
	RacerSlowdownProfile::Params& plane = m_params[1];
	SlXML::AccessF32(parent, "decelRate_Plane", &plane.m_decelRate, flags, 0.0f, 300.0f, 0.1f);
	SlXML::AccessF32(parent, "duration_Plane", &plane.m_duration, flags, 0.0f, 30.0f, 0.1f);
	SlXML::AccessF32(parent, "minSpeedMPH_Plane", &plane.m_minSpeedMPH, flags, 0.0f, 100.0f, 1.0f);
}

RacerSlowdownSurfaceProfile::Params::Params()
{
	m_decelRate = 10.0f;
	m_topSpeed = 50.0f;
}

void RacerSlowdownSurfaceProfile::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "Car", flags);
	RacerSlowdownSurfaceProfile::Params& car = m_params[0];
	SlXML::AccessF32(parent, "decelRate_Car", &car.m_decelRate, flags, 0.0f, 150.0f, 0.1f);
	SlXML::AccessF32(parent, "topSpeed_Car", &car.m_topSpeed, flags, 0.0f, 150.0f, 1.0f);
	SlXML::AccessGap(parent, "Boat", flags);
	RacerSlowdownSurfaceProfile::Params& boat = m_params[2];
	SlXML::AccessF32(parent, "decelRate_Boat", &boat.m_decelRate, flags, 0.0f, 150.0f, 0.1f);
	SlXML::AccessF32(parent, "topSpeed_Boat", &boat.m_topSpeed, flags, 0.0f, 150.0f, 1.0f);
	SlXML::AccessGap(parent, "Plane", flags);
	RacerSlowdownSurfaceProfile::Params& plane = m_params[1];
	SlXML::AccessF32(parent, "decelRate_Plane", &plane.m_decelRate, flags, 0.0f, 150.0f, 0.1f);
	SlXML::AccessF32(parent, "topSpeed_Plane", &plane.m_topSpeed, flags, 0.0f, 150.0f, 1.0f);
}

RacerSlowdownSetup::RacerSlowdownSetup()
{
	m_debugTextOriginX = 780.0f;
	m_renderDebug = 0;
	m_debugTextOriginY = 300.0f;
	m_applyModifiersToAI = 0;
	m_aIOnAIDuration = 0.0f;
	m_enableSlowdownTest = 0;
	m_slowdownProfileToTest = 2;
	m_aIOnHumanDuration = 3.0f;
	m_humanOnAIDuration = 0.0f;
	m_humanOnHumanDuration = 0.6f;
	m_profiles[0].m_severity = SlowdownSeverity::kSeverity_Light;
	m_surfaceProfiles[0].m_surface = SlowdownSeverity::kSeverity_Light;
	m_profiles[1].m_severity = SlowdownSeverity::kSeverity_Medium;
	m_surfaceProfiles[1].m_surface = SlowdownSeverity::kSeverity_Medium;
	m_profiles[2].m_severity = SlowdownSeverity::kSeverity_Heavy;
	m_surfaceProfiles[2].m_surface = SlowdownSeverity::kSeverity_Heavy;
	m_surfaceProfiles[0].m_params[0].m_topSpeed = 70.0f;
	m_surfaceProfiles[1].m_params[0].m_topSpeed = 50.0f;
	m_surfaceProfiles[2].m_params[0].m_topSpeed = 30.0f;
	m_surfaceProfiles[2].m_params[1].m_topSpeed = 30.0f;
	m_surfaceProfiles[2].m_params[2].m_topSpeed = 30.0f;
	m_surfaceProfiles[0].m_params[1].m_topSpeed = 70.0f;
	m_surfaceProfiles[0].m_params[2].m_topSpeed = 70.0f;
	m_surfaceProfiles[1].m_params[1].m_topSpeed = 50.0f;
	m_surfaceProfiles[1].m_params[2].m_topSpeed = 50.0f;
}

RacerSlowdownService::RacerSlowdownService()
{
	m_timeSinceHit = 0.0f;
	m_pRacer = 0;
	m_hitStamp = 0.0f;
	m_stepped = 0;
	m_initialised = 0;
	m_clock = 0.0f;
	m_pSetup = 0;
	m_timeSinceSlowdown = 0.0f;
	m_timeLeft = 0.0f;
	m_lastSeverity = SlowdownSeverity::kSeverity_None;
	m_activeSeverity = SlowdownSeverity::kSeverity_None;
	m_surfaceKind = SlowdownSeverity::kSeverity_None;
}

RacerSlowdownService::~RacerSlowdownService()
{
}

// Not in the original: a physics step (Racer_StepServices). A slowing surface takes hold, and a hit's slow down runs
// out, at a step.
void RacerSlowdownService::StepService(float dt)
{
	m_stepped = 1;
	if (m_pRacer != 0 && m_initialised != 0)
	{
		++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_Slowdown];
	}
	AdvanceSlowdown(dt);
}

void RacerSlowdownService::UpdateService(float dt)
{
	if (m_stepped != 0)
	{
		m_stepped = 0;
		return;
	}
	if (m_pRacer != 0 && m_initialised != 0)
	{
		++SeTickRate::g_statServiceTicks[SeTickRate::kStepService_Slowdown];
	}
	AdvanceSlowdown(dt);
}

// The clocks run; when the weapon slowdown runs out everything is reset. Off boost, the surface
// under the vehicle (flags 0x400 / 0x800 / 0x1000) picks the surface profile, whose top speed and
// deceleration go to the vehicle's SlowDown.
// (the original's UpdateService)
void RacerSlowdownService::AdvanceSlowdown(float dt)
{
	if (m_pRacer == 0 || m_initialised == 0)
	{
		return;
	}
	m_timeSinceHit = dt + m_timeSinceHit;
	m_clock = m_clock + dt;
	const float timeLeft = m_timeLeft - dt;
	m_timeLeft = timeLeft;
	if (timeLeft <= 0.0f)
	{
		Reset();
	}
	Racer* const racer = m_pRacer;
	const int mode = racer->m_driveMode;
	SlowDown* slowDown = 0;
	bool known = true;
	switch (mode)
	{
	case eDriveMode_Car:
		slowDown = static_cast<CarPhysics*>(racer->m_models[eVehicleType_Car].m_pBody)->m_pSlowDown;
		break;
	case eDriveMode_Plane:
		slowDown = &static_cast<SlAeroplane*>(racer->m_models[eVehicleType_Plane].m_pBody)->m_slowDown;
		break;
	case eDriveMode_Boat:
		slowDown = static_cast<BoatPhysics*>(racer->m_models[eVehicleType_Boat].m_pBody)->m_pSlowDown;
		break;
	default:
		known = false;
		break;
	}
	if (known && slowDown != 0)
	{
		const unsigned int surface = racer->GetSurfaceFlags();
		if (!m_pRacer->IsBoosting())
		{
			if ((surface & CollisionMaterial_SlowHeavy) != 0)
			{
				m_surfaceKind = SlowdownSeverity::kSeverity_Heavy;
			}
			else if ((surface & CollisionMaterial_SlowMedium) != 0)
			{
				m_surfaceKind = SlowdownSeverity::kSeverity_Medium;
			}
			else if ((surface & CollisionMaterial_SlowLight) != 0)
			{
				m_surfaceKind = SlowdownSeverity::kSeverity_Light;
			}
			else
			{
				m_surfaceKind = SlowdownSeverity::kSeverity_None;
			}
			if (m_surfaceKind == SlowdownSeverity::kSeverity_None)
			{
				const Racer* const owner = m_pRacer;
				static_cast<CarPhysics*>(owner->m_models[eVehicleType_Car].m_pBody)->m_pSlowDown->m_surfaceActive = 0;
				static_cast<SlAeroplane*>(owner->m_models[eVehicleType_Plane].m_pBody)->m_slowDown.m_surfaceActive = 0;
				static_cast<BoatPhysics*>(owner->m_models[eVehicleType_Boat].m_pBody)->m_pSlowDown->m_surfaceActive = 0;
			}
			else
			{
				const float statMul = m_pRacer->GetSlowdownStatMul();
				const float classMul = m_pRacer->GetCarClassSpeedMul();
				const float decel = m_pSetup->m_surfaceProfiles[m_surfaceKind].m_params[mode].m_decelRate;
				const float topSpeed = m_pSetup->m_surfaceProfiles[m_surfaceKind].m_params[mode].m_topSpeed * kMphToMetresPerSecond;
				slowDown->m_surfaceActive = 1;
				slowDown->m_surfaceTopSpeed = topSpeed * statMul * classMul;
				slowDown->m_surfaceDecel = decel;
			}
		}
	}
	int severity = m_activeSeverity;
	if (severity <= m_surfaceKind)
	{
		severity = m_surfaceKind;
	}
	if (severity == SlowdownSeverity::kSeverity_None)
	{
		m_timeSinceSlowdown = m_timeSinceSlowdown + dt;
		return;
	}
	m_lastSeverity = severity;
	m_timeSinceSlowdown = 0.0f;
}

// A weapon hit of the given severity: unless the racer is still immune to hits from this kind of
// attacker, the profile's deceleration, duration and minimum speed (scaled by the racer's stats,
// its class and its position) start the vehicle's slowdown, and drifting and boosting stop.
void RacerSlowdownService::ActivateSlowdown(SlowdownSeverity severity, SlowdownOriginator originator)
{
	Racer* racer = m_pRacer;
	if (racer == 0 || m_initialised == 0 || severity.m_value < m_activeSeverity)
	{
		return;
	}
	if (originator != SlowdownOriginator_None && m_hitStamp != m_clock)
	{
		if (m_timeSinceHit <= GetImmunityDuration(originator == SlowdownOriginator_Human))
		{
			return;
		}
	}
	m_hitStamp = m_clock;
	m_timeSinceHit = 0.0f;
	if (severity.m_value < 0)
	{
		return;
	}
	if (severity.m_value > SlowdownSeverity::kSeverity_Heavy)
	{
		return;
	}
	const int mode = racer->m_driveMode;
	if (mode >= eDriveMode_Any)
	{
		return;
	}
	const RacerSlowdownProfile& profile = m_pSetup->m_profiles[severity.m_value];
	const float decel = profile.m_params[mode].m_decelRate;
	const float duration = profile.m_params[mode].m_duration;
	const float minSpeed = static_cast<float>(profile.m_params[mode].m_minSpeedMPH * kMphToMetresPerSecond);
	const float statMul = racer->GetSlowdownStatMul();
	const float classMul = m_pRacer->GetCarClassSpeedMul();
	const float speed = GetPositionModifier(&m_pSetup->m_modifiers) *
		(statMul * minSpeed * classMul);
	switch (mode)
	{
	case eDriveMode_Car:
		static_cast<CarPhysics*>(racer->m_models[eVehicleType_Car].m_pBody)->m_pSlowDown->StartSlowdown(decel, duration, speed);
		break;
	case eDriveMode_Plane:
		static_cast<SlAeroplane*>(racer->m_models[eVehicleType_Plane].m_pBody)->m_slowDown.StartSlowdown(decel, duration, speed);
		break;
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(racer->m_models[eVehicleType_Boat].m_pBody)->m_pSlowDown->StartSlowdown(decel, duration, speed);
		break;
	}
	m_pRacer->ForceEndDrift();
	static_cast<DriftBoostService*>(m_pRacer->m_services.GetService(ServiceHash_DRIFTBOOSTSERVICE))->Reset();
	static_cast<BoostService*>(m_pRacer->m_services.GetService(ServiceHash_BOOSTSERVICE))->Reset();
	m_timeLeft = duration;
	m_activeSeverity = severity.m_value;
	m_pRacer->InvalidateCurrentStunt(1);
}

// The setup's XML: the per-vehicle position modifiers and the profiles by severity / surface.
void RacerSlowdownSetup::SerialiseModifiers(SlXMLAttribute* parent, unsigned int flags, unsigned int vehicle, const char* name)
{
	if (vehicle >= 3)
	{
		return;
	}
	SlStringT<char> text;
	text.Sprintf("%sPositionalModifiers", name);
	SlXML::AccessGap(parent, text.AsChar(), flags);
	text.Sprintf("weaponSlowdownModFirst_%s", name);
	SlXML::AccessF32(parent, text.AsChar(), &m_modifiers.m_vehicles[vehicle].m_first, flags, 0.0f, 2.0f, 0.01f);
	text.Sprintf("weaponSlowdownModLast_%s", name);
	SlXML::AccessF32(parent, text.AsChar(), &m_modifiers.m_vehicles[vehicle].m_last, flags, 0.0f, 2.0f, 0.01f);
}

void RacerSlowdownSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	if (flags == 0)
	{
		SlXML::AccessGap(parent, "Debug", 0);
		SlXML::AccessBool(parent, "renderDebug", &m_renderDebug, 0);
		SlXML::AccessF32(parent, "debugTextOriginX", &m_debugTextOriginX, 0, 0.0f, 1000.0f, 0.1f);
		SlXML::AccessF32(parent, "debugTextOriginY", &m_debugTextOriginY, 0, 0.0f, 1000.0f, 0.1f);
	}
	SlXML::AccessGap(parent, "Modifiers", flags);
	SlXML::AccessBool(parent, "applyModifiersToAI", &m_applyModifiersToAI, flags);
	SlXML::AccessGap(parent, "ImmunityDuration", flags);
	SlXML::AccessF32(parent, "AIOnAIDuration", &m_aIOnAIDuration, flags, 0.0f, 10.0f, 0.001f);
	SlXML::AccessF32(parent, "AIOnHumanDuration", &m_aIOnHumanDuration, flags, 0.0f, 10.0f, 0.001f);
	SlXML::AccessF32(parent, "HumanOnAIDuration", &m_humanOnAIDuration, flags, 0.0f, 10.0f, 0.001f);
	SlXML::AccessF32(parent, "HumanOnHumanDuration", &m_humanOnHumanDuration, flags, 0.0f, 10.0f, 0.001f);
	SerialiseModifiers(parent, flags, 0, "Car");
	SerialiseModifiers(parent, flags, 2, "Boat");
	SerialiseModifiers(parent, flags, 1, "Plane");

	SlStringT<char> name;
	SlXMLAttribute* const profiles = SlXML::AccessAttribute(parent, "SlowdownProfiles", flags, 1);
	if (flags == 0)
	{
		SlXML::AccessGap(profiles, "Debug", 0);
		SlXML::AccessBool(profiles, "enableSlowdownTest", &m_enableSlowdownTest, 0);
		SlXML::AccessS32(profiles, "slowdownProfileToTest", &m_slowdownProfileToTest, 0, 0, 2);
	}
	for (int i = 2; i >= 0; --i)
	{
		name.Sprintf("%s_%d", g_RacerSlowdownSetup_severityNames[i], i);
		SlXMLAttribute* const child = SlXML::AccessAttribute(profiles, name.AsChar(), flags, 1);
		if (child != 0)
		{
			m_profiles[i].Serialise(child, flags);
		}
	}
	SlXMLAttribute* const surfaces = SlXML::AccessAttribute(parent, "SurfaceSlowDown", flags, 1);
	for (int i = 2; i >= 0; --i)
	{
		name.Sprintf("%s_%d", g_RacerSlowdownSetup_severityNames[i], i);
		SlXMLAttribute* const child = SlXML::AccessAttribute(surfaces, name.AsChar(), flags, 1);
		if (child != 0)
		{
			m_surfaceProfiles[i].Serialise(child, flags);
		}
	}
	SlXMLAttribute* const games = SlXML::AccessAttribute(parent, "GameModeTopSpeedManagement", flags, 1);
	for (unsigned int i = 0; i < GameDatabase::m_uNumGames; ++i)
	{
		GameInfo* const game = GameDatabase::GetGameByIndex(i);
		if (game != 0)
		{
			SlXMLAttribute* const child = SlXML::AccessAttribute(games, game->m_pName, flags, 0);
			SlXML::AccessBool(child, "TopSpeedManagementEnabled", &game->m_topSpeedManagementEnabled, flags);
			SlXML::AccessF32(child, "MinDistance", &game->m_minDistance, flags, 0.0f, 5000.0f, 1.0f);
			SlXML::AccessF32(child, "MaxDistance", &game->m_maxDistance, flags, 0.0f, 5000.0f, 1.0f);
			SlXML::AccessF32(child, "LeadHuman_TopSpeedMul", &game->m_leadHumanTopSpeedMul, flags, 0.0f, 2.0f, 0.01f);
			SlXML::AccessF32(child, "LastHuman_TopSpeedMul", &game->m_lastHumanTopSpeedMul, flags, 0.0f, 2.0f, 0.01f);
		}
	}
}

// the XML callback of the slowdown setup file: the shared default setup
void RacerSlowdownService::SerialiseSetup(SlXMLAttribute* parent, unsigned int flags)
{
	defaultSetup.Serialise(parent, flags);
}

void RacerSlowdownService::OnMsg(Message*)
{
}

void RacerSlowdownService::Render()
{
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void RacerSlowdownService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}
