#include "CSizedStringGen.inl"
#include "AnimSequenceManager.h"
#include "CSizedStringGen.h"
#include "GameDataLoader.h"
#include "GameManager.h"
#include "StateMachine.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "GameModeInformation.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "SceneHelper.h"
#include "VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>

namespace
{
	enum
	{
		kState_WaitForResources = 0,    // wait for the dynamic UI resources, then build the scene
		kState_ButtonBarIn = 1,         // wait for the button bar to finish appearing
		kState_Showing = 2,             // wait for the display time or a skip press
		kState_ButtonBarOut = 3,        // wait for the button bar to finish going away
		kState_Leave = 4,               // go to the next game state
		kState_SceneRequested = 5       // set just before CreateScene; behaves like kState_Leave
	};

	const int kPodiumPlaces = 3;
	const int kStickersPerPlayer = 3;

	const unsigned int kNameBufferSize = 64;
}

CSceneHelper g_TopThreeSequence;  // 0x00C50B68  only used by this file

void GameState_ShowTopThree::OnEnter()
{
	m_state = kState_Leave;
}

void GameState_ShowTopThree::OnUpdate()
{
	m_animSequence.OnUpdate();

	m_timer += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;

	if (GetSceneManager() == 0 && m_state != kState_SceneRequested)
	{
		return;
	}

	switch (m_state)
	{
	case kState_WaitForResources:
		if (GameDataLoader::IsLoadedDynamicUIResources())
		{
			m_state = kState_SceneRequested;
			if (g_TopThreeSequence.CreateScene("TOP_3_SEQUENCE", true, 0))
			{
				char objectName[64];
				const char* placeNames[kPodiumPlaces] = { "1ST", "2ND", "3RD" };

				int numPlaces = RaceHandler::m_iNumActiveRacers;
				if (numPlaces >= kPodiumPlaces)
				{
					numPlaces = kPodiumPlaces;
				}

				for (int place = kPodiumPlaces - 1; place >= numPlaces; --place)
				{
					const char* const placeName = placeNames[place];
					g_TopThreeSequence.HideObject(placeName, true);
					sprintf(objectName, "GAMERTAG_%s", placeName);
					g_TopThreeSequence.HideObject(objectName, true);
					for (int sticker = kStickersPerPlayer; sticker != 0; --sticker)
					{
						sprintf(objectName, "STICKER_%d_%s", sticker, placeName);
						g_TopThreeSequence.HideObject(objectName, true);
					}
				}

				// fill in the gamer tag and stickers of the places that are taken
				for (int place = numPlaces; place != 0;)
				{
					--place;
					if (&RaceHandler::m_pRacePositions[place] != 0)
					{
						const char* const placeName = placeNames[place];
						sprintf(objectName, "GAMERTAG_%s", placeName);
						strcpy_s(m_pNameString->m_pBuffer,
							kNameBufferSize, GetTopThreePlayerNameString(place));
						g_TopThreeSequence.ChangeObjectString(objectName, m_pNameString);
						for (int sticker = kStickersPerPlayer; sticker != 0;)
						{
							--sticker;
							sprintf(objectName, "STICKER_%d_%s", sticker + 1, placeName);
							g_TopThreeSequence.SetNewTexture(objectName, GetTopThreePlayerSticker(place, sticker),
								"STICKERSIMAGES");
						}
					}
					else
					{
						sprintf(objectName, "POS_%d", place + 1);
						g_TopThreeSequence.HideObject(objectName, true);
					}
				}

				m_state = kState_ButtonBarIn;
			}
		}
		break;

	case kState_ButtonBarIn:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			m_state = kState_Showing;
		}
		break;

	case kState_Showing:
		if (m_timer >= m_displayTime || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1))
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
			m_state = kState_ButtonBarOut;
		}
		break;

	case kState_ButtonBarOut:
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			m_state = kState_Leave;
		}
		break;

	case kState_Leave:
	case kState_SceneRequested:
		switch (GetGameMode())
		{
		case eGameMode_Online:
			GotoState(StateID_ShowResultsMatchMaking);
			break;
		case eGameMode_PartyPlay:
			GotoState(StateID_ShowResultsPartyPlay);
			break;
		case eGameMode_SingleRace:
			GotoState(StateID_ShowResultsSingleRace);
			break;
		case eGameMode_GrandPrix:
			GotoState(StateID_ShowResultsGrandPrix);
			break;
		default:
			GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
			break;
		}
		break;
	}
}
