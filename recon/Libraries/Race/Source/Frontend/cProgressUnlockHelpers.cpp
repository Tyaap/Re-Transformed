#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"

#include "Libraries/Race/Source/CharacterXPInfo.h"

#include "Libraries/Race/Source/Experience.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"

#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/PositionXPInfo.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/RacingGame/ScoringMoveService.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"

#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include <stdio.h>
#include "FeUnlock.h"
#include "cASNProfile.h"

#include "cGrandPrixSelect.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/GrandPrixTournament.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "WTBaseNodeInfo.h"
#include <vector>
#include "cCharacterSelectMulti.h"
#include "cPartyPlayChooseNetType.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/eDifficultyClass.h"
#include "Libraries/Race/Source/Frontend/GPEventInfo.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Progress and unlock bookkeeping between the game and the front end. Things unlocked by the last
// event are queued for the front end's "unlocked" pop-ups: records of 0xC bytes (kind hash, value,
// extra), a list of pointers to them, and a read index.
// Records of the data base are read raw.
// GetGPTrophyCoinType returns a rank 0..12 for the best trophy of a grand prix (four difficulty words of
// the record, 0 gold .. 2 bronze). The g_Unlock* names are descriptive; FeSetter is the matched symbol
// of the list's count.
// The XP of a race. A finishing position is worth the XP of the data base record "POS_<n>"
// (GetPositionXPInfo); the bonus record (GetBonusXPInfo) adds per difficulty the XP of the grand prix,
// single race and party play (front end modes 3, 6 and 1), the online XP (mode 5, where the positions
// count from POS_11 for the last of the racers) and, in time attack (mode 4), the XP for beating the
// track's four target times (mirrored; the racer's time is the game type's time, 0x14 bytes a racer).
// The in-game XP is the racer's total trick score. All of it together is capped by the front end's maximum
// (the exposed globals).
// The goal text, the chapter trophy's coin, the party scores, the experience and its mods, and the
// unlocks that follow a grand prix or a world tour event (a node's five links: a hash each, an extra
// word ("MIRRORED" for a mirror track, the mod of "MOD_SPECIAL") and the stars they need).

FeUnlock* g_UnlockList[80];                  // 0x00C4E090
FeUnlock g_UnlockRecords[40];                // 0x00C4E1D0
unsigned int g_UnlockNumRecords;                                             // 0x00C4E3B0
unsigned int g_Unlock_C4E3B4;                                                // 0x00C4E3B4
unsigned int g_UnlockReadIndex;                                              // 0x00C4E3B8
unsigned int g_InGameUnlockCount;                                            // 0x00C4E3BC
unsigned int g_FeSetter;                                                     // 0x00C4E3C0

namespace
{
	const unsigned int kBonus_Online = 2;
	const unsigned int kBonus_Difficulty[4] = { 0, 1, 2, 3 };
	const unsigned int kBonus_TimeAttack[4] = { 8, 9, 10, 11 };
	const int kOnlinePositionBase = 10;

	const unsigned int kInGameUnlocks = 40;
	// Guessed: the names.
	enum
	{
		kRank_ExpertGold = 12,
		kRank_ExpertBronze = 10
	};

	const unsigned int kLinks = 5;
	const unsigned int kChapter_BonusChapter = 5;
	const unsigned int kModLevels = 5;
	const int kNoMoreStars = 99999;
}

// the bonus XP for finishing the current world tour event at the profile's difficulty
int cProgressUnlockHelpers::GetWorldTourXpPointsEarned(unsigned int)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_WorldTour && RaceHandler::m_pGameType->Succeeded(-1) != 0 && g_ASNProfile != 0)
	{
		switch (static_cast<int>(g_ASNProfile->m_difficulty))
		{
		case ::kClass_C:
			return GameDatabase::GetBonusXPInfo()->m_bonusXP[4];
		case ::kClass_B:
			return GameDatabase::GetBonusXPInfo()->m_bonusXP[5];
		case ::kClass_A:
			return GameDatabase::GetBonusXPInfo()->m_bonusXP[6];
		case ::kClass_AllStar:
			return GameDatabase::GetBonusXPInfo()->m_bonusXP[7];
		}
	}
	return 0;
}

int cProgressUnlockHelpers::GetGrandPrixSingleRacePartyPlayXpPointsEarned(unsigned int racer)
{
	const int mode = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode;
	if (mode != eFrontEndMode_GrandPrix && mode != eFrontEndMode_PartyPlay && mode != eFrontEndMode_SingleRace)
	{
		return 0;
	}
	char name[10];
	sprintf_s(name, sizeof(name), "POS_%d", RaceHandler::GetFinalPositionForRacer(racer) + 1);
	const PositionXPInfo* const position = GameDatabase::GetPositionXPInfo(Hash(name));
	if (g_ASNProfile == 0)
	{
		return 0;
	}
	switch (static_cast<int>(g_ASNProfile->m_difficulty))
	{
	case ::kClass_C:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_Difficulty[0]] + position->m_positionBonus;
	case ::kClass_B:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_Difficulty[1]] + position->m_positionBonus;
	case ::kClass_A:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_Difficulty[2]] + position->m_positionBonus;
	case ::kClass_AllStar:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_Difficulty[3]] + position->m_positionBonus;
	}
	return 0;
}
int cProgressUnlockHelpers::GetOnlineXpPointsEarned(unsigned int racer)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online)
	{
		const int numRacers = g_GameConfig.m_numCars;
		int position = RaceHandler::GetFinalPositionForRacer(racer);
		position += kOnlinePositionBase - numRacers;
		char name[10];
		sprintf_s(name, sizeof(name), "POS_%d", position + 1);
		const int xp = GameDatabase::GetPositionXPInfo(Hash(name))->m_positionBonus;
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_Online] + xp;
	}
	return 0;
}

// the medal is the best of the four target times the racer beat (the bonus record is fetched
// once more before the medal is looked at, as the PC code does)
int cProgressUnlockHelpers::GetTimeAttackXpPointsEarned(unsigned int racer)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_TimeAttack)
	{
		return 0;
	}
	float targets[4];
	if (g_GameConfig.m_mirrored != 0)
	{
		targets[0] = g_GameConfig.m_pTrack->m_staffGhostTimesMirrored[0];
		targets[1] = g_GameConfig.m_pTrack->m_staffGhostTimesMirrored[1];
		targets[2] = g_GameConfig.m_pTrack->m_staffGhostTimesMirrored[2];
		targets[3] = g_GameConfig.m_pTrack->m_staffGhostTimesMirrored[3];
	}
	else
	{
		targets[0] = g_GameConfig.m_pTrack->m_staffGhostTimes[0];
		targets[1] = g_GameConfig.m_pTrack->m_staffGhostTimes[1];
		targets[2] = g_GameConfig.m_pTrack->m_staffGhostTimes[2];
		targets[3] = g_GameConfig.m_pTrack->m_staffGhostTimes[3];
	}
	const float time = static_cast<Race_GameTypeHotLap*>(RaceHandler::m_pGameType)->m_lapRecords[racer][3];
	int medal;
	for (medal = 3; medal >= 0; --medal)
	{
		if (time < targets[medal])
		{
			break;
		}
	}
	GameDatabase::GetBonusXPInfo();
	switch (medal)
	{
	case 0:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_TimeAttack[0]];
	case 1:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_TimeAttack[1]];
	case 2:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_TimeAttack[2]];
	case 3:
		return GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonus_TimeAttack[3]];
	}
	return 0;
}

int cProgressUnlockHelpers::GetWorldTourPrimaryGoalValue(unsigned int difficulty)
{
	WTBaseNodeInfo node;
	const int selectedChapter = GetSelectedWTChapter();
	const int selectedEvent = GetSelectedWTEvent();
	memcpy(&node, &GameDatabase::m_pWTChapterInfo[selectedChapter]->m_nodes[selectedEvent], sizeof(node));
	const WTEventInfo* const event = node.m_pEvent;
	if (static_cast<unsigned int>(event->m_hDGoal) == GameDatabase::kHash_Empty)
	{
		return 0;
	}
	switch (difficulty)
	{
	case ::kClass_B:
		return event->m_targetScoreB;
	case ::kClass_A:
		return event->m_targetScoreA;
	case ::kClass_AllStar:
		return event->m_targetScoreAS;
	default:
		return event->m_targetScoreC;
	}
}

char* cProgressUnlockHelpers::GetWorldTourPrimaryGoalString(unsigned int difficulty)
{
	WTBaseNodeInfo node;
	const int selectedChapter = GetSelectedWTChapter();
	const int selectedEvent = GetSelectedWTEvent();
	memcpy(&node, &GameDatabase::m_pWTChapterInfo[selectedChapter]->m_nodes[selectedEvent], sizeof(node));
	const WTEventInfo* const event = node.m_pEvent;
	if (static_cast<unsigned int>(event->m_hDGoal) == GameDatabase::kHash_Empty)
	{
		return const_cast<char*>("0");
	}
	switch (difficulty)
	{
	case ::kClass_B:
		return const_cast<char*>(event->m_targetTimeB);
	case ::kClass_A:
		return const_cast<char*>(event->m_targetTimeA);
	case ::kClass_AllStar:
		return const_cast<char*>(event->m_targetTimeAS);
	default:
		return const_cast<char*>(event->m_targetTimeC);
	}
}

// the selected event's goal description with its number (or text) filled in
char* cProgressUnlockHelpers::GetWorldTourPrimaryGoalText(unsigned int difficulty)
{
	WTBaseNodeInfo node;
	const int selectedChapter = GetSelectedWTChapter();
	const int selectedEvent = GetSelectedWTEvent();
	memcpy(&node, &GameDatabase::m_pWTChapterInfo[selectedChapter]->m_nodes[selectedEvent], sizeof(node));
	const WTEventInfo* const info = node.m_pEvent;
	if (static_cast<unsigned int>(info->m_hDGoal) == GameDatabase::kHash_Empty)
	{
		return const_cast<char*>("DEFAULT EMPTY WT GOAL TEXT FOUND!");
	}
	const bool useText = info->m_timeBased;
	unsigned int number = 0;
	char* text = 0;
	SceneManager* scenes;
	if (useText)
	{
		text = GetWorldTourPrimaryGoalString(difficulty);
		scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	}
	else
	{
		number = static_cast<unsigned int>(GetWorldTourPrimaryGoalValue(difficulty));
		scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
	}
	// the front end fetched before the goal text (0x007FCAE5)
	::cFrontEndManager* const frontEnd = cFrontEndManager::ms_pSE_RTTI_SINGLETON;
	char* const parsed = frontEnd->GoalParse(
		scenes->GetTextString(Hash("GOAL_TEXT"), static_cast<unsigned int>(info->m_hDGoal)), useText, number, text);
	if (parsed == 0)
	{
		return const_cast<char*>("NO WT GOAL TEXT FOUND!");
	}
	return parsed;
}

// the chapter trophy's coin from the stars of its events: 5 every event at four stars, 4 every
// event at three, 2 at two, 1 at one, 3 none; then the mixes in between
int cProgressUnlockHelpers::GetTrophyCoinType(unsigned int chapter)
{
	const WTChapterInfo* const info = GameDatabase::m_pWTChapterInfo[chapter];
	int events = 0;
	int none = 0;
	int one = 0;
	int two = 0;
	int three = 0;
	int four = 0;
	for (unsigned int node = 0; node < info->m_numNodes; ++node)
	{
		const WTBaseNodeInfo* const record = &info->m_nodes[node];
		if (record->m_islandType == Hash("Event"))
		{
			++events;
			switch (record->m_stars)
			{
			case 0:
				++none;
				break;
			case 1:
				++one;
				break;
			case 2:
				++two;
				break;
			case 3:
				++three;
				break;
			case 4:
				++four;
				break;
			}
		}
	}
	if (four == events)
	{
		return 5;
	}
	if (three == events)
	{
		return 4;
	}
	if (two == events)
	{
		return 2;
	}
	if (one == events)
	{
		return 1;
	}
	if (none == events)
	{
		return 3;
	}
	if (four + three == events)
	{
		return 4;
	}
	if (three + two == events)
	{
		return 2;
	}
	if (two + one == events)
	{
		return 1;
	}
	if (none + one == events)
	{
		return 3;
	}
	if (four + three + two == events)
	{
		return 2;
	}
	if (three + two + one == events)
	{
		return 1;
	}
	return four + three + two + one == events;
}

int cProgressUnlockHelpers::GetGPTrophyCoinType(unsigned int grandPrix)
{
	const GPInfo* const info = GameDatabase::m_pGPInfo[grandPrix];
	// hardest difficulty first; within one difficulty gold, silver, bronze
	switch (info->m_bestPositions[3])
	{
	case 0:
		return 12;
	case 1:
		return 11;
	case 2:
		return 10;
	}
	switch (info->m_bestPositions[2])
	{
	case 0:
		return 9;
	case 1:
		return 8;
	case 2:
		return 7;
	}
	switch (info->m_bestPositions[1])
	{
	case 0:
		return 6;
	case 1:
		return 5;
	case 2:
		return 4;
	}
	switch (info->m_bestPositions[0])
	{
	case 0:
		return 3;
	case 1:
		return 2;
	case 2:
		return 1;
	}
	return 0;
}

bool cProgressUnlockHelpers::HaveWeCompletedAllGpsInExpert()
{
	unsigned int count = 0;
	for (unsigned int i = 0; i < kNumGPs; ++i)
	{
		if (GetGPTrophyCoinType(i) == kRank_ExpertGold)
		{
			++count;
		}
	}
	return count == kNumGPs;
}

bool cProgressUnlockHelpers::HaveWePassedAllGpsInExpert()
{
	unsigned int count = 0;
	for (unsigned int i = 0; i < kNumGPs; ++i)
	{
		if (GetGPTrophyCoinType(i) >= kRank_ExpertBronze)
		{
			++count;
		}
	}
	return count == kNumGPs;
}

bool cProgressUnlockHelpers::HaveWeUnlockedSpecialMod(unsigned int mod)
{
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		const RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		if (racer->m_superMod == mod && racer->m_dlcPack == 0 &&
			(racer->m_unlockedMods & RacerInfo::kMod_Super) != 0)
		{
			return 1;
		}
	}
	return 0;
}

void cProgressUnlockHelpers::AddToUnlock(unsigned int frontEnd, unsigned int kind, unsigned int value, unsigned int extra)
{
	g_UnlockRecords[g_UnlockNumRecords].m_kind = kind;
	g_UnlockRecords[g_UnlockNumRecords].m_value = value;
	g_UnlockRecords[g_UnlockNumRecords].m_extra = extra;
	if (frontEnd == 1)
	{
		g_UnlockList[g_FeSetter] = &g_UnlockRecords[g_UnlockNumRecords];
		++g_FeSetter;
		++g_UnlockNumRecords;
		return;
	}
	g_UnlockList[kInGameUnlocks + g_InGameUnlockCount] = &g_UnlockRecords[g_UnlockNumRecords];
	++g_InGameUnlockCount;
	++g_UnlockNumRecords;
}

void cProgressUnlockHelpers::ClearUnlocks()
{
	g_UnlockNumRecords = 0;
	g_Unlock_C4E3B4 = 0;
	g_UnlockReadIndex = 0;
	g_InGameUnlockCount = 0;
	g_FeSetter = 0;
}

int cProgressUnlockHelpers::GetNumberOfFrontendUnlocks()
{
	return static_cast<int>(g_FeSetter);
}

// whether a front end unlock carries the value (an event or grand prix index)
bool cProgressUnlockHelpers::IsEventInUnlockList(unsigned int value)
{
	for (unsigned int i = 0; i < g_FeSetter; ++i)
	{
		if (g_UnlockList[i]->m_value == value)
		{
			return true;
		}
	}
	return false;
}

bool cProgressUnlockHelpers::HasACharacterBeenUnlocked()
{
	for (unsigned int i = 0; i < g_FeSetter; ++i)
	{
		if (g_UnlockList[i]->m_kind == Hash("CHARACTER"))
		{
			return 1;
		}
	}
	return 0;
}

bool cProgressUnlockHelpers::HasATrackBeenUnlocked()
{
	for (unsigned int i = 0; i < g_InGameUnlockCount; ++i)
	{
		if (g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("TRACK") || g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("MIRROR_TRACK"))
		{
			return 1;
		}
	}
	return 0;
}

int cProgressUnlockHelpers::GetAmountOfTracksUnlocked()
{
	int count = 0;
	for (unsigned int i = 0; i < g_InGameUnlockCount; ++i)
	{
		if (g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("TRACK"))
		{
			++count;
		}
		if (g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("MIRROR_TRACK"))
		{
			++count;
		}
	}
	return count;
}

bool cProgressUnlockHelpers::HasAGameModeBeenUnlocked()
{
	for (unsigned int i = 0; i < g_InGameUnlockCount; ++i)
	{
		if (g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("GAME_MODE"))
		{
			return 1;
		}
	}
	return 0;
}

bool cProgressUnlockHelpers::HasAWTEventBeenUnlocked()
{
	for (unsigned int i = 0; i < g_FeSetter; ++i)
	{
		if (g_UnlockList[i]->m_kind == Hash("WT_EVENT"))
		{
			return 1;
		}
	}
	return 0;
}

bool cProgressUnlockHelpers::HasAGPChapterBeenUnlocked()
{
	for (unsigned int i = 0; i < g_FeSetter; ++i)
	{
		if (g_UnlockList[i]->m_kind == Hash("GP_CHAPTER"))
		{
			return 1;
		}
	}
	return 0;
}

FeUnlock* cProgressUnlockHelpers::GetNextFeUnlock()
{
	FeUnlock* const next = g_UnlockList[g_UnlockReadIndex];
	++g_UnlockReadIndex;
	return next;
}

void cProgressUnlockHelpers::UpdateOnlineStats()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_Online || g_ASNProfile == 0)
	{
		return;
	}
	const unsigned int list = Network_GetMatchmakingGameIndex();
	for (unsigned int i = 0; i < static_cast<unsigned int>(g_GameConfig.m_numCars); ++i)
	{
		if (g_GameConfig.m_driverTypes[i] == EControlType_AI || g_GameConfig.m_driverTypes[i] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[i] == EControlType_Remote)
		{
			continue;
		}
		const int position = RaceHandler::GetFinalPositionForRacer(i);
		if (position == 0)
		{
			if (RaceHandler::GetFinishReason(i) == ::eFinishReason_Finished)
			{
				++g_ASNProfile->m_matchmakingStats[list][::cASNProfile::kOnlineStats_Wins];
			}
		}
		else if (position >= 3)
		{
			break;
		}
		++g_ASNProfile->m_matchmakingStats[list][::cASNProfile::kOnlineStats_TopThree];
		break;
	}
	++g_ASNProfile->m_matchmakingStats[list][::cASNProfile::kOnlineStats_Games];
}

// party play: each human's points for the finish (10 for the winner down to 1, then none), on
// the local party or (online) the local players' scores
void cProgressUnlockHelpers::UpdatePartyPlayStats()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_PartyPlay)
	{
		return;
	}
	const unsigned int racers = static_cast<unsigned int>(g_GameConfig.m_numCars);
	if (!cPartyPlayChooseNetType::m_bIsLocal)
	{
		if (!Network_IsJoinedGame())
		{
			return;
		}
		for (unsigned int racer = 0; racer < racers; ++racer)
		{
			if (Network_IsPlayerLocal(racer))
			{
				const int position = RaceHandler::GetFinalPositionForRacer(static_cast<int>(racer));
				const int pad = Network_GetLocalPadIndex(racer);
				const unsigned int points[12] = { 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0 };
				Network_IncrementLocalScore(static_cast<unsigned int>(pad), points[position]);
			}
		}
		return;
	}
	for (unsigned int racer = 0; racer < racers; ++racer)
	{
		if (g_GameConfig.m_driverTypes[racer] == EControlType_AI || g_GameConfig.m_driverTypes[racer] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[racer] == EControlType_Remote)
		{
			continue;
		}
		const int position = RaceHandler::GetFinalPositionForRacer(static_cast<int>(racer));
		const unsigned int points[12] = { 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0 };
		Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
		PartyManager::IncrementMemberPartyPlayOfflineScore(car->m_pUser->m_device, points[position]);
	}
}

// the racer's total trick score (a copy of its experience is reset first, as the PC code does)
int cProgressUnlockHelpers::GetInGameXpPointsEarned(unsigned int racer)
{
	Racer* const car = (RaceHandler::m_ppCar != 0 && static_cast<int>(racer) >= 0 && static_cast<int>(racer) < RaceHandler::m_iNumCarsInRace)
		? RaceHandler::m_ppCar[racer] : 0;
	if (car == 0 || car->m_pUser == 0)
	{
		return 0;
	}
	Experience experience = car->m_pUser->m_experience;
	experience.Reset();
	const ScoringMoveService* const scoring
		= static_cast<ScoringMoveService*>(car->m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
	if (scoring == 0)
	{
		return 0;
	}
	return scoring->GetTotalScore();
}

unsigned int cProgressUnlockHelpers::GetAllXpEarned(unsigned int racer)
{
	unsigned int total = GetWorldTourXpPointsEarned(racer);
	total += GetGrandPrixSingleRacePartyPlayXpPointsEarned(racer);
	total += GetOnlineXpPointsEarned(racer);
	total += GetTimeAttackXpPointsEarned(racer);
	total += GetInGameXpPointsEarned(racer);
	const unsigned int maximum = static_cast<unsigned int>(::stFrontEndExposedGlobals::GetInstance()->m_fMaxEarnedXP);
	return total < maximum ? total : maximum;
}

void cProgressUnlockHelpers::SetCurrentPlayersPlayed()
{
	for (int i = 0; i < g_GameConfig.m_numCars; ++i)
	{
		if (g_GameConfig.m_driverTypes[i] != EControlType_AI && g_GameConfig.m_driverTypes[i] != EControlType_RemoteAI && g_GameConfig.m_driverTypes[i] != EControlType_Remote)
		{
			g_GameConfig.m_pRacerInfo[i]->m_played = true;
		}
	}
}

void cProgressUnlockHelpers::SetCurrentWorldTourEventDifficultyAchieved(bool played)
{
	if (g_ASNProfile == 0 || cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_WorldTour)
	{
		return;
	}
	const int selectedChapter = GetSelectedWTChapter();
	const int selectedEvent = GetSelectedWTEvent();
	WTBaseNodeInfo* const node = &GameDatabase::m_pWTChapterInfo[selectedChapter]->m_nodes[selectedEvent];
	// remember the previous best before raising it
	node->m_previousStars = node->m_stars;

	unsigned int achieved;
	if (played)
	{
		achieved = 1;
	}
	else
	{
		if (RaceHandler::m_pGameType->Succeeded(-1) == 0)
		{
			return;
		}
		achieved = static_cast<unsigned int>(static_cast<int>(g_ASNProfile->m_difficulty) + 1);
	}
	if (node->m_stars > achieved)
	{
		achieved = node->m_stars;
	}
	node->m_stars = achieved;
}

// gives every (unlocked) character the mod "mod". With "testOnly" nothing is changed and the
// result says whether nobody had it yet; otherwise the result says whether anybody got it, and
// "queuePopup" adds a front end pop-up for it.
bool cProgressUnlockHelpers::UnlockSpecialMod(unsigned int mod, bool queuePopup, bool testOnly)
{
	bool unlockedAny = false;
	bool alreadyHad = false;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		if ((racer->m_dlcPack == 0 || racer->m_hash == Hash("alexkidd")) && racer->m_superMod == mod)
		{
			if ((racer->m_unlockedMods & 0x40) == 0)
			{
				// the AGES mod completing every character's set earns a sticker
				if (mod == Hash("AGES") && RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 &&
					static_cast<int>(i) < RaceHandler::m_iNumCarsInRace && RaceHandler::m_ppCar[i] != 0 &&
					RaceHandler::m_ppCar[i]->m_pUser != 0 && FeGameDatabaseHelpers::HaveAllCharactersModsBeenUnlocked())
				{
					Racer* const car = RaceHandler::GetCar(static_cast<int>(i));
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(car->m_pUser, "Chapter Unlocker 5", 1, 0);
				}
				if (!testOnly)
				{
					racer->m_unlockedMods |= 0x40;
				}
				unlockedAny = true;
			}
			else
			{
				alreadyHad = true;
			}
		}
	}

	if (testOnly)
	{
		return !alreadyHad;
	}
	if (!unlockedAny)
	{
		return false;
	}
	if (queuePopup)
	{
		AddToUnlock(1, Hash("SUPERMOD"), mod, 0);
	}
	return true;
}

bool cProgressUnlockHelpers::UnlockAllStarDifficulty(bool queuePopup, bool testOnly)
{
	if (g_ASNProfile == 0 || static_cast<unsigned char>(g_ASNProfile->m_allStarClass) != 0)
	{
		return false;
	}
	if (!testOnly)
	{
		g_ASNProfile->m_allStarClass = 1;
	}
	if (queuePopup)
	{
		AddToUnlock(1, Hash("ALL_STAR_DIFFICULTY"), 0, 0);
	}
	return true;
}

// each human's experience goes to its character; a win with a mod on earns the "Parts Shop"
// sticker; each experience level passed unlocks the character's next mod (queued for the
// pop-ups) and the "You Got The Horn" sticker
void cProgressUnlockHelpers::AddXPPointsEarned()
{
	if (g_ASNProfile == 0)
	{
		return;
	}
	const unsigned int racers = static_cast<unsigned int>(g_GameConfig.m_numCars);
	const unsigned int* selectedMod = cCharacterSelectMulti::m_uiSelectedMod;
	for (unsigned int racer = 0; racer < racers; ++racer)
	{
		const RacerInfo* const info = g_GameConfig.m_pRacerInfo[racer];
		if (g_GameConfig.m_driverTypes[racer] == EControlType_AI || g_GameConfig.m_driverTypes[racer] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[racer] == EControlType_Remote)
		{
			continue;
		}
		const unsigned int index = GameDatabase::GetRacerIndex(info);
		const unsigned int earned = GetAllXpEarned(racer);
		g_ASNProfile->m_characterXP[index] += earned;
		if (GetGameMode() == eGameMode_TimeAttack)
		{
			continue;
		}
		if (*selectedMod != 0 && RaceHandler::GetFinishReason(static_cast<int>(racer)) == 1 &&
			RaceHandler::GetFinalPositionForRacer(static_cast<int>(racer)) == 0 && RaceHandler::GetCar(static_cast<int>(racer)) != 0 &&
			RaceHandler::GetCar(static_cast<int>(racer))->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(RaceHandler::GetCar(static_cast<int>(racer))->m_pUser, "Parts Shop", 1, 0);
		}
		++selectedMod;
	}
	unsigned int thresholds[kModLevels] = { 0 };
	for (unsigned int level = 0; level < kModLevels; ++level)
	{
		thresholds[level] = static_cast<unsigned int>(GameDatabase::GetCharacterXPInfoByIndex(level + 1)->m_xp);
	}
	const unsigned int modBits[kModLevels] = { 2, 4, 8, 0x10, 0x20 };
	for (unsigned int racer = 0; racer < racers; ++racer)
	{
		const RacerInfo* const info = g_GameConfig.m_pRacerInfo[racer];
		const unsigned int index = GameDatabase::GetRacerIndex(info);
		if (g_GameConfig.m_driverTypes[racer] == EControlType_AI || g_GameConfig.m_driverTypes[racer] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[racer] == EControlType_Remote)
		{
			continue;
		}
		for (unsigned int level = 0; level < kModLevels; ++level)
		{
			if (g_ASNProfile == 0 || g_ASNProfile->m_characterXP[index] <= thresholds[level] ||
				(info->m_unlockedMods & modBits[level]) != 0)
			{
				continue;
			}
			const unsigned int name = info->m_hash;
			const unsigned int owned = FeGameDatabaseHelpers::GetCharacterModsOwned(name);
			if ((modBits[level] & owned) == 0)
			{
				FeGameDatabaseHelpers::SetCharacterModsBits(name, owned | modBits[level]);
				AddToUnlock(0, Hash("MOD"), modBits[level], name);
			}
			if (RaceHandler::GetCar(static_cast<int>(racer)) != 0 && RaceHandler::GetCar(static_cast<int>(racer))->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(RaceHandler::GetCar(static_cast<int>(racer))->m_pUser, "You Got The Horn", 1,
					0);
			}
		}
	}
}
void cProgressUnlockHelpers::SetCurrentGPPlayed()
{
	const unsigned int selected = cGrandPrixSelect::m_uiSelectedGP;
	const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
	gps[selected]->m_played = true;
}

bool cProgressUnlockHelpers::UnlockGameMode(unsigned int mode, bool queuePopup, bool testOnly)
{
	const ::std::vector<EventInfo* > modes = FeGameDatabaseHelpers::GetAllAvailableGameModes();
	const unsigned int count = modes.size();
	for (unsigned int i = 0; i < count; ++i)
	{
		if (modes[i]->m_nameHash != mode)
		{
			continue;
		}
		if (modes[i]->m_unlocked)
		{
			return false;
		}
		if (!testOnly)
		{
			modes[i]->m_unlocked = true;
		}
		if (queuePopup)
		{
			const unsigned int value = modes[i]->m_nameHash;
			AddToUnlock(0, Hash("GAME_MODE"), value, 0);
		}
		return true;
	}
	return false;
}

bool cProgressUnlockHelpers::UnlockCharacter(unsigned int character, bool queuePopup, bool testOnly)
{
	const ::std::vector<RacerInfo* > racers = FeGameDatabaseHelpers::GetAllCharacters(false, false);
	const unsigned int count = racers.size();
	for (unsigned int i = 0; i < count; ++i)
	{
		if (racers[i]->m_hash != character)
		{
			continue;
		}
		if (racers[i]->m_unlocked)
		{
			return false;
		}
		if (!testOnly)
		{
			racers[i]->m_unlocked = true;
		}
		if (queuePopup)
		{
			const unsigned int value = racers[i]->m_hash;
			AddToUnlock(1, Hash("CHARACTER"), value, 0);
		}
		return true;
	}
	return false;
}

bool cProgressUnlockHelpers::UnlockTrack(unsigned int track, bool mirror, bool queuePopup, bool testOnly)
{
	const ::std::vector<TrackInfo* > tracks = FeGameDatabaseHelpers::GetAllTracks();
	const unsigned int count = tracks.size();
	for (unsigned int i = 0; i < count; ++i)
	{
		if (tracks[i]->m_nameHash != track)
		{
			continue;
		}
		if (mirror)
		{
			if (tracks[i]->m_mirrorUnlocked)
			{
				return false;
			}
			if (!testOnly)
			{
				tracks[i]->m_mirrorUnlocked = true;
			}
			if (queuePopup)
			{
				const unsigned int value = tracks[i]->m_nameHash;
				AddToUnlock(0, Hash("MIRROR_TRACK"), value, 0);
			}
			return true;
		}
		else
		{
			if (tracks[i]->m_unlocked)
			{
				return false;
			}
			if (!testOnly)
			{
				tracks[i]->m_unlocked = true;
			}
			if (queuePopup)
			{
				const unsigned int value = tracks[i]->m_nameHash;
				AddToUnlock(0, Hash("TRACK"), value, 0);
			}
			return true;
		}
	}
	return false;
}

void cProgressUnlockHelpers::SetPlayedWhatWeNeedTo()
{
	SetCurrentGPPlayed();
	if (g_GameConfig.m_mirrored != 0)
	{
		g_GameConfig.m_pTrack->m_mirrorPlayed = true;
	}
	else
	{
		g_GameConfig.m_pTrack->m_played = true;
	}
	SetCurrentPlayersPlayed();
	g_GameConfig.m_pEvent->m_played = true;
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_WorldTour)
	{
		const int chapter = GetSelectedWTChapter();
		const int event = GetSelectedWTEvent();
		WTChapterInfo* const info = GameDatabase::m_pWTChapterInfo[chapter];
		info->m_played = 1;
		info->m_nodes[event].m_played = 1;
	}
}

// after the last round of a grand prix: the best finish and time, then for a human on the podium
// the next cup (and after the fifth cup the mii and the avatar), or after the last cup the
// all-star class and eggman
void cProgressUnlockHelpers::UnlockNextGPItems()
{
	const unsigned int cup = cGrandPrixSelect::m_uiSelectedGP;
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_GrandPrix)
	{
		return;
	}
	const ::std::vector<GPInfo* > gps = FeGameDatabaseHelpers::GetAllGPs();
	if (GrandPrixTournament::m_CurrentRound != 4)
	{
		return;
	}
	if (cup < GameDatabase::m_uNumGPS - 1)
	{
		const int difficulty = g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0;
		for (int position = 0; position < g_GameConfig.m_numCars; ++position)
		{
			const unsigned int racer = GrandPrixTournament::GetRacerInPosition(static_cast<unsigned int>(position));
			if (g_GameConfig.m_driverTypes[racer] == EControlType_AI || g_GameConfig.m_driverTypes[racer] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[racer] == EControlType_Remote)
			{
				continue;
			}
			GPInfo* const gp = gps[cup];
			if (position < gp->m_bestPositions[difficulty])
			{
				gp->m_bestPositions[difficulty] = position;
			}
			const float time = GrandPrixTournament::GetRacerTime(racer, -1);
			if (time < gp->m_bestTime)
			{
				gp->m_bestTime = time;
			}
			break;
		}
		for (int racer = 0; racer < RaceHandler::m_iNumActiveRacers; ++racer)
		{
			if (GrandPrixTournament::GetRacerPosition(racer) >= 3)
			{
				continue;
			}
			const int control = RaceHandler::GetCar(racer)->m_control;
			if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
			{
				continue;
			}
			GPInfo* const next = gps[cup + 1];
			if (!next->m_unlocked)
			{
				next->m_unlocked = true;
				AddToUnlock(1, Hash("GP_CHAPTER"), next->m_nameHash, 0);
			}
			if (cup == 4)
			{
				UnlockCharacter(Hash("mii"), true, false);
				UnlockCharacter(Hash("avatar"), true, false);
			}
			break;
		}
	}
	else if (cup == GameDatabase::m_uNumGPS - 1)
	{
		const int difficulty = g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0;
		for (int position = 0; position < g_GameConfig.m_numCars; ++position)
		{
			const unsigned int racer = GrandPrixTournament::GetRacerInPosition(static_cast<unsigned int>(position));
			if (g_GameConfig.m_driverTypes[racer] == EControlType_AI || g_GameConfig.m_driverTypes[racer] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[racer] == EControlType_Remote)
			{
				continue;
			}
			GPInfo* const gp = gps[cup];
			if (position < gp->m_bestPositions[difficulty])
			{
				gp->m_bestPositions[difficulty] = position;
			}
			const float time = GrandPrixTournament::GetRacerTime(racer, -1);
			if (time < gp->m_bestTime)
			{
				gp->m_bestTime = time;
			}
			break;
		}
		if (g_ASNProfile != 0 && g_ASNProfile->m_allStarClass == 0)
		{
			g_ASNProfile->m_allStarClass = 1;
			AddToUnlock(1, Hash("ALL_STAR_DIFFICULTY"), 0, 0);
		}
		UnlockCharacter(Hash("eggman"), true, false);
	}
}

// a link of a world tour node: a chapter, an event of the chapter, a game mode, a character, a
// track (mirrored with "MIRRORED"), a special mod or the all-star class; unlocked (unless only
// testing) and queued for the pop-ups when asked; true when it was still locked
bool cProgressUnlockHelpers::CheckWTUnlock(unsigned int link, unsigned int index, WTChapterInfo* chapterInfo, WTBaseNodeInfo node,
	bool queuePopup, bool testOnly)
{
	WTChapterInfo* const chapter = chapterInfo;
	const ::std::vector<WTChapterInfo* > chapters = FeGameDatabaseHelpers::GetAllWTChapters();
	const ::std::vector<EventInfo* > modes = FeGameDatabaseHelpers::GetAllAvailableGameModes();
	const ::std::vector<RacerInfo* > characters = FeGameDatabaseHelpers::GetAllCharacters(false, false);
	const ::std::vector<TrackInfo* > tracks = FeGameDatabaseHelpers::GetAllTracks();
	for (unsigned int i = 0; i < chapters.size(); ++i)
	{
		WTChapterInfo* const other = chapters[i];
		if (other->m_nameHash != link || other->m_unlocked)
		{
			continue;
		}
		if (!testOnly)
		{
			other->m_unlocked = true;
		}
		if (queuePopup)
		{
			AddToUnlock(1, Hash("WT_CHAPTER"), other->m_nameHash, 0);
			if (i == kChapter_BonusChapter && g_ASNProfile != 0 && g_ASNProfile->m_allStarClass == 0)
			{
				g_ASNProfile->m_allStarClass = 1;
				AddToUnlock(1, Hash("ALL_STAR_DIFFICULTY"), 0, 0);
			}
		}
		return true;
	}
	for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
	{
		WTBaseNodeInfo* const other = &chapter->m_nodes[i];
		if (other->m_nameHash != link || other->m_unlocked != 0)
		{
			continue;
		}
		if (!testOnly)
		{
			other->m_unlocked = 1;
		}
		if (queuePopup)
		{
			AddToUnlock(1, Hash("WT_EVENT"), other->m_nameHash, 0);
		}
		return true;
	}
	for (unsigned int i = 0; i < modes.size(); ++i)
	{
		if (modes[i]->m_nameHash == link)
		{
			return UnlockGameMode(link, queuePopup, testOnly);
		}
	}
	for (unsigned int i = 0; i < characters.size(); ++i)
	{
		if (characters[i]->m_hash == link)
		{
			return UnlockCharacter(link, queuePopup, testOnly);
		}
	}
	for (unsigned int i = 0; i < tracks.size(); ++i)
	{
		if (tracks[i]->m_nameHash == link)
		{
			return UnlockTrack(link, static_cast<unsigned int>(node.m_unlockExtra[index]) == Hash("MIRRORED"), queuePopup, testOnly);
		}
	}
	if (link == Hash("MOD_SPECIAL"))
	{
		return UnlockSpecialMod(static_cast<unsigned int>(node.m_unlockExtra[index]), queuePopup, testOnly);
	}
	if (link == Hash("ALL_STAR_DIFFICULTY"))
	{
		return UnlockAllStarDifficulty(queuePopup, testOnly);
	}
	return false;
}

// after a world tour event that was passed (or forced): every link of its node the stars allow
// is unlocked and queued; testing stops at the first one still locked
bool cProgressUnlockHelpers::UnlockNextWorldTourItems(bool force, bool ignoreStars, bool testOnly)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_WorldTour)
	{
		return false;
	}
	if (!force && RaceHandler::m_pGameType->Succeeded(-1) == 0)
	{
		return false;
	}
	const int selectedChapter = GetSelectedWTChapter();
	const int selectedEvent = GetSelectedWTEvent();
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[selectedChapter];
	const WTBaseNodeInfo node = chapter->m_nodes[selectedEvent];
	unsigned int stars = static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned());
	if (ignoreStars)
	{
		stars = kNoMoreStars;
	}
	for (unsigned int link = 0; link < kLinks; ++link)
	{
		const unsigned int hash = static_cast<unsigned int>(node.m_unlockOnSuccess[link]);
		const unsigned int needed = static_cast<unsigned int>(node.m_intCriteria[link]);
		if (hash == GameDatabase::kHash_Empty || (stars < needed && needed != 0))
		{
			continue;
		}
		if (testOnly)
		{
			if (CheckWTUnlock(hash, link, static_cast<WTChapterInfo*>(chapter), node, false, testOnly))
			{
				return true;
			}
		}
		else
		{
			CheckWTUnlock(hash, link, static_cast<WTChapterInfo*>(chapter), node, true, false);
		}
	}
	return false;
}

// true when everything the node's links lead to (that its stars allow) is already unlocked
bool cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(unsigned int chapterIndex, unsigned int nodeIndex, bool ignoreStars)
{
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[chapterIndex];
	const WTBaseNodeInfo node = chapter->m_nodes[nodeIndex];
	unsigned int stars = static_cast<unsigned int>(FeGameDatabaseHelpers::GetStarsEarned());
	if (ignoreStars)
	{
		stars = kNoMoreStars;
	}
	if (node.m_islandType == Hash("Event"))
	{
		return true;
	}
	for (unsigned int link = 0; link < kLinks; ++link)
	{
		const unsigned int hash = static_cast<unsigned int>(node.m_unlockOnSuccess[link]);
		if (hash == GameDatabase::kHash_Empty)
		{
			continue;
		}
		const unsigned int needed = static_cast<unsigned int>(node.m_intCriteria[link]);
		if (stars < needed && needed != 0)
		{
			return false;
		}
		if (CheckWTUnlock(hash, link, static_cast<WTChapterInfo*>(chapter), node, false, true))
		{
			return false;
		}
	}
	return true;
}

// The queued unlocks of one kind, in order: the front end's (world tour events, grand prix
// chapters, characters) or the in-game ones (tracks and mirror tracks, game modes).
::std::vector<FeUnlock* > cProgressUnlockHelpers::GetUnlockedWTEvents()
{
	::std::vector<FeUnlock* > unlocks;
	for (unsigned int i = 0; i < g_FeSetter; ++i)
	{
		if (g_UnlockList[i]->m_kind == Hash("WT_EVENT"))
		{
			unlocks.push_back(g_UnlockList[i]);
		}
	}
	return unlocks;
}

::std::vector<FeUnlock* > cProgressUnlockHelpers::GetUnlockedGPChapters()
{
	::std::vector<FeUnlock* > unlocks;
	for (unsigned int i = 0; i < g_FeSetter; ++i)
	{
		if (g_UnlockList[i]->m_kind == Hash("GP_CHAPTER"))
		{
			unlocks.push_back(g_UnlockList[i]);
		}
	}
	return unlocks;
}

::std::vector<FeUnlock* > cProgressUnlockHelpers::GetUnlockedTracks()
{
	::std::vector<FeUnlock* > unlocks;
	for (unsigned int i = 0; i < g_InGameUnlockCount; ++i)
	{
		if (g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("TRACK") || g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("MIRROR_TRACK"))
		{
			unlocks.push_back(g_UnlockList[kInGameUnlocks + i]);
		}
	}
	return unlocks;
}

::std::vector<FeUnlock* > cProgressUnlockHelpers::GetUnlockedGameModes()
{
	::std::vector<FeUnlock* > unlocks;
	for (unsigned int i = 0; i < g_InGameUnlockCount; ++i)
	{
		if (g_UnlockList[kInGameUnlocks + i]->m_kind == Hash("GAME_MODE"))
		{
			unlocks.push_back(g_UnlockList[kInGameUnlocks + i]);
		}
	}
	return unlocks;
}

::std::vector<FeUnlock* > cProgressUnlockHelpers::GetUnlockedCharacters()
{
	::std::vector<FeUnlock* > unlocks;
	for (unsigned int i = 0; i < g_FeSetter; ++i)
	{
		if (g_UnlockList[i]->m_kind == Hash("CHARACTER"))
		{
			unlocks.push_back(g_UnlockList[i]);
		}
	}
	return unlocks;
}

// A race has ended: the unlock lists start over, the XP goes in, and the world tour node keeps
// its previous stars and its best difficulty; whatever the race unlocked follows, then the
// stats and the profile's race counters.
void Progress_UpdateAfterRace()
{
	cProgressUnlockHelpers::ClearUnlocks();
	cProgressUnlockHelpers::SetPlayedWhatWeNeedTo();
	cProgressUnlockHelpers::AddXPPointsEarned();
	if (g_ASNProfile != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_WorldTour)
	{
		const int chapter = GetSelectedWTChapter();
		WTBaseNodeInfo& node = GameDatabase::m_pWTChapterInfo[chapter]->m_nodes[GetSelectedWTEvent()];
		node.m_previousStars = node.m_stars;
		if (RaceHandler::m_pGameType->Succeeded(-1) != 0)
		{
			const unsigned int reached = g_ASNProfile->m_difficulty + 1;
			node.m_stars = node.m_stars > reached ? node.m_stars : reached;
		}
	}
	cProgressUnlockHelpers::UnlockNextGPItems();
	cProgressUnlockHelpers::UnlockNextWorldTourItems(false, false, false);
	cProgressUnlockHelpers::UpdateOnlineStats();
	cProgressUnlockHelpers::UpdatePartyPlayStats();
	cProgressUnlockHelpers::UnlockGameMode(RaceHandler::m_pCurrentGame->m_nameHash, true, false);
	cProgressUnlockHelpers::UnlockTrack(RaceHandler::m_pTrack->m_pInfo->m_nameHash, g_GameConfig.m_mirrored != 0, true, false);
	++g_ASNProfile->m_racesFinished;
	if (RaceHandler::m_pGameType->Succeeded(-1) != 0)
	{
		++g_ASNProfile->m_racesSucceeded;
	}
	GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->UpdateProgression();
}
