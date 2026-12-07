// After a time trial the best time goes to the leaderboard: the first racer that is not AI or remote (states
// 7, 8 and 9 skipped) gives the user record, the time must beat the old best (or there was none), stay under
// five minutes and not be suspiciously fast for the track (the table gives each track's factor; under
// (factor - 1) * 0.75 seconds the game type's times are cleared instead). The board is the track number - 1,
// or + 0x14 when mirrored. Stage 1 then polls the write; 5 and 6 end, 6 also after a failed start.
// The stage names, g_TimeTrialTrackFactors and the record layout are descriptive.
#include "GameState_PostResults.h"
#include "PartyManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "PopupHelper_functions.h"
#include <math.h>

#include "NetBoardsUserData.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/RacingGame/SpectreService.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeClockManager.h"
#include "GameState_PostResultsOnline.h"
#include "User.h"
#include "UserManager.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Finisher.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cPartyPlayGameModeSelect.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

struct TimeTrialTrackFactor
{
	int m_track;
	float m_factor;
};

TimeTrialTrackFactor g_TimeTrialTrackFactors[25] =
{
	{ Hash("afterburner"), 56.112f },
	{ Hash("asnfinale"), 74.856f },
	{ Hash("billyhatcher"), 53.001f },
	{ Hash("burningrangers"), 36.225f },
	{ Hash("classic_a"), 51.564f },
	{ Hash("classic_b"), 49.656f },
	{ Hash("classic_c"), 67.235f },
	{ Hash("classic_d"), 47.523f },
	{ Hash("goldenaxe"), 79.853f },
	{ Hash("houseofthedead"), 76.422f },
	{ Hash("jetsetradio"), 46.468f },
	{ Hash("monkeyball"), 56.235f },
	{ Hash("nights"), 70.564f },
	{ Hash("outrun"), 66.856f },
	{ Hash("panzerdragoon"), 58.654f },
	{ Hash("samba"), 49.326f },
	{ Hash("seasidehill2"), 30.069f },
	{ Hash("shinobi"), 59.658f },
	{ Hash("skiesofarcadia"), 60.589f },
	{ Hash("skysanctuary"), 58.265f },
	{ Hash("starlightcarnival"), 60.002f },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 }
};      // 0x00C51828

namespace
{
	const float kMaxTime = 300.0f;
	const float kDefaultMinimum = 21.80175f;

	const unsigned int kRecordingSize = 0x3000;
}

GameState_PostResults::GameState_PostResults()
{
	m_stage = kStage_Idle;
	m_resetTimeout = 0.0f;
	m_elapsed = 0.0f;
	m_limit = 0.0f;
	m_pRecording = 0;
}

void GameState_PostResults::OnEnter()
{
	const float kTimeout = 10.0f;
	m_timeout = kTimeout;
	Racer* racer = 0;
	if (RaceHandler::m_iNumActiveRacers != 0)
	{
		unsigned int i = 0;
		int state;
		do
		{
			racer = RaceHandler::GetCar(i);
			state = racer->m_control;
		} while ((state == EControlType_AI || state == EControlType_RemoteAI || state == EControlType_Remote) && ++i != RaceHandler::m_iNumActiveRacers);
	}
	m_limit = 10.0f;
	m_resetTimeout = kTimeout;
	m_elapsed = 0.0f;
	m_stage = kStage_Done;
	if (racer == 0 || !PartyManager::IsNetworkAvailableForMaster(false))
	{
		return;
	}
	const RacerInfo* const user = racer->m_pRacerInfo;
	const float oldBest = GetOldBestCurrentTimeTrialTime();
	float best = GetBestCurrentTimeTrialTime();
	float minimum = kDefaultMinimum;
	for (unsigned int i = 0; i < 25; ++i)
	{
		if (g_TimeTrialTrackFactors[i].m_track == static_cast<int>(RaceHandler::m_pTrack->m_pInfo->m_nameHash))
		{
			minimum = (g_TimeTrialTrackFactors[i].m_factor - 1.0f) * 0.75f;
			break;
		}
	}
	if (best < minimum && RaceHandler::m_pGameType != 0 && GetGameMode() == eGameMode_TimeAttack)
	{
		for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
		{
			static_cast<Race_GameTypeHotLap*>(RaceHandler::m_pGameType)->m_lapRecords[i][3] = kNoTime;
			best = kNoTime;
		}
	}
	if (((user != 0 && best < oldBest) || (oldBest <= 0.0f && best != kNoTime) || (oldBest == kNoTime && best != kNoTime)) &&
		best < kMaxTime)
	{
		const unsigned int score = static_cast<unsigned int>(best * 1000.0f);
		const int trackNumber = RaceHandler::m_pTrack->m_pInfo->m_networkId;
		int board = trackNumber - 1;
		if (g_GameConfig.m_mirrored != 0)
		{
			board = trackNumber + 0x14;
		}
		SumoNet::NetBoards::UserData record;
		record.m_values[0] = static_cast<unsigned int>(user->m_networkId + 1);
		record.m_values[1] = 0;
		for (int i = 0; i < 8; ++i)
		{
			record.m_values[2 + i] = 0;
		}
		PopupHelper::PlayOnLoadSaveIcon();
		const int started = Leaderboards_StartWrite(1, board, score, &record);
		m_stage = started != -1 ? kStage_Writing : kStage_Done;
		return;
	}
	m_stage = kStage_NotPosted;
}

namespace
{
	// kept: the popup's close callback, a real function of the original (pushed by OnUpdate).
	void OnUnableToPostClosed(void* data, int)
	{
		static_cast<GameState_PostResults*>(data)->m_stage = GameState_PostResults::kStage_Done;
	}
}

// OnUpdate runs the posting stages: 1 polls the score write (timing out to 8 after the stored time; done
// goes to 2, failed to 6), 2 notes the ghost board rank (written as 0 when there was none), takes the user's
// spectre recording (0x3000 bytes) and starts the attachment upload (under 999.999 seconds only; 5 when
// slower, 6 when there is no recording or the start failed, else 3 with a fresh timeout), 3 polls the upload
// (done 4, failed 7), 4 .. 6 free the recording, stop the saving icon and leave for state 0x14, 7 shows
// "unable to post" (closing it goes to 6) and waits in 9, 8 (timed out) goes to 6.
void GameState_PostResults::OnUpdate()
{
	PopUpManager* const popups = PopUpManager::ms_pSE_RTTI_SINGLETON;
	switch (m_stage)
	{
	case kStage_Writing:
	{
		m_elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_elapsed;
		if (m_elapsed >= m_limit)
		{
			m_stage = kStage_TimedOut;
		}
		const int result = Leaderboards_UpdateWrite();
		if (result == 1 || result == -1)
		{
			m_stage = result == -1 ? kStage_Done : kStage_Written;
			return;
		}
		break;
	}
	case kStage_Written:
	{
		if (g_ASNProfile != 0)
		{
			const bool mirrored = g_GameConfig.m_mirrored != 0;
			const unsigned int track = RaceHandler::m_pTrack->m_pInfo->m_nameHash;
			unsigned int rank = mirrored;
			g_ASNProfile->ReadGhostLeaderboardRank(track, rank, mirrored);
			if (rank == 0xFFFFFFFF)
			{
				g_ASNProfile->WriteGhostLeaderboardRank(track, 0, mirrored);
			}
		}
		if (RaceHandler::m_iNumActiveRacers == 0)
		{
			break;
		}
		Racer* racer;
		int i = 0;
		int state;
		do
		{
			racer = RaceHandler::GetCar(i);
			state = racer->m_control;
		} while ((state == EControlType_AI || state == EControlType_RemoteAI || state == EControlType_Remote) && ++i != RaceHandler::m_iNumActiveRacers);
		SpectreService* const spectre = static_cast<SpectreService*>(
			racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
		const unsigned int score = static_cast<unsigned int>(GetBestCurrentTimeTrialTime() * 1000.0f);
		if (score >= 999999)
		{
			m_stage = kStage_NotPosted;
			return;
		}
		int board = RaceHandler::m_pTrack->m_pInfo->m_networkId - 1;
		if (g_GameConfig.m_mirrored != 0)
		{
			board += 0x15;
		}
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		m_pRecording = g_pGlobalAllocator->Alloc(kRecordingSize, 4, 1, 0);
		const unsigned int size = spectre->GetRecordingData(m_pRecording);
		if (size == 0)
		{
			m_stage = kStage_Done;
			return;
		}
		const int started = Leaderboards_StartWriteAttachment(1, board, score, m_pRecording, size);
		m_stage = started != -1 ? kStage_WritingAttachment : kStage_Done;
		m_limit = m_timeout;
		m_resetTimeout = m_timeout;
		m_elapsed = 0.0f;
		break;
	}
	case kStage_WritingAttachment:
	{
		m_elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_elapsed;
		if (m_elapsed >= m_limit)
		{
			m_stage = kStage_TimedOut;
		}
		const int result = Leaderboards_UpdateWriteAttachment();
		if (result == 1 || result == -1)
		{
			m_stage = result != -1 ? kStage_Posted : kStage_Failed;
			return;
		}
		break;
	}
	case kStage_Failed:
		popups->PostOpenRequest(Hash("kDIALOG_NETWORK_UNABLETOPOST"), OnUnableToPostClosed, this, -1, 0, 0, -1, 0);
		m_stage = kStage_Popup;
		return;
	case kStage_TimedOut:
		m_stage = kStage_Done;
		return;
	case kStage_Posted:
	case kStage_NotPosted:
	case kStage_Done:
		if (m_pRecording != 0)
		{
			MemFreeTemp(m_pRecording);
			m_pRecording = 0;
		}
		PopupHelper::PlayOffLoadSaveIcon();
		Goto(StateID_ShowResultsTimeAttack);
		return;
	}
}

// 0x00818520 folded into GameState_PostResultsOnline::OnExit on PC (identical code)
void GameState_PostResults::OnExit()
{
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
	if (user != 0)
	{
		user->ClearMatchmakingPlayedFlags();
		g_ASNProfile->OnSave();
	}
}
