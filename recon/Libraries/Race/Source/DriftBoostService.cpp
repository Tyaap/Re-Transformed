// GetRequiredDriftTime scales the drift time needed for the next boost level by a factor from
// the fruit machine awards table when the racer has a particular award (the id in the
// award record the racer points to, -1 for none) in the vehicle mode that award belongs to.
// Identifiers that are not from the matched symbols are
// descriptive guesses: ::ServiceHash_BOOSTSERVICE, kRacer_*, kAward_* (the award ids are the values the code
// compares with; their names are not known), kAwardEntry_* (the awards table entries of the factors)
// and the locals. The stickers
// string "Sonic Drift" is the one passed.
#include "AllStarSetup.h"
#include "BoostService.h"
#include "DriftBoostService.h"

#include "GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "ServiceList.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/RacingGame/SmsMsgParam.h"
#include "GenHashTable_FruitMachineAwards.h"
#include "Libraries/Race/Source/BoostSetup.h"
#include "Libraries/Race/Source/BoostTypeSetup.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "RacerParams.h"
#include "User.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "World.h"
#include "AudioGameSyncs.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// the awards table entries whose values scale the drift time
	// Guessed: the names.
	enum
	{
		kAwardEntry_AIRDRIFTER = 21,
		kAwardEntry_BOATDRIFTER = 19,
		kAwardEntry_LANDDRIFTER = 17,
		kAwardEntry_SUPERAIRDRIFTER = 22,
		kAwardEntry_SUPERBOATDRIFTER = 20,
		kAwardEntry_SUPERLANDDRIFTER = 18
	};
}

// Clears the drift (level, drifting) and its two timers; the slowdown service calls it when a
// weapon hit ends a drift.
void DriftBoostService::Reset()
{
	m_driftTime = 0.0f;
	m_drifting = 0;
	m_chainTimer = 0.0f;
	m_driftState = 0;
}

// no racer, no drift
DriftBoostService::DriftBoostService()
	: m_pRacer(0),
	m_driftState(0),
	m_driftTime(0.0f),
	m_chainTimer(0.0f),
	m_cooldown(0.0f),
	m_boostCount(0),
	m_drifting(0)
{
}

DriftBoostService::~DriftBoostService()
{
}

void DriftBoostService::InitialiseService()
{
	m_sonicDriftAwarded = 0;
	m_tornadoAwarded = 0;
	const int criteria = GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Sonic Drift");
	m_drifting = 0;
	m_driftTime = 0.0f;
	m_driftState = 0;
	m_chainTimer = 0.0f;
	m_sonicDriftCriteria = criteria;
}

float DriftBoostService::GetRequiredDriftTime(float time)
{
	Racer* const racer = m_pRacer;
	const int control = racer->m_control;

	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		const int award = racer->m_pRacerStats->m_fruitItem;
		if (award != -1)
		{
			const int mode = racer->m_driveMode;

			if (award == FM_AIRDRIFTER)
			{
				if (mode == ::eDriveMode_Plane)
				{
					return GameDatabase::m_pFruitMachineAwardsInfo[kAwardEntry_AIRDRIFTER].m_value * time;
				}
			}
			else if (award == FM_BOATDRIFTER)
			{
				if (mode == ::eDriveMode_Boat)
				{
					return GameDatabase::m_pFruitMachineAwardsInfo[kAwardEntry_BOATDRIFTER].m_value * time;
				}
			}
			else if (award == FM_LANDDRIFTER)
			{
				if (mode == ::eDriveMode_Car)
				{
					return GameDatabase::m_pFruitMachineAwardsInfo[kAwardEntry_LANDDRIFTER].m_value * time;
				}
			}
			else if (award == FM_SUPERAIRDRIFTER)
			{
				if (mode == ::eDriveMode_Plane)
				{
					return GameDatabase::m_pFruitMachineAwardsInfo[kAwardEntry_SUPERAIRDRIFTER].m_value * time;
				}
			}
			else if (award == FM_SUPERBOATDRIFTER)
			{
				if (mode == ::eDriveMode_Boat)
				{
					return GameDatabase::m_pFruitMachineAwardsInfo[kAwardEntry_SUPERBOATDRIFTER].m_value * time;
				}
			}
			else if (award == FM_SUPERLANDDRIFTER)
			{
				if (mode == ::eDriveMode_Car)
				{
					return GameDatabase::m_pFruitMachineAwardsInfo[kAwardEntry_SUPERLANDDRIFTER].m_value * time;
				}
			}
		}
	}
	return time;
}

void DriftBoostService::UpdateService(float dt)
{
	if (m_pRacer == 0)
	{
		return;
	}
	if (m_cooldown > 0.0f)
	{
		const float cooldown = m_cooldown - dt;
		m_cooldown = cooldown;
		if (cooldown < 0.0f)
		{
			m_cooldown = 0.0f;
		}
	}
	const unsigned int previousLevel = m_driftState;
	const BoostSystemSetup* const setup = g_pBoostSystemSetup;
	const RacerParams* const params = GameDatabase::m_pRacerParams;
	int holding = m_pRacer->IsHoldingDrift();
	if ((m_pRacer->m_statusController.m_activeStatusMask & ::status_AllStar) != 0 &&
		AllStar::AllStarSetup::m_defaultSetup.m_useBoost == 0)
	{
		holding = 0;
	}
	else if (holding != 0)
	{
		const VehicleModel* const model = m_pRacer->GetVehicleModel(static_cast<::eVehicleTypes>(m_pRacer->GetVehicleModelType()));
		if (model != 0)
		{
			const RacerCollisionListener* const listener = model->m_pListener;
			if (listener != 0 && listener->m_vehicleHit == RacerCollisionListener::kHit_Surface)
			{
				bool hit = true;
				if (1 <= static_cast<int>(listener->m_shuntSeverity) && listener->m_impactAngle <= params->m_collision.m_impactAngleForceOutOfDrift)
				{
					holding = 0;
					m_driftState = 0;
					m_pRacer->ForceEndDrift();
				}
				else if (1 <= static_cast<int>(listener->m_shuntSeverity) || listener->m_contactTime >= params->m_collision.m_scrapeTimeLoseDrift)
				{
					holding = 0;
					m_driftState = 0;
					m_pRacer->ResetDriftCounterSteer();
				}
				else
				{
					hit = false;
				}
				if (hit)
				{
					if (m_cooldown == 0.0f)
					{
						m_pRacer->TriggerBoostFailEffect();
					}
					m_cooldown = setup->m_drift.m_afterBoostDriftBoostWaitTime;
				}
			}
		}
	}
	const float driftTime = m_pRacer->GetTotalDriftTime();
	const int control = m_pRacer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI)
	{
		if (driftTime > 0.0f && RaceHandler::m_eRaceType != ::eRaceType_Arena)
		{
			::User* const user = m_pRacer->m_pUser;
			if (user != 0)
			{
				const char shown = user->m_tutorialShown;
				user->m_unknownAC4 = 0;
				if (shown == 2)
				{
					user->SetTutorialState(TUTORIAL_DRIFTING, 1);
				}
			}
		}
		if (m_sonicDriftAwarded == 0 && driftTime > static_cast<float>(m_sonicDriftCriteria))
		{
			const RacerInfo* const info = m_pRacer->m_pRacerInfo;
			if (info != 0 && info->m_hash == Hash("sonic") && m_pRacer->m_pUser != 0 &&
				!RaceHandler::GetIsFinished(m_pRacer->m_index))
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Sonic Drift", 1, 0);
				m_sonicDriftAwarded = 1;
			}
		}
	}
	if (!(0.0f < driftTime) || holding != 0)
	{
		m_chainTimer = setup->m_drift.m_driftChainTimer;
	}
	else
	{
		m_chainTimer = m_chainTimer - dt;
	}
	if ((0.0f <= m_chainTimer && m_chainTimer < setup->m_drift.m_driftChainTimer) || holding != 0)
	{
		Racer* const racer = m_pRacer;
		if (racer->m_pUser != 0)
		{
			const int position = racer->m_pRacerStats->m_position;
			if (m_drifting == 0)
			{
				m_driftStartPosition = position;
				SMS::MsgParam direction(racer->GetDriftDirection());
				m_pRacer->HandleScoringMessage(HASH_Score_StartDrift, &direction, 1);
			}
			else if (RaceHandler::m_eRaceType == ::eRaceType_Race &&
				GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Battle Outrunner") <= m_driftStartPosition - position)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Battle Outrunner", 1, 0);
			}
		}
		m_drifting = 1;
		if (m_cooldown <= 0.0f)
		{
			float time = 0.0f;
			if (holding != 0)
			{
				time = m_driftTime + dt;
			}
			else if (m_driftState != 0)
			{
				time = setup->m_drift.m_levels[m_driftState - 1].m_startTime;
			}
			const unsigned int level = m_driftState;
			m_driftTime = time;
			if (level < kNumDriftLevels && m_driftTime >= GetRequiredDriftTime(setup->m_drift.m_levels[level].m_startTime))
			{
				switch (level)
				{
				case 0:
					m_pRacer->HandleScoringMessage(HASH_Score_TechnicalDrift1, 0, 1);
					break;
				case 1:
					m_pRacer->HandleScoringMessage(HASH_Score_TechnicalDrift2, 0, 1);
					break;
				case 2:
					m_pRacer->HandleScoringMessage(HASH_Score_TechnicalDrift3, 0, 1);
					break;
				}
				Racer* const human = m_pRacer;
				if (human->IsHumanControlled() && m_driftState < kNumDriftLevels)
				{
					RaceHandler::m_pWorld->m_pAudioManager->SetSwitchOnRacer(AudioGameSyncs::GetGameSync(AudioSwitch_Boost_Level),
						AudioGameSyncs::GetGameSync(AudioSwitch_level_1) + m_driftState, human, 0, 1);
					RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Extra_1, ::kWPN_BOOST, m_pRacer, 0, 1);
					m_pRacer->PostRumbleEvent(::kPlay_Rumble_Short_Med, 0);
				}
				Racer* const player = m_pRacer;
				if (player->IsPlayerRacer() != 0 && player->m_pUser != 0 && m_tornadoAwarded == 0 && m_driftState == 2 &&
					player->m_driveMode == ::eDriveMode_Plane && !RaceHandler::GetIsFinished(player->m_index))
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Tornado", 1, 0);
					m_tornadoAwarded = 1;
				}
				++m_driftState;
			}
		}
		return;
	}
	if (m_drifting != 0)
	{
		m_cooldown = setup->m_drift.m_afterBoostDriftBoostWaitTime;
		m_drifting = 0;
		m_pRacer->HandleScoringMessage(HASH_Score_DriftEnd, 0, 1);
	}
	if (previousLevel != 0 && (m_driftState == 0 || m_pRacer->GetFailedDriftBoost() != 0))
	{
		m_pRacer->TriggerBoostFailEffect();
	}
	else if (m_driftState != 0 && static_cast<unsigned int>(m_driftState) <= kNumDriftLevels)
	{
		Racer* const player = m_pRacer;
		if (player->IsPlayerRacer() != 0 && player->m_pUser != 0)
		{
			if (Network_IsNetworkGame() && !RaceHandler::GetIsFinished(m_pRacer->m_index))
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Legend Of The Streets", 1, 0);
			}
			::User* const user = m_pRacer->m_pUser;
			if (user->m_tutorialShown == TUTORIAL_DRIFT_BOOST_1)
			{
				user->SetTutorialState(TUTORIAL_DRIFT_BOOST_1, 1);
			}
		}
		float scale = 1.0f;
		if (m_driftState == 1)
		{
			scale = 1.0f - SlUnitRatio(m_pRacer->GetLastDriftCountersteerRatio(), setup->m_drift.m_countersteerRatioFullBoost,
				setup->m_drift.m_countersteerRatioNoBoost);
			++m_boostCount;
		}
		m_pRacer->RequestBoost(BoostType_Drift, setup->m_drift.m_levels[m_driftState - 1].m_boostLevel, -1.0f, 1, scale);
	}
	m_driftTime = 0.0f;
	m_chainTimer = 0.0f;
	m_drifting = 0;
	m_driftState = 0;
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void DriftBoostService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}
