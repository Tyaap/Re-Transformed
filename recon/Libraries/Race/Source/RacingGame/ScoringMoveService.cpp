#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CameoObjectManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Message.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Knockout.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionListener.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "RacerTransformService.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "ScoringMove.h"
#include "ScoringMoveService.h"
#include "Libraries/Race/Source/ScoringMoveSetup.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/StatusEffect.h"

#include "Libraries/Race/Source/User.h"
#include "WarningIndicatorService.h"
#include "WeaponLaunchProperties.h"
#include "WeaponObject.h"
#include "WeaponObject_Mine.h"
#include "WeaponObject_Rocket.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "RacePosition.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SmsMsgParam.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "WeaponType.h"
#include <float.h>
#include <math.h>
#include <new>
#include <stdio.h>
#include <string.h>
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Environment_Node.h"
#include "Libraries/Race/Source/BehaviourAIPlaneBase.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Guessed names: ScoringMoveQueue, PopFront,

// shows the move's name (and sticker) in the racer's HUD text.
void ShowScoringMoveOnHud(Racer* racer, const ScoringMove* move);

namespace
{
	const int kNumTallies = 10;
	const int kNumScoringMoves = 178;
	const unsigned int kResultsQueue = 3;
	// a racer service (name unknown) listing the weapons heading for the racer
	enum
	{
		kRacerFlags_40 = 0x40,
		kRacerFlags_NoJumpScoring = 0x203C82,
		// Racer status flags, animation and voice ids
		kRacerFlags_NoHitScoring = 0x48,
		kRacerFlags_Protected = 0x8
	};

	const int kVoice_Crash = 0x46;
}

void ShowScoringMoveOnHud(Racer* racer, const ScoringMove* move)
{
	char text[256];
	char shown[256];
	if (static_cast<int>(racer->m_view) >= 0)
	{
		const unsigned int name = Hash(move->m_name);
		const unsigned int table = Hash("SCORING_MOVES");
		SceneManager* scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		sprintf_s(text, sizeof(text), "%s", scenes->GetTextString(table, name));
		const unsigned int sticker = static_cast<unsigned int>(move->m_value);
		if (sticker != 0)
		{
			const unsigned int stickers = Hash("STICKERS");
			scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			sprintf_s(text, sizeof(text), "%s %s", text, scenes->GetTextString(stickers, sticker));
		}
		sprintf_s(shown, sizeof(shown), "%s", text);
		const HUD::MsgParam params[5] = { HUD::MsgParam(0), HUD::MsgParam(static_cast<int>(move->m_level)), HUD::MsgParam(shown),
											HUD::MsgParam(0), HUD::MsgParam(static_cast<int>(move->m_allStarValue)) };
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MESSAGE_TEXT, racer->m_view,
			params, 5);
	}
}

// the swarm's last bee: its track distance and racer
void ScoringMoveService::SetPositionOfLastBee(float distance, int racer)
{
	m_lastWeaponTime = distance;
	m_lastWeaponId = racer;
}

// Two of the score totals on their own (the UI's XP breakdown reads them).
int ScoringMoveService::GetScoreB() const
{
	return m_scores[1];
}

int ScoringMoveService::GetScoreA() const
{
	return m_scores[0];
}

int ScoringMoveService::GetTotalScore() const
{
	return m_scores[2] + m_scores[1] + m_scores[0];
}

void ScoringMoveService::Reset()
{
	for (int i = 0; i < 3; ++i)
	{
		m_queues[i].Clear();
		m_queueTimers[i] = 0.0f;
	}
	m_swarmHits[0] = 0xFF;
	m_swarmHits[1] = 0xFF;
	m_swarmHits[2] = 0xFF;
	m_overtakeTimer = 0.0f;
	m_hitTimer = 0.0f;
	m_hitHumanPlayer = 0;
	m_crashCooldown = 0.0f;
	m_lastHitIsMine = 0;
	m_sinceFirstPlaceHit = 0.0f;
	m_lastHitTime = 0;
	m_comboMultiplier = 0.0f;
	m_overtakeChain = 0;
	m_firstPlaceTimer = 0.0f;
	m_boostOvertakes = 0;
	m_boostTimer = 0.0f;
	m_flag40Overtakes = 0;
	m_hitFlag = 0;
	m_lastWeaponTime = -1.0f;
	m_pLastAttacker = 0;
	m_leaderReached = 0;
	m_airTime = 0.0f;
	m_secondReached = 0;
	m_thirdReached = 0;
	m_lastPickupValue = 0.0f;
	m_timesInFirstPlace = 0;
	m_areaWeaponTimer = 0.0f;
	m_inFirstPlace = 0;
	m_stuntComboTimer = 0.0f;
	memset(m_boostAwarded, 0, sizeof(m_boostAwarded));
	m_hitChainCount = 0;
	m_swarmHitCount = 0;
	m_mostRacersHit = 0;
	m_areaWeaponFlag = 0;
	m_areaWeaponType = -1;
	m_revengeIndex = 0;
	m_firstFinishAwarded = 0;
	m_challengeAwarded = 0;
	m_stuntCombo = 0;
	// the tallies of every move in the table
	for (int move = 0; move < kNumScoringMoves; ++move)
	{
		for (int i = 0; i < kNumTallies; ++i)
		{
			ScoringMoveSetup::scoringMoves[move].m_tallies[i] = 0;
		}
	}
	m_hitsTaken[0] = 0;
	m_hitsTaken[1] = 0;
	m_hitsTaken[2] = 0;
	m_crashes[0] = 0;
	m_crashes[1] = 0;
	m_crashes[2] = 0;
	m_respots[0] = 0;
	m_respots[1] = 0;
	m_respots[2] = 0;
	m_hitChain[0] = 0;
	m_hitChain[1] = 0;
	m_hitChain[2] = 0;
	memset(m_firstPlaceAwarded, 0, sizeof(m_firstPlaceAwarded));
	m_unknown3A30 = -1;
	m_unknown3A32 = '\xFF';
	m_scores[0] = 0;
	m_scores[1] = 0;
	m_scores[2] = 0;
}

// 0x007C7660: forwards to ScoringMoveService::Reset (0x007C7470)
void ScoringMoveService::InitialiseService()
{
	this->::ScoringMoveService::Reset();
}

void ScoringMoveService::Render()
{
}

void ScoringMoveService::SynchronisedUpdateService()
{
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void ScoringMoveService::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

void ScoringMoveService::HandleCrash()
{
	Racer* const racer = m_pRacer;
	if (m_crashCooldown <= 0.0f)
	{
		const unsigned int index = static_cast<unsigned int>(racer->m_pRacerStats->m_currentLap);
		if (index < 3)
		{
			++m_crashes[index];
		}
	}
	if ((m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote) && Network_IsNetworkGame() && GetGameMode() == eGameMode_Online)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Scrap Brain", 1, 0);
	}
	m_lastHitIsMine = 0;
	m_crashCooldown = ScoringMoveSetup::crashResetDuration;
	m_lastHitTime = 0;
	m_airTime = 0.0f;
	m_comboMultiplier = 2.0f;
}

void ScoringMoveService::OnHitByWeapon(const WeaponObject& weapon, Racer* attacker)
{
	Racer* racer = m_pRacer;
	if ((racer->m_statusController.m_activeStatusMask & kRacerFlags_NoHitScoring) != 0)
	{
		return;
	}
	if ((racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote) && attacker == racer)
	{
		RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlWeaponHitSelf, 0, 3000, false);
		m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_OwnWeaponHitMe), 0.0f, 1);
	}
	racer = m_pRacer;
	m_airTime = 0.0f;
	m_hitTimer = 0.0f;
	m_hitFlag = 0;
	m_pLastAttacker = attacker != racer ? attacker : 0;
	const unsigned int index = static_cast<unsigned int>(racer->m_pRacerStats->m_currentLap);
	if (index < 3)
	{
		++m_hitsTaken[index];
	}
	if (weapon.m_type == KWPN_1ST_PLACE_ATTACK)
	{
		m_lastWeaponId = -1;
		m_lastWeaponTime = -1.0f;
	}
	m_pRacer->m_statusController.SetStatus(::status_RecentlyHit, 1.0f);
}

void ScoringMoveService::TriggerAudienceReaction(const ScoringMove& move)
{
	if (static_cast<int>(move.m_level) <= 0x3 && m_pRacer != 0 && (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote) &&
		move.m_audienceEvent != GAMAE_None)
	{
		RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(static_cast<GAMAE>(move.m_audienceEvent), 0, 3000, false);
	}
}

int ScoringMoveService::GetNumberOfHumanPlayers()
{
	int count = 0;
	for (int i = 0; i < 10; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace &&
			RaceHandler::m_ppCar[i] != 0 && (RaceHandler::m_ppCar[i]->m_control != EControlType_AI && RaceHandler::m_ppCar[i]->m_control != EControlType_RemoteAI && RaceHandler::m_ppCar[i]->m_control != EControlType_Remote))
		{
			++count;
		}
	}
	return count;
}

ScoringMoveService::~ScoringMoveService()
{
	Reset();
}

void ScoringMoveService::ProcessQueue(float dt)
{
	for (int i = 0; i < 3; ++i)
	{
		ScoringMoveQueue& queue = m_queues[i];
		float& shown = m_queueTimers[i];
		if (queue.m_uCount == 0)
		{
			continue;
		}
		if (shown == 0.0f)
		{
			const ScoringMove* const move = &queue.Front();
			if (m_pRacer != 0 && (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote))
			{
				TriggerAudienceReaction(*move);
			}
			ShowScoringMoveOnHud(m_pRacer, &queue.Front());
		}
		const float time = dt + shown;
		shown = time;
		const bool queuedLongEnough = ScoringMoveSetup::minDisplayTime <= time;
		const bool shownLongEnough = ScoringMoveSetup::maxDisplayTime <= time;
		if ((queue.m_uCount > 1 && queuedLongEnough) || shownLongEnough)
		{
			queue.Pop();
			shown = 0.0f;
		}
	}
}

void ScoringMoveService::UpdateCrashMonitor(float dt)
{
	if (m_crashCooldown > 0.0f)
	{
		if (SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running != 0)
		{
			m_crashCooldown -= dt;
		}
		return;
	}
	VehicleModel* const model = m_pRacer->GetVehicleModel(static_cast<::eVehicleTypes>(m_pRacer->GetVehicleModelType()));
	if (model == 0)
	{
		return;
	}
	const RacerCollisionListener* const physics = model->m_pListener;
	if (physics == 0 || physics->m_vehicleHit != RacerCollisionListener::kHit_Surface)
	{
		return;
	}
	const int contacts = static_cast<int>(physics->m_shuntSeverity);
	if (contacts >= 1)
	{
		if (!static_cast<char>(RaceHandler::GetIsFinished(m_pRacer->m_index)))
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, kVoice_Crash, 0, 0x80, 2000);
		}
		m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_Collision), 0.0f, 1);
		HandleCrash();
		return;
	}
	if (contacts != 0)
	{
		return;
	}
	float threshold = FLT_MAX;
	switch (m_pRacer->m_driveMode)
	{
	case ::eDriveMode_Car:
		threshold = ScoringMoveSetup::minCarScrapeDuration;
		break;
	case ::eDriveMode_Plane:
		threshold = ScoringMoveSetup::minPlaneScrapeDuration;
		break;
	case ::eDriveMode_Boat:
		threshold = ScoringMoveSetup::minBoatScrapeDuration;
		break;
	}
	if (physics->m_contactTime > threshold)
	{
		HandleCrash();
	}
}

// the announcer shout of a move, for local human racers only: the move's own shout, or for the
// level dependent ones a level 1 shout (one time in five) or the level 2 shout
void ScoringMoveService::PlayScoringMoveVO(int move)
{
	if (!(m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote))
	{
		return;
	}
	const unsigned int shout = static_cast<unsigned int>(ScoringMoveSetup::scoringMoves[move].m_shout);
	if (shout == 0)
	{
		return;
	}
	if (ScoringMoveSetup::scoringMoves[move].m_shoutByLevel != 0)
	{
		if (ScoringMoveSetup::scoringMoves[move].m_level == 1)
		{
			if (static_cast<double>(RandGame.genrand_f32()) > 0.8f)
			{
				Announcer::PlayAnnouncerShout(HASH_Scoring_Level2, 1, 0x15E, 2000);
			}
		}
		else if (ScoringMoveSetup::scoringMoves[move].m_level == 2)
		{
			Announcer::PlayAnnouncerShout(HASH_Scoring_Level3, 1, 0x15E, 2000);
		}
	}
	else
	{
		Announcer::PlayAnnouncerShout(shout, 1, 0x15E, 2000);
	}
}

void ScoringMoveService::AddScoringMove(ScoringMove::Move move, float scale, unsigned int eventTypes, int value)
{
	if (RaceHandler::GetIsFinished(m_pRacer->m_index) != 0 &&
		ScoringMoveSetup::scoringMoves[move].m_level != 3 && move != ScoringMove::kMove_SPECIAL_STICKER_AWARDED)
	{
		return;
	}
	if (eventTypes != 0 && (eventTypes & GetEventType()) == 0)
	{
		return;
	}
	const ScoringMove* const record = &ScoringMoveSetup::scoringMoves[move];
	if (record->m_id == 0 || record->m_enabled == 0)
	{
		return;
	}
	::User* const user = m_pRacer->m_pUser;
	if (user != 0)
	{
		++user->m_experience.m_moveCounts[record->m_id];
	}
	m_pRacer->m_pRacerStats->ModifyFruitMachineChallenge(move, static_cast<int>(scale));
	if (scale != 0.0f)
	{
		ScoringMove copy = *record;
		++ScoringMoveSetup::scoringMoves[copy.m_id].m_tallies[m_pRacer->m_index];
		ScoringMoveQueue* const queue = &m_queues[copy.m_level];
		copy.m_score = static_cast<int>(scale * copy.m_score * ScoringMoveSetup::globalScoreMultiplier);
		if (record->m_id != ScoringMove::kMove_ALLSTAR_MEDAL)
		{
			m_scores[copy.m_total] += copy.m_score;
		}
		copy.m_value = value;
		if (user != 0)
		{
			user->m_experience.m_scores[user->m_experience.m_scoreIndex] += copy.m_score;
		}
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0 || move != ScoringMove::kMove_SPECIAL_STICKER_AWARDED)
		{
			PlayScoringMoveVO(move);
			queue->Push(copy);
		}
	}
}

// clears the jump state, then AddScoringMove(::ScoringMove::kMove_SOA_COLLECTOR, 1.0f, 0x1000, 0)
void ScoringMoveService::DisableJump(unsigned int)
{
	m_hitChainCount = 0;
	m_swarmHitCount = 0;
	m_revengeIndex = 0;
	m_swarmHits[0] = 0xFF;
	m_swarmHits[1] = 0xFF;
	m_swarmHits[2] = 0xFF;
	const ScoringMove* const record = &ScoringMoveSetup::scoringMoves[ScoringMove::kMove_SOA_COLLECTOR];
	if (RaceHandler::GetIsFinished(m_pRacer->m_index) != 0 && record->m_level != 3)
	{
		return;
	}
	if ((GetEventType() & eEventType_SkiesOfArcadia) == 0 || record->m_id == 0 || record->m_enabled == 0)
	{
		return;
	}
	::User* const user = m_pRacer->m_pUser;
	if (user != 0)
	{
		++user->m_experience.m_moveCounts[record->m_id];
	}
	m_pRacer->m_pRacerStats->ModifyFruitMachineChallenge(ScoringMove::kMove_SOA_COLLECTOR, 1);
	ScoringMove copy = *record;
	const float score = static_cast<float>(copy.m_score) * ScoringMoveSetup::globalScoreMultiplier;
	++ScoringMoveSetup::scoringMoves[copy.m_id].m_tallies[m_pRacer->m_index];
	ScoringMoveQueue* const queue = &m_queues[copy.m_level];
	copy.m_score = static_cast<int>(score);
	if (record->m_id != ScoringMove::kMove_ALLSTAR_MEDAL)
	{
		m_scores[copy.m_total] += copy.m_score;
	}
	copy.m_value = 0;
	if (user != 0)
	{
		user->m_experience.m_scores[user->m_experience.m_scoreIndex] += copy.m_score;
	}
	RaceHandler::GetIsFinished(m_pRacer->m_index);
	PlayScoringMoveVO(ScoringMove::kMove_SOA_COLLECTOR);
	queue->Push(copy);
}

// An overtake of "overtaken" by the owner. Overtakes within maxTimeBetweenOvertakes of each other form a chain; the chain counts
// overtakes made while boosting (boost type 2), while holding a drift and with racer flag 0x40 (a counter cycling 1..3), each
// awarding its own moves. Then the plain overtake moves, the knockout back marker and reaching first, second or third place.
// Every AddScoringMove call is inlined.
void ScoringMoveService::HandleOvertake(Racer* overtaken)
{
	const bool boosting = m_pRacer->IsBoosting() &&
		m_pRacer->HasCurrentBoostType(BoostType_PickUp);
	const unsigned int flag40 = m_pRacer->m_statusController.m_activeStatusMask & kRacerFlags_40;
	const bool drifting = m_pRacer->IsDrifting() != 0 &&
		m_pRacer->IsHoldingDrift() != 0;
	if (m_overtakeTimer <= ScoringMoveSetup::maxTimeBetweenOvertakes)
	{
		++m_overtakeChain;
		if (flag40 != 0 && 3 < ++m_flag40Overtakes)
		{
			m_flag40Overtakes = 1;
		}
		if (boosting && ++m_boostOvertakes > ScoringMoveSetup::minPlayersOvertakenWithBoost3)
		{
			m_boostOvertakes = 1;
		}
		if (drifting && ++m_driftOvertakes > ScoringMoveSetup::minPlayersOvertakenWithDrift3)
		{
			m_driftOvertakes = 1;
		}
	}
	else
	{
		m_overtakeChain = 1;
		m_boostOvertakes = boosting;
		m_driftOvertakes = drifting;
		m_flag40Overtakes = flag40 != 0;
	}
	if (flag40 != 0)
	{
		const int count = m_flag40Overtakes;
		if (count == 1)
		{
			AddScoringMove(ScoringMove::kMove_ALLSTAR_OVERTAKE, 1.0f, 0, 0);
		}
		else
		{
			AddScoringMove(ScoringMove::kMove_ALLSTAR_OVERTAKE_X, static_cast<float>(count), 0, 0);
		}
	}
	if (boosting)
	{
		if (m_overtakeChain == 1 && RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x43, 0x96, 0x80, 2000);
		}
		const unsigned int count = m_boostOvertakes;
		if (count >= ScoringMoveSetup::minPlayersOvertakenWithBoost3)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_BOOST_OVERTAKE_3, 1.0f, 0, 0);
		}
		else if (count >= ScoringMoveSetup::minPlayersOvertakenWithBoost2)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_BOOST_OVERTAKE_2, 1.0f, 0, 0);
		}
		else if (count >= ScoringMoveSetup::minPlayersOvertakenWithBoost1)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_BOOST_OVERTAKE_1, 1.0f, 0, 0);
		}
	}
	if (drifting)
	{
		const unsigned int count = m_driftOvertakes;
		if (count >= ScoringMoveSetup::minPlayersOvertakenWithDrift3)
		{
			AddScoringMove(ScoringMove::kMove_RACE_OVERTAKE_MEGADRIFTOVERTAKE, 1.0f, 0, 0);
		}
		else if (count >= ScoringMoveSetup::minPlayersOvertakenWithDrift2)
		{
			AddScoringMove(ScoringMove::kMove_RACE_OVERTAKE_SUPERDRIFTOVERTAKE, 1.0f, 0, 0);
		}
		else if (count >= ScoringMoveSetup::minPlayersOvertakenWithDrift1)
		{
			AddScoringMove(ScoringMove::kMove_RACE_OVERTAKE_DRIFTOVERTAKE, 1.0f, 0, 0);
		}
	}
	if (!boosting && flag40 == 0 && !drifting)
	{
		AddScoringMove(ScoringMove::kMove_RACE_OVERTAKE, 1.0f, 0, 0);
		AddScoringMove(ScoringMove::kMove_VS_OVERTAKE, 1.0f, 0x40, 0);
	}
	m_overtakeTimer = 0.0f;
	if (GetEventType() == eEventType_Knockout && Race_GameTypeKnockout::m_BackMarkerTarget == overtaken->m_index)
	{
		AddScoringMove(ScoringMove::kMove_KNOCKOUT_SAFEPASS, 1.0f, 4, 0);
	}
	AddScoringMove(ScoringMove::kMove_RINGRACE_OVERTAKE, 1.0f, 8, 0);

	const int index = m_pRacer->m_index;
	if (RaceHandler::m_pRacePositions[0].m_racer == index)
	{
		if (m_leaderReached == 0)
		{
			if (RaceHandler::m_eRaceType != ::eRaceType_Arena)
			{
				AddScoringMove(ScoringMove::kMove_RACE_FIRSTPLACE, 1.0f, 0x2D, 0);
				if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
				{
					RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x48, 0, 0x80, 2000);
				}
				m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_Gain1stPlace), 0.0f, 1);
			}
			m_leaderReached = 1;
		}
		m_firstPlaceTimer = 0.0f;
		m_inFirstPlace = 1;
		memset(m_firstPlaceAwarded, 0, sizeof(m_firstPlaceAwarded));
		++m_timesInFirstPlace;
		return;
	}
	if (RaceHandler::m_pRacePositions[1].m_racer == index)
	{
		if (m_secondReached != 0)
		{
			return;
		}
		m_secondReached = 1;
		AddScoringMove(ScoringMove::kMove_RACE_SECONDPLACE, 1.0f, 0xD, 0);
	}
	else if (RaceHandler::m_pRacePositions[2].m_racer == index)
	{
		if (m_thirdReached != 0)
		{
			return;
		}
		m_thirdReached = 1;
		AddScoringMove(ScoringMove::kMove_RACE_THIRDPLACE, 1.0f, 0xD, 0);
	}
}

// The owner's weapon hit "victim": revenge on the last attacker, every fifth hit in a row, hits with racer flag 0x40, air hits,
// rocket / mine hits that were not fired to the rear, reverse hits and then the moves of the weapon type (the switch), the team
// modes and the victim's reaction. Every AddScoringMove call is inlined.
void ScoringMoveService::OnMyWeaponHit(const WeaponObject& weapon, Racer* victim)
{
	const int type = weapon.m_type;
	m_areaWeaponTimer = 0.0f;
	bool reacted = false;
	int victimReacted = 0;
	m_pRacer->m_statusController.SetStatus(static_cast<::status_type>(0x20), 2.0f);
	if (victim == m_pLastAttacker && ScoringMoveSetup::revengeMinTime <= m_hitTimer &&
		m_hitTimer <= ScoringMoveSetup::revengeMaxTime)
	{
		m_pLastAttacker = 0;
		AddScoringMove(ScoringMove::kMove_AGRESSIVE_REVENGE, 1.0f, 0, 0);
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x48, 200, 0x80, 2000);
		}
		m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_AggressiveRevenge), 0.0f, 1);
		reacted = true;
	}
	const int control = m_pRacer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && victim->m_control != EControlType_AI &&
		victim->m_control != EControlType_RemoteAI)
	{
		m_hitHumanPlayer = 1;
	}
	if (++m_hitFlag == 5)
	{
		AddScoringMove(ScoringMove::kMove_AGRESSIVE_FIVEINAROW, 1.0f, 0, 0);
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x48, 0x1C2, 0x80, 2000);
		}
		m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_Aggressive5InaRow), 0.0f, 1);
		reacted = true;
		m_hitFlag = 0;
	}
	if ((static_cast<unsigned char>(m_pRacer->m_statusController.m_activeStatusMask) & kRacerFlags_40) != 0)
	{
		AddScoringMove(ScoringMove::kMove_ALLSTAR_HIT, 1.0f, 0, 0);
	}
	if (victim->GetTimeInAir() > ScoringMoveSetup::minTimeInAirForAirHit)
	{
		AddScoringMove(ScoringMove::kMove_SKILLSHOT_AIRHIT, 1.0f, 0, 0);
	}
	if (weapon.m_launchedHolding != 0)
	{
		int rear;
		bool check = true;
		if (WeaponObject::IsTypeNonHomingRocket(weapon.m_type) != 0)
		{
			rear = weapon.m_pRocket->GetIsRearFiring();
		}
		else if (weapon.m_type == ::kWPN_MINE && weapon.m_pMine->m_dropped == 0)
		{
			rear = weapon.m_pMine->m_bounceCount;
		}
		else if (weapon.m_type == ::kWPN_FIREWORK && weapon.m_pMine1A->m_dropped == 0)
		{
			rear = weapon.m_pMine1A->m_bounceCount;
		}
		else
		{
			rear = 0;
			check = false;
		}
		if (check && rear == 0)
		{
			AddScoringMove(ScoringMove::kMove_SKILLSHOT_DRIFTHIT, 1.0f, 0, 0);
		}
	}
	if (weapon.IsFiringBackwards() != 0 && weapon.m_age0 < ScoringMoveSetup::maxTimeForReverseHit)
	{
		AddScoringMove(ScoringMove::kMove_SKILLSHOT_REVERSEHIT, 1.0f, 0, 0);
	}
	if (!reacted)
	{
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x47, 0x226, 0x80, 2000);
		}
		m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_GenericScoringMove), 0.0f, 1);
	}
	if (m_revengeIndex != 0)
	{
		if (victim->m_index == m_revengeIndex)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_SHIELD_PAYBACK, 1.0f, 0, 0);
		}
		m_revengeIndex = 0;
	}

	switch (type)
	{
	case ::kWPN_ROCKET:
	case ::kWPN_ROCKET_ALT:
	case ::kWPN_ARENA_ROCKET:
	case ::kWPN_TORPEDO:
	case ::kWPN_TORPEDO_ALT:
	case ::kWPN_ARENA_TORPEDO:
	case ::kWPN_AIR_HOMINGBOLT:
	case ::kWPN_FLIPPY:
	case ::kWPN_FLIPPY_ALT:
	case KWPN_RC_HOMING_MISSILE:
		if (weapon.IsFiringBackwards() == 0)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_HOMINGWEAPON, 1.0f, 0, 0);
		}
		if (RaceHandler::GetIsFinished(victim->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(victim, 0x46, 0x4E2, 0x80, 2000);
		}
		victim->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_WeaponHitMe), 0.25f, 1);
		victimReacted = 1;
		break;
	case ::kWPN_NON_HOMING_ROCKET:
	case ::kWPN_NON_HOMING_ROCKET_ALT:
	case ::kWPN_WATER_ICE_CANNON:
	case ::kWPN_WATER_ICE_CANNON_ALT:
	case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_AIR_ICE_CANNON_ALT:
	{
		// three hits in a row: the same racer three times, or three different racers
		bool sameRacer = false;
		if (m_hitChainCount < 3)
		{
			m_hitChain[m_hitChainCount] = victim->m_index;
			if (++m_hitChainCount == 3)
			{
				const int first = m_hitChain[0];
				const int second = m_hitChain[1];
				m_hitChainCount = 0;
				if (first == second)
				{
					if (second == m_hitChain[2] && first != 0 && second != 0 && m_hitChain[2] != 0)
					{
						sameRacer = true;
						AddScoringMove(ScoringMove::kMove_POWERUP_ICECANNON_FULLYSHOT, 1.0f, 0, 0);
					}
				}
				else if (second != m_hitChain[2] && first != 0)
				{
					AddScoringMove(ScoringMove::kMove_POWERUP_ICECANNON_SCATTERSHOT, 1.0f, 0, 0);
					::User* const user = m_pRacer->m_pUser;
					if (user != 0)
					{
						GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(user, "Shoot! Shoot! Shoot!", 1, 0);
					}
				}
			}
		}
		if (weapon.m_ownerIsAI == 0 && weapon.IsFiringBackwards() != 0)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_SKILLSHOT_BLINDFIRE, 1.0f, 0, 0);
			break;
		}
		const SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(m_pRacer->GetPhysPosition()) - SlSimdMath::SlVec(victim->GetPhysPosition());
		if (weapon.IsFiringBackwards() == 0 && ScoringMoveSetup::minDistanceForLongshot <= SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(offset))).X())
		{
			if (sameRacer && m_pRacer->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Arrow Of Light", 1, 0);
			}
			AddScoringMove(ScoringMove::kMove_POWERUP_SKILLSHOT_LONGSHOT, 1.0f, 0, 0);
		}
		else if (weapon.IsFiringBackwards() != 0 && ScoringMoveSetup::minDistanceForReverseLongshot <= SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(offset))).X())
		{
			if (sameRacer && m_pRacer->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Arrow Of Light", 1, 0);
			}
			AddScoringMove(ScoringMove::kMove_POWERUP_SKILLSHOT_LONGREVERSE, 1.0f, 0, 0);
		}
		else
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_ICECANNON_HIT, 1.0f, 0, 0);
		}
		break;
	}
	case ::kWPN_MINE:
	case ::kWPN_BLAST:
		if (weapon.IsFiringBackwards() != 0 || type == ::kWPN_BLAST)
		{
			m_areaWeaponFlag = 1;
			m_areaWeaponType = type;
			m_mostRacersHit = static_cast<unsigned char>(static_cast<unsigned int>(m_mostRacersHit) < static_cast<unsigned int>(weapon.m_numHitRacers)
				? static_cast<unsigned int>(weapon.m_numHitRacers) : static_cast<unsigned int>(m_mostRacersHit));  // the most racers one weapon hit
		}
		else if (weapon.IsFiringBackwards() == 0)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_BOMB_FORWARD, 1.0f, 0, 0);
		}
		break;
	case ::kWPN_FIREWORK:
	{
		const SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(m_pRacer->GetPhysPosition()) - SlSimdMath::SlVec(victim->GetPhysPosition());
		if (weapon.IsFiringBackwards() == 0 && ScoringMoveSetup::minDistanceForLongshot <= SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(offset))).X())
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_SKILLSHOT_LONGSHOT, 1.0f, 0, 0);
		}
		else if (weapon.IsFiringBackwards() == 0 || !(ScoringMoveSetup::minDistanceForReverseLongshot <= SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(offset))).X()))
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_FIREWORK_HIT, 1.0f, 0, 0);
		}
		else
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_SKILLSHOT_LONGREVERSE, 1.0f, 0, 0);
		}
		break;
	}
	case ::kWPN_WARP:
		m_areaWeaponFlag = 1;
		m_areaWeaponType = 0x20;
		m_mostRacersHit = static_cast<unsigned char>(static_cast<unsigned int>(m_mostRacersHit) < static_cast<unsigned int>(weapon.m_numHitRacers)
			? static_cast<unsigned int>(weapon.m_numHitRacers) : static_cast<unsigned int>(m_mostRacersHit));  // the most racers one weapon hit
		break;
	case KWPN_1ST_PLACE_ATTACK:
	{
		if (ScoringMoveSetup::delayBetweenFirstPlaceHits < m_sinceFirstPlaceHit &&
			RaceHandler::m_pRacePositions[0].m_racer == victim->m_index)
		{
			AddScoringMove(ScoringMove::kMove_1ST_PLACE_ATTACK_HIT, 1.0f, 0, 0);
			m_sinceFirstPlaceHit = 0.0f;
		}
		// the racers hit by one swarm, each counted once
		unsigned int i;
		for (i = 0; i < m_swarmHitCount; ++i)
		{
			if (victim->m_index == m_swarmHits[i])
			{
				break;
			}
		}
		if (i < m_swarmHitCount || 2 < m_swarmHitCount)
		{
			break;
		}
		m_swarmHits[m_swarmHitCount] = victim->m_index;
		const unsigned int count = ++m_swarmHitCount;
		if (count == ScoringMoveSetup::minPlayersHitWithSwarm3)
		{
			Racer* const owner = weapon.m_pOwnerRacer;
			if (owner != 0 && owner->IsHumanControlled() && owner->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Buzz Bomber", 1, 0);
			}
			AddScoringMove(ScoringMove::kMove_POWERUP_BEES_TRIPLE, 1.0f, 0, 0);
		}
		else if (count == ScoringMoveSetup::minPlayersHitWithSwarm2)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_BEES_DOUBLE, 1.0f, 0, 0);
		}
		else if (count == ScoringMoveSetup::minPlayersHitWithSwarm1)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_BEES_HIT, 1.0f, 0, 0);
		}
		break;
	}
	default:
		break;
	}

	if ((GetGameMode() == 0x4000 || GetGameMode() == 0x8000) && victim->m_index == 0)
	{
		AddScoringMove(ScoringMove::kMove_MONKEYBALL_BALLHIT, 1.0f, 0x4000, 0);
		AddScoringMove(ScoringMove::kMove_SHINOBI_HIT, 1.0f, 0x8000, 0);
	}
	if (victimReacted == 0 && (victim->m_statusController.m_activeStatusMask & kRacerFlags_40) == 0)
	{
		if (RaceHandler::GetIsFinished(victim->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(victim, 0x46, 0x226, 0x80, 2000);
		}
		victim->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_WeaponHitMe), 0.0f, 1);
	}
}

// an empty record of the given move
ScoringMove::ScoringMove(Move move)
{
	m_id = move;
	m_total = 2;
	m_score = 0;
	m_name = 0;
	m_level = 0;
	m_enabled = 1;
	m_audienceEvent = GAMAE_None;
	m_allStarValue = 0;
	m_nameHash = 0;
	m_value = 0;
	for (int i = 0; i < kNumTallies; ++i)
	{
		m_tallies[i] = 0;
	}
	memset(m_text, 0, sizeof(m_text));
}

void ScoringMoveService::HandleWeaponHitRacer(const WeaponObject& weapon, const Racer& victim)
{
	Racer* const attacker = weapon.m_pOwnerRacer;
	if (weapon.m_type == kWPN_AIR_MACHINEGUN)
	{
		return;
	}
	if (&victim == m_pRacer)
	{
		OnHitByWeapon(weapon, attacker);
	}
	else if (attacker == m_pRacer && (victim.m_statusController.m_activeStatusMask & kRacerFlags_Protected) == 0)
	{
		OnMyWeaponHit(weapon, const_cast<Racer*>(&victim));
	}
}

// The move record (0xD8 bytes): the move, the score total it counts towards (0..2), the score, the text, the per racer tallies
// (ten), the level (the queue; level 3 moves still count after the finish), enabled, the audience event, the announcer shout, a
// value given by the caller, and a flag set when the shout depends on the level instead.
ScoringMove::ScoringMove(int)
{
	m_id = 0;
	m_score = 0;
	m_name = 0;
	m_level = 0;
	m_allStarValue = 0;
	m_nameHash = 0;
	m_value = 0;
	m_total = 2;
	m_enabled = 1;
	m_audienceEvent = GAMAE_None;
	for (int i = 0; i < kNumTallies; ++i)
	{
		m_tallies[i] = 0;
	}
	memset(m_text, 0, sizeof(m_text));
}

// the owner's weapon hit another racer's weapon: soon after firing (powerup hit), or a rocket
// that was heading for the owner
void ScoringMoveService::HandleWeaponHitWeapon(const WeaponObject& mine, const WeaponObject& other)
{
	if (mine.m_pOwnerRacer != m_pRacer || other.m_pOwnerRacer == m_pRacer)
	{
		return;
	}
	if (mine.CanBeCancelled() != 0)
	{
		return;
	}
	if (WeaponObject::IsTypeRocket(other.m_type) == 0)
	{
		if (mine.m_age0 <= ScoringMoveSetup::maxTimeForPowerupHit)
		{
			AddScoringMove(ScoringMove::kMove_SKILLSHOT_POWERUPHIT, 1.0f, 0, 0);
		}
		return;
	}
	const WarningIndicatorService* const incoming =
		static_cast<const WarningIndicatorService*>(m_pRacer->m_services.GetService(ServiceHash_WARNINGINDICATOR));
	if (incoming != 0 && incoming->m_numIncoming != 0)
	{
		WeaponObject* const* weapon = &incoming->m_incoming[0];
		unsigned int i = 0;
		do
		{
			if (*weapon == &other)
			{
				AddScoringMove(ScoringMove::kMove_TECHNICAL_BLOCKED, 1.0f, 0, 0);
			}
			++weapon;
			++i;
		} while (i < incoming->m_numIncoming);
	}
}

// the stunts of one jump: "counts" holds four kinds of stunt; the first two and the last two
// kinds each award a move by their total (1..4), a stunt while transforming awards another; the
// stunt combo chain counts jumps with stunts within maxTimeBetweenStuntCombos of each other
void ScoringMoveService::HandleStunt(unsigned int tricks, const unsigned int* counts)
{
	unsigned int first = counts[1] + counts[0];
	if (4 < first)
	{
		first = 4;
	}
	unsigned int second = counts[3] + counts[2];
	if (4 < second)
	{
		second = 4;
	}
	unsigned int total = second + first;
	if (4 < total)
	{
		total = 4;
	}
	switch (first)
	{
	case 1:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_ROLL_1, 1.0f, 0, 0);
		break;
	case 2:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_ROLL_2, 1.0f, 0, 0);
		break;
	case 3:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_ROLL_3, 1.0f, 0, 0);
		break;
	case 4:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_ROLL_4, 1.0f, 0, 0);
		break;
	}
	switch (second)
	{
	case 1:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_FLIP_1, 1.0f, 0, 0);
		break;
	case 2:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_FLIP_2, 1.0f, 0, 0);
		break;
	case 3:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_FLIP_3, 1.0f, 0, 0);
		break;
	case 4:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_FLIP_4, 1.0f, 0, 0);
		break;
	}
	const float transformTime = m_pRacer->GetRacerTransformService()->m_settleTime;
	if (static_cast<unsigned int>(m_pRacer->GetRacerTransformService()->m_state) - 2 < 2 || transformTime > 0.0f)
	{
		if (2 < static_cast<int>(total) && (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote))
		{
			::User* const user = m_pRacer->m_pUser;
			if (user != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(user, "Genesis", 1, 0);
			}
		}
		AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_TRANSFORM, 1.0f, 0, 0);
	}
	if (1 < tricks && m_pRacer->m_pUser != 0 &&
		RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Shadow Step", 1, 0);
	}
	if (ScoringMoveSetup::maxTimeBetweenStuntCombos < m_stuntComboTimer)
	{
		m_stuntCombo = 1;
	}
	else
	{
		const unsigned int combo = ++m_stuntCombo;
		if (combo >= ScoringMoveSetup::minStuntsForCombo3)
		{
			AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_COMBO3, 1.0f, 0, 0);
		}
		else if (combo >= ScoringMoveSetup::minStuntsForCombo2)
		{
			AddScoringMove(ScoringMove::kMove_TECHNICAL_STUNT_COMBO2, 1.0f, 0, 0);
		}
	}
	m_stuntComboTimer = 0.0f;
}

// firing weapon 0x16 within maxTimeForOvertakeRecovery of the air time reset
void ScoringMoveService::HandleWeaponFire(const WeaponLaunchProperties& properties)
{
	if (properties.m_type == ::kWPN_BOOST && m_airTime <= ScoringMoveSetup::maxTimeForOvertakeRecovery)
	{
		AddScoringMove(ScoringMove::kMove_POWERUP_BOOST_RECOVERY, 1.0f, 0, 0);
	}
}

void ScoringMoveService::HandleWarped(unsigned int racer)
{
	if (racer == m_pRacer->m_index)
	{
		AddScoringMove(ScoringMove::kMove_POWERUP_WARP_HIT, 1.0f, 0, 0);
	}
	else
	{
		AddScoringMove(ScoringMove::kMove_POWERUP_WARP_STEAL, 1.0f, 0, 0);
	}
}

// the oldest move of the results queue, or a blank one
ScoringMove ScoringMoveService::PopResultsMove()
{
	ScoringMove move(ScoringMove::kMove_None);
	ScoringMoveQueue& queue = m_queues[kResultsQueue];
	if (queue.m_uCount > 0)   // unsigned > 0 (0x007CC898 jbe)
	{
		move = queue.Front();
		queue.Pop();
	}
	return move;
}

// four queues (levels 0..2 shown on the HUD, 3 the results), each emptied with a blank move
ScoringMoveService::ScoringMoveService()
	: m_pRacer(0)
{
	Reset();
}

// The service's messages: 7 the owner crossed the line (the first finish among human players, a photo finish with another
// human), 0xD a lap completed (clean laps, the race's lap moves, the audience and the finish reactions) and 0xF a racer event
// (1, 5, 6, 8 a respot, 2..4 a crash). Every AddScoringMove call is inlined.
void ScoringMoveService::OnMsg(Message* message)
{
	if (message == 0)
	{
		return;
	}
	switch (message->m_id)
	{
	case MSG_RACE_COMPLETED:
	{
		if (m_pRacer->IsUnderAiControl())
		{
			return;
		}
		if (m_hitHumanPlayer == 0 && 2 <= static_cast<unsigned int>(GetNumberOfHumanPlayers()))
		{
			AddScoringMove(ScoringMove::kMove_ENDING_COOP_FRIENDLY, 1.0f, 0, 0);
			m_hitHumanPlayer = 1;
		}
		for (int i = 0; static_cast<unsigned int>(i) < 10; ++i)
		{
			if (i != m_pRacer->m_index && RaceHandler::m_ppCar != 0 && i >= 0 &&
				i < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[i] != 0 && (RaceHandler::m_ppCar[i]->m_control != EControlType_AI && RaceHandler::m_ppCar[i]->m_control != EControlType_RemoteAI && RaceHandler::m_ppCar[i]->m_control != EControlType_Remote) &&
				RaceHandler::GetIsFinished(i) != 0 &&
				SlAbs(RaceHandler::GetDistanceBetweenRacers(i, m_pRacer->m_index)) <= ScoringMoveSetup::Coop::maxDistanceForStickTogether)
			{
				AddScoringMove(ScoringMove::kMove_ENDING_COOP_STICK_TOGETHER, 1.0f, 0, 0);
				return;
			}
		}
		return;
	}
	case MSG_LAP_COMPLETE:
	{
		RacerStats* stats = m_pRacer->m_pRacerStats;
		if (stats != 0 && stats->m_currentLap == stats->m_numLaps - 1)
		{
			CameoObjectManager::ms_pSE_RTTI_SINGLETON->OnRacerFinalLap(m_pRacer);
		}
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) != 0)
		{
			CameoObjectManager::ms_pSE_RTTI_SINGLETON->OnRacerFinished();
		}
		// a lap without hits, crashes or respots
		const unsigned int lap = static_cast<unsigned int>(m_pRacer->m_pRacerStats->m_currentLap) - 1;
		if (lap < 3 && m_respots[lap] + m_crashes[lap] + m_hitsTaken[lap] == 0)
		{
			AddScoringMove(ScoringMove::kMove_TECHNICAL_CLEANLAP, 1.0f, 0, 0);
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_CleanLap), 0.0f, 1);
		}
		// the whole race clean
		if (RaceHandler::m_iNumLaps <= m_pRacer->m_pRacerStats->m_currentLap)
		{
			bool clean = true;
			for (unsigned int i = 0; static_cast<int>(i) < RaceHandler::m_iNumLaps; ++i)
			{
				if (2 < i || m_hitsTaken[i] + m_respots[i] + m_crashes[i] != 0)
				{
					clean = false;
					break;
				}
			}
			if (clean)
			{
				AddScoringMove(ScoringMove::kMove_ENDING_BOOSTCHALLENGE_CLEAN_RACE, 1.0f, 0x400, 0);
			}
		}
		AddScoringMove(ScoringMove::kMove_BOOSTCHALLENGE_LAPCOMPLETE, 1.0f, 0x400, 0);
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) != 0)
		{
			stats = m_pRacer->m_pRacerStats;
			if (stats != 0)
			{
				bool led = true;
				for (unsigned int i = 0; static_cast<int>(i) < RaceHandler::m_iNumLaps; ++i)
				{
					if (stats->GetLapPosition(i) != 1)
					{
						led = false;
						break;
					}
				}
				if (led)
				{
					AddScoringMove(ScoringMove::kMove_ENDING_RACE_LAPLEADER, 1.0f, 1, 0);
				}
			}
			if (stats->GetLapPosition(0) != 0)
			{
				AddScoringMove(ScoringMove::kMove_ENDING_RINGRACE_FIRSTFINISH, 1.0f, 8, 0);
			}
		}
		if ((m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote) && RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			stats = m_pRacer->m_pRacerStats;
			if (stats != 0)
			{
				const int second = stats->GetLapPosition(1);
				const int first = stats->GetLapPosition(0);
				if (second == 1 && first == 1)
				{
					m_pRacer->Audio_TriggerAudienceChant();
				}
			}
			const int position = m_pRacer->m_pRacerStats->m_position;
			if (position == 0)
			{
				RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlNewLapLead, 0, 2500, false);
			}
			else if (position == RaceHandler::m_iNumActiveRacers - 1)
			{
				RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlNewLapLast, 0, 2500, false);
				m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_NewLapAndLast), 0.0f, 1);
			}
			else
			{
				RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlNewLapOther, 0, 2500, false);
			}
		}
		if (!(m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->m_control != EControlType_Remote) || RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			return;
		}
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_RaceFinishSplash, RaceHandler::m_pWorld->m_pAudioManager->Get2DOutputIndexFromRacer(m_pRacer, 7));
		stats = m_pRacer->m_pRacerStats;
		if (stats == 0)
		{
			return;
		}
		const int position = stats->m_position;
		if (position == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlRaceFin1st, 0, 2500, false);
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x45, 500, 0x80, 2000);
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish1st), 0.0f, 1);
		}
		else if (position == RaceHandler::m_iNumActiveRacers - 1)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x44, 500, 0x80, 2000);
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_FinishLast), 0.0f, 1);
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlRaceFinLast, 0, 2500, false);
		}
		else if (static_cast<unsigned int>(position - 1) > 1)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlRaceFinLowPos, 0, 2500, false);
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_FinishLower), 0.0f, 1);
		}
		else
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlRaceFin2ndor3rd, 0, 2500, false);
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_Finish2ndOr3rd), 0.0f, 1);
		}
		return;
	}
	case MSG_RESPOT:
		switch (static_cast<int>(message->m_payload[0]))
		{
		case RespotReason_Hazard:
		case RespotReason_WrongWay:
		case RespotReason_OutOfBounds:
		case RespotReason_Triggered:
		{
			const unsigned int lap = static_cast<unsigned int>(m_pRacer->m_pRacerStats->m_currentLap);
			if (lap < 3)
			{
				++m_respots[lap];
				if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
				{
					RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x46, 0x2EE, 0x80, 2000);
				}
				m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_Respot), 0.0f, 1);
			}
			m_hitFlag = 0;
			m_comboMultiplier = 2.0f;
			m_lastHitIsMine = 0;
			m_lastHitTime = 0;
			return;
		}
		case RespotReason_Crashed:
		case RespotReason_Inverted:
		case RespotReason_Grounded:
			HandleCrash();
			return;
		}
		return;
	}
}

void ScoringMoveService::UpdateInFirstPlaceTimer(float dt)
{
	if (m_inFirstPlace == 0 || RaceHandler::m_eRaceType == ::eRaceType_Arena)
	{
		return;
	}
	m_firstPlaceTimer += dt;
	if (m_firstPlaceTimer >= ScoringMoveSetup::firstPlace1Timer && m_firstPlaceAwarded[0] == 0)
	{
		m_firstPlaceAwarded[0] = 1;
		AddScoringMove(ScoringMove::kMove_RACE_FIRSTPLACE_1, 1.0f, 5, 0);
	}
	if (ScoringMoveSetup::firstPlace2Timer <= m_firstPlaceTimer && m_firstPlaceAwarded[1] == 0)
	{
		m_firstPlaceAwarded[1] = 1;
		AddScoringMove(ScoringMove::kMove_RACE_FIRSTPLACE_2, 1.0f, 5, 0);
	}
	if (ScoringMoveSetup::firstPlace3Timer <= m_firstPlaceTimer && m_firstPlaceAwarded[2] == 0)
	{
		m_firstPlaceAwarded[2] = 1;
		AddScoringMove(ScoringMove::kMove_RACE_FIRSTPLACE_3, 1.0f, 5, 0);
	}
}

// while airborne in the race (situation 4, transform state 1) the jump's level rises with the
// time in the air; on landing the level awards move 0x38, 0x39 or 0x3A (a level 3 jump without a
// stunt also gets a voice and a reaction). Nothing is timed during the cool-down after a crash.
void ScoringMoveService::UpdateJumpTimer(float dt)
{
	if (0.0f < m_comboMultiplier)
	{
		const float cooldown = m_comboMultiplier - dt;
		m_comboMultiplier = cooldown;
		if (0.0f <= cooldown)
		{
			return;
		}
		m_comboMultiplier = 0.0f;
		return;
	}
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing && m_pRacer->GetTransformState() == 1)
	{
		const float airTime = m_pRacer->GetTimeInAir();
		if (airTime > 0.0f)
		{
			m_lastHitTime = m_lastHitTime != 0 || m_pRacer->GetIsPerformingStunt() != 0;
			const int level = m_lastHitIsMine;
			if ((m_pRacer->m_statusController.m_activeStatusMask & kRacerFlags_NoJumpScoring) == 0 &&
				level < ScoringMoveSetup::MaxJumpLevels && airTime > ScoringMoveSetup::jumpTimings[level])
			{
				m_lastHitIsMine = level + 1;
			}
		}
		if (airTime != 0.0f)
		{
			return;
		}
	}
	const int level = m_lastHitIsMine;
	if (level < 1)
	{
		m_lastHitTime = 0;
		return;
	}
	switch (level)
	{
	case 1:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_JUMP_1, 1.0f, 0, 0);
		break;
	case 2:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_JUMP_2, 1.0f, 0, 0);
		break;
	case 3:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_JUMP_3, 1.0f, 0, 0);
		if (m_lastHitTime == 0)
		{
			if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
			{
				RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x47, 0x226, 0x80, 2000);
			}
			m_pRacer->RequestRacerReaction(static_cast<GenHashTable_AnimationHashes>(HASH_React_Jump_Lvl_3), 0.0f, 1);
		}
		break;
	}
	m_lastHitIsMine = 0;
	m_lastHitTime = 0;
}

// the time spent boosting: move 0x5A at the second boost chain timer, else 0x59 at the first
void ScoringMoveService::UpdateBoostTimer(float dt)
{
	if (!m_pRacer->IsBoosting())
	{
		memset(m_boostAwarded, 0, sizeof(m_boostAwarded));
		m_boostTimer = 0.0f;
		return;
	}
	const float time = m_boostTimer + dt;
	m_boostTimer = time;
	if (ScoringMoveSetup::minBoostChainTimer2 <= time && m_boostAwarded[0] == 0)
	{
		m_boostAwarded[0] = 1;
		AddScoringMove(ScoringMove::kMove_BOOSTCHALLENGE_SUPERCHAIN, 1.0f, 0x400, 0);
	}
	else if (ScoringMoveSetup::minBoostChainTimer1 <= time && m_boostAwarded[1] == 0)
	{
		m_boostAwarded[1] = 1;
		AddScoringMove(ScoringMove::kMove_BOOSTCHALLENGE_CHAIN, 1.0f, 0x400, 0);
	}
}

// move 0x4F once, when the racer's fruit machine challenge succeeds
void ScoringMoveService::UpdateChallenges()
{
	if (m_challengeAwarded != 0)
	{
		return;
	}
	if (m_pRacer->m_pRacerStats->GetFruitMachineChallengeSuccess() != 0)
	{
		AddScoringMove(ScoringMove::kMove_CHALLENGE_COMPLETE, 1.0f, 0, 0);
		m_challengeAwarded = 1;
		::User* const user = m_pRacer->m_pUser;
		if (user != 0)
		{
			user->SetFruitMachineChallengeSuccess(1);
		}
	}
}

// The scoring messages the racer receives (SMS: a message hash, its parameters and their count). Most award one move; the others
// pass their parameters on to the Handle* functions. Every AddScoringMove call with a constant move is inlined.
void ScoringMoveService::HandleMessage(int message, const SMS::MsgParam* params, unsigned int count)
{
	switch (message)
	{
	case HASH_Score_SwagEnemydown:
		AddScoringMove(ScoringMove::kMove_SWAG_ENEMYDOWN, 1.0f, 0x100, 0);
		break;
	case HASH_Score_ShinobiLastmanstanding:
		AddScoringMove(ScoringMove::kMove_SHINOBI_LASTMANSTANDING, 1.0f, 0x8000, 0);
		break;
	case HASH_Score_EndingTimeattackBeatghost:
		AddScoringMove(ScoringMove::kMove_ENDING_TIMEATTACK_BEATGHOST, 1.0f, 0x20000, 0);
		break;
	case HASH_Score_WeaponPickup:
		if (params != 0 && count == 2)
		{
			DisableJump(params[0].m_uint);
		}
		break;
	case HASH_Score_CapturechaoDeliverchao:
		AddScoringMove(ScoringMove::kMove_CAPTURECHAO_DELIVERCHAO, 1.0f, 0x10, 0);
		break;
	case HASH_Score_EndingKnockoutCarriedbomb:
		AddScoringMove(ScoringMove::kMove_ENDING_KNOCKOUT_CARRIEDBOMB, 1.0f, 0x4, 0);
		break;
	case HASH_Score_DriftEnd:
		if (m_pRacer->IsHumanControlled())
		{
			m_lastPickupValue = 0.0f;
		}
		break;
	case HASH_Score_MonkeyballCrushed:
		AddScoringMove(ScoringMove::kMove_MONKEYBALL_CRUSHED, 1.0f, 0x4000, 0);
		break;
	case HASH_Score_DriftchallengeTimeBonus3:
		if (params != 0 && count == 1)
		{
			const float time = params[0].m_float;
			if (ScoringMoveSetup::Drift::minTimeBonusForDrift3 <= time)
			{
				AddScoringMove(ScoringMove::kMove_DRIFTCHALLENGE_TIME_BONUS_3, 1.0f, 0x200, 0);
			}
			else if (ScoringMoveSetup::Drift::minTimeBonusForDrift2 <= time)
			{
				AddScoringMove(ScoringMove::kMove_DRIFTCHALLENGE_TIME_BONUS_2, 1.0f, 0x200, 0);
			}
			else if (ScoringMoveSetup::Drift::minTimeBonusForDrift1 <= time)
			{
				AddScoringMove(ScoringMove::kMove_DRIFTCHALLENGE_TIME_BONUS_1, 1.0f, 0x200, 0);
			}
		}
		// fall through
	case HASH_Score_GoldenaxeCaptured:
		AddScoringMove(ScoringMove::kMove_GOLDENAXE_CAPTURED, 1.0f, 0x40000, 0);
		break;
	case HASH_Score_EndingVersusPerfectwin:
		AddScoringMove(ScoringMove::kMove_ENDING_VERSUS_PERFECTWIN, 1.0f, 0x40, 0);
		break;
	case HASH_Score_TechnicalEvaded:
		if (params == 0 || count != 1)
		{
			break;
		}
		AddScoringMove(ScoringMove::kMove_TECHNICAL_EVADED, 1.0f, 0, 0);
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x47, 0x226, 0x80, 2000);
		}
		m_pRacer->RequestRacerReaction(HASH_React_TechnicalEvade, 0.0f, 1);
		if (m_pRacer->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Fighting Viper", 1, 0);
			if (GetGameMode() == eGameMode_Online && Network_IsNetworkGame())
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Like A Butterfly", 1, 0);
			}
		}
		if ((params[0].m_int == kWPN_ROCKET || params[0].m_int == KWPN_RC_HOMING_MISSILE) && m_pRacer->IsBoosting())
		{
			AddScoringMove(ScoringMove::kMove_TECHNICAL_EVADE_BOOST, 1.0f, 0, 0);
		}
		break;
	case HASH_Score_MonkeyballRestore:
		AddScoringMove(ScoringMove::kMove_MONKEYBALL_RESTORE, 1.0f, 0x4000, 0);
		break;
	case HASH_Score_VsBeatai:
		AddScoringMove(ScoringMove::kMove_VS_BEATAI, 1.0f, 0x40, 0);
		break;
	case HASH_Score_NearMissBoost3:
		AddScoringMove(ScoringMove::kMove_NEAR_MISS_BOOST3, 1.0f, 0, 0);
		break;
	case HASH_Score_PursuitSurvivedwave:
		AddScoringMove(ScoringMove::kMove_PURSUIT_SURVIVEDWAVE, 1.0f, 0x800, 0);
		break;
	case HASH_Score_EndingCaptruethechaoPerfectwin:
		AddScoringMove(ScoringMove::kMove_ENDING_CAPTRUETHECHAO_PERFECTWIN, 1.0f, 0x10, 0);
		break;
	case HASH_Score_EndingSwagTopgun:
		AddScoringMove(ScoringMove::kMove_ENDING_SWAG_TOPGUN, 1.0f, 0x100, 0);
		break;
	case HASH_Score_WiiupursuitEnemyhit:
		if (params != 0 && count == 1)
		{
			switch (params[0].m_int)
			{
			case 1:
				AddScoringMove(ScoringMove::kMove_WIIUPURSUIT_ENEMYHIT, 1.0f, 0x10000, 0);
				break;
			case 2:
				AddScoringMove(ScoringMove::kMove_WIIUPURSUIT_DOUBLEHIT, 1.0f, 0x10000, 0);
				break;
			case 3:
				AddScoringMove(ScoringMove::kMove_WIIUPURSUIT_TRIPLEHIT, 1.0f, 0x10000, 0);
				break;
			default:
				AddScoringMove(ScoringMove::kMove_WIIUPURSUIT_QUADRUPLEHIT, 1.0f, 0x10000, 0);
				break;
			}
		}
		break;
	case HASH_Score_SoaWaveclear:
		AddScoringMove(ScoringMove::kMove_SOA_WAVECLEAR, 1.0f, 0x1000, 0);
		break;
	case HASH_Score_EndingCrazycongaBestcombo:
		AddScoringMove(ScoringMove::kMove_ENDING_CRAZYCONGA_BESTCOMBO, 1.0f, 0x20, 0);
		break;
	case HASH_Score_WeaponHitRacer:
		if (params != 0 && count == 2 && params[0].m_pWeapon != 0 && params[1].m_pRacer != 0)
		{
			HandleWeaponHitRacer(*params[0].m_pWeapon, *params[1].m_pRacer);
		}
		break;
	case HASH_Score_RingraceCleared:
		AddScoringMove(ScoringMove::kMove_RINGRACE_CLEARED, 1.0f, 0x8, 0);
		break;
	case HASH_Score_JetsettagBeathit:
		AddScoringMove(ScoringMove::kMove_JETSETTAG_BEATHIT, 1.0f, 0x2000, 0);
		break;
	case HASH_Score_GoldenaxeLastchickenstanding:
		AddScoringMove(ScoringMove::kMove_GOLDENAXE_LASTCHICKENSTANDING, 1.0f, 0x40000, 0);
		break;
	case HASH_Score_PursuitBreakthrough:
		AddScoringMove(ScoringMove::kMove_PURSUIT_BREAKTHROUGH, 1.0f, 0x10800, 0);
		break;
	case HASH_Score_TechnicalCaughtWeapon:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_CAUGHT_WEAPON, 1.0f, 0, 0);
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x47, 0x226, 0x80, 2000);
		}
		m_pRacer->RequestRacerReaction(HASH_React_WeaponCaught, 0.0f, 1);
		m_revengeIndex = m_pRacer->m_lastAttacker;
		if (m_pRacer->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Billy Catcher", 1, 0);
		}
		break;
	case HASH_Score_JetsettagGotcan:
		AddScoringMove(ScoringMove::kMove_JETSETTAG_GOTCAN, 1.0f, 0x2000, 0);
		break;
	case HASH_Score_Crashed:
		if (params != 0 && count == 1)
		{
			HandleCrash();
		}
		break;
	case HASH_Score_NearMissBoost1:
		AddScoringMove(ScoringMove::kMove_NEAR_MISS_BOOST1, 1.0f, 0, 0);
		break;
	case HASH_Score_WeaponFired:
		if (params != 0 && count == 1)
		{
			HandleWeaponFire(*params[0].m_pLaunch);
		}
		break;
	case HASH_Score_EndingShinobiSolesurvivor:
		AddScoringMove(ScoringMove::kMove_ENDING_SHINOBI_SOLESURVIVOR, 1.0f, 0x8000, 0);
		break;
	case HASH_Score_SwagReturn:
		AddScoringMove(ScoringMove::kMove_SWAG_RETURN, 1.0f, 0x100, 0);
		break;
	case HASH_Score_PlaneBoostRing:
		AddScoringMove(ScoringMove::kMove_PLANE_BOOST_RING, 1.0f, 0, 0);
		break;
	case HASH_Score_NearMissBoost2:
		AddScoringMove(ScoringMove::kMove_NEAR_MISS_BOOST2, 1.0f, 0, 0);
		break;
	case HASH_Score_TechnicalBlocked:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_BLOCKED, 1.0f, 0, 0);
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 0x47, 0x226, 0x80, 2000);
		}
		m_pRacer->RequestRacerReaction(HASH_React_TechnicalBlock, 0.0f, 1);
		if (m_pRacer->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Fighting Viper", 1, 0);
		}
		break;
	case HASH_Score_EndingBattleSolesurvivor:
		AddScoringMove(ScoringMove::kMove_ENDING_BATTLE_SOLESURVIVOR, 1.0f, 0x2, 0);
		break;
	case HASH_Score_CapturechaoStealchao:
		if (params != 0 && count == 1)
		{
			AddScoringMove(params[0].m_int != 0 ? ScoringMove::kMove_CAPTURECHAO_STEALCHAO : ScoringMove::kMove_CAPTURECHAO_GRABCHAO, 1.0f, 0x10, 0);
		}
		break;
	case HASH_Score_EndingPursuitTankbuster:
		AddScoringMove(ScoringMove::kMove_ENDING_PURSUIT_TANKBUSTER, 1.0f, 0x10800, 0);
		break;
	case HASH_Score_BattleResurected:
		AddScoringMove(ScoringMove::kMove_BATTLE_RESURECTED, 1.0f, 0x2, 0);
		break;
	case HASH_Score_TrafficattackLinkbroken:
		AddScoringMove(ScoringMove::kMove_TRAFFICATTACK_LINKBROKEN, 1.0f, 0x80, 0);
		break;
	case HASH_Score_EndingCoopTeamwork:
		if (m_firstFinishAwarded == 0)
		{
			AddScoringMove(ScoringMove::kMove_ENDING_COOP_TEAMWORK, 1.0f, 0, 0);
			m_firstFinishAwarded = 1;
		}
		break;
	case HASH_Score_Overtake:
		if (params != 0 && count == 1)
		{
			HandleOvertake(params[0].m_pRacer);
		}
		break;
	case HASH_Score_BattleLastmanstanding:
		AddScoringMove(ScoringMove::kMove_BATTLE_LASTMANSTANDING, 1.0f, 0x2, 0);
		break;
	case HASH_Score_DemoAllStar:
		AddScoringMove(ScoringMove::kMove_ALLSTAR_DEMO_ACTIVATE, 1.0f, 0, 0);
		break;
	case HASH_Score_EndingMonkeyballCaughtthemall:
		AddScoringMove(ScoringMove::kMove_ENDING_MONKEYBALL_CAUGHTTHEMALL, 1.0f, 0x4000, 0);
		break;
	case HASH_Score_BoostchallengeCheckpointPassed:
		AddScoringMove(ScoringMove::kMove_BOOSTCHALLENGE_CHECKPOINT_PASSED, 1.0f, 0x400, 0);
		break;
	case HASH_Score_EndingJetsettagEliminatebeat:
		AddScoringMove(ScoringMove::kMove_ENDING_JETSETTAG_ELIMINATEBEAT, 1.0f, 0x2000, 0);
		break;
	case HASH_Score_PowerupFlippySurvived:
		if (m_pRacer->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Swirling Ranger!", 1, 0);
		}
		AddScoringMove(ScoringMove::kMove_POWERUP_FLIPPY_SURVIVED, 1.0f, 0, 0);
		break;
	case HASH_Score_EndingWiiupursuitUntouched:
		if (params != 0 && count == 1 && ScoringMoveSetup::WiiUPursuit::minLivesToGetUntouched <= params[0].m_uint)
		{
			AddScoringMove(ScoringMove::kMove_ENDING_WIIUPURSUIT_UNTOUCHED, 1.0f, 0x10000, 0);
		}
		break;
	case HASH_Score_SuperPickup:
		if (m_pRacer->IsHumanControlled())
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Super_Pickup"), 0, 0);
		}
		if (params != 0 && count == 2)
		{
			AddScoringMove(ScoringMove::kMove_TECHNICAL_SUPER_PICKUP, 1.0f, 0, 0);
		}
		break;
	case HASH_Score_Warped:
		if (params != 0 && count == 1)
		{
			HandleWarped(params[0].m_uint);
		}
		break;
	case HASH_Score_GoldenaxeEscaped:
		AddScoringMove(ScoringMove::kMove_GOLDENAXE_ESCAPED, 1.0f, 0x40000, 0);
		break;
	case HASH_Score_JetsettagDroppedcan:
		AddScoringMove(ScoringMove::kMove_JETSETTAG_DROPPEDCAN, 1.0f, 0x2000, 0);
		break;
	case HASH_Score_StartDrift:
		if (params != 0 && count == 1 && m_pRacer->IsHumanControlled() &&
			params[0].m_float != m_lastPickupValue)
		{
			m_lastPickupValue = params[0].m_float;
			AddScoringMove(ScoringMove::kMove_TECHNICAL_SWITCHDRIFT, 1.0f, 0, 0);
		}
		break;
	case HASH_Score_WeaponHitWeapon:
		if (params != 0 && count == 2 && params[0].m_pWeapon != 0 && params[1].m_pWeapon != 0)
		{
			HandleWeaponHitWeapon(*params[0].m_pWeapon, *params[1].m_pWeapon);
		}
		break;
	case HASH_Score_BattleHit:
		AddScoringMove(ScoringMove::kMove_BATTLE_HIT, 1.0f, 0x2, 0);
		break;
	case HASH_Score_SoaGunshipdown:
		if (params != 0 && count == 1)
		{
			if (params[0].m_int == 1)
			{
				AddScoringMove(ScoringMove::kMove_SOA_GUNSHIPDOWN, 1.0f, 0x1000, 0);
			}
			else if (params[0].m_int == 2)
			{
				AddScoringMove(ScoringMove::kMove_SOA_CRUISERDOWN, 1.0f, 0x1000, 0);
			}
		}
		break;
	case HASH_Score_KnockoutLatepass:
		if (params != 0 && count == 1)
		{
			if (params[0].m_float <= ScoringMoveSetup::Knockout::maxTimeForLatePass)
			{
				AddScoringMove(ScoringMove::kMove_KNOCKOUT_LATEPASS, 1.0f, 4, 0);
			}
			AddScoringMove(ScoringMove::kMove_KNOCKOUT_PASSEDBOMB, 1.0f, 4, 0);
		}
		break;
	case HASH_Score_Stunt:
		if (params != 0 && count == 5)
		{
			unsigned int tricks = params[0].m_uint;
			if (4 < tricks)
			{
				tricks = 4;
			}
			unsigned int stunts[4];
			stunts[0] = params[1].m_uint;
			stunts[1] = params[2].m_uint;
			stunts[2] = params[3].m_uint;
			stunts[3] = params[4].m_uint;
			HandleStunt(tricks, stunts);
		}
		break;
	case HASH_Score_EndingShinobiMostcaptures:
		AddScoringMove(ScoringMove::kMove_ENDING_SHINOBI_MOSTCAPTURES, 1.0f, 0x8000, 0);
		break;
	case HASH_Score_TimeAdded:
		AddScoringMove(ScoringMove::kMove_TIME_ADDED, 1.0f, 0, 0);
		break;
	case HASH_Score_EndingGoldenaxeFirstescape:
		AddScoringMove(ScoringMove::kMove_ENDING_GOLDENAXE_FIRSTESCAPE, 1.0f, 0x40000, 0);
		break;
	case HASH_Score_CrazycongaBreak:
		AddScoringMove(ScoringMove::kMove_CRAZYCONGA_BREAK, 1.0f, 0x20, 0);
		break;
	case HASH_Score_CapturechaoDropchao:
		AddScoringMove(ScoringMove::kMove_CAPTURECHAO_DROPCHAO, 1.0f, 0x10, 0);
		break;
	case HASH_Score_SpecialStickerAwarded:
		if (params != 0 && count == 1)
		{
			const StickerInfo* const sticker = GameDatabase::GetStickerFromName(params[0].m_string);
			AddScoringMove(ScoringMove::kMove_SPECIAL_STICKER_AWARDED, 1.0f, 0, sticker != 0 ? static_cast<int>(sticker->m_nameHash) : 0);
		}
		break;
	case HASH_Score_EndingMonkeyballSolesurvivor:
		AddScoringMove(ScoringMove::kMove_ENDING_MONKEYBALL_SOLESURVIVOR, 1.0f, 0x4000, 0);
		break;
	case HASH_Score_CrazycongaAwesomereturn:
		if (params != 0 && count == 1)
		{
			const unsigned int dancers = params[0].m_uint;
			if (dancers >= ScoringMoveSetup::CrazyConga::minDancersReturnedForAwesome)
			{
				AddScoringMove(ScoringMove::kMove_CRAZYCONGA_AWESOMERETURN, 1.0f, 0x20, 0);
			}
			else if (dancers >= ScoringMoveSetup::CrazyConga::minDancersReturnedForGreat)
			{
				AddScoringMove(ScoringMove::kMove_CRAZYCONGA_GREATRETURN, 1.0f, 0x20, 0);
			}
			else if (dancers >= ScoringMoveSetup::CrazyConga::minDancersReturnedForGood)
			{
				AddScoringMove(ScoringMove::kMove_CRAZYCONGA_GOODRETURN, 1.0f, 0x20, 0);
			}
			AddScoringMove(ScoringMove::kMove_CRAZYCONGA_COLLECTED, static_cast<float>(params[0].m_uint), 0x20, 0);
		}
		break;
	case HASH_Score_EndingGoldenaxeCaughtthemall:
		AddScoringMove(ScoringMove::kMove_ENDING_GOLDENAXE_CAUGHTTHEMALL, 1.0f, 0x40000, 0);
		break;
	case HASH_Score_CrazycongaSteal:
		AddScoringMove(ScoringMove::kMove_CRAZYCONGA_STEAL, 1.0f, 0x20, 0);
		break;
	case HASH_Score_TechnicalDrift1:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_DRIFT_1, 1.0f, 0, 0);
		break;
	case HASH_Score_SwagSaved:
		AddScoringMove(ScoringMove::kMove_SWAG_SAVED, 1.0f, 0x100, 0);
		break;
	case HASH_Score_ShinobiConverted3:
		if (params != 0 && count == 2)
		{
			const unsigned int value = params[0].m_uint;
			if (value >= 3)
			{
				AddScoringMove(ScoringMove::kMove_SHINOBI_CONVERTED_3, 1.0f, 0x8000, 0);
			}
			else if (value >= 2)
			{
				AddScoringMove(ScoringMove::kMove_SHINOBI_CONVERTED_2, 1.0f, 0x8000, 0);
			}
			else if (value != 0)
			{
				AddScoringMove(ScoringMove::kMove_SHINOBI_CONVERTED_1, 1.0f, 0x8000, 0);
			}
			if (params[1].m_int != 0)
			{
				AddScoringMove(ScoringMove::kMove_SHINOBI_ASSASSIN, 1.0f, 0x8000, 0);
			}
		}
		break;
	case HASH_Score_EndingGpSeriesleader:
		AddScoringMove(ScoringMove::kMove_ENDING_GP_SERIESLEADER, 1.0f, 0, 0);
		break;
	case HASH_Score_TechnicalDrift3:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_DRIFT_3, 1.0f, 0, 0);
		break;
	case HASH_Score_VsDominated:
		AddScoringMove(ScoringMove::kMove_VS_DOMINATED, 1.0f, 0x40, 0);
		break;
	case HASH_Score_EndingTrafficattackUntouched:
		AddScoringMove(ScoringMove::kMove_ENDING_TRAFFICATTACK_UNTOUCHED, 1.0f, 0x80, 0);
		break;
	case HASH_Score_BattleTakedown:
		AddScoringMove(ScoringMove::kMove_BATTLE_TAKEDOWN, 1.0f, 0x2, 0);
		break;
	case HASH_Score_MonkeyballLastmanstanding:
		AddScoringMove(ScoringMove::kMove_MONKEYBALL_LASTMANSTANDING, 1.0f, 0x4000, 0);
		break;
	case HASH_Score_TechnicalDrift2:
		AddScoringMove(ScoringMove::kMove_TECHNICAL_DRIFT_2, 1.0f, 0, 0);
		break;
	case HASH_Score_BoatBoostGate:
		AddScoringMove(ScoringMove::kMove_BOAT_BOOST_GATE, 1.0f, 0, 0);
		break;
	case HASH_Score_Overtaken:
		if (params != 0 && count == 1)
		{
			m_inFirstPlace = 0;
			m_firstPlaceTimer = 0.0f;
		}
		break;
	case HASH_Score_EndingSoaTopgun:
		AddScoringMove(ScoringMove::kMove_ENDING_SOA_TOPGUN, 1.0f, 0x1000, 0);
		break;
	case HASH_Score_EndingDiftchallengePerfectdrift:
		AddScoringMove(ScoringMove::kMove_ENDING_DIFTCHALLENGE_PERFECTDRIFT, 1.0f, 0x200, 0);
		break;
	case HASH_Score_SwagWaveclear:
		AddScoringMove(ScoringMove::kMove_SWAG_WAVECLEAR, 1.0f, 0x100, 0);
		break;
	case HASH_Score_PursuitHitbadnik:
		AddScoringMove(ScoringMove::kMove_PURSUIT_HITBADNIK, 1.0f, 0x10800, 0);
		break;
	case HASH_Score_AllStarMedal:
		AddScoringMove(ScoringMove::kMove_ALLSTAR_MEDAL, 1.0f, 0, 0);
		if (m_pRacer->IsHumanControlled())
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_COIN, 0, 0, 0);
		}
		break;
	case HASH_Score_EndingJetsettagUntouchable:
		AddScoringMove(ScoringMove::kMove_ENDING_JETSETTAG_UNTOUCHABLE, 1.0f, 0x2000, 0);
		break;
	case HASH_Score_JetsettagTagged:
		AddScoringMove(ScoringMove::kMove_JETSETTAG_TAGGED, 1.0f, 0x2000, 0);
		break;
	}
}

void ScoringMoveService::UpdateService(float dt)
{
	m_hitTimer += dt;
	m_sinceFirstPlaceHit += dt;
	m_overtakeTimer += dt;
	m_airTime += dt;
	m_areaWeaponTimer += dt;
	m_stuntComboTimer += dt;
	UpdateJumpTimer(dt);
	UpdateCrashMonitor(dt);
	UpdateInFirstPlaceTimer(dt);
	UpdateChallenges();
	UpdateBoostTimer(dt);
	ProcessQueue(dt);
	if (static_cast<char>(m_areaWeaponFlag) != 0 && m_areaWeaponTimer > 0.125f)
	{
		const int type = m_areaWeaponType;
		const unsigned int count = m_mostRacersHit;
		if (type == 0x1E)
		{
			if (count >= ScoringMoveSetup::minPlayersHitWithBlast3)
			{
				AddScoringMove(ScoringMove::kMove_POWERUP_BLAST_TRIPLE, 1.0f, 0, 0);
			}
			else if (count >= ScoringMoveSetup::minPlayersHitWithBlast2)
			{
				AddScoringMove(ScoringMove::kMove_POWERUP_BLAST_DOUBLE, 1.0f, 0, 0);
			}
			else if (count >= ScoringMoveSetup::minPlayersHitWithBlast1)
			{
				AddScoringMove(ScoringMove::kMove_POWERUP_BLAST, 1.0f, 0, 0);
			}
		}
		else if (type == 0x18)
		{
			if (count >= ScoringMoveSetup::minPlayersHitWithBomb1)
			{
				AddScoringMove(ScoringMove::kMove_POWERUP_BOMB, 1.0f, 0, 0);
			}
		}
		else if (type == 0x20 && count >= 3)
		{
			AddScoringMove(ScoringMove::kMove_POWERUP_WARP_TRIPLE, 1.0f, 0, 0);
		}
		m_mostRacersHit = 0;
		m_areaWeaponFlag = 0;
		m_areaWeaponType = -1;
	}
	if (m_lastWeaponTime != -1.0f && m_pRacer->m_index != m_lastWeaponId)
	{
		const float distance = m_pRacer->m_lineTracker.GetTrackDistTo(m_lastWeaponTime);
		if (distance < -ScoringMoveSetup::minDistanceAfterSwarmToEvade)
		{
			AddScoringMove(ScoringMove::kMove_TECHNICAL_EVADE_BEES, 1.0f, 0, 0);
			m_lastWeaponId = -1;
			m_lastWeaponTime = -1.0f;
		}
	}
}

// A record of the move table (the static initializer builds all 178): the move, its score, name
// and text (0x80 characters, cleared without one), level, enabled, the total it counts towards,
// audience event, all-star value, announcer shout and whether the shout depends on the level; no
// tallies or value yet, and the name's hash.

ScoringMove::ScoringMove(int id, int score, const char* name, const char* text, int level, int enabled, int total,
	int audienceEvent, unsigned int allStarValue, int shout, unsigned int shoutByLevel)
{
	m_id = id;
	m_name = name;
	m_total = total;
	m_score = score;
	m_audienceEvent = audienceEvent;
	m_level = level;
	m_enabled = enabled;
	m_shoutByLevel = shoutByLevel;
	m_allStarValue = allStarValue;
	m_shout = shout;
	m_value = 0;
	for (int i = 0; i < kNumTallies; ++i)
	{
		m_tallies[i] = 0;
	}
	if (text != 0)
	{
		strcpy_s(m_text, sizeof(m_text), text);
	}
	else
	{
		memset(m_text, 0, sizeof(m_text));
	}
	m_nameHash = Hash(m_name);
}
