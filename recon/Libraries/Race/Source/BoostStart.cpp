#include "BoostStart.h"
#include "Libraries/Race/Source/BoostSetup.h"
#include "Libraries/Race/Source/BoostTypeSetup.h"
#include "ControlScheme.h"

#include "Libraries/Race/Source/GameManager.h"
#include "GameState_ShowCountdown.h"
#include "RaceDirector.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "User.h"

#include "GameEventTypeHashes.h"
#include "SuMTRand.h"
#include <math.h>
#include "GenHashTable_FruitMachineAwards.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "GameInfo.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/RaceHandlerObject.h"
#include "SlInput/Common/SlGamepad.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/BoostService.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// 0x00BD036C: the BoostSystemSetup that GameDatabase allocates (0x294 bytes) and frees
// 0x00B69578, the gameplay random number generator (xorshift 13/17/5)

namespace
{
	// Guessed: the names.
	enum
	{
		kRacerMode_AI = 7,
		kRacerMode_Remote = 8,
		kRacerMode_AIAlt = 9
	};

	const unsigned int kAbility_AutoStartBoost = FM_AUTOSTARTBOOST;
	const int kNumStages = 3;
	const int kFullBoostLevel = 3;

	const float kRevThreshold = 0.5f;
	const float kAltControlWindowScale = 3.0f;
	const float kAutoSlackMin = 0.05f;                      // the binary adds them as doubles (0x00AB43E8, 0x00AB4500)
	const float kAutoSlackMax = 0.25f;

	const char* const kSpinDashSticker = "Spin Dash";
}

void BoostStart::OnRevEngine()
{
	if (RaceHandler::GetCurrentStateID() != StateID_ShowCountdown)
	{
		return;
	}
	GameState_ShowCountdown* const countdown = static_cast<GameState_ShowCountdown*>(RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent);
	if (countdown != 0)
	{
		const float remaining = countdown->GetTotalTimeRemaining();
		BoostTypeDataStartLine* const setup = &g_pBoostSystemSetup->m_startLine;
		if (remaining < setup->m_startTimeThreshold)
		{
			return;
		}
		const BoostTriggerCondition* const windows = setup->m_triggers;
		for (int i = 0; i < kNumStages; ++i)
		{
			if (m_stageHit[i] != 0)
			{
				continue;
			}
			float scale = 1.0f;
			if (m_pRacer->m_pUser != 0 && m_pRacer->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
			{
				scale = kAltControlWindowScale;
			}
			if (fabsf(windows[i].m_triggerTimeRemaining - remaining) < windows[i].m_triggerThreshold * scale)
			{
				++m_numHits;
				m_stageHit[i] = 1;
				m_boostDuration = setup->GetBoostDuration(m_numHits);
				++m_boostLevel;
				if ((m_autoMask & kAuto_Local) != 0)
				{
					return;
				}
				m_pRacer->m_startBoostLevel = m_boostLevel;
				const int mode = m_pRacer->m_control;
				if (mode != kRacerMode_Remote && mode != kRacerMode_AIAlt)
				{
					m_pRacer->SendStartBoostLevel(m_boostLevel);
				}
				return;
			}
		}
	}
	++m_numFails;
	m_numHits = 0;
	m_boostLevel = 0;
	m_pRacer->TriggerBoostFailEffect();
	m_pRacer->m_startBoostLevel = 0;
	const int mode = m_pRacer->m_control;
	if (mode != kRacerMode_Remote && mode != kRacerMode_AIAlt)
	{
		m_pRacer->SendStartBoostLevel(-1);
	}
}

void BoostStart::OnExit()
{
	if (!(RaceHandler::m_pCurrentGame->m_allowBoostStart != 0 || RaceHandler::m_pCurrentGame->m_allowAutoBoostStart != 0) || m_pRacer == 0)
	{
		return;
	}
	m_pRacer->m_startBoostLevel = 0;
	if (m_pRacer == 0)
	{
		return;
	}
	int mode = m_pRacer->m_control;
	if (mode == kRacerMode_Remote || mode == kRacerMode_AIAlt)
	{
		return;
	}
	BoostTypeDataStartLine* const setup = &g_pBoostSystemSetup->m_startLine;
	if (m_boostLevel <= 0)
	{
		return;
	}
	const unsigned int level = setup->GetBoostLevel(m_boostLevel);
	m_pRacer->RequestBoost(BoostType_StartLine, level, m_boostDuration, 1, 1.0f);

	Racer* const racer = m_pRacer;
	mode = racer->m_control;
	if (mode == kRacerMode_AI || mode == kRacerMode_AIAlt || mode == kRacerMode_Remote)
	{
		return;
	}
	if (m_boostLevel != kFullBoostLevel || RaceHandler::m_pCurrentGame->m_allowAutoBoostStart != 0)
	{
		return;
	}
	int stickerCount = 1;
	const int vehicle = racer->m_driveMode;
	if (vehicle == ::eDriveMode_Plane)
	{
		stickerCount = 2;
	}
	else if (vehicle == ::eDriveMode_Boat)
	{
		stickerCount = 4;
	}
	::User* const user = racer->m_pUser;
	if (user != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(user, kSpinDashSticker, stickerCount, 1);
	}
}

void BoostStart::Update()
{
	Racer* const racer = m_pRacer;
	if (racer == 0 || !(RaceHandler::m_pCurrentGame->m_allowBoostStart != 0 || RaceHandler::m_pCurrentGame->m_allowAutoBoostStart != 0))
	{
		return;
	}
	const int mode = racer->m_control;
	if (mode != kRacerMode_AI && mode != kRacerMode_AIAlt && mode != kRacerMode_Remote)
	{
		if (m_bAutoBoost == 0)
		{
			// the accelerate input of the vehicle's control scheme (schemes: car, boat, plane)
			int scheme = 0;
			const int vehicle = racer->m_driveMode;
			if (vehicle == ::eDriveMode_Plane)
			{
				scheme = 2;
			}
			else if (vehicle == ::eDriveMode_Boat)
			{
				scheme = 1;
			}
			SlInputDevice* const pad = racer->GetGamepad();
			if (pad == 0)
			{
				return;
			}
			ControlSchemeList* const schemes = ControlSchemeList::GetPadSchemeList(static_cast<SlGamepad*>(pad), m_pRacer->m_pUser);
			float amount = schemes->m_schemes[scheme].GetInputAmount(
				::eControlFunction_Accelerate, pad, ::eControlButtonType_Down, 0);
			if (m_pRacer->m_pUser != 0 && m_pRacer->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad && RaceHandler::GetCurrentStateID() == StateID_ShowCountdown &&
				static_cast<GameState_ShowCountdown*>(RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent) != 0 && static_cast<GameState_ShowCountdown*>(RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent)->TakeRevRequest() != 0)
			{
				amount = 1.0f;
			}
			if (m_bRevHeld == 0 && amount > kRevThreshold)
			{
				m_bRevHeld = 1;
				OnRevEngine();
				return;
			}
			if (amount <= kRevThreshold)
			{
				m_bRevHeld = 0;
			}
			return;
		}
	}
	else if (m_bAutoBoost == 0)
	{
		return;
	}

	if (RaceHandler::GetCurrentStateID() != StateID_ShowCountdown || static_cast<GameState_ShowCountdown*>(RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent) == 0)
	{
		return;
	}
	const float remaining = static_cast<GameState_ShowCountdown*>(RaceHandler::m_pRaceHandler->m_stateMachine->m_pCurrent)->GetTotalTimeRemaining();
	const BoostTriggerCondition* const windows = g_pBoostSystemSetup->m_startLine.m_triggers;
	for (int i = 0; i < kNumStages; ++i)
	{
		if (m_stageHit[i] != 0)
		{
			continue;
		}
		const BoostTriggerCondition& window = windows[i];
		const float distance = fabsf(window.m_triggerTimeRemaining - remaining);
		if (((i == 0 && (m_autoMask & kAuto_HitStage0) != 0) ||
			 (i == 1 && (m_autoMask & kAuto_HitStage1) != 0) ||
			 (i == 2 && (m_autoMask & kAuto_HitStage2) != 0)) &&
			distance < static_cast<float>(window.m_triggerThreshold + m_autoSlack))
		{
			OnRevEngine();
			if ((m_autoMask & kAuto_StopAfterHit) != 0)
			{
				m_bAutoBoost = 0;
			}
			continue;
		}
		if (remaining < window.m_triggerTimeRemaining &&
			((i == 0 && (m_autoMask & kAuto_PassedStage0) != 0) ||
			 (i == 1 && (m_autoMask & kAuto_PassedStage1) != 0) ||
			 (i == 2 && (m_autoMask & kAuto_PassedStage2) != 0)))
		{
			OnRevEngine();
			return;
		}
	}
}

void BoostStart::DetermineAutoBoost()
{
	Racer* const racer = m_pRacer;
	unsigned int stage = 0;
	unsigned int autoBoost = 0;
	if (racer != 0)
	{
		if (RaceHandler::m_pCurrentGame->m_allowAutoBoostStart != 0 ||
			static_cast<unsigned int>(racer->m_pRacerStats->m_fruitItem) == kAbility_AutoStartBoost)
		{
			const int mode = racer->m_control;
			if (RaceHandler::m_pCurrentEvent->m_nameHash != HASH_Versus ||
				(mode != kRacerMode_AI && mode != kRacerMode_AIAlt && mode != kRacerMode_Remote))
			{
				m_autoMask = kAuto_Ability;
				m_autoSlack = 0.0f;
				racer->m_startBoostLevel = kFullBoostLevel;
				const int ownMode = m_pRacer->m_control;
				if (ownMode != kRacerMode_Remote && ownMode != kRacerMode_AIAlt)
				{
					m_pRacer->SendStartBoostLevel(kFullBoostLevel);
				}
				autoBoost = 1;
			}
		}
		else
		{
			const int mode = racer->m_control;
			if (mode != kRacerMode_AI && mode != kRacerMode_AIAlt && mode != kRacerMode_Remote)
			{
				m_autoMask = 0;
				autoBoost = static_cast<unsigned int>(racer->m_pRacerStats->m_fruitItem) == kAbility_AutoStartBoost;
				if (autoBoost != 0)
				{
					m_autoMask = kAuto_PassAll;
					m_autoSlack = 0.0f;
					m_bAutoBoost = autoBoost;
					return;
				}
			}
			else if ((mode == kRacerMode_AI || mode == kRacerMode_AIAlt) && racer->m_pRacerStats != 0)
			{
				const AIProfile_Opponent* const profile = RaceHandler::m_RaceDirector.GetOpponentProfileForRacer(racer->m_index);
				autoBoost = 0;
				m_autoMask = 0;
				if (profile == 0)
				{
					m_autoSlack = 0.0f;
					m_bAutoBoost = autoBoost;
					return;
				}
				const int skill = profile->m_startBoostLevel;
				if (skill > 0)
				{
					autoBoost = 1;
					if (RandGame.genrand_f32(0.0f, 1.0f) < profile->m_startBoostFailChance)
					{
						stage = RandGame.genrand_u32() % (skill + 1U);
					}
					if (skill == 1)
					{
						switch (RandGame.genrand_u32() & 7)
						{
						case 0: m_autoMask = kAuto_PassedStage0 | kAuto_PassedStage2 | kAuto_HitStage1; break;
						case 1: m_autoMask = kAuto_PassedStage2 | kAuto_HitStage0 | kAuto_HitStage1; break;
						case 2: m_autoMask = kAuto_PassedStage1 | kAuto_HitStage0; break;
						case 3: m_autoMask = kAuto_PassedStage1; break;
						case 4: m_autoMask = kAuto_PassedStage2; break;
						case 5: m_autoMask = kAuto_PassedStage2 | kAuto_HitStage1; break;
						case 6: m_autoMask = kAuto_PassedStage2 | kAuto_HitStage0; break;
						default: m_autoMask = kAuto_PassedStage0; break;
						}
					}
					else if (skill == 2)
					{
						const unsigned int pick = RandGame.genrand_u32() % 3;
						if (pick == 0)
						{
							m_autoMask = kAuto_PassedStage1 | kAuto_PassedStage2 | kAuto_HitStage0;
						}
						else if (pick == 1)
						{
							m_autoMask = kAuto_PassedStage0 | kAuto_PassedStage2;
						}
						else
						{
							m_autoMask = kAuto_PassedStage1 | kAuto_PassedStage2;
						}
					}
					else if (skill == 3)
					{
						m_autoMask = kAuto_PassAll;
					}
					if (static_cast<int>(stage) > 0)
					{
						if (stage == 1)
						{
							m_autoMask |= kAuto_HitStage0;
						}
						else if (stage == 2)
						{
							m_autoMask |= kAuto_HitStage1;
						}
						else if (stage == 3)
						{
							m_autoMask |= kAuto_HitStage2;
						}
						m_autoMask |= kAuto_StopAfterHit;
						// the threshold of window stage - 1, widened by 0.05 .. 0.25
						const BoostTriggerCondition& window = (g_pBoostSystemSetup->m_startLine.m_triggers)[stage - 1];
						m_autoSlack = RandGame.genrand_f32(static_cast<float>(window.m_triggerThreshold + static_cast<double>(kAutoSlackMin)),
							static_cast<float>(window.m_triggerThreshold + static_cast<double>(kAutoSlackMax)));
						m_bAutoBoost = autoBoost;
						return;
					}
				}
			}
		}
	}
	m_bAutoBoost = autoBoost;
}

BoostStart::BoostStart(Racer* racer)
{
	m_bRevHeld = 0;
	m_stageHit[0] = 0;
	m_stageHit[1] = 0;
	m_stageHit[2] = 0;
	m_boostDuration = 0.0f;
	m_boostLevel = 0;
	m_numFails = 0;
	m_numHits = 0;
	m_pRacer = racer;
	DetermineAutoBoost();
	m_unknown30 = -1.0f;
}

// the destructor has an empty body.
BoostStart::~BoostStart()
{
}
