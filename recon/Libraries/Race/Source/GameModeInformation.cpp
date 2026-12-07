// Small queries about the current game: the front end's selected mode mapped to the game mode enum, the
// event type bit of the current event (looked up by the event's name hash), whether the grand prix has run
// its last round, and whether the world tour event was passed (asked of the game type, with -1).
// These are free functions (no class in the symbols), declared in GameModeInformation.h. The event name
// hashes are those of event names whose strings are not known; g_pCurrentEvent is the pointer (first word:
// the event's name hash).
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "GameEventTypeHashes.h"
#include "Libraries/Race/Source/RacingGame/TrackHashes.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "GrandPrixTournament.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

int GetGameMode()
{
	switch (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode)
	{
	case ::eFrontEndMode_SingleRace:
		return ::eGameMode_SingleRace;
	case ::eFrontEndMode_WorldTour:
		return ::eGameMode_WorldTour;
	case ::eFrontEndMode_GrandPrix:
		return ::eGameMode_GrandPrix;
	case ::eFrontEndMode_TimeAttack:
		return ::eGameMode_TimeAttack;
	case ::eFrontEndMode_Online:
		return ::eGameMode_Online;
	case ::eFrontEndMode_PartyPlay:
		return ::eGameMode_PartyPlay;
	default:
		return ::eGameMode_None;
	}
}

int GetEventType()
{
	switch (g_GameConfig.m_pEvent->m_nameHash)
	{
	case HASH_SingleRace: return 1;
	case HASH_BattleArena: return 2;
	case HASH_BattleRace: return 2;
	case HASH_Knockout: return 4;
	case HASH_RingRace: return 8;
	case HASH_CaptureTheChao: return 0x10;
	case HASH_CrazyConga: return 0x20;
	case HASH_Versus: return 0x40;
	case HASH_Overtake: return 0x80;
	case HASH_Swag: return 0x100;
	case HASH_DriftChallenge: return 0x200;
	case HASH_BoostChallenge: return 0x400;
	case HASH_Pursuit: return 0x800;
	case HASH_SkiesOfArcadia: return 0x1000;
	case HASH_JetSetTag: return 0x2000;
	case HASH_BillyHatcher: return 0x4000;
	case HASH_billyhatcher: return 0x4000;
	case HASH_monkeyball: return 0x4000;
	case HASH_shinobi: return 0x8000;
	case HASH_Shinobi: return 0x8000;
	case HASH_WiiUPursuit: return 0x10000;
	case HASH_HotLapWT: return 0x20000;
	case HASH_TimeTrial: return 0x20000;
	case HASH_HotLap: return 0x20000;
	case HASH_GoldenAxe: return 0x40000;
	case HASH_goldenaxe: return 0x40000;
	case HASH_BoostRace: return 0x80000;
	default: return 0;
	}
}

int IsFinalRoundComplete()
{
	return GrandPrixTournament::m_NumRounds <= GrandPrixTournament::m_CurrentRound;
}

unsigned int IsWorldTourPassed()
{
	return RaceHandler::m_pGameType->Succeeded(-1);
}