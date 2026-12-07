// Identifiers that are not from the matched symbols are
// descriptive guesses: ValidateLevel (the function has no symbol), m_fruitMachineState,
// m_levelValidated, SlDebugPrintfNoLevel, SlDebugPrintf, RaceHandler::Disable3DRendering, the g_*
// stand-in declarations for globals and the k* constants.
//
// The source lines 0x30, 0x54 and 0x7E passed to the trace output are the original file's line
// numbers of the three trace statements.
#include "CameoObjectManager.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameDataLoader.h"
#include "Libraries/Race/Source/GameManager.h"
#include "GameState_LoadGameData.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SeCore/Common/SeNodeBase.h"
#include "TrackManager.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SeApp.h"
#include "SeRender/Common/SeEntity.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// value of m_fruitMachineState (what cFrontEndManager::SetupFruitMachineScene returned)
	// for which the fruit machine is driven from OnUpdate
	const int kFruitMachine_Running = 1;
}

void GameState_LoadGameData::OnEnter()
{
	m_fruitMachineState = cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetupFruitMachineScene();

	CameoObjectManager::ms_pSE_RTTI_SINGLETON->m_enabled = 0;
	TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_enabled = 0;

	RaceHandler::PreLoadCreateGameWorld();
	RaceHandler::SetFullScreen(false);
	RaceHandler::Disable3DRendering();

	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameStateLoadGameData.cpp", 0x30);
	SlDebugPrintf(SlDebugLevel_Info, "-> GameState_LoadGameData OnEnter. Starting to load game resources!");

	GameDataLoader::Reset();
	GameDataLoader::LoadGameResources();
	GameManager::ms_pSE_RTTI_SINGLETON->StickersReset();

	RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_LOADING);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Loading, OutputRouting_Main);

	m_levelValidated = 0;
}

void GameState_LoadGameData::OnExit()
{
	CameoObjectManager::ms_pSE_RTTI_SINGLETON->m_enabled = 1;
	CameoObjectManager::ms_pSE_RTTI_SINGLETON->SetUpFlagMan();
	TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_enabled = 1;
	SeNodeBase::ResolveNodes();
}

// ValidateLevel (once, m_levelValidated): unless the tools are running (SeApp flag), the game manager checks
// the race's track (the name of the game config's track info); an invalid level is traced. (The original
// first calls a member of the world's track manager, whose body always returns 0; that call is left out.)
void GameState_LoadGameData::ValidateLevel()
{
	if (m_levelValidated != 0 || RaceHandler::m_pWorld->m_pTrackManager->IsLoading() != 0 ||
		SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		return;
	}
	SlStringT<char> level(g_GameConfig.m_pTrack->m_pTrackDirectory);
	const int valid = GameManager::ValidateGame(SePtr<SeInstanceEntityNode>(), &level, 0);
	m_levelValidated = 1;
	if (valid == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameStateLoadGameData.cpp", 0x7E);
		SlDebugPrintf(SlDebugLevel_Info, "-> GameState_LoadGameData Level Invalid!");
	}
}

void GameState_LoadGameData::OnUpdate()
{
	if (GameDataLoader::IsLoadingFinished() &&
		(m_fruitMachineState == 0 || cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasFinishedFruitMachine()))
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameStateLoadGameData.cpp", 0x54);
		SlDebugPrintf(SlDebugLevel_Info, "-> GameState_LoadGameData loading finished.");
		ValidateLevel();
		Goto(StateID_SetupGameData);
	}
	else if (m_fruitMachineState == kFruitMachine_Running)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->FruitMachineHandler();
	}
}
