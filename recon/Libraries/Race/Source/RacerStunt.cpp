#include "Racer.h"
#include "RacerStunt.h"
#include "GenHashTable_AnimationHashes.h"
#include "GenHashTable_AnnouncerHashes.h"
#include "GenHashTable_GameHashes.h"
#include "BoostSetup.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "User.h"
#include "CarRaceStats.h"
#include "World.h"
#include "Audio_Announcer.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "Libraries/Race/Source/RacingGame/SmsMsgParam.h"
#include "Libraries/Race/Source/RacingGame/RacerHandOfGod.h"
#include "GameConfig.h"
#include "GameDatabase.h"
#include "NetworkFEHelpers.h"
#include "BoostService.h"
#include "SlPhysics/Common/Shared/SlStuntDirection.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"

namespace SMS { class MsgParam; }

void RacerStunt::InitialiseService()
{
	m_enabled = 1;
	m_direction = eStuntDirection_None;
	m_inAir = 0;
	m_active = 1;
	m_stickReleased = 1;
	m_pending = 0;
	m_transformedStunt = 0;
	m_failShouted = 0;
}

void RacerStunt::Render()
{
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void RacerStunt::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

// The stunts of the current jump are counted by the racer.
int RacerStunt::GetNumStuntsThisJump()
{
	return m_pRacer->GetCurrentNumberOfStunts();
}

RacerStunt::RacerStunt()
{
	m_pRacer = 0;
	m_stepped = 0;
	m_inAir = 0;
	m_pending = 0;
	m_transformedStunt = 0;
	m_failShouted = 0;
	m_enabled = 1;
	m_direction = eStuntDirection_None;
	m_active = 1;
	m_stickReleased = 1;
}

RacerStunt::~RacerStunt()
{
}

void RacerStunt::OnFaliedStunt(unsigned int landed, unsigned int quiet)
{
	if (m_pending == 0)
	{
		return;
	}
	if (landed == 0)
	{
		if (m_failShouted == 0)
		{
			Racer* const racer = m_pRacer;
			if (racer->IsHumanControlled())
			{
				m_failShouted = 1;
				if (RaceHandler::GetIsFinished(racer->m_index) == 0)
				{
					Announcer::PlayAnnouncerShout(HASH_HUD_StuntFailed, 0, 0, 2000);
				}
			}
		}
		m_pRacer->m_hitState = Racer::kHitState_Weapon;
		SlowdownSeverity light;
		light.m_value = SlowdownSeverity::kSeverity_Light;
		m_pRacer->StartRacerSlowDown(light, 0, SlowdownOriginator_None);
	}
	if (quiet == 0)
	{
		GenHashTable_AnimationHashes reaction;
		reaction = HASH_React_FailedStunt;
		m_pRacer->RequestRacerReaction(reaction, 0.0f, 1);
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 70, 550, 128, 2000);
		}
	}
	m_pending = 0;
	m_active = 0;
	m_transformedStunt = 0;
}

void RacerStunt::OnSuccessfulStunt()
{
	const unsigned int stunts = static_cast<unsigned int>(m_pRacer->GetCurrentNumberOfStunts());
	if (stunts > 0)
	{
		if (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote && m_pRacer->m_pUser != 0 &&
			static_cast<unsigned char>(m_pRacer->m_pUser->m_tutorialShown) == TUTORIAL_STUNTS_LAND)
		{
			m_pRacer->m_pUser->SetTutorialState(TUTORIAL_STUNTS_LAND, 1);
		}
		const unsigned int* const directions = m_pRacer->GetStuntsCompletedArray();
		unsigned int level;
		if (stunts <= 1)
		{
			level = g_pBoostSystemSetup->m_stunts.m_single;
		}
		else if (stunts == 2)
		{
			level = g_pBoostSystemSetup->m_stunts.m_double;
		}
		else
		{
			level = g_pBoostSystemSetup->m_stunts.m_triple;
		}
		if (stunts >= 3)
		{
			const unsigned int used = (directions[3] != 0) + (directions[2] != 0) + (directions[1] != 0) + (directions[0] != 0);
			if (used >= 3)
			{
				level = g_pBoostSystemSetup->m_stunts.m_tripleUnique;
			}
		}
		m_pRacer->RequestBoost(BoostType_Stunt, level, -1.0f, 1, 1.0f);
		if (stunts <= 2)
		{
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_SuccessfulStunt_Lvl_2), 0.0f, 1);
		}
		else
		{
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_SuccessfulStunt_Lvl_3), 0.0f, 1);
		}
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 71, 550, 128, 2000);
		}
		const SMS::MsgParam message[5] = { SMS::MsgParam(stunts), SMS::MsgParam(static_cast<unsigned int>(directions[0])), SMS::MsgParam(static_cast<unsigned int>(directions[1])),
										  SMS::MsgParam(static_cast<unsigned int>(directions[2])), SMS::MsgParam(static_cast<unsigned int>(directions[3])) };
		if (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote)
		{
			m_pRacer->HandleScoringMessage(HASH_Score_Stunt, message, 5);
		}
		if (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI &&
			m_pRacer->m_control != EControlType_Remote && stunts >= 4 && m_pRacer->m_pUser != 0 && directions[0] != 0 &&
			directions[1] != 0 && directions[2] != 0 && directions[3] != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Virtua Trickster", 1, 0);
		}
	}
	RacerStats* const stats = m_pRacer->m_pRacerStats;
	stats->m_stunts += stunts;
	if (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote && Network_IsNetworkGame() &&
		stats->m_stunts > static_cast<unsigned int>(GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Super Paralooper")) &&
		RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Super Paralooper", 1, 0);
	}
	m_pending = 0;
}

// the stunt in progress fails, as OnFaliedStunt.
void RacerStunt::InvalidateStunt(unsigned int landed, unsigned int quiet)
{
	OnFaliedStunt(landed, quiet);
}

// the configuration's event
static const EventInfo* CurrentEvent()
{
	return g_GameConfig.m_pEvent;
}

// Not in the original: a physics step (Racer_StepServices)
void RacerStunt::StepService(float)
{
	if (m_pRacer == 0)
	{
		return;
	}
	m_stepped = 1;
	++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_Stunt];
	AdvanceStunt();
}

void RacerStunt::UpdateService(float)
{
	if (m_stepped != 0)
	{
		m_stepped = 0;
		return;
	}
	if (m_pRacer != 0)
	{
		++SeTickRate::g_statServiceTicks[SeTickRate::kStepService_Stunt];
	}
	AdvanceStunt();
}

// the original's UpdateService
void RacerStunt::AdvanceStunt()
{
	Racer* const racer = m_pRacer;
	if (racer == 0 || (CurrentEvent() != 0 && CurrentEvent()->m_nameHash == HASH_ApprovalsViewer) || m_enabled == 0)
	{
		return;
	}
	if ((racer->m_statusController.m_activeStatusMask & status_AllStar) != 0 &&
		racer->GetAllStarDriveMode() != eDriveMode_Plane)
	{
		return;
	}
	const unsigned int inAir = RacerHandOfGod::TestSurfaceVehicleInAir(*m_pRacer);
	if (inAir == 0)
	{
		if (m_inAir != 0)
		{
			if (m_pending != 0)
			{
				// not in the original: the self test counts the AI's (SeTickRate::g_statAIStunts)
				const int control = m_pRacer->m_control;
				const bool ai = control == EControlType_AI || control == EControlType_RemoteAI;
				if (m_pRacer->GetIsPerformingStunt() == 0)
				{
					SeTickRate::g_statAIStunts[9] += ai ? 1 : 0;
					OnSuccessfulStunt();
				}
				else
				{
					SeTickRate::g_statAIStunts[8] += ai ? 1 : 0;
					OnFaliedStunt(0, 0);
				}
			}
			m_pRacer->ResetNumberOfStunts();
		}
	}
	else
	{
		if (m_inAir == 0)
		{
			m_pRacer->ResetNumberOfStunts();
			m_failShouted = 0;
		}
		if (m_stickReleased != 0 && m_active != 0 && m_direction != eStuntDirection_None)
		{
			if (m_pRacer->GetCanTriggerStunt() == 0)
			{
				m_pRacer->TriggerBoostFailEffect();
				m_active = 0;
				OnFaliedStunt(1, 0);
			}
			else
			{
				Racer* const performer = m_pRacer;
				m_pending = 1;
				if ((performer->m_control == EControlType_AI || performer->m_control == EControlType_RemoteAI) &&
					m_direction >= 0 && m_direction < 4)
				{
					++SeTickRate::g_statAIStunts[4 + m_direction];
				}
				if (performer->IsLocallyControlled() != 0)
				{
					performer->SendPerformStuntMessage(m_direction);
				}
				// not in the original: the stunt test times it (SART_STUNTTEST)
				RaceHandler_StuntTestStarted(performer);
				m_stickReleased = 0;
				m_transformedStunt = m_pRacer->GetTransformState() == 3;
			}
		}
	}
	if (m_pRacer->GetIsPerformingStunt() == 0)
	{
		m_active = 1;
	}
	if (m_direction == eStuntDirection_None)
	{
		m_stickReleased = 1;
	}
	m_inAir = inAir;
}
