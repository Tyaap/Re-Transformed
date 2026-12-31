#include "cGameDatabaseHelpers.h"
#include "GPEventInfo.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/UserManager.h"
#include "WTBaseNodeInfo.h"
#include "Libraries/Race/Source/WTEventInfo.h"
#include "cASNProfile.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cLoadingScreen.h"
#include "cMainMenuScene.h"
#include "cStartGame.h"
#include "Libraries/Race/Source/SartTestHooks.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "cLobby.h"
#include "cPartyPlayChooseNetType.h"
#include "SlCore/Common/SlStringT.h"
#include "cGrandPrixSelect.h"
#include "cPartyPlayGameModeSelect.h"
#include "cSingleRaceTrackSelect.h"
#include "cTimeAttackSelect.h"
#include "cWorldTourChapterSelect.h"
#include "cWorldTourSelectEvent.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <vector>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

namespace
{
	// Guessed: the names. The scene's steps in m_updateStep: beginning, starting the chosen mode (until the memory card is
	// idle), waiting for matchmaking's save.
	enum
	{
		kStep_Begin = 0,
		kStep_Launch = 1,
		kStep_WaitMatchmaking = 2
	};

	const unsigned int kNoPlayer = 0xFF;

	enum
	{
		kMode_QuickRace = 1,
		kMode_WorldTour = 2,
		kMode_GrandPrix = 3,
		kMode_TimeAttack = 4,
		kMode_Matchmaking = 5,
		kMode_PartyPlay = 6
	};

	// a network player's racer; not in the original: the first with a network id for a number no racer has (the players send
	// the numbers)
	RacerInfo* NetworkRacer(unsigned int player)
	{
		RacerInfo* racer = GameDatabase::GetRacerFromNetworkID(static_cast<int>(Network_GetCharacter(player)));
		for (unsigned int i = 0; racer == 0 && i < GameDatabase::m_uNumRacers; ++i)
		{
			RacerInfo* const other = GameDatabase::GetRacerFromIndex(i);
			if (other != 0 && other->m_networkId >= 0 && other->m_availableInFrontEnd)
			{
				racer = other;
			}
		}
		return racer;
	}
}

// Party play

cStartGame::cStartGame()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 0;
	if (cFrontEndManager::m_bIsDemo == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillScene("cPartyMenu");
	}
}

void cStartGame::PreUpdate()
{
	NextState();
}

void cStartGame::PostUpdate()
{
	NextState();
}

// the local players' cars get the stats of the mod they chose in the character select
void cStartGame::PassOnModsToGame()
{
	for (unsigned int car = 0; car < static_cast<unsigned int>(GameManager::m_GameConfig.m_numCars); ++car)
	{
		const int control = GameManager::m_GameConfig.m_driverTypes[car];
		RacerInfo* const racer = GameManager::m_GameConfig.m_pRacerInfo[car];
		if (control < 0 || control > 6)
		{
			continue;
		}
		const RacerModsInfo* mods[7];
		mods[0] = GameDatabase::GetRacerModsInfo(racer->m_defaultMod);
		mods[1] = GameDatabase::GetRacerModsInfo(racer->m_challengeMod);
		mods[2] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[0]);
		mods[3] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[1]);
		mods[4] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[2]);
		mods[5] = GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[3]);
		mods[6] = GameDatabase::GetRacerModsInfo(racer->m_superMod);
		const RacerModsInfo* const mod = mods[cCharacterSelectMulti::m_uiSelectedMod[GameManager::m_GameConfig.m_driverTypes[car]]];
		racer->m_speedBonus = mod->m_speed;
		racer->m_accelerationBonus = mod->m_acceleration;
		racer->m_handlingBonus = mod->m_handling;
		racer->m_boostBonus = mod->m_boost;
		racer->m_allStarBonus = mod->m_allStar;
	}
}

// on to the loading screen (or back to the main menu when an online party was left)
void cStartGame::Finish()
{
	const bool partyLeft = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_networkErrorShown != 0 &&
		(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == kMode_Matchmaking ||
			(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == kMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal));
	if (!partyLeft)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLoadingScreen", new ::cLoadingScreen(), 3);
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new ::cMainMenuScene(), 3);
}

// a random character of the list other than the one with the hash 'exclude' (0: any)
RacerInfo* cStartGame::GetRandomAvailableUnlockedCharacter(std::vector<RacerInfo*>* characters, unsigned int exclude)
{
	unsigned int random = RandGame.genrand_u32();
	const unsigned int count = static_cast<unsigned int>(characters->size());
	unsigned int pick = random % count;
	if (exclude != 0)
	{
		while (characters->at(pick)->m_hash == exclude)
		{
			random = RandGame.genrand_u32();
			pick = random % count;
		}
	}
	return characters->at(pick);
}

// takes the character with the hash out of the list
void __stdcall cStartGame::RemoveCharacterFromList(std::vector<RacerInfo*>* characters, unsigned int hash)
{
	for (std::vector<RacerInfo*>::iterator it = characters->begin(); it != characters->end(); ++it)
	{
		if ((*it)->m_hash == hash)
		{
			characters->erase(it);
			return;
		}
	}
}

// a single race: the local players then random AI characters for the rest of the grid, on the
// race chosen in the track select
// Not in the original: test runs (SartTestHooks.h). SART_EVENTLIST: the grand prix tracks and the party play and
// World Tour events, one a line, for tests\run_campaign.ps1.
static void SartTest_ListEvents()
{
	const char* const path = getenv("SART_EVENTLIST");
	if (path == 0 || path[0] == 0)
	{
		return;
	}
	FILE* file = 0;
	if (fopen_s(&file, path, "w") != 0 || file == 0)
	{
		return;
	}
	const std::vector<GPInfo*> cups = FeGameDatabaseHelpers::GetAllGPs();
	for (unsigned int cup = 0; cup < cups.size(); ++cup)
	{
		for (unsigned int i = 0; i < cups[cup]->m_numEvents && i < 4; ++i)
		{
			const GPEventInfo& event = cups[cup]->m_events[i];
			const TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(event.m_track));
			fprintf(file, "gp,%u,%u,%s,%d\n", cup, i, track != 0 && track->m_pTrackDirectory != 0 ? track->m_pTrackDirectory : "?", event.m_mirrored ? 1 : 0);
		}
	}
	for (unsigned int i = 0; i < GameDatabase::m_uNumPPEvents; ++i)
	{
		const PPEventInfo& event = GameDatabase::m_pPPEventsInfo[i];
		const EventInfo* const mode = GameDatabase::GetEvent(event.m_eventType);
		const TrackInfo* const track = GameDatabase::GetTrack(event.m_track);
		fprintf(file, "pp,%u,%s,%s,%d\n", i, mode != 0 && mode->m_pName != 0 ? mode->m_pName : "?",
			track != 0 && track->m_pTrackDirectory != 0 ? track->m_pTrackDirectory : "?", event.m_mirrored ? 1 : 0);
	}
	for (unsigned int i = 0; i < GameDatabase::m_uNumWTEvents; ++i)
	{
		const WTEventInfo& event = GameDatabase::m_pWTEventsInfo[i];
		const EventInfo* const mode = GameDatabase::GetEvent(static_cast<unsigned int>(event.m_eventType));
		const TrackInfo* const track = GameDatabase::GetTrack(static_cast<unsigned int>(event.m_location));
		fprintf(file, "wt,%u,%s,%s,%d\n", i, mode != 0 && mode->m_pName != 0 ? mode->m_pName : "?",
			track != 0 && track->m_pTrackDirectory != 0 ? track->m_pTrackDirectory : "?", event.m_mirrored ? 1 : 0);
	}
	const std::vector<RacerInfo*> racers = FeGameDatabaseHelpers::GetAllCharactersIncludingDLCEventIfNotGot(false);
	for (size_t i = 0; i < racers.size(); ++i)
	{
		fprintf(file, "racer,%u,%s,%u,%d\n", static_cast<unsigned int>(i), racers[i]->m_pName != 0 ? racers[i]->m_pName : "?",
			static_cast<unsigned int>(racers[i]->m_dlcPack), racers[i]->m_unlocked ? 1 : 0);
	}
	fclose(file);
}

// Not in the original: SART_RACERS (SartTestHooks.h), the character it names for a car (locked and DLC ones too), taken out
// of the list of the rest; 0 when it names none
static RacerInfo* SartTest_NamedRacer(unsigned int car, std::vector<RacerInfo*>* rest)
{
	char name[64];
	if (!SartTestHooks::AutoRace() || !SartTestHooks::RacerName(car, name, sizeof(name)))
	{
		return 0;
	}
	const std::vector<RacerInfo*> racers = FeGameDatabaseHelpers::GetAllCharactersIncludingDLCEventIfNotGot(false);
	for (size_t i = 0; i < racers.size(); ++i)
	{
		if (racers[i]->m_pName != 0 && _stricmp(racers[i]->m_pName, name) == 0)
		{
			for (size_t j = 0; j < rest->size(); ++j)
			{
				if ((*rest)[j] == racers[i])
				{
					rest->erase(rest->begin() + j);
					break;
				}
			}
			return racers[i];
		}
	}
	return 0;
}

// Not in the original: SART_AUTOEVENT (SartTestHooks.h), a party play or World Tour event's mode, track and tuning
// with one car at pad 0 that gets no input (modes such as Battle Arena take no AI-only field; with SART_AUTOHUD 2 to 4
// that many, at pads 0 to N-1, split screen) and AI cars. False
// when none is asked for.
static bool SartTest_EventStart()
{
	unsigned int index;
	const int kind = SartTestHooks::AutoEvent(&index);
	if (kind == 0 || (kind == 1 && index >= GameDatabase::m_uNumPPEvents) || (kind == 2 && index >= GameDatabase::m_uNumWTEvents))
	{
		return false;
	}
	unsigned int eventType;
	const char* sheet;
	unsigned int track;
	bool mirrored;
	int maxAIOverride;
	int maxPlayersOverride;
	int laps;
	if (kind == 1)
	{
		const PPEventInfo& event = GameDatabase::m_pPPEventsInfo[index];
		eventType = event.m_eventType;
		sheet = event.m_modeSetupSheet;
		track = GameDatabase::GetTrack(event.m_track)->m_nameHash;
		mirrored = event.m_mirrored;
		maxAIOverride = event.m_maxAIOverride;
		maxPlayersOverride = event.m_maxPlayersOverride;
		laps = event.m_laps;
	}
	else
	{
		const WTEventInfo& event = GameDatabase::m_pWTEventsInfo[index];
		eventType = static_cast<unsigned int>(event.m_eventType);
		sheet = event.m_modeSetupSheet;
		track = static_cast<unsigned int>(event.m_location);
		mirrored = event.m_mirrored;
		maxAIOverride = event.m_maxAIOverride;
		maxPlayersOverride = event.m_maxPlayersOverride;
		laps = 3;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event = static_cast<int>(index);
	}
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetTuningSheet(sheet);
	GameManager::m_GameConfig.Reset();
	GameManager::m_GameConfig.SetEventInfo(eventType);
	const EventInfo* const mode = GameManager::m_GameConfig.m_pEvent;
	GameManager::m_GameConfig.m_limit = static_cast<unsigned int>(maxAIOverride);
	GameManager::m_GameConfig.m_missing = static_cast<unsigned int>(maxPlayersOverride);
	// a test run's race is S class (3; the profile's default is B, 1)
	GameManager::m_GameConfig.m_difficulty = 3;
	GameManager::m_GameConfig.m_aiDifficulty = 3;
	GameManager::m_GameConfig.m_numLapsOverride = static_cast<unsigned int>(laps);
	GameManager::m_GameConfig.m_startValue = -1;
	GameManager::m_GameConfig.m_game = 0;
	GameManager::m_GameConfig.m_useTrackGames = 1;
	unsigned int maxAI = static_cast<unsigned int>(maxAIOverride != 0 ? maxAIOverride : mode->m_maxAIRacers);
	const unsigned int numCars = static_cast<unsigned int>(maxPlayersOverride != 0 ? maxPlayersOverride : mode->m_maxRacers);
	unsigned int ai = 0;
	for (unsigned int car = 0; car < numCars && !characters.empty(); ++car)
	{
		RacerInfo* racer = SartTest_NamedRacer(car, &characters);
		if (racer == 0)
		{
			const unsigned int pick = RandGame.genrand_u32() % characters.size();
			racer = characters[pick];
			characters.erase(characters.begin() + pick);
		}
		if (car == 0 || car < SartTestHooks::AutoPlayers())
		{
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(FrontEnd_PassThrough(car)), 0);
			continue;
		}
		if (ai >= maxAI)
		{
			break;
		}
		GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_AI, 0);
		++ai;
	}
	GameManager::m_GameConfig.AddTrack(track, mirrored);
	// the human cars have no input: the game's own takeover (a kiosk feature) hands an idle human car to the
	// AI after 5 seconds, so the cars race
	GameManager::ms_pSE_RTTI_SINGLETON->m_takeover = 1;
	return true;
}

void cStartGame::QuickRaceStart()
{
	// test runs (SartTestHooks.h): the event list, and a party play or World Tour event in place of the single race
	if (SartTestHooks::AutoRace())
	{
		SartTest_ListEvents();
		if (SeApp::ms_pSingleton->FindManager("GameManager") != 0 && SartTest_EventStart())
		{
			return;
		}
	}
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	// a test run's race (SartTestHooks.h) has no character select and no human players: all AI
	const unsigned int humans = SartTestHooks::AutoRace() ? 0u : PartyManager::CountMemberNum();
	for (unsigned int member = 0; member < humans; ++member)
	{
		const unsigned int chosen = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(member)));
		if (chosen != 0)
		{
			cStartGame::RemoveCharacterFromList(&characters, GameDatabase::GetRacer(chosen)->m_hash);
		}
	}
	if (!(SeApp::ms_pSingleton->FindManager("GameManager") != 0))
	{
		return;
	}
	GameManager::m_GameConfig.Reset();
	{
		const SlStringT<char> event("SingleRace");
		GameManager::m_GameConfig.SetEventInfo(event);
	}
	GameManager::m_GameConfig.m_limit = 0;
	GameManager::m_GameConfig.m_missing = 0;
	GameManager::m_GameConfig.m_difficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_aiDifficulty = g_ASNProfile->m_difficulty;
	// not in the original: a test run's race (SartTestHooks.h) is S class (3; the profile's default is B, 1)
	if (SartTestHooks::AutoRace())
	{
		GameManager::m_GameConfig.m_difficulty = 3;
		GameManager::m_GameConfig.m_aiDifficulty = 3;
	}
	GameManager::m_GameConfig.m_numLapsOverride = 3;
	GameManager::m_GameConfig.m_startValue = -1;
	GameManager::m_GameConfig.m_game = 0;
	GameManager::m_GameConfig.m_useTrackGames = 1;
	for (int car = 0; car < GameManager::m_GameConfig.m_pEvent->m_maxRacers; ++car)
	{
		if (static_cast<unsigned int>(car) < humans)
		{
			unsigned int character = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(car)));
			if (character == 0 || GameDatabase::GetRacer(character) == 0)
			{
				character = cStartGame::GetRandomAvailableUnlockedCharacter(&characters, 0)->m_hash;
			}
			cStartGame::RemoveCharacterFromList(&characters, character);
			RacerInfo* const racer = GameDatabase::GetRacer(character);
			if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(car))
			{
				++racer->m_progressValue;
			}
			const unsigned int pad = static_cast<unsigned int>(FrontEnd_PassThrough(PartyManager::GetPadIndexByCount(car)));
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(pad), 0);
			continue;
		}
		unsigned int random = RandGame.genrand_u32();
		RacerInfo* racer = characters[random % characters.size()];
		// not in the original: a test run can choose car 0's character (SartTestHooks::Car0)
		if (car == 0 && SartTestHooks::AutoRace() && SartTestHooks::Car0() != 0)
		{
			for (size_t i = 0; i < characters.size(); ++i)
			{
				if (characters[i]->m_pName != 0 && _stricmp(characters[i]->m_pName, SartTestHooks::Car0()) == 0)
				{
					racer = characters[i];
				}
			}
		}
		// not in the original: a test run with the HUD (SartTestHooks::AutoPlayers) has car 0 as a human car with no input,
		// which the game's idle takeover hands to the AI; with SART_AUTOHUD 2 to 4 cars 0 to N-1, on pads 0 to N-1 (split screen)
		if (static_cast<unsigned int>(car) < SartTestHooks::AutoPlayers() && SartTestHooks::AutoRace())
		{
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(FrontEnd_PassThrough(car)), 0);
			GameManager::ms_pSE_RTTI_SINGLETON->m_takeover = 1;
			RemoveCharacterFromList(&characters, racer->m_hash);
			continue;
		}
		GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_AI, 0);
		RemoveCharacterFromList(&characters, racer->m_hash);
	}
	cFrontEndManager* const frontEnd = cFrontEndManager::ms_pSE_RTTI_SINGLETON;
	if (frontEnd->m_dlcTrackChosen == 0)
	{
		const std::vector<GPInfo*> cups = FeGameDatabaseHelpers::GetAllGPs();
		const GPInfo* const cup = cups[cSingleRaceTrackSelect::m_uiSelectedSR];
		unsigned int track = static_cast<unsigned int>(cup->m_events[cSingleRaceTrackSelect::m_uiSelectedSRTrack].m_track);
		if (track == Hash("seasidehill"))
		{
			track = Hash("seasidehill2");
		}
		GameManager::m_GameConfig.AddTrack(track, cup->m_events[cSingleRaceTrackSelect::m_uiSelectedSRTrack].m_mirrored);
	}
	else
	{
		GameManager::m_GameConfig.AddTrack(frontEnd->m_pDlcTrack->m_nameHash, frontEnd->m_dlcTrackMirrored);
		frontEnd->m_dlcTrackChosen = 0;
	}
}

// a party play mini game: the event's mode decides a fixed character for the player on the
// GamePad (Beat, Gilius with everyone else on Chicken Leg, Joe Musashi or AiAi) and which player
// is the special one (Skies of Arcadia, console Pursuit: the GamePad player)
void cStartGame::MiniGameStart()
{
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int chosen = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(member)));
		if (chosen != 0)
		{
			cStartGame::RemoveCharacterFromList(&characters, GameDatabase::GetRacer(chosen)->m_hash);
		}
	}
	if (!(SeApp::ms_pSingleton->FindManager("GameManager") != 0))
	{
		return;
	}
	GameManager::m_GameConfig.Reset();
	const PPEventInfo* const event = cLobby::m_PartyPlayEvent;
	GameManager::m_GameConfig.SetEventInfo(event->m_eventType);
	GameManager::m_GameConfig.m_limit = 0;
	GameManager::m_GameConfig.m_missing = 0;
	GameManager::m_GameConfig.m_difficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_aiDifficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_numLapsOverride = static_cast<unsigned int>(event->m_laps);
	GameManager::m_GameConfig.m_startValue = -1;
	GameManager::m_GameConfig.m_useTrackGames = 1;
	GameManager::m_GameConfig.m_game = 0;
	const unsigned int gamepadPlayer = SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_pad;
	unsigned int special = Hash("beat");
	unsigned int others = 0;
	unsigned int flagged = kNoPlayer;
	const unsigned int mode = event->m_eventType;
	if (mode == Hash("GoldenAxe"))
	{
		special = Hash("gilius");
		others = Hash("chickenleg");
	}
	else if (mode == Hash("JetSetTag"))
	{
		special = Hash("beat");
	}
	else if (mode == Hash("Shinobi"))
	{
		special = Hash("joemusashi");
	}
	else if (mode == Hash("BillyHatcher"))
	{
		special = Hash("aiai");
	}
	else if (mode == Hash("SkiesOfArcadia"))
	{
		flagged = gamepadPlayer;
	}
	else if (mode == Hash("WiiUPursuit"))
	{
		flagged = gamepadPlayer;
		special = Hash("beat");
	}
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		unsigned int character;
		if (member == gamepadPlayer)
		{
			character = special;
		}
		else if (others != 0)
		{
			character = others;
		}
		else
		{
			character = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(member)));
			if (character == 0)
			{
				character = GetRandomAvailableUnlockedCharacter(&characters, special)->m_hash;
			}
		}
		RemoveCharacterFromList(&characters, character);
		RacerInfo* const racer = GameDatabase::GetRacer(character);
		if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(member))
		{
			++racer->m_progressValue;
		}
		const unsigned int pad = static_cast<unsigned int>(FrontEnd_PassThrough(PartyManager::GetPadIndexByCount(member)));
		GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(pad), member == flagged);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetTuningSheet(event->m_modeSetupSheet);
	GameManager::m_GameConfig.AddTrack(GameDatabase::GetTrack(event->m_track)->m_nameHash, event->m_mirrored);
}

// the voted matchmaking event with the match's players (local pads, network cars); the user
// remembers which kind of matchmaking it played
void cStartGame::MatchMakingStart()
{
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	if (!(SeApp::ms_pSingleton->FindManager("GameManager") != 0))
	{
		return;
	}
	GameManager::m_GameConfig.Reset();
	const unsigned int index = Network_GetPlaylistIndex();
	unsigned int kind;
	switch (Network_GetGameType())
	{
	case NetGameType_Race:
		kind = 0;
		break;
	case NetGameType_Battle:
		kind = 1;
		break;
	default:
		kind = 2;
		break;
	}
	const PPEventInfo* event = FeGameDatabaseHelpers::GetMatchMakingEventByIndex(kind, index);
	if (event == 0)  // not in the original (an index past the list): the first
	{
		event = FeGameDatabaseHelpers::GetMatchMakingEventByIndex(kind, 0);
	}
	GameManager::m_GameConfig.SetEventInfo(event->m_eventType);
	GameManager::m_GameConfig.m_limit = static_cast<unsigned int>(event->m_maxAIOverride);
	GameManager::m_GameConfig.m_missing = static_cast<unsigned int>(event->m_maxPlayersOverride);
	GameManager::m_GameConfig.m_difficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_aiDifficulty = 3;
	GameManager::m_GameConfig.m_numLapsOverride = static_cast<unsigned int>(event->m_laps);
	GameManager::m_GameConfig.m_startValue = -1;
	GameManager::m_GameConfig.m_game = 0;
	GameManager::m_GameConfig.m_useTrackGames = 1;
	for (unsigned int player = 0; player < static_cast<unsigned int>(Network_GetNumPlayers()); ++player)
	{
		if (Network_IsPlayerAI(player))
		{
			continue;
		}
		if (Network_IsPlayerLocal(player))
		{
			RacerInfo* const racer = NetworkRacer(player);
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(FrontEnd_PassThrough(Network_GetLocalPadIndex(player))), 0);
			RemoveCharacterFromList(&characters, racer->m_hash);
			if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(player))
			{
				++racer->m_progressValue;
			}
		}
		else
		{
			RacerInfo* const racer = NetworkRacer(player);
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_Remote, 0);
			RemoveCharacterFromList(&characters, racer->m_hash);
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetTuningSheet(event->m_modeSetupSheet);
	GameManager::m_GameConfig.AddTrack(GameDatabase::GetTrack(event->m_track)->m_nameHash, event->m_mirrored);
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetUser(cFrontEndManager::m_MasterPlayerDevice);
	if (user == 0)
	{
		return;
	}
	switch (Network_GetGameType())
	{
	case NetGameType_Race:
		user->SetPlayedFlag(32);
		break;
	case NetGameType_Battle:
		user->SetPlayedFlag(33);
		break;
	case NetGameType_LuckyDip:
		user->SetPlayedFlag(34);
		break;
	}
	g_ASNProfile->OnSave();
	SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->StartAutoSave();
}

// time attack: only the local players, the AI difficulty fixed at 3, on the chosen race
void cStartGame::TAStart()
{
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int chosen = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(member)));
		if (chosen != 0)
		{
			cStartGame::RemoveCharacterFromList(&characters, GameDatabase::GetRacer(chosen)->m_hash);
		}
	}
	if (!(SeApp::ms_pSingleton->FindManager("GameManager") != 0))
	{
		return;
	}
	GameManager::m_GameConfig.Reset();
	{
		const SlStringT<char> event("HotLap");
		GameManager::m_GameConfig.SetEventInfo(event);
	}
	GameManager::m_GameConfig.m_limit = 0;
	GameManager::m_GameConfig.m_missing = 0;
	GameManager::m_GameConfig.m_difficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_aiDifficulty = 3;
	GameManager::m_GameConfig.m_numLapsOverride = 3;
	GameManager::m_GameConfig.m_startValue = -1;
	GameManager::m_GameConfig.m_game = 0;
	GameManager::m_GameConfig.m_useTrackGames = 1;
	for (int car = 0; car < GameManager::m_GameConfig.m_pEvent->m_maxRacers; ++car)
	{
		if (static_cast<unsigned int>(car) < PartyManager::CountMemberNum())
		{
			const unsigned int member = static_cast<unsigned int>(car);
			unsigned int character = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(member)));
			if (character == 0 || GameDatabase::GetRacer(character) == 0)
			{
				character = GetRandomAvailableUnlockedCharacter(&characters, 0)->m_hash;
			}
			RemoveCharacterFromList(&characters, character);
			RacerInfo* const racer = GameDatabase::GetRacer(character);
			const unsigned int pad = static_cast<unsigned int>(FrontEnd_PassThrough(PartyManager::GetPadIndexByCount(member)));
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(pad), 0);
			if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(member))
			{
				++racer->m_progressValue;
			}
		}
	}
	cFrontEndManager* const frontEnd = cFrontEndManager::ms_pSE_RTTI_SINGLETON;
	if (frontEnd->m_dlcTrackChosen == 0)
	{
		const std::vector<GPInfo*> cups = FeGameDatabaseHelpers::GetAllGPs();
		const GPEventInfo* const event = &cups[cTimeAttackSelect::m_uiSelectedTA]->m_events[cTimeAttackSelect::m_uiSelectedTATrack];
		unsigned int track = static_cast<unsigned int>(event->m_track);
		if (track == Hash("seasidehill"))
		{
			track = Hash("seasidehill2");
		}
		GameManager::m_GameConfig.AddTrack(track, event->m_mirrored);
	}
	else
	{
		GameManager::m_GameConfig.AddTrack(frontEnd->m_pDlcTrack->m_nameHash, frontEnd->m_dlcTrackMirrored);
		frontEnd->m_dlcTrackChosen = 0;
	}
}

// Grand prix
// a grand prix: the local players and random AI characters, one of the AI cars picked as the rival,
// and the cup's four tracks written into the event (Seaside Hill as its second layout)
void cStartGame::GPStart()
{
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int chosen = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(member)));
		if (chosen != 0)
		{
			cStartGame::RemoveCharacterFromList(&characters, GameDatabase::GetRacer(chosen)->m_hash);
		}
	}
	if (!(SeApp::ms_pSingleton->FindManager("GameManager") != 0))
	{
		return;
	}
	GameManager::m_GameConfig.Reset();
	{
		const SlStringT<char> event("GrandPrix");
		GameManager::m_GameConfig.SetEventInfo(event);
	}
	const unsigned int cup = cGrandPrixSelect::m_uiSelectedGP;
	const std::vector<GPInfo*> cups = FeGameDatabaseHelpers::GetAllGPs();
	const GPInfo* const gp = cups[cup];
	GameManager::m_GameConfig.m_limit = 0;
	GameManager::m_GameConfig.m_missing = 0;
	GameManager::m_GameConfig.m_difficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_aiDifficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_numLapsOverride = 3;
	GameManager::m_GameConfig.m_game = 0;
	GameManager::m_GameConfig.m_useTrackGames = 1;
	GameManager::m_GameConfig.m_startValue = -1;
	std::vector<unsigned int> aiCars;
	for (int car = 0; car < GameManager::m_GameConfig.m_pEvent->m_maxRacers; ++car)
	{
		if (static_cast<unsigned int>(car) < PartyManager::CountMemberNum())
		{
			unsigned int character = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(car)));
			if (character == 0 || GameDatabase::GetRacer(character) == 0)
			{
				character = cStartGame::GetRandomAvailableUnlockedCharacter(&characters, 0)->m_hash;
			}
			cStartGame::RemoveCharacterFromList(&characters, character);
			RacerInfo* const racer = GameDatabase::GetRacer(character);
			if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(car))
			{
				++racer->m_progressValue;
			}
			const unsigned int pad = static_cast<unsigned int>(FrontEnd_PassThrough(PartyManager::GetPadIndexByCount(car)));
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(pad), 0);
			continue;
		}
		unsigned int random = RandGame.genrand_u32();
		RacerInfo* const racer = characters.at(random % characters.size());
		GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_AI, 0);
		RemoveCharacterFromList(&characters, racer->m_hash);
		aiCars.push_back(static_cast<unsigned int>(car));
	}
	if (!aiCars.empty())
	{
		unsigned int random = RandGame.genrand_u32();
		GameManager::m_GameConfig.m_startValue = aiCars[random % aiCars.size()];
	}
	unsigned int tracks[4];
	for (unsigned int race = 0; race < 4; ++race)
	{
		tracks[race] = static_cast<unsigned int>(gp->m_events[race].m_track);
		if (tracks[race] == Hash("seasidehill"))
		{
			tracks[race] = Hash("seasidehill2");
		}
	}
	GameManager::m_GameConfig.AddTrack(tracks[0], gp->m_events[0].m_mirrored);
	EventInfo* const event = GameManager::m_GameConfig.m_pEvent;
	for (unsigned int race = 0; race < 4; ++race)
	{
		event->m_tracks[race] = static_cast<int>(tracks[race]);
		event->m_mirrored[race] = static_cast<unsigned char>(gp->m_events[race].m_mirrored);
	}
}

// a world tour event: the event's setup, the local players and AI cars up to the event's counts; a
// versus event takes its rivals (by difficulty) from the rival table of the race setup, a rival
// some player already drives replaced by a random character
void cStartGame::WorldTourStart()
{
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
	{
		const unsigned int chosen = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(member)));
		if (chosen != 0)
		{
			cStartGame::RemoveCharacterFromList(&characters, GameDatabase::GetRacer(chosen)->m_hash);
		}
	}
	g_ASNProfile->m_starsSeen = FeGameDatabaseHelpers::GetStarsEarned();
	std::vector<RacerInfo*> rivals;
	std::vector<RacerInfo*> taken;
	const WTBaseNodeInfo node = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]
		->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
	const WTEventInfo* const event = node.m_pEvent;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetTuningSheet(event->m_modeSetupSheet);
	for (unsigned int i = 0; i < GameDatabase::m_uNumWTEvents; ++i)
	{
		if (event->m_nameHash == GameDatabase::m_pWTEventsInfo[i].m_nameHash)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event = i;
			break;
		}
	}
	if (!(SeApp::ms_pSingleton->FindManager("GameManager") != 0))
	{
		return;
	}
	GameManager::m_GameConfig.Reset();
	GameManager::m_GameConfig.SetEventInfo(static_cast<unsigned int>(event->m_eventType));
	EventInfo* const mode = GameManager::m_GameConfig.m_pEvent;
	GameManager::m_GameConfig.m_limit = event->m_maxAIOverride;
	GameManager::m_GameConfig.m_missing = event->m_maxPlayersOverride;
	GameManager::m_GameConfig.m_difficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_aiDifficulty = g_ASNProfile->m_difficulty;
	GameManager::m_GameConfig.m_numLapsOverride = 3;
	GameManager::m_GameConfig.m_startValue = -1;
	GameManager::m_GameConfig.m_games[0] = event->m_aIProfileClassC;
	GameManager::m_GameConfig.m_games[1] = event->m_aIProfileClassB;
	GameManager::m_GameConfig.m_games[2] = event->m_aIProfileClassA;
	GameManager::m_GameConfig.m_games[3] = event->m_aIProfileClassAllStar;
	GameManager::m_GameConfig.m_useTrackGames = 0;
	unsigned int maxAI = static_cast<unsigned int>(event->m_maxAIOverride);
	if (maxAI == 0)
	{
		maxAI = static_cast<unsigned int>(mode->m_maxAIRacers);
	}
	unsigned int numCars = static_cast<unsigned int>(event->m_maxPlayersOverride);
	if (numCars == 0)
	{
		numCars = static_cast<unsigned int>(mode->m_maxRacers);
	}
	if (mode->m_nameHash == Hash("Versus"))
	{
		const VersusCharacterInfo* table = 0;
		for (unsigned int i = 0; i < 6; ++i)
		{
			table = GameDatabase::m_pVersusCharacters[i];
			if (strcmp(table->m_sheetName, event->m_modeSetupSheet) == 0)
			{
				break;
			}
			table = 0;
		}
		if (table != 0)  // not in the original: an event whose sheet is not in the table has no rivals
		{
			maxAI = static_cast<unsigned int>(table->m_numberRounds);
			for (unsigned int round = 0; round < static_cast<unsigned int>(table->m_numberRounds); ++round)
			{
				char name[64];
				sprintf_s(name, sizeof(name), "Round_%d_rival", round + 1);
				rivals.push_back(GameDatabase::GetRacer(static_cast<unsigned int>(table->m_rivals[GameManager::m_GameConfig.m_difficulty + round * 4])));
			}
			for (unsigned int round = 0; round < static_cast<unsigned int>(table->m_numberRounds); ++round)
			{
				RemoveCharacterFromList(&characters, rivals.at(round)->m_hash);
			}
		}
	}
	unsigned int ai = 0;
	for (int car = 0; car < static_cast<int>(numCars); ++car)
	{
		if (static_cast<unsigned int>(car) < PartyManager::CountMemberNum())
		{
			unsigned int character = static_cast<unsigned int>(cCharacterSelectMulti::GetSelectedRacerHash(PartyManager::GetPadIndexByCount(car)));
			if (character == 0)
			{
				character = GetRandomAvailableUnlockedCharacter(&characters, 0)->m_hash;
				RemoveCharacterFromList(&characters, character);
			}
			else
			{
				RacerInfo* racer = GameDatabase::GetRacer(character);
				if (racer != 0)
				{
					RemoveCharacterFromList(&characters, racer->m_hash);
					taken.push_back(racer);
				}
				else
				{
					racer = GetRandomAvailableUnlockedCharacter(&characters, 0);
					character = racer->m_hash;
					RemoveCharacterFromList(&characters, racer->m_hash);
					taken.push_back(racer);
				}
			}
			RacerInfo* const racer = GameDatabase::GetRacer(character);
			if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(car))
			{
				++racer->m_progressValue;
			}
			const unsigned int pad = static_cast<unsigned int>(FrontEnd_PassThrough(PartyManager::GetPadIndexByCount(car)));
			GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(pad), 0);
			continue;
		}
		if (ai >= maxAI)
		{
			continue;
		}
		if (mode->m_nameHash == Hash("Versus") && ai < rivals.size())
		{
			// the round's rival, unless a player already has that character
			while (IsCharacterInList(&taken, rivals.at(ai)->m_hash))
			{
				unsigned int random = RandGame.genrand_u32();
				rivals[ai] = characters.at(random % characters.size());
			}
			taken.push_back(rivals.at(ai));
			RemoveCharacterFromList(&characters, rivals.at(ai)->m_hash);
			GameManager::m_GameConfig.AddCar(rivals.at(ai)->m_hash, EControlType_AI, 0);
			++ai;
			continue;
		}
		unsigned int random = RandGame.genrand_u32();
		RacerInfo* const racer = characters.at(random % characters.size());
		GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_AI, 0);
		RemoveCharacterFromList(&characters, racer->m_hash);
		++ai;
	}
	GameManager::m_GameConfig.AddTrack(static_cast<unsigned int>(event->m_location), event->m_mirrored);
}

cStartGame::~cStartGame()
{
}

// a party play race (the mini games go to MiniGameStart): online, the match's players (network,
// local and AI cars); locally, each member's character from the party (or a random one) and AI
// cars up to the event's count
void cStartGame::PartyPlayStart()
{
	if (cPartyPlayGameModeSelect::m_bModeIsMinigame)
	{
		MiniGameStart();
		return;
	}
	std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(false);
	if (cPartyPlayChooseNetType::m_bIsLocal)
	{
		for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
		{
			if (PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(member)) != -1)
			{
				const std::vector<RacerInfo*> playable = FeGameDatabaseHelpers::GetPlayerUseableUnlockedCharacters(true);
				const int chosen = PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(member));
				RemoveCharacterFromList(&characters, playable[chosen]->m_hash);
			}
		}
	}
	if (!(SeApp::ms_pSingleton->FindManager("GameManager") != 0))
	{
		return;
	}
	GameManager::m_GameConfig.Reset();
	unsigned int index;
	unsigned int difficulty;
	unsigned int aiDifficulty;
	if (!cPartyPlayChooseNetType::m_bIsLocal)
	{
		index = Network_GetPlaylistIndex();
		difficulty = Network_GetDifficulty();
		aiDifficulty = Network_GetDifficulty();
		cLobby::m_PartyPlayEvent = FeGameDatabaseHelpers::GetPartyPlayEventByIndex(index);
	}
	else
	{
		index = FeGameDatabaseHelpers::GetPartyPlayEventIndex(cLobby::m_PartyPlayEvent);
		aiDifficulty = g_ASNProfile->m_difficulty;
		difficulty = aiDifficulty;
	}
	const PPEventInfo* const event = FeGameDatabaseHelpers::GetPartyPlayEventByIndex(index);
	GameManager::m_GameConfig.SetEventInfo(event->m_eventType);
	GameManager::m_GameConfig.m_limit = static_cast<unsigned int>(event->m_maxAIOverride);
	GameManager::m_GameConfig.m_missing = static_cast<unsigned int>(event->m_maxPlayersOverride);
	GameManager::m_GameConfig.m_numLapsOverride = static_cast<unsigned int>(event->m_laps);
	GameManager::m_GameConfig.m_startValue = -1;
	GameManager::m_GameConfig.m_game = 0;
	GameManager::m_GameConfig.m_useTrackGames = 1;
	unsigned int maxAI = static_cast<unsigned int>(event->m_maxAIOverride);
	if (maxAI == 0)
	{
		maxAI = static_cast<unsigned int>(GameManager::m_GameConfig.m_pEvent->m_maxAIRacers);
	}
	unsigned int numCars = static_cast<unsigned int>(event->m_maxPlayersOverride);
	if (numCars == 0)
	{
		numCars = static_cast<unsigned int>(GameManager::m_GameConfig.m_pEvent->m_maxRacers);
	}
	GameManager::m_GameConfig.m_difficulty = difficulty;
	GameManager::m_GameConfig.m_aiDifficulty = aiDifficulty;
	unsigned int ai = 0;
	if (!cPartyPlayChooseNetType::m_bIsLocal)
	{
		for (unsigned int player = 0; player < static_cast<unsigned int>(Network_GetNumPlayers()); ++player)
		{
			if (!Network_IsPlayerAI(player))
			{
				if (Network_IsPlayerLocal(player))
				{
					RacerInfo* const racer = NetworkRacer(player);
					GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(FrontEnd_PassThrough(Network_GetLocalPadIndex(player))), 0);
					if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(player))
					{
						++racer->m_progressValue;
					}
					RemoveCharacterFromList(&characters, racer->m_hash);
				}
				else
				{
					RacerInfo* const racer = NetworkRacer(player);
					GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_Remote, 0);
					RemoveCharacterFromList(&characters, racer->m_hash);
				}
			}
			else if (ai < maxAI)
			{
				RacerInfo* const racer = NetworkRacer(player);
				GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_AI, 0);
				RemoveCharacterFromList(&characters, racer->m_hash);
				++ai;
			}
		}
	}
	else
	{
		for (unsigned int car = 0; car < numCars; ++car)
		{
			if (car <PartyManager::CountMemberNum())
			{
				const int chosen = PartyManager::GetMemberCharacter(PartyManager::GetPadIndexByCount(car));
				unsigned int character;
				if (chosen == -1)
				{
					character = GetRandomAvailableUnlockedCharacter(&characters, 0)->m_hash;
					RemoveCharacterFromList(&characters, character);
				}
				else
				{
					const std::vector<RacerInfo*> playable = FeGameDatabaseHelpers::GetPlayerUseableUnlockedCharacters(true);
					character = playable[chosen]->m_hash;
					RemoveCharacterFromList(&characters, character);
				}
				RacerInfo* const racer = GameDatabase::GetRacer(character);
				if (static_cast<int>(cFrontEndManager::m_MasterPlayerDevice) == PartyManager::GetPadIndexByCount(car))
				{
					++racer->m_progressValue;
				}
				const unsigned int pad = static_cast<unsigned int>(FrontEnd_PassThrough(PartyManager::GetPadIndexByCount(car)));
				GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), static_cast<EControlTypes>(pad), 0);
			}
			else if (ai < maxAI)
			{
				RacerInfo* const racer = GetRandomAvailableUnlockedCharacter(&characters, 0);
				GameManager::m_GameConfig.AddCar(Hash(racer->m_pName), EControlType_AI, 0);
				RemoveCharacterFromList(&characters, racer->m_hash);
				++ai;
			}
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetTuningSheet(event->m_modeSetupSheet);
	GameManager::m_GameConfig.AddTrack(GameDatabase::GetTrack(event->m_track)->m_nameHash, event->m_mirrored);
}

// whether a character (by hash) is in the list
bool cStartGame::IsCharacterInList(std::vector<RacerInfo*>* list, unsigned int hash)
{
	for (unsigned int i = 0; i < list->size(); ++i)
	{
		if ((*list)[i]->m_hash == hash)
		{
			return true;
		}
	}
	return false;
}

// fills the game config once, then waits for the memory card
void cStartGame::Update()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == kMode_Matchmaking ||
		(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == kMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal))
	{
		const int flow = cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(cFrontEndManager::kNetMode_Lobby, true);
		if (flow != cFrontEndManager::kNetFlow_Continue && flow != cFrontEndManager::kNetFlow_InGame)
		{
			NextState();
			return;
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetTuningSheet(0);
	if (m_updateStep == kStep_Begin)
	{
		m_updateStep = kStep_Launch;
	}
	if (m_updateStep == kStep_Launch)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event = -1;
		switch (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode)
		{
		case kMode_QuickRace:
			QuickRaceStart();
			break;
		case kMode_Matchmaking:
			MatchMakingStart();
			m_updateStep = kStep_WaitMatchmaking;
			break;
		case kMode_GrandPrix:
			GPStart();
			break;
		case kMode_TimeAttack:
			TAStart();
			break;
		case kMode_WorldTour:
			WorldTourStart();
			break;
		case kMode_PartyPlay:
			PartyPlayStart();
			break;
		}
		PassOnModsToGame();
		if (SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
		{
			NextState();
		}
	}
	if (m_updateStep == kStep_WaitMatchmaking && SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->m_state == SeMemoryCardManager::kState_Idle)
	{
		NextState();
	}
}
