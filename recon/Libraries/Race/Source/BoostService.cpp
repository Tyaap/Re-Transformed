#include "AllStarSetup.h"
#include "BoostService.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "World.h"
#include "GenHashTable_FruitMachineAwardHashes.h"
#include "BoostSetup.h"
#include "CarRaceStats.h"
#include "GameDatabase.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

namespace
{
	const int kRecordCount = 10;

	const unsigned int kFlag_StartSound = 0x100;
	const unsigned int kFlag_Rumble = 0xFFFFFDFF;
	const unsigned int kFlag_Audience = 0x23;

	float kSoundTimerReset = 3.0f;  // 0x00B8E468

	const unsigned int kAudienceVolume = 128;

	const unsigned int kType_StartBoost = 8;
	const unsigned int kMinLevel = 1;
	const unsigned int kMaxLevel = 6;
}

BoostSystemSetup* g_pBoostSystemSetup;  // 0x00BD036C

void BoatControls::SetBoost(float amount)
{
	if (amount < 0.0f)
	{
		m_boostActive = 0.0f;
	}
	else
	{
		m_boostActive = amount > 1.0f ? 1.0f : amount;
	}
}

void CarControls::SetBoost(float amount)
{
	if (amount < 0.0f)
	{
		m_boost = 0.0f;
	}
	else
	{
		m_boost = amount > 1.0f ? 1.0f : amount;
	}
}

// The boost amount UpdateBoostSetup blends for a plane or a boat,
// kept within 0 .. 1.
void PlaneControls::SetBoost(float amount)
{
	if (amount < 0.0f)
	{
		m_boostActive = 0.0f;
	}
	else
	{
		m_boostActive = amount > 1.0f ? 1.0f : amount;
	}
}

void BoostService::Reset()
{
	for (int i = 0; i < kRecordCount; ++i)
	{
		m_records[i].m_started = 0;
		m_records[i].m_time = 0.0f;
		m_records[i].m_level = 0;
		m_records[i].m_scale = 1.0f;
		m_records[i].m_cameraEffects = 1;
	}

	m_boostLevel = 0;
	m_boostFlags = 0;
	m_soundTimer = 0.0f;
	m_played = 0;
	m_strength = 0.0f;
	m_boostTime = 0.0f;
	m_stepChanges = 0;  // not in the original
}

void BoostService::InitialiseService()
{
	BoostService::Reset();
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void BoostService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

float BoostService::GetBoostTimeRemaining() const
{
	if (m_pRacer == 0)
	{
		return 0.0f;
	}
	float longest = 0.0f;
	for (int i = 0; i < kRecordCount; ++i)
	{
		const float time = m_records[i].m_time;
		if (0.0f < time && longest < time)
		{
			longest = time;
		}
	}
	return longest;
}

void BoostService::ResetBoostOfType(BoostType type)
{
	bool changed = false;

	for (int i = 0; i < kRecordCount; ++i)
	{
		BoostRecord& record = m_records[i];
		if (record.m_type == static_cast<unsigned int>(type))
		{
			record.m_started = 0;
			record.m_time = 0.0f;
			record.m_level = 0;
			record.m_scale = 1.0f;
			record.m_cameraEffects = 1;
			changed = true;
		}
	}

	if (changed)
	{
		UpdateService(0.0f);
	}
}

BoostService::BoostService()
{
	m_pRacer = 0;
	m_stepChanges = 0;
	Reset();
}

BoostService::~BoostService()
{
}

void BoostService::RequestBoost(BoostType type, unsigned int level, float time, unsigned int cameraEffects, float scale)
{
	BoostSystemSetup* const setup = g_pBoostSystemSetup;
	Racer* const racer = m_pRacer;
	if ((racer->m_statusController.m_activeStatusMask & status_AllStar) != 0 && AllStar::AllStarSetup::m_defaultSetup.m_useBoost == 0)
	{
		return;
	}
	float bonus = 1.0f;
	const int state = racer->m_control;
	if (state != EControlType_AI && state != EControlType_RemoteAI && state != EControlType_Remote)
	{
		// the character bonus on the boost time of some boost types
		const FruitMachineAwardInfo* const awards = GameDatabase::m_pFruitMachineAwardsInfo;
		switch (racer->m_pRacerStats->m_fruitItem)
		{
		case FM_SUPERBOOSTER:
			bonus = type == 2 ? awards[16].m_value : 1.0f;
			break;
		case static_cast<int>(FM_BOOSTER):
			bonus = type == 2 ? awards[15].m_value : 1.0f;
			break;
		case static_cast<int>(FM_SUPERSTUNTBOOSTER):
			bonus = type == 5 ? awards[24].m_value : 1.0f;
			break;
		case FM_STUNTBOOSTER:
			bonus = type == 5 ? awards[23].m_value : 1.0f;
			break;
		default:
			bonus = 1.0f;
			break;
		}
	}
	if (level == 0xFFFFFFFF)
	{
		level = static_cast<unsigned int>(setup->GetDefaultLevel(type));
	}
	if (level == 0)
	{
		return;
	}
	if (static_cast<int>(level) < static_cast<int>(kMinLevel))
	{
		level = kMinLevel;
	}
	else if (static_cast<int>(kMaxLevel) < static_cast<int>(level))
	{
		level = kMaxLevel;
	}
	BoostRecord* record = 0;
	for (unsigned int i = 0; i < kRecordCount && record == 0; ++i)
	{
		if (m_records[i].m_level == 0)
		{
			record = &m_records[i];
		}
	}
	if (record == 0)
	{
		return;
	}
	record->m_cameraEffects = 1;
	record->m_time = 0.0f;
	record->m_level = 0;
	record->m_started = 0;
	record->m_scale = 1.0f;
	const float* const levelTime = (setup->m_numLevels < level || level == 0)
		? 0
		: &setup->m_levels[level - 1].m_duration;
	record->m_level = level;
	record->m_type = static_cast<unsigned int>(type);
	record->m_time = levelTime != 0 ? *levelTime * bonus : 0.0f;  // not in the original: the test, for a level the data lacks
	record->m_scale = scale;
	record->m_cameraEffects = (cameraEffects != 0 && setup->GetUseCameraEffects(type) != 0) ? 1u : 0u;
	if (record->m_cameraEffects != 0 && (m_pRacer->m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		record->m_cameraEffects = AllStar::AllStarSetup::m_defaultSetup.m_useBoostCameraEffects;
	}
	const float overrideTime = setup->GetTimeOverride(static_cast<BoostType>(record->m_type));
	if (0.0f < overrideTime)
	{
		record->m_time = overrideTime;
	}
	if (0.0f < time)
	{
		record->m_time = time;
	}
}

void BoostService::UpdateBoostSetup()
{
	if (m_pRacer == 0)
	{
		return;
	}
	float topSpeedMul = 1.0f;
	float force = 1.0f;
	float drag = 1.0f;
	float grip = 1.0f;
	static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->m_boost = 0.0f;
	static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->m_boostActive = 0.0f;
	static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.m_boostActive = 0.0f;

	const BoostSystemSetup* const setup = g_pBoostSystemSetup;
	const unsigned int count = setup->m_numLevels;
	float level = static_cast<float>(count);
	if (m_strength < level)
	{
		level = m_strength;
	}
	if (level > 0.0f)
	{
		const float whole = floor(level);
		const unsigned int low = static_cast<unsigned int>(whole) < count ? static_cast<unsigned int>(whole) : count;
		const unsigned int high = static_cast<unsigned int>(ceilf(level)) < setup->m_numLevels ? static_cast<unsigned int>(ceilf(level)) : setup->m_numLevels;
		const float t = level - static_cast<float>(low);
		const float a = 1.0f - t;
		const BoostLevelSetup& from = low != 0 ? *(low <= setup->m_numLevels && low != 0 ? &setup->m_levels[low - 1] : 0) : setup->m_levels[6];
		const BoostLevelSetup& to = *(high <= setup->m_numLevels && high != 0 ? &setup->m_levels[high - 1] : 0);
		switch (m_pRacer->m_driveMode)
		{
		case eDriveMode_Car:
			static_cast<CarPhysics*>(m_pRacer->m_models[eVehicleType_Car].m_pBody)->m_pControls->SetBoost(1.0f);
			topSpeedMul = from.m_carTopSpeedMul * a + to.m_carTopSpeedMul * t;
			force = from.m_carTorque * a + to.m_carTorque * t;
			drag = from.m_carDrag * a + to.m_carDrag * t;
			grip = from.m_carGrip * a + to.m_carGrip * t;
			break;
		case eDriveMode_Plane:
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_controls.SetBoost(1.0f);
			topSpeedMul = from.m_planeTopSpeedMul * a + to.m_planeTopSpeedMul * t;
			static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_setup.m_main.m_boostMultiplier = from.m_planeForce * a + to.m_planeForce * t;
			break;
		case eDriveMode_Boat:
			static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetBoost(1.0f);
			topSpeedMul = from.m_boatTopSpeedMul * a + to.m_boatTopSpeedMul * t;
			force = from.m_boatPropForce * a + to.m_boatPropForce * t;
			drag = from.m_boatDrag * a + to.m_boatDrag * t;
			break;
		}
	}

	m_pRacer->m_boostLevelsAbove = topSpeedMul < 1.0f ? 1.0f : topSpeedMul;
	m_pRacer->m_boostTuning[1] = grip < 1.0f ? 1.0f : grip;
	m_pRacer->m_boostTuning[2] = force < 1.0f ? 1.0f : force;
	m_pRacer->m_boostTuning[3] = drag > 1.0f ? 1.0f : drag;
	m_pRacer->m_boostTuning[4] = force > 1.0f ? force : 1.0f;
	m_pRacer->m_boostTuning[5] = drag < 1.0f ? drag : 1.0f;
}

void BoostService::PlayBoostEffects()
{
	if (m_pRacer == 0)
	{
		return;
	}

	if ((m_boostFlags & kFlag_StartSound) != 0)
	{
		RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(kPlay_Extra_1, kWPN_BLAST, m_pRacer, 0, 0);
	}

	const int state = m_pRacer->m_control;
	if (state == EControlType_AI || state == EControlType_RemoteAI || state == EControlType_Remote)
	{
		return;
	}

	if (m_soundTimer <= 0.0f)
	{
		RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(kPlay_Appear, kWPN_BOOST, m_pRacer, 0, 0);
		m_soundTimer = kSoundTimerReset;
	}
	else
	{
		RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(kPlay_PerformAction, kWPN_BOOST, m_pRacer, 0, 0);
	}

	const unsigned int level = m_boostLevel;
	const bool rumble = (m_boostFlags & kFlag_Rumble) != 0;
	m_played = 1;

	if (level == 0)
	{
		return;
	}

	switch (level)
	{
	case 1:
		if (rumble)
		{
			m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_1, 0);
			m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_1_FallOff, 0);
		}
		break;
	case 2:
		if (rumble)
		{
			m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_2, 0);
			m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_2_FallOff, 0);
		}
		if ((m_boostFlags & kFlag_Audience) != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_ScoringSystemL2, kAudienceVolume, 0xFFFFFFFF, false);
		}
		break;
	default:
		if (rumble)
		{
			m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_3, 0);
			m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_3_FallOff, 0);
		}
		if ((m_boostFlags & kFlag_Audience) != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_ScoringSystemL3, kAudienceVolume, 0xFFFFFFFF, false);
		}
		break;
	}
}

// The original's UpdateService, its sounds apart (PlayChangeSounds): the boosts counted down, the level worked out and
// the vehicle's boost setup set. The original played the sounds of a change before setting the setup; neither reads
// what the other writes.
unsigned int BoostService::AdvanceRecords(float dt)
{
	const BoostSystemSetup* const setup = g_pBoostSystemSetup;
	bool started = false;
	unsigned int oldLevel = m_boostLevel;
	if (setup->m_numLevels <= oldLevel)
	{
		oldLevel = setup->m_numLevels;
	}
	float scales = 0.0f;
	float best = 0.0f;
	int running = 0;
	unsigned int highest = 0;
	const BoostRecord* bestRecord = 0;
	m_boostFlags = 0;
	for (int i = 0; i < kRecordCount; ++i)
	{
		BoostRecord& record = m_records[i];
		if (!(record.m_time > 0.0f))
		{
			continue;
		}
		if (record.m_started == 0)
		{
			m_boostTime = 0.0f;
			record.m_started = 1;
			if (started || record.m_cameraEffects != 0)
			{
				started = true;
			}
		}
		record.m_time = record.m_time - dt;
		if (record.m_time > 0.0f)
		{
			++running;
			if (highest < record.m_level)
			{
				highest = record.m_level;
			}
			scales = scales + record.m_scale;
			const float weighted = static_cast<float>(record.m_level) * record.m_scale;
			if (best < weighted)
			{
				best = weighted;
				bestRecord = &record;
			}
			m_boostFlags |= 1u << (record.m_type & 0x1F);
		}
		else
		{
			record.m_time = 0.0f;
			record.m_cameraEffects = 1;
			record.m_started = 0;
			record.m_scale = 1.0f;
			record.m_level = 0;
		}
	}
	float strength = 0.0f;
	if (bestRecord != 0)
	{
		strength = static_cast<float>(bestRecord->m_level) * bestRecord->m_scale + (scales - bestRecord->m_scale);
	}
	m_strength = strength;
	const int extra = running == 0 ? 0 : running - 1;
	m_boostLevel = static_cast<unsigned int>(extra) + highest;
	if (static_cast<unsigned int>(extra) + highest != 0 && setup->m_overrideLevel != 0)
	{
		m_boostLevel = setup->m_overrideLevel;
	}
	if (started)
	{
		const GameCamera* const camera = m_pRacer->m_pGameCamera;
		camera->m_pCameras[camera->m_type]->m_pSubject->m_boostLevel = m_boostLevel;
	}
	m_boostTime = dt + m_boostTime;
	unsigned int newLevel = setup->m_numLevels;
	if (m_boostLevel < newLevel)
	{
		newLevel = m_boostLevel;
	}
	UpdateBoostSetup();
	if (oldLevel < newLevel)
	{
		return kChange_Rose;
	}
	if (newLevel < oldLevel && newLevel == 0 && (m_boostFlags & (1u << kType_StartBoost)) == 0)
	{
		return kChange_Ended;
	}
	return 0;
}

// the boost sounds and rumble of the changes AdvanceRecords made (a rise first: the original's update saw one change)
void BoostService::PlayChangeSounds(unsigned int changes)
{
	if ((changes & kChange_Rose) != 0)
	{
		PlayBoostEffects();
		return;
	}
	if ((changes & kChange_Ended) != 0 && m_played != 0)
	{
		RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(kPlay_FadeAway, kWPN_BOOST, m_pRacer, 0, 1);
		m_played = 0;
	}
}

// Not in the original: a physics step (Racer_StepServices). The boosts run out, and a boost asked for in the 60 Hz
// update starts, at a step; the boost's own controls and tuning are set then (UpdateBoostSetup), the vehicle setup at
// the next 60 Hz update's Racer::UpdateVehicleSetups, as the original.
void BoostService::StepService(float dt)
{
	if (m_pRacer == 0)
	{
		return;
	}
	m_stepChanges |= kChange_Stepped | AdvanceRecords(dt);
	++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_Boost];
}

void BoostService::UpdateService(float dt)
{
	if (m_pRacer == 0)
	{
		return;
	}
	if (m_soundTimer > 0.0f)
	{
		m_soundTimer = m_soundTimer - dt;
	}
	unsigned int changes;
	if ((m_stepChanges & kChange_Stepped) != 0)
	{
		// the physics steps since the last update advanced the boosts (StepService)
		changes = m_stepChanges;
		m_stepChanges = 0;
	}
	else
	{
		changes = AdvanceRecords(dt);
		++SeTickRate::g_statServiceTicks[SeTickRate::kStepService_Boost];
	}
	PlayChangeSounds(changes);
}
