// After a Grand Prix the state writes the finishing time of the best racer who is still racing to the leaderboard,
// shows the saving icon while that runs, and then goes to state 0x10. m_writeState: 0 = nothing written yet, 1 = write
// started, 2 = finished or nothing to write, 3 = the write could not be started or failed.
#include "GameState_PostResultsGrandPrix.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "PopupHelper_functions.h"
#include "NetBoardsUserData.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/Frontend/cGrandPrixSelect.h"
#include "LeaderboardFEHelpers.h"
#include "VehicleAudioTweaks.h"

// 0x00752420, Libraries/Race/Source/Frontend/cPopupHelper.cpp

namespace
{
	const float kMaxValidTime = 3600.0f;                // seconds
	const double kMillisecondsPerSecond = 1000.0;
}

GameState_PostResultsGrandPrix::GameState_PostResultsGrandPrix()
{
	m_writeState = GrandPrixWriteState_None;
}

void GameState_PostResultsGrandPrix::OnUpdate()
{
	if (m_writeState == GrandPrixWriteState_Writing)
	{
		const int result = Leaderboards_UpdateWrite();
		if (result == 1 || result == -1)
		{
			m_writeState = result == -1 ? GrandPrixWriteState_Failed : GrandPrixWriteState_Done;
		}
	}
	else if (static_cast<unsigned int>(m_writeState - GrandPrixWriteState_Done) <= 1)
	{
		GotoState(StateID_ShowResultsGrandPrix);
		PopupHelper::PlayOffLoadSaveIcon();
	}
}

// with no active racers the write state is left as it is
void GameState_PostResultsGrandPrix::OnEnter()
{
	unsigned int index = 0;
	int racerIndex = -1;
	Racer* car = 0;

	if (RaceHandler::m_iNumActiveRacers != 0)
	{
		// the first racer not AI- or remotely controlled; if there is none, -1 and the last racer
		do
		{
			car = RaceHandler::GetCar(static_cast<int>(index));
			const int control = car->m_control;
			if (control != EControlType_AI && control != EControlType_Remote && control != EControlType_RemoteAI)
			{
				racerIndex = static_cast<int>(index);
				break;
			}
			++index;
		} while (index != RaceHandler::m_iNumActiveRacers);

		RacerInfo* const user = car->m_pRacerInfo;
		const float time = GrandPrixTournament::GetRacerTime(static_cast<unsigned int>(racerIndex), -1);

		if (user != 0 && time > 0.0f && time < kMaxValidTime)
		{
			const unsigned int score = static_cast<unsigned int>(static_cast<__int64>(time * kMillisecondsPerSecond));

			SumoNet::NetBoards::UserData userData;
			userData.m_values[0] = static_cast<unsigned int>(user->m_networkId + 1);
			userData.m_values[1] = GameManager::m_GameConfig.m_difficulty;
			for (int i = 0; i < 8; ++i)
			{
				userData.m_values[2 + i] = 0;
			}

			const int started = Leaderboards_StartWrite(0, static_cast<int>(cGrandPrixSelect::m_uiSelectedGP), score, &userData);
			m_writeState = started == -1 ? GrandPrixWriteState_Failed : GrandPrixWriteState_Writing;
			PopupHelper::PlayOnLoadSaveIcon();
			return;
		}
		m_writeState = GrandPrixWriteState_Done;
	}
}
