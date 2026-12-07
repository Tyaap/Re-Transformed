#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "ASNProfileSave.h"
#include "Libraries/Race/Source/CharacterXPInfo.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/GrandPrixTournament.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Race_GameTypeBattle.h"
#include "Race_GameTypeBillyHatchet.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/CarRaceStats.h"

#include "Track.h"

#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/GameEventTypeHashes.h"
#include "RacePosition.h"
#include "eFinishReason.h"
#include <stdio.h>

#include "Libraries/Race/Source/Frontend/WTBaseNodeInfo.h"
#include "Libraries/Race/Source/StickerFunctions.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/Frontend/cWorldTourChapterSelect.h"
#include "Libraries/Race/Source/Frontend/cWorldTourSelectEvent.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "ScoringMoveService.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Race_GameTypeCaptureChao.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SlCore/Common/SlStringT.h"

#include <string.h>
#include "Libraries/Race/Source/Frontend/FeUnlock.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/TimeTrialPlayer.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Small getters the result / award screens bind their texts and icons to.
// These are free functions with no generated declarations, so their signatures are not from the original (return types chosen
// to fit). The awards (gRewardProcess: m_shown {sticker, racer, value}, m_count) and the world tour tables are described by use.
// The text buffers are the original static buffers.

extern RewardProcessing gRewardProcess;                             // 0x00C56528  (the awards: m_shown, m_count)

namespace
{
	const unsigned int kEventsPerChapter = 0x18;
	const int kMaxAwardsToDisplay = 5;

	// Guessed: the names.
	enum
	{
		kLap_Best = 3,
		kLap_OldBest = 4
	};

	const unsigned int kNumProfileStickers = 0x87;

	const float kNoProfileTime = FLT_MAX;
	const int kNumGhostGroups = 8;
	const int kNumGhostRecords = 6;
	const unsigned int kBoard_Online = 1;

	const unsigned int kNumLevels = 5;
	const unsigned int kNumStaffTimes = 4;
	const int kNoProfileXP = 0x96;

	const unsigned int kScoreTextSize = 0x40;

	const unsigned int kOutcomeSize = 0x40;
	const unsigned int kNumPlaces = 10;

	const int kBoardOnline = 1;

	// an unsigned char slot
	const StickerInfo* StickerEarned(unsigned char slot)
	{
		unsigned int sticker = 0;
		if (slot < 8)
		{
			sticker = static_cast<unsigned char>(GameManager::ms_pSE_RTTI_SINGLETON->m_justAwarded[slot]);
		}
		return GameDatabase::GetStickerFromOrderIndex(sticker + 1);
	}
}

// every controller uses the fifth options layout on PC
unsigned int GetControllerOptionsLayout(unsigned int)
{
	return 5;
}

namespace
{
	// an unsigned char index (the caller tests the bound first)
	const RewardInteresting& Award(unsigned char index)
	{
		const int entry = index;
		return entry < gRewardProcess.m_count ? gRewardProcess.m_shown[entry] : gRewardProcess.m_shown[0];
	}
}

int GetPlacingScreenPointsForRacer(int racerIndex)
{
	const int position = RaceHandler::GetFinalPositionForRacer(racerIndex);
	if (position == -1)
	{
		return 0;
	}
	return RaceHandler::m_pCurrentGame->m_placePoints[position];
}

bool GetHasPlayerEarnedMod(int racerIndex)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0)
	{
		::User* const user = racer->m_pUser;
		if (user != 0 && GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "You Got The Horn"))
		{
			return 1;
		}
	}
	return 0;
}

char* GetPlayerModEarnedTitleText(int player)
{
	static char szBuffer[64];                                               // 0x00C52440
	sprintf(szBuffer, "#Mod Earned Title Player (%d)", player);
	return szBuffer;
}

char* GetPlayerModEarnedDescriptionText(int player)
{
	static char szBuffer[64];                                               // 0x00C52480
	sprintf(szBuffer, "#Mod Earned Description Player (%d)", player);
	return szBuffer;
}

unsigned int GetLevelForXP(int xp)
{
	for (unsigned int level = 0; static_cast<int>(level) <= static_cast<int>(kNumLevels); ++level)
	{
		const CharacterXPInfo* const info = GameDatabase::GetCharacterXPInfoByIndex(level);
		if (info != 0 && xp < info->m_xp)
		{
			return static_cast<int>(level) - 1 < 1 ? 0 : level - 1;
		}
	}
	return kNumLevels;
}

int GetXPForLevel(unsigned int level)
{
	const CharacterXPInfo* const info = GameDatabase::GetCharacterXPInfoByIndex(level);
	return info != 0 ? info->m_xp : 0;
}

int GetPlayerEarnedXPTrophyPoints(int player)
{
	const int mode = GetGameMode();
	if (mode == eGameMode_WorldTour)
	{
		return ::cProgressUnlockHelpers::GetWorldTourXpPointsEarned(static_cast<unsigned int>(player));
	}
	if (mode == eGameMode_TimeAttack)
	{
		return ::cProgressUnlockHelpers::GetTimeAttackXpPointsEarned(static_cast<unsigned int>(player));
	}
	return 0;
}

int GetPlayerEarnedXPOutcomePoints(int player)
{
	switch (GetGameMode())
	{
	case eGameMode_Online:
		return ::cProgressUnlockHelpers::GetOnlineXpPointsEarned(static_cast<unsigned int>(player));
	case eGameMode_PartyPlay:
	case eGameMode_SingleRace:
	case eGameMode_GrandPrix:
		return ::cProgressUnlockHelpers::GetGrandPrixSingleRacePartyPlayXpPointsEarned(static_cast<unsigned int>(player));
	default:
		return 0;
	}
}

unsigned int GetModNameForLevel(int level, unsigned int racerId)
{
	Hash("Default");
	const RacerInfo* const racer = GameDatabase::GetRacer(racerId);
	if (racer != 0)
	{
		unsigned int mod;
		switch (level)
		{
		case 1:
			mod = racer->m_challengeMod;
			break;
		case 2:
			mod = racer->m_levelUpMods[0];
			break;
		case 3:
			mod = racer->m_levelUpMods[1];
			break;
		case 4:
			mod = racer->m_levelUpMods[2];
			break;
		case 5:
			mod = racer->m_levelUpMods[3];
			break;
		default:
			return Hash("DUMMY");
		}
		const RacerModsInfo* const mods = GameDatabase::GetRacerModsInfo(mod);
		if (mods != 0)
		{
			return static_cast<unsigned int>(mods->m_displayHash);
		}
	}
	return Hash("DUMMY");
}

unsigned int GetModHashForLevel(int level, unsigned int racerId)
{
	unsigned int mod = Hash("Default");
	const RacerInfo* const racer = GameDatabase::GetRacer(racerId);
	if (racer != 0)
	{
		switch (level)
		{
		case 1:
			mod = racer->m_challengeMod;
			break;
		case 2:
			mod = racer->m_levelUpMods[0];
			break;
		case 3:
			mod = racer->m_levelUpMods[1];
			break;
		case 4:
			mod = racer->m_levelUpMods[2];
			break;
		case 5:
			mod = racer->m_levelUpMods[3];
			break;
		default:
			break;
		}
		const RacerModsInfo* const info = GameDatabase::GetRacerModsInfo(mod);
		if (info != 0)
		{
			return static_cast<unsigned int>(info->m_textureHash);
		}
	}
	return Hash("Mod_Default.tga");
}

bool GetHasEarnedLicenseUpgrade()
{
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetMasterPadUser();
	if (user == 0)
	{
		return false;
	}
	if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank B") || GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank A") || GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank S") ||
		GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "SEGA All Star") || GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "SEGA Super Star"))
	{
		return true;
	}
	return false;
}

const char* GetLicenseUpgradeText()
{
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetMasterPadUser();
	if (user != 0)
	{
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank B"))
		{
			return "LICENCE_BRONZE";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank A"))
		{
			return "LICENCE_SILVER";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank S"))
		{
			return "LICENCE_GOLD";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "SEGA All Star"))
		{
			return "LICENCE_ALLSTAR";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "SEGA Super Star"))
		{
			return "LICENCE_SUPER_ALLSTAR";
		}
	}
	return "LICENCE_UPGRADE";
}

const char* GetLicenseUpgradeIcon()
{
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetMasterPadUser();
	if (user != 0)
	{
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank B"))
		{
			return "License_Badge_B.tga";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank A"))
		{
			return "License_Badge_A.tga";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "Rank S"))
		{
			return "License_Badge_S.tga";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "SEGA All Star"))
		{
			return "License_Badge_Star.tga";
		}
		if (GameManager::ms_pSE_RTTI_SINGLETON->WasJustAwarded(user, "SEGA Super Star"))
		{
			return "License_Badge_3Star.tga";
		}
	}
	return "License_Badge_C.tga";
}

int GetNumberOfStickersEarned()
{
	return GameManager::ms_pSE_RTTI_SINGLETON->m_numJustAwarded;
}

char* GetStickerEarnedIcon(unsigned char slot)
{
	static char szBuffer[0x40];                                             // 0x00C524C0
	unsigned int sticker = 0;
	if (slot < 8)
	{
		sticker = static_cast<unsigned char>(GameManager::ms_pSE_RTTI_SINGLETON->m_justAwarded[slot]);
	}
	sprintf(szBuffer, "PH_%d.tga", sticker + 1);
	return szBuffer;
}

unsigned int GetStickerEarnedTitleHash(int sticker)
{
	const StickerInfo* const info = StickerEarned(sticker);
	return info != 0 ? info->m_nameHash : 0;
}

unsigned int GetStickerEarnedTextHash(int sticker)
{
	const StickerInfo* const info = StickerEarned(sticker);
	return info != 0 ? info->m_awardDescHash : 0;
}

bool GetHasEarnedTracks()
{
	return ::cProgressUnlockHelpers::HasATrackBeenUnlocked();
}

int GetNumberOfTracksEarned()
{
	return ::cProgressUnlockHelpers::GetAmountOfTracksUnlocked();
}

bool GetHasEarnedGameMode()
{
	return ::cProgressUnlockHelpers::HasAGameModeBeenUnlocked();
}

const char* GetGrandPrixSecondaryGoalOutcomeIcon(int racerIndex, int round)
{
	if (RaceHandler::GetCar(racerIndex) != 0)
	{
		if (round == -1)
		{
			round = static_cast<int>(GrandPrixTournament::m_CurrentRound) - 1;
		}
		if (GrandPrixTournament::HasRacerCompletedSecondaryGoal(racerIndex, static_cast<unsigned int>(round)) != 0)
		{
			return "ResultIcon_Pass.tga";
		}
	}
	return "ResultIcon_Fail.tga";
}

unsigned int GetSelectedWTChapter()
{
	unsigned int chapter = cWorldTourChapterSelect::m_uiSelectedChapter;
	if (cWorldTourSelectEvent::m_uiSelectedEvent[chapter] == 0xFFFFFFFF)
	{
		// nothing chosen in the menu: find the chapter of the event being played
		chapter = 0;
		const WTEventInfo* const event = &GameDatabase::m_pWTEventsInfo[cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event];
		if (event != 0)
		{
			for (chapter = 0; chapter < 8; ++chapter)
			{
				const WTChapterInfo* const info = GameDatabase::m_pWTChapterInfo[chapter];
				if (info != 0)
				{
					for (unsigned int slot = 0; slot < kEventsPerChapter; ++slot)
					{
						const WTBaseNodeInfo node = info->m_nodes[slot];
						if (node.m_pEvent != 0 && node.m_pEvent->m_nameHash == event->m_nameHash)
						{
							return chapter;
						}
					}
				}
			}
			chapter = 0;
		}
	}
	return chapter;
}
unsigned int GetSelectedWTEvent()
{
	unsigned int selected = cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter];
	if (selected == 0xFFFFFFFF)
	{
		const unsigned int chapter = GetSelectedWTChapter();
		const WTEventInfo* const event = &GameDatabase::m_pWTEventsInfo[cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_event];
		if (GameDatabase::m_pWTChapterInfo[chapter] != 0 && event != 0)
		{
			for (unsigned int slot = 0; slot < kEventsPerChapter; ++slot)
			{
				const WTBaseNodeInfo node = GameDatabase::m_pWTChapterInfo[chapter]->m_nodes[slot];
				if (node.m_pEvent != 0 && node.m_pEvent->m_nameHash == event->m_nameHash)
				{
					return slot;
				}
			}
		}
		selected = 0;
	}
	return selected;
}

int GetWorldTourEventNumberOfStarsToEnable()
{
	if (g_ASNProfile != 0)
	{
		return g_ASNProfile->m_allStarClass != 0 ? 4 : 3;
	}
	return 4;
}

bool GetWorldTourEventShowMultiplayerLeaderboardPanel()
{
	return 1 < RaceHandler::GetNumHumanRacers();
}

unsigned int GetWorldTourEventNumberMuliplayerDetailsToShow()
{
	return PartyManager::CountMemberNum();
}

int GetNumberOfAwardsToDisplay()
{
	return gRewardProcess.m_count < kMaxAwardsToDisplay ? gRewardProcess.m_count : kMaxAwardsToDisplay;
}

unsigned int GetAwardsAwardTitle(unsigned char award)
{
	return GameDatabase::m_pStickerInfo[Award(award).sticker].m_nameHash;
}

unsigned int GetAwardsAwardDescription(unsigned char award)
{
	return GameDatabase::m_pStickerInfo[Award(award).sticker].m_awardDescHash;
}

const char* GetAwardsAwardGamerScore(unsigned char award)
{
	static char szBuffer[32];                                               // 0x00C52500
	szBuffer[0] = 0;
	sprintf(szBuffer, "%d", Award(award).value);
	return szBuffer;
}

const char* GetAwardsAwardNumber(unsigned char award)
{
	static char szBuffer[32];                                               // 0x00C52520
	szBuffer[0] = 0;
	const RewardInteresting& entry = Award(award);
	if (GameManager::ms_pSE_RTTI_SINGLETON->GetStickerSpreadsheetInfo(entry.sticker) != 0)
	{
		sprintf(szBuffer, "%d", entry.sticker + 1);
	}
	return szBuffer;
}

const char* GetAwardsAwardSticker(int award)
{
	static char szBuffer[0x10];                                             // 0x00C52540
	if (award < gRewardProcess.m_count)
	{
		sprintf(szBuffer, "PH_%d.tga", Award(award).sticker + 1);
		return szBuffer;
	}
	return "locked.tga";
}

// a racer's online points (its stats keep them x 100000)
int GetRacerOnlinePoints(Racer* racer)
{
	return racer->m_pRacerStats->m_rankChange / 100000;
}

// whether a racer finished properly (finish reason 1)
bool GetRacerFinished(Racer* racer)
{
	switch (RaceHandler::GetFinishReason(racer->m_index))
	{
	case ::eFinishReason_Finished:
		return true;
	case ::eFinishReason_None:
	case ::eFinishReason_TimeOver:
	case ::eFinishReason_Eliminated:
	case ::eFinishReason_Failed:
	case ::eFinishReason_Beaten:
		return false;
	}
	return false;
}

// the grand prix next race screen's track name and picture of a round (both compile to a jump)
unsigned int GetNextRaceGPTrackInfoLine2(int round)
{
	return GrandPrixTournament::GetRoundTrackName(round);
}

unsigned int GetNextRaceGPTrackImageHash(int round)
{
	return GrandPrixTournament::GetRoundTrackHash(round);
}

// The finishing order: no points or places, the current places the first array, no previous ones;
// a racer's points and place recorded by index.
void RaceFinishOrder::SetPoints(int racer, int points)
{
	m_points[racer] = points;
}

RaceFinishOrder::RaceFinishOrder()
{
	for (int i = 0; i < 10; ++i)
	{
		m_points[i] = 0;
	}
	for (int i = 0; i < 10; ++i)
	{
		m_places[i] = 0;
		m_placesB[i] = 0;
	}
	m_pPlaces = m_places;
	m_pPreviousPlaces = 0;
}

void RaceFinishOrder::SetPlace(int racer, int place)
{
	m_pPlaces[racer] = place;
}
unsigned char GetTimeTrialBeatenStaffGhosts()
{
	const bool mirrored = g_GameConfig.m_mirrored != 0;
	if (mirrored)
	{
		return RaceHandler::m_pTrack->m_pInfo->m_staffGhostsBeatenMirrored;
	}
	return RaceHandler::m_pTrack->m_pInfo->m_staffGhostsBeaten;
}

float GetOldBestCurrentTimeTrialTime()
{
	float best = kNoTime;
	if (RaceHandler::m_pGameType != 0 && GetGameMode() == eGameMode_TimeAttack)
	{
		best = static_cast<const Race_GameTypeHotLap*>(RaceHandler::m_pGameType)->m_lapRecords[0][kLap_OldBest];
	}
	return best;
}

// GetPlayerTimeTrialPosition: for the online board (1, with the network) the profile's leaderboard rank (-1 when unknown);
// otherwise 4 minus the staff ghost level reached, or 0 once all staff ghosts are beaten.
// Small getters of the results / level up screens. The stickers just earned (GameManager's count, then the order indices) give
// the sticker records (title word, description). The character XP table gives each level's XP; a level is the last one whose XP
// is not above the points (0..5). The staff ghosts are 3, or 4 with the extra set unlocked (the profile's); the profile's best
// time beats the staff times (the track's, mirrored) below the first one above it. A racer's name is its party member name (a
// local player while the party is up), its network name (a remote player) or its driver's name. The XP a player earned adds
// the mode's XP (world tour / time attack), the two scoring totals and the online or grand prix / single race / party XP; the
// total is the profile's XP for the character (the three special characters count from the top level plus what was earned) or,
// without a profile, level 1 plus 150.
// GetPartyPlayScoreValue writes a racer's results column value ("0" first): Billy Hatchet the racer's bananas (the game type's
// value per racer; the WON / LOST text is behind a check that is always false (a "return 0" member called on the racer),
// last alive the survival time (the game type's value per racer; for the battle race event the secondary game type's), chaos the
// chao count, points the stats' points; otherwise the finish time for a finished racer (finish reason 1, the stats' finish time)
// or "DNF".
int GetPlayerTimeTrialPosition(unsigned int board)
{
	if (PartyManager::IsNetworkAvailableForMaster(false) && board == kBoard_Online)
	{
		unsigned int rank = 0xFFFFFFFF;
		if (RaceHandler::m_pTrack == 0 || RaceHandler::m_pTrack->m_pInfo == 0)
		{
			return -1;
		}
		if (!g_ASNProfile->ReadGhostLeaderboardRank(RaceHandler::m_pTrack->m_pInfo->m_nameHash, rank,
			g_GameConfig.m_mirrored != 0))
		{
			return -1;
		}
		return static_cast<int>(rank);
	}
	if (g_ASNProfile != 0 && RaceHandler::m_pTrack != 0 && RaceHandler::m_pTrack->m_pInfo != 0)
	{
		unsigned int level = 0;
		g_ASNProfile->ReadGhostStaffLevel(RaceHandler::m_pTrack->m_pInfo->m_nameHash, &level,
			g_GameConfig.m_mirrored != 0);
		if (GetTimeTrialBeatenStaffGhosts() == 0)
		{
			return 4 - static_cast<int>(level);
		}
	}
	return 0;
}

bool GetIsPlayerTimeTrialPosition(int position, unsigned int board)
{
	if (PartyManager::IsNetworkAvailableForMaster(false) && board == kBoard_Online)
	{
		return true;
	}
	return position == GetPlayerTimeTrialPosition(board);
}

unsigned int GetTimeTrialLeaderboardRow(unsigned int row, unsigned int board)
{
	if (PartyManager::IsNetworkAvailableForMaster(false) && board == kBoard_Online)
	{
		return 0xFFFFFFFF;
	}
	if (GetIsPlayerTimeTrialPosition(row, board))
	{
		return 0xFFFFFFFF;
	}
	if (row < static_cast<unsigned int>(GetPlayerTimeTrialPosition(board)))
	{
		return row;
	}
	return row - 1;
}

unsigned int GetPartyPlayScoreHeading()
{
	Hash("TIME_HEADING");
	switch (GetEventType())
	{
	case eEventType_BillyHatcher:
		if (static_cast<Race_GameTypeBillyHatchet*>(RaceHandler::m_pGameType)->HasBallWon() != 0)
		{
			return Hash("RESULTS");
		}
		return Hash("BANANAS");
	case eEventType_Battle:
		return Hash("LAST_ALIVE");
	case eEventType_CaptureTheChao:
		return Hash("CHAOS");
	case eEventType_Shinobi:
		return Hash("POINTS_HEADING");
	}
	return Hash("TIME_HEADING");
}

void GetPartyPlayScoreValue(int racerIndex, CSizedStringGen* out)
{
	strcpy_s(out->m_pBuffer, kScoreTextSize, "0");
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer == 0)
	{
		return;
	}
	switch (GetEventType())
	{
	case eEventType_BillyHatcher:
		if (racer->IsDRCPlayer() != 0)
		{
			if (static_cast<Race_GameTypeBillyHatchet*>(RaceHandler::m_pGameType)->HasBallWon() != 0)
			{
				strcpy_s(out->m_pBuffer, kScoreTextSize, static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(
					Hash("RESULTS"), Hash("WON")));
				return;
			}
			strcpy_s(out->m_pBuffer, kScoreTextSize, static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(
				Hash("RESULTS"), Hash("LOST")));
			return;
		}
		sprintf_s(out->m_pBuffer, kScoreTextSize, "%d", static_cast<Race_GameTypeBillyHatchet*>(RaceHandler::m_pGameType)->m_scores[racerIndex]);
		return;
	case eEventType_Battle:
		if (g_GameConfig.m_pEvent->m_nameHash != HASH_BattleRace)
		{
			strcpy_s(out->m_pBuffer, kScoreTextSize, CreateStringFromTimeMS(static_cast<Race_GameTypeBattle*>(RaceHandler::m_pGameType)->m_scores[racerIndex], false, false));
		}
		else if (RaceHandler::m_pGameSecondaryType != 0)
		{
			strcpy_s(out->m_pBuffer, kScoreTextSize,
				CreateStringFromTimeMS(static_cast<Race_GameTypeBattle*>(RaceHandler::m_pGameSecondaryType)->m_scores[racerIndex], false, false));
		}
		return;
	case eEventType_CaptureTheChao:
		sprintf_s(out->m_pBuffer, kScoreTextSize, "%d", static_cast<Race_GameTypeCaptureChao*>(RaceHandler::m_pGameType)->GetNumChaos(racerIndex));
		return;
	case eEventType_Shinobi:
		if (racer->m_pRacerStats != 0)
		{
			sprintf_s(out->m_pBuffer, kScoreTextSize, "%d", racer->m_pRacerStats->m_score);
		}
		return;
	}
	switch (RaceHandler::GetFinishReason(racer->m_index))
	{
	case ::eFinishReason_Finished:
		if (racer->m_pRacerStats != 0)
		{
			strcpy_s(out->m_pBuffer, kScoreTextSize, CreateStringFromTimeMS(racer->m_pRacerStats->m_finishTime, false, false));
			return;
		}
		break;
	case ::eFinishReason_None:
	case ::eFinishReason_TimeOver:
	case ::eFinishReason_Eliminated:
	case ::eFinishReason_Failed:
	case ::eFinishReason_Beaten:
		break;
	}
	strcpy_s(out->m_pBuffer, kScoreTextSize, static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(
		Hash("RESULTS"), Hash("DNF")));
}

int GetXPNeededForFullLevel(unsigned int level)
{
	if (static_cast<int>(level) > static_cast<int>(kNumLevels))
	{
		level = kNumLevels;
	}
	else if (static_cast<int>(level) < 1)
	{
		level = 1;
	}
	return GetXPForLevel(level) - GetXPForLevel(level - 1);
}

int GetPlayerEarnedXPDrivingPoints(int index)
{
	Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)
	{
		return 0;
	}
	ScoringMoveService* const service =
		static_cast<ScoringMoveService*>(racer->m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
	return service != 0 ? service->GetScoreB() : 0;
}

int GetPlayerEarnedXPWeaponPoints(int index)
{
	Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)
	{
		return 0;
	}
	ScoringMoveService* const service =
		static_cast<ScoringMoveService*>(racer->m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
	return service != 0 ? service->GetScoreA() : 0;
}

bool GetHasEarnedStickers()
{
	return 0 < GameManager::ms_pSE_RTTI_SINGLETON->m_numJustAwarded;
}

const char* GetPlayerGametagString(int racerId)
{
	Racer* const racer = RaceHandler::GetCar(racerId);
	if (racer == 0)
	{
		return "Unknown";
	}
	const int control = racer->m_control;
	if (control != EControlType_AI)
	{
		if (control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			if (PartyManager::IsInitialised())
			{
				return PartyManager::GetMemberName(static_cast<unsigned int>(racer->m_control));
			}
			return racer->m_pRacerInfo->m_pDisplayName;
		}
		if (control != EControlType_RemoteAI && Network_IsNetworkGame())
		{
			return Network_GetPlayerName(static_cast<unsigned int>(racerId));
		}
	}
	if (racer->m_pRacerInfo != 0)
	{
		return racer->m_pRacerInfo->m_pDisplayName;
	}
	return "Unknown";
}

const char* GetAwardsPlayerNameString(unsigned char award)
{
	const Racer* const racer = RaceHandler::GetCar(Award(award).racer);
	if (racer != 0)
	{
		return GetPlayerGametagString(racer->m_index);
	}
	return "unknown";
}

const char* GetProfileStickerForRacer(int racerIndex, unsigned int slot)
{
	static char szBuffer[0x40];                                             // 0x00C52550
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace)
	{
		return "empty.tga";
	}
	const Racer* const racer = RaceHandler::m_ppCar[racerIndex];
	if (racer == 0)
	{
		return "empty.tga";
	}
	unsigned int sticker;
	const int control = racer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		if (!Network_IsNetworkGame() || racer->m_control == EControlType_AI ||
			racer->m_control == EControlType_RemoteAI)
		{
			return "empty.tga";
		}
		int stickers[3];
		Network_LobbyGetStickers(static_cast<unsigned int>(racerIndex), stickers[0], stickers[1], stickers[2]);
		sticker = static_cast<unsigned int>(stickers[slot]);
	}
	else
	{
		if (g_ASNProfile == 0 || &g_ASNProfile->m_saveData == 0)
		{
			return "empty.tga";
		}
		const ::User* const master = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetMasterPadUser();
		if (master == 0 || master != racer->m_pUser)
		{
			return "empty.tga";
		}
		sticker = g_ASNProfile->m_stickers[slot];
	}
	if (sticker <= kNumProfileStickers - 1)
	{
		sprintf(szBuffer, "PH_%d.tga", sticker + 1);
		return szBuffer;
	}
	return "empty.tga";
}

const char* GetAwardsAwardPlayerSticker(unsigned int award, unsigned int slot)
{
	if (award < static_cast<unsigned int>(gRewardProcess.m_count) && slot < 3)
	{
		return GetProfileStickerForRacer(Award(static_cast<unsigned char>(award)).racer, slot);
	}
	return "locked.tga";
}

const char* GetTopThreePlayerSticker(unsigned int position, unsigned int slot)
{
	if (position < 3 && slot < 3)
	{
		const RacePosition* const entry = &RaceHandler::m_pRacePositions[position];
		if (entry != 0)
		{
			return GetProfileStickerForRacer(entry->m_racer, slot);
		}
	}
	return "locked.tga";
}

const char* GetTopThreePlayerNameString(int position)
{
	if (position < RaceHandler::m_iNumActiveRacers)
	{
		const RacePosition* const entry = &RaceHandler::m_pRacePositions[position];
		if (entry != 0)
		{
			return GetPlayerGametagString(entry->m_racer);
		}
	}
	return "PLAYER NAME";
}

// GetBestProflieTimeTrialTime: the best time the profile holds for the current track (and the current staff ghost set, flag bit
// 0): 8 groups (0x12078 bytes apart) of 6 records (0x3014 bytes apart: the track hash, the flags and the time); FLT_MAX when
// there is none.
float GetBestProflieTimeTrialTime()
{
	float best = kNoProfileTime;
	if (RaceHandler::m_pTrack == 0 || RaceHandler::m_pTrack->m_pInfo == 0)
	{
		return kNoProfileTime;
	}
	const unsigned int track = RaceHandler::m_pTrack->m_pInfo->m_nameHash;
	if (g_ASNProfile == 0)
	{
		return kNoProfileTime;
	}
	for (int group = 0; group < kNumGhostGroups; ++group)
	{
		for (int i = 0; i < kNumGhostRecords; ++i)
		{
			const ProfileGhost* const record = &g_ASNProfile->m_ghosts[group * kNumGhostRecords + i];
			if (record->m_track == track && ((record->m_flags & 1) != 0) == (g_GameConfig.m_mirrored != 0) && record->m_time < best)
			{
				best = record->m_time;
			}
		}
	}
	return best;
}

float GetBestCurrentTimeTrialTime()
{
	float best = FLT_MAX;
	if (RaceHandler::m_pGameType == 0 || GetGameMode() != eGameMode_TimeAttack)
	{
		return best;
	}
	for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
	{
		const float entry = static_cast<const Race_GameTypeHotLap*>(RaceHandler::m_pGameType)->m_lapRecords[i][kLap_Best];
		if (entry < best)
		{
			best = entry;
		}
	}
	return best;
}

unsigned int GetStaffGhostsBeatenByProfile()
{
	const float best = GetBestProflieTimeTrialTime();
	if (RaceHandler::m_pTrack == 0 || RaceHandler::m_pTrack->m_pInfo == 0)
	{
		return 0;
	}
	const TrackInfo* const track = RaceHandler::m_pTrack->m_pInfo;
	const float* const times = g_GameConfig.m_mirrored != 0 ? track->m_staffGhostTimesMirrored : track->m_staffGhostTimes;
	for (unsigned int i = 0; i < kNumStaffTimes; ++i)
	{
		if (best < times[i])
		{
			return i;
		}
	}
	return 0;
}

const char* GetPlayerModEarnedIcon(int)
{
	// (placeholder behaviour of the original: a random mod icon)
	unsigned int seed = RandGame.genrand_u32();
	switch (seed & 7)
	{
	case 0:
		return "Mod_Acc.tga";
	case 1:
		return "Mod_AllStar.tga";
	case 2:
		return "Mod_Boost.tga";
	case 4:
		return "Mod_Speed.tga";
	case 5:
		return "Mod_Super.tga";
	default:
		return "Mod_Default.tga";
	}
}

int GetPlayerEarnedXP(int index)
{
	int mode = GetGameMode();
	int xp = 0;
	if (mode == eGameMode_WorldTour)
	{
		xp = ::cProgressUnlockHelpers::GetWorldTourXpPointsEarned(static_cast<unsigned int>(index));
	}
	else if (mode == eGameMode_TimeAttack)
	{
		xp = ::cProgressUnlockHelpers::GetTimeAttackXpPointsEarned(static_cast<unsigned int>(index));
	}
	const int scoreB = GetPlayerEarnedXPDrivingPoints(index);
	const int scoreA = GetPlayerEarnedXPWeaponPoints(index);
	switch (static_cast<unsigned int>(GetGameMode()))
	{
	case eGameMode_Online:
		return ::cProgressUnlockHelpers::GetOnlineXpPointsEarned(static_cast<unsigned int>(index)) + scoreA + scoreB + xp;
	case eGameMode_PartyPlay:
	case eGameMode_SingleRace:
	case eGameMode_GrandPrix:
		return ::cProgressUnlockHelpers::GetGrandPrixSingleRacePartyPlayXpPointsEarned(static_cast<unsigned int>(index)) + scoreA + scoreB + xp;
	default:
		return scoreA + scoreB + xp;
	}
}

int GetPlayerCurrentXP(int index)
{
	Racer* const racer = RaceHandler::GetCar(index);
	const int control = racer->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return 0;
	}
	if (g_ASNProfile == 0)
	{
		return GetXPForLevel(1) + kNoProfileXP;
	}
	const RacerInfo* const info = racer->m_pRacerInfo;
	if (info == 0)
	{
		return 0;
	}
	const unsigned int character = info->m_hash;
	if (character != Hash("metalsonic") && character != Hash("yogscast") && character != Hash("dragon"))
	{
		return g_ASNProfile->m_characterXP[GameDatabase::GetRacerIndex(info)];
	}
	return GetXPForLevel(kNumLevels) + GetPlayerEarnedXP(index) + 1;
}

// GetWorldTourEventOutcomeString: the selected world tour event's result for a racer. The game type's criteria value is shown as
// a time ("m:ss.hh", thousandths for event type 0x20000, "-:--.--" for none) when the event's goal is timed (its goal record);
// otherwise an eliminated racer (finish reason 3) in a last alive event (or an elimination event the mode marks as succeeded,
// with -1) reads "ELIMINATED", and anything else fills the goal text (the current event's goal text, or the second one when it
// has one and the racer has not succeeded): {n} the value, {p} the finishing place's text (1..10), {d} / {t} the versus / tank
// pursuit difficulty names for the profile's difficulty, upper-cased.
void GetWorldTourEventOutcomeString(char* out, int racer)
{
	const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[GetSelectedWTChapter()];
	const unsigned int eventIndex = GetSelectedWTEvent();
	const EventInfo* const current = RaceHandler::m_pCurrentEvent;
	const WTBaseNodeInfo node = chapter->m_nodes[eventIndex];
	char places[kNumPlaces][0x20] = {
		"FINISH_1ST", "FINISH_2ND", "FINISH_3RD", "FINISH_4TH", "FINISH_5TH",
		"FINISH_6TH", "FINISH_7TH", "FINISH_8TH", "FINISH_9TH", "FINISH_10TH",
	};
	const unsigned int value = static_cast<unsigned int>(RaceHandler::m_pGameType->GetWTCriteria(racer));
	if (node.m_pEvent->m_timeBased)
	{
		if (value != 0xFFFFFFFF)
		{
			const float seconds = static_cast<float>(static_cast<int>(value)) / 1000.0f;
			const unsigned int minutes = static_cast<unsigned int>(seconds) / 60;
			const unsigned int rest = static_cast<unsigned int>(seconds) % 60;
			if (GetEventType() == eEventType_HotLap)
			{
				sprintf_s(out, kOutcomeSize, "%01d:%02d.%03d", minutes, rest, value % 1000);
			}
			else
			{
				sprintf_s(out, kOutcomeSize, "%01d:%02d.%02d", minutes, rest, static_cast<int>((value / 10) % 100));
			}
		}
		else
		{
			strcpy_s(out, kOutcomeSize, "-:--.--");
		}
		return;
	}
	if (RaceHandler::GetFinishReason(racer) == ::eFinishReason_Eliminated &&
		(GetEventType() == eEventType_Battle || (GetEventType() == eEventType_Pursuit && RaceHandler::m_pGameType->Succeeded(-1) != 0)))
	{
		sprintf_s(out, kOutcomeSize, "%s", ::GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash("ELIMINATED")));
		return;
	}
	sprintf_s(out, kOutcomeSize, "%d", value);
	unsigned int textHash;
	if (current->m_failHash == 0 || RaceHandler::m_pGameType->Succeeded(racer) != 0)
	{
		textHash = current->m_completionHash;
	}
	else
	{
		textHash = current->m_failHash;
	}
	const char* const text = ::GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), textHash);
	if (text == 0)
	{
		return;
	}
	SlStringT<char> result(text);
	result.Replace("{n}", out);
	if (static_cast<int>(value) >= 1 && value <= kNumPlaces)
	{
		sprintf_s(out, kOutcomeSize, "%s", ::GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash(places[value - 1])));
		result.Replace("{p}", out);
	}
	unsigned int versus[4];
	versus[0] = Hash("VERSUS_EASY");
	versus[1] = Hash("VERSUS_MEDIUM");
	versus[2] = Hash("VERSUS_HARD");
	versus[3] = Hash("VERSUS_EXPERT");
	unsigned int tank[4];
	tank[0] = Hash("PURSUIT_TANK_EASY");
	tank[1] = Hash("PURSUIT_TANK_MEDIUM");
	tank[2] = Hash("PURSUIT_TANK_HARD");
	tank[3] = Hash("PURSUIT_TANK_EXPERT");
	result.Replace("{d}", ::GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), versus[g_ASNProfile == 0 ? 0 : static_cast<int>(g_ASNProfile->m_difficulty)]));
	result.Replace("{t}", ::GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), tank[g_ASNProfile == 0 ? 0 : static_cast<int>(g_ASNProfile->m_difficulty)]));
	result.SetToUpper();
	strcpy_s(out, kOutcomeSize, result.AsChar());
}

// GetRacerPoints: the points of a racer (index below 10) so far: in a grand prix (mode 2) those of its finishing place, in a
// tournament (mode 5) its score up to the last round when it takes part in the current one (the last round's finish state).
int GetRacerPoints(Racer* racer)
{
	if (racer == 0)
	{
		return 0;
	}
	const unsigned int index = static_cast<unsigned int>(racer->m_index);
	if (index >= 10)
	{
		return 0;
	}
	switch (GetGameMode())
	{
	case eGameMode_PartyPlay:
	{
		const RaceFinishOrder* const order = RaceFinishOrder::GetInstance();
		if (index < 10)
		{
			const unsigned int place = order->m_pPlaces[index];
			if (place < 10)
			{
				const int points = GrandPrixTournament::GetPositionScore(place);
				if (points > 0)
				{
					return points;
				}
			}
		}
		break;
	}
	case eGameMode_GrandPrix:
		if (GrandPrixTournament::m_Rounds[GrandPrixTournament::m_CurrentRound - 1].m_finishState[index] == 1)
		{
			return GrandPrixTournament::GetRacerScore(index, GrandPrixTournament::m_CurrentRound - 1);
		}
		break;
	}
	return 0;
}

int GetRacerDelta(Racer* racer)
{
	const unsigned int index = static_cast<unsigned int>(racer->m_index);
	unsigned int current = 0;
	unsigned int previous = 0;
	switch (GetGameMode())
	{
	case eGameMode_PartyPlay:
	{
		if (!RaceFinishOrder::GetInstance()->CanGetDelta())
		{
			return 0;
		}
		return RaceFinishOrder::GetInstance()->GetRacerDelta(index);
	}
	case eGameMode_GrandPrix:
		if (GrandPrixTournament::m_CurrentRound == 1)
		{
			return 0;
		}
		current = GrandPrixTournament::GetRoundStandingsPosition(index, GrandPrixTournament::m_CurrentRound - 1);
		previous = GrandPrixTournament::GetRoundStandingsPosition(index, GrandPrixTournament::m_CurrentRound - 2);
		break;
	default:
		return 0;
	}
	if (current < previous)
	{
		return 1;
	}
	return previous < current ? -1 : 0;
}

// A racer's points: in a grand prix (mode 2) its points in the finishing order (index below 10), in
// a tournament (mode 5) its scores of the rounds so far summed.
int GetRacerPointsTotal(Racer* racer)
{
	if (racer != 0)
	{
		switch (GetGameMode())
		{
		case eGameMode_PartyPlay:
			return RaceFinishOrder::GetInstance()->GetUserTotalScore(static_cast<unsigned int>(racer->m_index));
		case eGameMode_GrandPrix:
			{
				int total = 0;
				for (unsigned int round = 0; round < GrandPrixTournament::m_CurrentRound; ++round)
				{
					total += GrandPrixTournament::GetRacerScore(racer->m_index, round);
				}
				return total;
			}
		}
	}
	return 0;
}

unsigned int GetPlayerCurrentLevel(int character)
{
	const int xp = GetPlayerCurrentXP(character);
	unsigned int level = 0;
	for (;;)
	{
		const CharacterXPInfo* const info = GameDatabase::GetCharacterXPInfoByIndex(level);
		if (info != 0 && info->m_xp > xp)
		{
			break;
		}
		++level;
		if (5 < static_cast<int>(level))
		{
			return 5;
		}
	}
	const int previous = static_cast<int>(level) - 1;
	return previous <= 0 ? 0 : static_cast<unsigned int>(previous);
}

TimeTrialPlayer GetTimeTrialPlayer(unsigned int row, unsigned int board)
{
	TimeTrialPlayer player;
	const TrackInfo* info;
	if (PartyManager::IsNetworkAvailableForMaster(false) && static_cast<int>(board) == kBoardOnline)
	{
		const unsigned int position = GetPlayerTimeTrialPosition(1);
		int first = position - 4;
		if (first < 0)
		{
			first = 0;
		}
		else if (first > 6)
		{
			first = 6;
		}
		const bool beaten = g_GameConfig.m_mirrored == 0 ? RaceHandler::m_pTrack->m_pInfo->m_staffGhostsBeaten : RaceHandler::m_pTrack->m_pInfo->m_staffGhostsBeatenMirrored;
		if ((beaten && (row == 3 || position <= row)) || row < 3)
		{
			const int record = first + row;
			player.m_name = Leaderboards_GetName(0, record);
			player.m_position = Leaderboards_GetRank(0, record);
			const __int64 score = Leaderboards_GetScore(0, record);
			player.m_valid = 1;
			player.m_time = score / 1000.0f;
			const RacerInfo* const racer = GameDatabase::GetRacerFromNetworkID(Leaderboards_GetCharacter(0, row) - 1);
			if (racer != 0)
			{
				player.m_racer = racer->m_hash;
			}
		}
		else if (row != 3)
		{
			player.m_name = PartyManager::GetMemberName(cFrontEndManager::m_MasterPlayerDevice);
			player.m_time = GetBestProflieTimeTrialTime();
			player.m_position = GetPlayerTimeTrialPosition(1);
			player.m_valid = 1;
			if (RaceHandler::m_pTrack != 0 && RaceHandler::m_pTrack->m_pInfo != 0 && g_ASNProfile != 0 &&
				!g_ASNProfile->GetGhostCharacter(RaceHandler::m_pTrack->m_pInfo->m_nameHash, player.m_racer, g_GameConfig.m_mirrored != 0))
			{
				// the first car's racer (there must be one)
				Racer* const car = RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0 ? RaceHandler::m_ppCar[0] : 0;
				player.m_racer = car->m_pRacerInfo->m_hash;
			}
		}
		else if (RaceHandler::m_pTrack != 0 && (info = RaceHandler::m_pTrack->m_pInfo) != 0)
		{
			const unsigned int level = GetStaffGhostsBeatenByProfile();
			player.m_time = g_GameConfig.m_mirrored == 0 ? info->m_staffGhostTimes[3 - level] : info->m_staffGhostTimesMirrored[3 - level];
			SlStringT<char>::IntReserve(player.m_name, 0x20);
			player.m_racer = info->m_staffChars[3 - level];
			player.m_valid = 1;
			const char* key = 0;
			switch (level)
			{
			case 0: key = "STAFF_GHOST_EXPERT"; break;
			case 1: key = "STAFF_GHOST_HARD"; break;
			case 2: key = "STAFF_GHOST_MEDIUM"; break;
			case 3: key = "STAFF_GHOST_EASY"; break;
			default: player.m_name = "Unknown"; break;
			}
			if (key != 0)
			{
				const unsigned int text = Hash(key);
				const char* const name = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(Hash("BUTTON_BAR"), text);
				player.m_name = name != 0 ? name : "Unknown";
			}
		}
	}
	else
	{
		player.m_position = row + 1;
		if (GetIsPlayerTimeTrialPosition(row, board))
		{
			player.m_name = PartyManager::GetMemberName(cFrontEndManager::m_MasterPlayerDevice);
			player.m_time = GetBestProflieTimeTrialTime();
			player.m_valid = 1;
			if (RaceHandler::m_pTrack != 0 && RaceHandler::m_pTrack->m_pInfo != 0 && g_ASNProfile != 0 &&
				!g_ASNProfile->GetGhostCharacter(RaceHandler::m_pTrack->m_pInfo->m_nameHash, player.m_racer, g_GameConfig.m_mirrored != 0))
			{
				// the first car's racer (there must be one)
				Racer* const car = RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0 ? RaceHandler::m_ppCar[0] : 0;
				player.m_racer = car->m_pRacerInfo->m_hash;
			}
		}
		else if (RaceHandler::m_pTrack != 0 && (info = RaceHandler::m_pTrack->m_pInfo) != 0)
		{
			const unsigned int level = GetTimeTrialLeaderboardRow(row, board);
			player.m_time = g_GameConfig.m_mirrored == 0 ? info->m_staffGhostTimes[3 - level] : info->m_staffGhostTimesMirrored[3 - level];
			SlStringT<char>::IntReserve(player.m_name, 0x20);
			player.m_racer = info->m_staffChars[3 - level];
			player.m_valid = 1;
			const char* key = 0;
			switch (level)
			{
			case 0: key = "STAFF_GHOST_EXPERT"; break;
			case 1: key = "STAFF_GHOST_HARD"; break;
			case 2: key = "STAFF_GHOST_MEDIUM"; break;
			case 3: key = "STAFF_GHOST_EASY"; break;
			default: player.m_name = "Unknown"; break;
			}
			if (key != 0)
			{
				const unsigned int text = Hash(key);
				const char* const name = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetTextString(Hash("BUTTON_BAR"), text);
				player.m_name = name != 0 ? name : "Unknown";
			}
		}
	}
	if (player.m_position == 0)
	{
		player.m_position = -1;
	}
	return player;
}

// The unlocked track's title, with its mirrored variant; 0 for a track not unlocked.
unsigned int GetTrackEarnedText(int track)
{
	char name[0x80];
	::std::vector<FeUnlock*> tracks = ::cProgressUnlockHelpers::GetUnlockedTracks();
	if (static_cast<unsigned int>(track) < tracks.size() && track >= 0)
	{
		strcpy_s(name, 0x80, GameDatabase::GetTrackFromIndex(FeGameDatabaseHelpers::GetTrackIndex(tracks.at(track)->m_value))->m_pSumoToolRefString);
		if (g_GameConfig.m_mirrored != 0)
		{
			strcat_s(name, 0x80, "_MIRRORED");
		}
		return Hash(name);
	}
	return 0;
}

unsigned int GetTrackEarnedIcon(int track)
{
	::std::vector<FeUnlock*> tracks = ::cProgressUnlockHelpers::GetUnlockedTracks();
	if (static_cast<unsigned int>(track) < tracks.size() && track >= 0)
	{
		return GameDatabase::GetTrackFromIndex(FeGameDatabaseHelpers::GetTrackIndex(tracks.at(track)->m_value))->m_trackLobbyImageHash;
	}
	return Hash("Track_Locked.tga");
}

// The first unlocked game mode's name.
const char* GetGameModeEarnedText()
{
	::std::vector<FeUnlock*> modes = ::cProgressUnlockHelpers::GetUnlockedGameModes();
	if (modes.size() != 0)
	{
		return GameDatabase::GetEvent(modes[0]->m_value)->m_displayName;
	}
	return "Unknown";
}

unsigned int GetGameModeEarnedIcon()
{
	::std::vector<FeUnlock*> modes = ::cProgressUnlockHelpers::GetUnlockedGameModes();
	if (modes.size() != 0)
	{
		return GameDatabase::GetEvent(modes[0]->m_value)->m_sumoToolImageHash;
	}
	return Hash("GameMode_Race.tga");
}
