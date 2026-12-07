
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"

#include "Libraries/Race/Source/GameDatabase.h"

#include "cASNProfile.h"
#include "UnlockHashes.h"
#include <math.h>
#include <stdio.h>

#include "WTBaseNodeInfo.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/UserManager.h"
#include "FeLicenceInfo.h"

#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "Libraries/Race/Source/PartyManager.h"

#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// Front end queries on the game database: a racer's unlocked mods (bit mask of the racer record), grand prix records
// (best positions, best time), the world tour chapters (events of 0xBC bytes; an event slot has its id, kind hash,
// "unlocked", "new" and stars earned) and the party play events (0x24 bytes each: mode, track, mirrored).
// The track lists filter the track records (TrackInfo): non-zero for arenas, the track exists in this build, unlocked,
// played, new, the same three for the mirrored version, and DLC bits (0x38). DLC tracks only count when
// GameDatabase::m_bMetalSonicAndOutrunDLCAvailable is set. The game mode lists filter the 0xB4-byte records of
// GameDatabase::m_pEventData (unlocked, played, new, enabled, hidden). Each returns a std::vector by value.
// The two "real events" counters are kept under their mapped names although their bodies look swapped (the "Completed"
// one counts every event of kind "Event", the other only those with stars). The float to integer conversions truncate.

namespace
{
	const size_t kStringSize = 0x32;

	const unsigned int kModsPerCharacter = 6;
	const unsigned int kStaffGhostsPerTrack = 8;

	// the filter of GetUnlockedCharactersInternal (four bytes): sorted into the select grid's order,
	// player usable, AI usable (both unused on PC), leave out the DLC characters
	enum
	{
		kFilter_Sorted = 0,
		kFilter_PlayerUseable = 1,
		kFilter_AIUseable = 2,
		kFilter_NoDlc = 3
	};
}

// the licence screen's numbers
FeLicenceInfo g_FeLicenceInfo;                                // 0x00BD15E8

// The awards of a tier the machine may give this pad: a restricted award needs a game with all-stars, or a mod of the
// racer's selected set without that stat; one with a track list is refused on those tracks, "noarenas" on any arena.

unsigned int FeGameDatabaseHelpers::GetCharacterModsOwned(unsigned int racerId)
{
	const RacerInfo* const racer = GameDatabase::GetRacer(racerId);
	if (racer != 0)
	{
		return racer->m_unlockedMods;
	}
	return 0;
}

void FeGameDatabaseHelpers::SetCharacterModsBits(unsigned int racerId, unsigned int bits)
{
	RacerInfo* const racer = GameDatabase::GetRacer(racerId);
	if (racer != 0)
	{
		racer->m_unlockedMods = bits;
	}
}

// Mods, grand prix records, the world tour chapter / event lists and the star counts.

bool FeGameDatabaseHelpers::HasCharacterGotMod(unsigned int racerId, unsigned int mod)
{
	const RacerInfo* const racer = GameDatabase::GetRacer(racerId);
	if (racer != 0 && (racer->m_unlockedMods & mod) != 0)
	{
		return true;
	}
	return false;
}

bool FeGameDatabaseHelpers::HasCharacterGotModIndex(unsigned int racerId, unsigned int modIndex)
{
	const RacerInfo* const racer = GameDatabase::GetRacer(racerId);
	if (racer != 0)
	{
		switch (modIndex)
		{
		case 0:
			if ((racer->m_unlockedMods & RacerInfo::kMod_Default) != 0)
			{
				return 1;
			}
			break;
		case 1:
			if ((racer->m_unlockedMods & RacerInfo::kMod_Challenge) != 0)
			{
				return 1;
			}
			break;
		case 2:
			if ((racer->m_unlockedMods & RacerInfo::kMod_LevelUp1) != 0)
			{
				return 1;
			}
			break;
		case 3:
			if ((racer->m_unlockedMods & RacerInfo::kMod_LevelUp2) != 0)
			{
				return 1;
			}
			break;
		case 4:
			if ((racer->m_unlockedMods & RacerInfo::kMod_LevelUp3) != 0)
			{
				return 1;
			}
			break;
		case 5:
			if ((racer->m_unlockedMods & RacerInfo::kMod_LevelUp4) != 0)
			{
				return 1;
			}
			break;
		case 6:
			if ((racer->m_unlockedMods & RacerInfo::kMod_Super) != 0)
			{
				return 1;
			}
			break;
		}
	}
	return 0;
}

// the icon of one of a racer's mods (by its bit), from the racer's mod records
unsigned int FeGameDatabaseHelpers::GetModTextureHash(RacerInfo* racer, unsigned int mod)
{
	switch (mod)
	{
	case RacerInfo::kMod_Challenge: return static_cast<unsigned int>(GameDatabase::GetRacerModsInfo(racer->m_challengeMod)->m_textureHash);
	case RacerInfo::kMod_LevelUp1: return static_cast<unsigned int>(GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[0])->m_textureHash);
	case RacerInfo::kMod_LevelUp2: return static_cast<unsigned int>(GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[1])->m_textureHash);
	case RacerInfo::kMod_LevelUp3: return static_cast<unsigned int>(GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[2])->m_textureHash);
	case RacerInfo::kMod_LevelUp4: return static_cast<unsigned int>(GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[3])->m_textureHash);
	case RacerInfo::kMod_Super: return static_cast<unsigned int>(GameDatabase::GetRacerModsInfo(racer->m_superMod)->m_textureHash);
	case RacerInfo::kMod_Default: return Hash("Mod_Default.tga");
	}
	return Hash("Mod_Default.tga");
}

// the icon of a super mod pack
unsigned int FeGameDatabaseHelpers::GetSuperModTextureHash(unsigned int pack)
{
	switch (pack)
	{
	case HASH_GenesisPackMod: return Hash("Mod_GenesisPack.tga");
	case HASH_AllStarsPackMod: return Hash("Mod_AllStarsPack.tga");
	case HASH_SaturnPackMod: return Hash("Mod_SaturnPack.tga");
	case HASH_DreamcastPackMod: return Hash("Mod_DreamcastPack.tga");
	case HASH_ArcadePackMod: return Hash("Mod_ArcadePack.tga");
	case HASH_AgesPackMod: return Hash("Mod_AgesPack.tga");
	}
	return Hash("Mod_ArcadePack.tga");
}

// the text hash of the name of a racer's mod of a type (2 the all-star mod record, 8 / 0x10 / 0x20 the
// others), 0 when the record's kind is not known
unsigned int FeGameDatabaseHelpers::GetModNameHash(RacerInfo* racer, unsigned int mod)
{
	unsigned int slot = 0;
	switch (mod)
	{
	case RacerInfo::kMod_Challenge:
		slot = 4;
		break;
	case RacerInfo::kMod_LevelUp2:
		slot = 1;
		break;
	case RacerInfo::kMod_LevelUp3:
		slot = 2;
		break;
	case RacerInfo::kMod_LevelUp4:
		slot = 3;
		break;
	}
	unsigned int kinds[10];
	unsigned int names[10];
	kinds[0] = Hash("Handling");
	kinds[1] = Hash("Acceleration");
	kinds[2] = Hash("Boost");
	kinds[3] = Hash("Balanced");
	kinds[4] = Hash("Speed");
	kinds[5] = Hash("HandlingSuper");
	kinds[6] = Hash("AccelerationSuper");
	kinds[7] = Hash("BoostSuper");
	kinds[8] = Hash("BalancedSuper");
	kinds[9] = Hash("SpeedSuper");
	names[0] = Hash("MOD_HANDLING");
	names[1] = Hash("MOD_ACCELERATION");
	names[2] = Hash("MOD_BOOST");
	names[3] = Hash("MOD_BALANCED");
	names[4] = Hash("MOD_SPEED");
	names[5] = Hash("MOD_HANDLINGSUPER");
	names[6] = Hash("MOD_ACCELERATIONSUPER");
	names[7] = Hash("MOD_BOOSTSUPER");
	names[8] = Hash("MOD_BALANCEDSUPER");
	names[9] = Hash("MOD_SPEEDSUPER");
	const unsigned int kind = slot == 4 ? racer->m_challengeMod : racer->m_levelUpMods[slot];
	for (unsigned int i = 0; i < 10; ++i)
	{
		if (kind == kinds[i])
		{
			return names[i];
		}
	}
	return 0;
}

bool FeGameDatabaseHelpers::IsGPUnlockedByIndex(unsigned int index)
{
	const GPInfo* const gp = GameDatabase::m_pGPInfo[index];
	return gp != 0 ? gp->m_unlocked : false;
}

bool FeGameDatabaseHelpers::IsGPNewByIndex(unsigned int index)
{
	const GPInfo* const gp = GameDatabase::m_pGPInfo[index];
	if (gp != 0 && gp->m_unlocked)
	{
		return gp->m_new;
	}
	return 0;
}

int FeGameDatabaseHelpers::GetGpBestPositionByIndex(unsigned int grandPrix, unsigned int difficulty)
{
	const GPInfo* const info = GameDatabase::m_pGPInfo[grandPrix];
	if (info != 0)
	{
		return info->m_bestPositions[difficulty];
	}
	return 0;
}

float FeGameDatabaseHelpers::GetGpBestTimeByIndex(unsigned int grandPrix)
{
	const GPInfo* const info = GameDatabase::m_pGPInfo[grandPrix];
	if (info != 0)
	{
		return info->m_bestTime;
	}
	return FLT_MAX;
}

unsigned int FeGameDatabaseHelpers::GetGPIndex(unsigned int gpHash)
{
	for (unsigned int i = 0; i < GameDatabase::m_uNumGPS; ++i)
	{
		if (GameDatabase::m_pGPInfo[i]->m_nameHash == gpHash)
		{
			return i;
		}
	}
	return 0;
}

unsigned int FeGameDatabaseHelpers::GetTrackIndex(unsigned int trackHash)
{
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		if (GameDatabase::GetTrackFromIndex(i)->m_nameHash == trackHash)
		{
			return i;
		}
	}
	return 0;
}

int FeGameDatabaseHelpers::GetNumRealUnlockedButNewEventsInChapter(unsigned int chapterId)
{
	for (unsigned int i = 0; i < GameDatabase::m_uNumWTChapters; ++i)
	{
		const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[i];
		if (chapter->m_nameHash == chapterId && chapter->m_unlocked != 0)
		{
			int count = 0;
			for (unsigned int event = 0; event < chapter->m_numNodes; ++event)
			{
				const WTBaseNodeInfo* const slot = &chapter->m_nodes[event];
				if (slot->m_islandType == Hash("Event") && slot->m_unlocked != 0 &&
					slot->m_new != 0)
				{
					++count;
				}
			}
			return count;
		}
	}
	return 0;
}

int FeGameDatabaseHelpers::GetNumRealEventsCompletedInChapterIndex(int chapterIndex)
{
	const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[chapterIndex];
	int count = 0;
	for (unsigned int event = 0; event < chapter->m_numNodes; ++event)
	{
		if (chapter->m_nodes[event].m_islandType == Hash("Event"))
		{
			++count;
		}
	}
	return count;
}

int FeGameDatabaseHelpers::GetNumRealEventsInChapterIndex(int chapterIndex)
{
	const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[chapterIndex];
	int count = 0;
	for (unsigned int event = 0; event < chapter->m_numNodes; ++event)
	{
		const WTBaseNodeInfo* const slot = &chapter->m_nodes[event];
		if (slot->m_islandType == Hash("Event") && slot->m_stars > 0)
		{
			++count;
		}
	}
	return count;
}

const WTBaseNodeInfo* FeGameDatabaseHelpers::GetWTEventInChapter(unsigned int chapterIndex, unsigned int eventId)
{
	const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[chapterIndex];
	for (unsigned int event = 0; event < chapter->m_numNodes; ++event)
	{
		if (chapter->m_nodes[event].m_nameHash == eventId)
		{
			return &chapter->m_nodes[event];
		}
	}
	return 0;
}

bool FeGameDatabaseHelpers::IsWTChapterCompleted(unsigned int chapterIndex)
{
	const int withStars = GetNumRealEventsInChapterIndex(static_cast<int>(chapterIndex));
	const int all = GetNumRealEventsCompletedInChapterIndex(static_cast<int>(chapterIndex));
	return all <= withStars;
}

PPEventInfo* FeGameDatabaseHelpers::GetPartyPlayEventForGameModeAndTrack(unsigned int mode, unsigned int track, bool mirrored)
{
	for (unsigned int i = 0; i < GameDatabase::m_uNumPPEvents; ++i)
	{
		PPEventInfo* const event = &GameDatabase::m_pPPEventsInfo[i];
		if (event->m_eventType == mode && event->m_track == track && event->m_mirrored == mirrored)
		{
			return event;
		}
	}
	return GameDatabase::m_pPPEventsInfo;
}

unsigned int FeGameDatabaseHelpers::GetPartyPlayEventIndex(PPEventInfo* event)
{
	if (event != 0)
	{
		const PPEventInfo* current = GameDatabase::m_pPPEventsInfo;
		for (unsigned int i = 0; i < GameDatabase::m_uNumPPEvents; ++i, ++current)
		{
			if (current == event)
			{
				return i;
			}
		}
	}
	return 0;
}

PPEventInfo* FeGameDatabaseHelpers::GetPartyPlayEventByIndex(unsigned int index)
{
	return &GameDatabase::m_pPPEventsInfo[index];
}

void FeGameDatabaseHelpers::GetTimePlayedString(char* buffer, float seconds)
{
	// -1 = the profile's total play time
	if (seconds == -1.0f)
	{
		seconds = g_ASNProfile == 0 ? 0.0f : g_ASNProfile->m_totalPlayTime;
	}
	// truncated (unsigned conversions of doubles), not rounded
	const unsigned int hours = static_cast<unsigned int>(seconds / 3600.0f);
	const unsigned int minutes = static_cast<unsigned int>((seconds - static_cast<float>(hours) * 3600.0f) / 60.0f);
	sprintf_s(buffer, kStringSize, "%d:%02d", hours, minutes);
}

// GetModTitle: the title of a mod slot: "MOD_TITLE_1" for the first (and any unknown), the name of the
// racer's fitted mod for the slots 2, 8, 0x10 and 0x20 (the name of the kind found among the ten), the
// mod name for slot 4, "MOD_TITLE_7" for 0x40.
unsigned int FeGameDatabaseHelpers::GetModTitle(RacerInfo* racer, unsigned int slot)
{
	switch (slot)
	{
	case RacerInfo::kMod_Challenge:
		{
			unsigned int kinds[10];
			unsigned int names[10];
			kinds[0] = Hash("Handling");
			kinds[1] = Hash("Acceleration");
			kinds[2] = Hash("Boost");
			kinds[3] = Hash("Balanced");
			kinds[4] = Hash("Speed");
			kinds[5] = Hash("HandlingSuper");
			kinds[6] = Hash("AccelerationSuper");
			kinds[7] = Hash("BoostSuper");
			kinds[8] = Hash("BalancedSuper");
			kinds[9] = Hash("SpeedSuper");
			names[0] = Hash("MOD_HANDLING");
			names[1] = Hash("MOD_ACCELERATION");
			names[2] = Hash("MOD_BOOST");
			names[3] = Hash("MOD_BALANCED");
			names[4] = Hash("MOD_SPEED");
			names[5] = Hash("MOD_HANDLINGSUPER");
			names[6] = Hash("MOD_ACCELERATIONSUPER");
			names[7] = Hash("MOD_BOOSTSUPER");
			names[8] = Hash("MOD_BALANCEDSUPER");
			names[9] = Hash("MOD_SPEEDSUPER");
			for (unsigned int i = 0; i < 10; ++i)
			{
				if (racer->m_challengeMod == kinds[i])
				{
					return names[i];
				}
			}
			return 0;
		}
	case RacerInfo::kMod_LevelUp1:
		return GetModNameHash(racer, 4);
	case RacerInfo::kMod_LevelUp2:
		{
			unsigned int kinds[10];
			unsigned int names[10];
			kinds[0] = Hash("Handling");
			kinds[1] = Hash("Acceleration");
			kinds[2] = Hash("Boost");
			kinds[3] = Hash("Balanced");
			kinds[4] = Hash("Speed");
			kinds[5] = Hash("HandlingSuper");
			kinds[6] = Hash("AccelerationSuper");
			kinds[7] = Hash("BoostSuper");
			kinds[8] = Hash("BalancedSuper");
			kinds[9] = Hash("SpeedSuper");
			names[0] = Hash("MOD_HANDLING");
			names[1] = Hash("MOD_ACCELERATION");
			names[2] = Hash("MOD_BOOST");
			names[3] = Hash("MOD_BALANCED");
			names[4] = Hash("MOD_SPEED");
			names[5] = Hash("MOD_HANDLINGSUPER");
			names[6] = Hash("MOD_ACCELERATIONSUPER");
			names[7] = Hash("MOD_BOOSTSUPER");
			names[8] = Hash("MOD_BALANCEDSUPER");
			names[9] = Hash("MOD_SPEEDSUPER");
			for (unsigned int i = 0; i < 10; ++i)
			{
				if (racer->m_levelUpMods[1] == kinds[i])
				{
					return names[i];
				}
			}
			return 0;
		}
	case RacerInfo::kMod_LevelUp3:
		{
			unsigned int kinds[10];
			unsigned int names[10];
			kinds[0] = Hash("Handling");
			kinds[1] = Hash("Acceleration");
			kinds[2] = Hash("Boost");
			kinds[3] = Hash("Balanced");
			kinds[4] = Hash("Speed");
			kinds[5] = Hash("HandlingSuper");
			kinds[6] = Hash("AccelerationSuper");
			kinds[7] = Hash("BoostSuper");
			kinds[8] = Hash("BalancedSuper");
			kinds[9] = Hash("SpeedSuper");
			names[0] = Hash("MOD_HANDLING");
			names[1] = Hash("MOD_ACCELERATION");
			names[2] = Hash("MOD_BOOST");
			names[3] = Hash("MOD_BALANCED");
			names[4] = Hash("MOD_SPEED");
			names[5] = Hash("MOD_HANDLINGSUPER");
			names[6] = Hash("MOD_ACCELERATIONSUPER");
			names[7] = Hash("MOD_BOOSTSUPER");
			names[8] = Hash("MOD_BALANCEDSUPER");
			names[9] = Hash("MOD_SPEEDSUPER");
			for (unsigned int i = 0; i < 10; ++i)
			{
				if (racer->m_levelUpMods[2] == kinds[i])
				{
					return names[i];
				}
			}
			return 0;
		}
	case RacerInfo::kMod_LevelUp4:
		{
			unsigned int kinds[10];
			unsigned int names[10];
			kinds[0] = Hash("Handling");
			kinds[1] = Hash("Acceleration");
			kinds[2] = Hash("Boost");
			kinds[3] = Hash("Balanced");
			kinds[4] = Hash("Speed");
			kinds[5] = Hash("HandlingSuper");
			kinds[6] = Hash("AccelerationSuper");
			kinds[7] = Hash("BoostSuper");
			kinds[8] = Hash("BalancedSuper");
			kinds[9] = Hash("SpeedSuper");
			names[0] = Hash("MOD_HANDLING");
			names[1] = Hash("MOD_ACCELERATION");
			names[2] = Hash("MOD_BOOST");
			names[3] = Hash("MOD_BALANCED");
			names[4] = Hash("MOD_SPEED");
			names[5] = Hash("MOD_HANDLINGSUPER");
			names[6] = Hash("MOD_ACCELERATIONSUPER");
			names[7] = Hash("MOD_BOOSTSUPER");
			names[8] = Hash("MOD_BALANCEDSUPER");
			names[9] = Hash("MOD_SPEEDSUPER");
			for (unsigned int i = 0; i < 10; ++i)
			{
				if (racer->m_levelUpMods[3] == kinds[i])
				{
					return names[i];
				}
			}
			return 0;
		}
	case RacerInfo::kMod_Super:
		return Hash("MOD_TITLE_7");
	case RacerInfo::kMod_Default:
		return Hash("MOD_TITLE_1");
	default:
		return Hash("MOD_TITLE_1");
	}
}

// The racers given, each looked up again by its hash, in the order of their places on the grid; racers with
// the same place stay in the order given.
::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetCharacterGridSortedOrder(::std::vector<RacerInfo* > racers)
{
	::std::vector<RacerInfo* > sorted;
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacer(racers[i]->m_hash);
		if (i == 0)
		{
			sorted.push_back(racer);
			continue;
		}
		::std::vector<RacerInfo* >::iterator it = sorted.begin();
		while (it != sorted.end()
			&& static_cast<unsigned int>(racer->m_gridOrder) >= static_cast<unsigned int>((*it)->m_gridOrder))
		{
			++it;
		}
		if (it != sorted.end())
		{
			sorted.insert(it, 1, racer);
		}
		else
		{
			sorted.push_back(racer);
		}
	}
	return sorted;
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetUnlockedCharactersInternal(const unsigned char* filter)
{
	::std::vector<RacerInfo* > racers;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		if (racer->m_dlcPack == kDLCPack_MetalSonicAndOutrun && (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0 || filter[kFilter_NoDlc] != 0))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_TimedCharacter && !cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsTimedDLCCharUnlocked(racer))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC3 && (GameDatabase::m_bDLC3Available == 0 || filter[kFilter_NoDlc] != 0))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC4 && (GameDatabase::m_bDLC4Available == 0 || filter[kFilter_NoDlc] != 0))
		{
			continue;
		}
		if (racer->m_availableInFrontEnd && racer->m_unlocked &&
			racer->m_availableOnPc)
		{
			racers.push_back(racer);
		}
	}
	if (filter[kFilter_Sorted] != 0)
	{
		return GetCharacterGridSortedOrder(racers);
	}
	return racers;
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetPlayedCharacters(bool sorted)
{
	::std::vector<RacerInfo* > racers;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		if (racer->m_dlcPack == kDLCPack_MetalSonicAndOutrun && GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0)
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_TimedCharacter && !cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsTimedDLCCharUnlocked(racer))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC3 && GameDatabase::m_bDLC3Available == 0)
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC4 && GameDatabase::m_bDLC4Available == 0)
		{
			continue;
		}
		if (racer->m_availableInFrontEnd && racer->m_played && racer->m_availableOnPc)
		{
			racers.push_back(racer);
		}
	}
	if (sorted)
	{
		return GetCharacterGridSortedOrder(racers);
	}
	return racers;
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetLockedCharacters(bool sorted)
{
	::std::vector<RacerInfo* > racers;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		if (racer->m_dlcPack == kDLCPack_MetalSonicAndOutrun && GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0)
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_TimedCharacter && !cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsTimedDLCCharUnlocked(racer))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC3 && GameDatabase::m_bDLC3Available == 0)
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC4 && GameDatabase::m_bDLC4Available == 0)
		{
			continue;
		}
		if (racer->m_availableInFrontEnd && !racer->m_unlocked && racer->m_availableOnPc)
		{
			racers.push_back(racer);
		}
	}
	if (sorted)
	{
		return GetCharacterGridSortedOrder(racers);
	}
	return racers;
}

// the seven mod bits, 1 to 0x40
::std::vector< unsigned int > FeGameDatabaseHelpers::GetModFlags()
{
	::std::vector< unsigned int > flags;
	unsigned int flag = 1;
	for (unsigned int i = 0; i < 7; ++i)
	{
		flags.push_back(flag);
		flag += flag;
	}
	return flags;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetAllTracks()
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* const track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0)) && track->m_availableInFrontEnd)
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetAllUnlockedDLCTracks()
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if (track->m_availableInFrontEnd && (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && (track->m_dlcPack != 0) && track->m_unlocked)
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetAllUnlockedNewDLCTracks()
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if (track->m_availableInFrontEnd && (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && (track->m_dlcPack != 0) && track->m_unlocked &&
			track->m_new)
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetAllNoneArenaTracks(bool noDlc)
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || ((GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && !noDlc)) && track->m_availableInFrontEnd && !(track->m_arena != 0))
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetUnlockedTracks()
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0)) && track->m_availableInFrontEnd && track->m_unlocked)
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetUnlockedNoneArenaTracks(bool noDlc, bool noSambaOrClassic)
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || ((GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && !noDlc)) && track->m_availableInFrontEnd && track->m_unlocked &&
			!(track->m_arena != 0) && (!noSambaOrClassic || (track->m_nameHash != Hash("samba") && track->m_nameHash != Hash("classic_d"))))
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetPlayedTracks(bool noDlc)
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || ((GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && !noDlc)) && track->m_availableInFrontEnd && track->m_played)
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}
::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetPlayedNoneArenaTracks(bool noDlc)
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || ((GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && !noDlc)) && track->m_availableInFrontEnd && track->m_played &&
			!(track->m_arena != 0))
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetNewNoneArenaTracks()
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0)) && track->m_availableInFrontEnd && track->m_unlocked &&
			track->m_new && !(track->m_arena != 0))
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetUnlockedMirroredTracks()
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0)) && track->m_availableInFrontEnd && track->m_mirrorUnlocked)
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}
::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetUnlockedMirroredNoneArenaTracks(bool noDlc)
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || ((GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && !noDlc)) && track->m_availableInFrontEnd && track->m_mirrorUnlocked &&
			!(track->m_arena != 0))
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

// the flag is tested differently here than in the other lists: (!DLC && !noDlc) || DLC available
::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetPlayedMirroredTracks(bool noDlc)
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if (((!(track->m_dlcPack != 0) && !noDlc) || (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0)) && track->m_availableInFrontEnd && track->m_mirrorPlayed)
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}
::std::vector<TrackInfo* > FeGameDatabaseHelpers::GetPlayedMirroredNoneArenaTracks(bool noDlc)
{
	::std::vector<TrackInfo* > tracks;
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* track = GameDatabase::GetTrackFromIndex(i);
		if ((!(track->m_dlcPack != 0) || ((GameDatabase::m_bMetalSonicAndOutrunDLCAvailable != 0) && !noDlc)) && track->m_availableInFrontEnd && track->m_mirrorPlayed &&
			!(track->m_arena != 0))
		{
			tracks.push_back(track);
		}
	}
	return tracks;
}

::std::vector<GPInfo* > FeGameDatabaseHelpers::GetAllGPs()
{
	::std::vector<GPInfo* > gps;
	for (unsigned int i = 0; i < GameDatabase::m_uNumGPS; ++i)
	{
		GPInfo* const gp = GameDatabase::m_pGPInfo[i];
		gps.push_back(gp);
	}
	return gps;
}

::std::vector<GPInfo* > FeGameDatabaseHelpers::GetUnlockedGPs()
{
	::std::vector<GPInfo* > gps;
	for (unsigned int i = 0; i < GameDatabase::m_uNumGPS; ++i)
	{
		GPInfo* const gp = GameDatabase::m_pGPInfo[i];
		if (gp->m_unlocked)
		{
			gps.push_back(gp);
		}
	}
	return gps;
}
::std::vector<GPInfo* > FeGameDatabaseHelpers::GetPlayedGPs()
{
	::std::vector<GPInfo* > gps;
	for (unsigned int i = 0; i < GameDatabase::m_uNumGPS; ++i)
	{
		GPInfo* const gp = GameDatabase::m_pGPInfo[i];
		if (gp->m_played)
		{
			gps.push_back(gp);
		}
	}
	return gps;
}

::std::vector<GPInfo* > FeGameDatabaseHelpers::GetNewGPs()
{
	::std::vector<GPInfo* > gps;
	for (unsigned int i = 0; i < GameDatabase::m_uNumGPS; ++i)
	{
		GPInfo* const gp = GameDatabase::m_pGPInfo[i];
		if (gp->m_new && gp->m_unlocked)
		{
			gps.push_back(gp);
		}
	}
	return gps;
}

// the four races of a grand prix
::std::vector<GPEventInfo* > FeGameDatabaseHelpers::GetAllGPEvents(unsigned int gp)
{
	::std::vector<GPEventInfo* > events;
	GPEventInfo* event = GameDatabase::GetGP(gp)->m_events;
	for (unsigned int i = 0; i < 4; ++i)
	{
		events.push_back(event);
		++event;
	}
	return events;
}

::std::vector<WTChapterInfo* > FeGameDatabaseHelpers::GetAllWTChapters()
{
	::std::vector<WTChapterInfo* > chapters;
	for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[c];
		chapters.push_back(chapter);
	}
	return chapters;
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetWTChapterCharacterUnlocks(unsigned int chapterIndex, bool all)
{
	::std::vector<RacerInfo* > racers;
	const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[chapterIndex];
	for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
	{
		const WTBaseNodeInfo* const node = &chapter->m_nodes[i];
		if (node->m_islandType != Hash("Character"))
		{
			continue;
		}
		RacerInfo* const racer = GameDatabase::GetRacer(node->m_content);
		if (racer != 0 && (all || racer->m_unlocked != 0))
		{
			racers.push_back(racer);
		}
	}
	return racers;
}

::std::vector<WTChapterInfo* > FeGameDatabaseHelpers::GetUnlockedWTChapters()
{
	::std::vector<WTChapterInfo* > chapters;
	for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[c];
		if (chapter->m_unlocked != 0)
		{
			chapters.push_back(chapter);
		}
	}
	return chapters;
}

::std::vector<WTChapterInfo* > FeGameDatabaseHelpers::GetPlayedWTChapters()
{
	::std::vector<WTChapterInfo* > chapters;
	for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[c];
		if (chapter->m_played != 0)
		{
			chapters.push_back(chapter);
		}
	}
	return chapters;
}

// every node of the chapter with this hash (the first one that matches)
::std::vector<WTBaseNodeInfo* > FeGameDatabaseHelpers::GetAllWTChaptersEvents(unsigned int chapterHash)
{
	::std::vector<WTBaseNodeInfo* > events;
	WTChapterInfo* chapter = 0;
	for (unsigned int w = 0; w < GameDatabase::m_uNumWTChapters; ++w)
	{
		if (GameDatabase::m_pWTChapterInfo[w]->m_nameHash == chapterHash)
		{
			chapter = GameDatabase::m_pWTChapterInfo[w];
			break;
		}
	}
	if (chapter != 0)
	{
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			events.push_back(&chapter->m_nodes[i]);
		}
	}
	return events;
}

::std::vector<WTBaseNodeInfo* > FeGameDatabaseHelpers::GetAllWTChaptersEventsByIndex(unsigned int chapterIndex)
{
	::std::vector<WTBaseNodeInfo* > events;
	WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[chapterIndex];
	for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
	{
		events.push_back(&chapter->m_nodes[i]);
	}
	return events;
}

int FeGameDatabaseHelpers::GetNumberofRealWTEventsNew()
{
	const ::std::vector<WTChapterInfo* > chapters = GetUnlockedWTChapters();
	int count = 0;
	for (unsigned int i = 0; i < chapters.size(); ++i)
	{
		count += GetNumRealUnlockedButNewEventsInChapter(chapters[i]->m_nameHash);
	}
	return count;
}

::std::vector<WTBaseNodeInfo* > FeGameDatabaseHelpers::GetUnlockedWTChaptersEvents(unsigned int chapterHash)
{
	::std::vector<WTBaseNodeInfo* > events;
	WTChapterInfo* chapter = 0;
	for (unsigned int w = 0; w < GameDatabase::m_uNumWTChapters; ++w)
	{
		if (GameDatabase::m_pWTChapterInfo[w]->m_nameHash == chapterHash)
		{
			chapter = GameDatabase::m_pWTChapterInfo[w];
			break;
		}
	}
	if (chapter != 0)
	{
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			if (chapter->m_nodes[i].m_unlocked != 0)
			{
				events.push_back(&chapter->m_nodes[i]);
			}
		}
	}
	return events;
}

::std::vector<WTBaseNodeInfo* > FeGameDatabaseHelpers::GetPlayedWTChaptersEvents(unsigned int chapterHash)
{
	::std::vector<WTBaseNodeInfo* > events;
	WTChapterInfo* chapter = 0;
	for (unsigned int w = 0; w < GameDatabase::m_uNumWTChapters; ++w)
	{
		if (GameDatabase::m_pWTChapterInfo[w]->m_nameHash == chapterHash)
		{
			chapter = GameDatabase::m_pWTChapterInfo[w];
			break;
		}
	}
	if (chapter != 0)
	{
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			if (chapter->m_nodes[i].m_played != 0)
			{
				events.push_back(&chapter->m_nodes[i]);
			}
		}
	}
	return events;
}

// the race events (kind "Event") of every chapter
::std::vector<WTBaseNodeInfo* > FeGameDatabaseHelpers::GetAllWTChaptersEventsForAllChapters()
{
	::std::vector<WTBaseNodeInfo* > events;
	for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[c];
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			if (chapter->m_nodes[i].m_islandType == Hash("Event"))
			{
				events.push_back(&chapter->m_nodes[i]);
			}
		}
	}
	return events;
}

::std::vector<WTBaseNodeInfo* > FeGameDatabaseHelpers::GetAllPlayedWTChaptersEvents()
{
	::std::vector<WTBaseNodeInfo* > events;
	for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[c];
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			if (chapter->m_nodes[i].m_islandType == Hash("Event") && chapter->m_nodes[i].m_played != 0)
			{
				events.push_back(&chapter->m_nodes[i]);
			}
		}
	}
	return events;
}

::std::vector<WTBaseNodeInfo* > FeGameDatabaseHelpers::GetAllNewWTChaptersEvents()
{
	::std::vector<WTBaseNodeInfo* > events;
	for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[c];
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			WTBaseNodeInfo* const node = &chapter->m_nodes[i];
			if (node->m_islandType == Hash("Event") && node->m_new != 0 && node->m_unlocked != 0)
			{
				events.push_back(node);
			}
		}
	}
	return events;
}

::std::vector<EventInfo* > FeGameDatabaseHelpers::GetAllAvailableGameModes()
{
	::std::vector<EventInfo* > modes;
	for (unsigned int i = 0; i < GameDatabase::m_uNumEvents; ++i)
	{
		EventInfo* const mode = &GameDatabase::m_pEventData[i];
		if (mode->m_availableInFrontEnd && mode->m_availableInCustomGame && !mode->m_wiiUOnly)
		{
			modes.push_back(mode);
		}
	}
	return modes;
}

::std::vector<EventInfo* > FeGameDatabaseHelpers::GetAllUnlockedGameModes()
{
	::std::vector<EventInfo* > modes;
	for (unsigned int i = 0; i < GameDatabase::m_uNumEvents; ++i)
	{
		EventInfo* const mode = &GameDatabase::m_pEventData[i];
		if (mode->m_availableInFrontEnd && mode->m_availableInCustomGame && mode->m_unlocked &&
			!mode->m_wiiUOnly)
		{
			modes.push_back(mode);
		}
	}
	return modes;
}

::std::vector<EventInfo* > FeGameDatabaseHelpers::GetAllPlayedGameModes()
{
	::std::vector<EventInfo* > modes;
	for (unsigned int i = 0; i < GameDatabase::m_uNumEvents; ++i)
	{
		EventInfo* const mode = &GameDatabase::m_pEventData[i];
		if (mode->m_availableInFrontEnd && mode->m_availableInCustomGame && mode->m_played &&
			!mode->m_wiiUOnly)
		{
			modes.push_back(mode);
		}
	}
	return modes;
}

::std::vector<EventInfo* > FeGameDatabaseHelpers::GetAllNewGameModes()
{
	::std::vector<EventInfo* > modes;
	for (unsigned int i = 0; i < GameDatabase::m_uNumEvents; ++i)
	{
		EventInfo* const mode = &GameDatabase::m_pEventData[i];
		if (mode->m_availableInFrontEnd && mode->m_availableInCustomGame && mode->m_new &&
			mode->m_unlocked && !mode->m_wiiUOnly)
		{
			modes.push_back(mode);
		}
	}
	return modes;
}

::std::vector<PPEventInfo* > FeGameDatabaseHelpers::GetAllPartyPlayEvents()
{
	::std::vector<PPEventInfo* > events;
	for (unsigned int i = 0; i < GameDatabase::m_uNumPPEvents; ++i)
	{
		events.push_back(&GameDatabase::m_pPPEventsInfo[i]);
	}
	return events;
}

::std::vector<PPEventInfo* > FeGameDatabaseHelpers::GetAllPartyPlayEventsForGameMode(unsigned int gameMode)
{
	::std::vector<PPEventInfo* > events;
	for (unsigned int i = 0; i < GameDatabase::m_uNumPPEvents; ++i)
	{
		PPEventInfo* const event = &GameDatabase::m_pPPEventsInfo[i];
		if (event->m_eventType == gameMode)
		{
			events.push_back(event);
		}
	}
	return events;
}

// the online events of a kind: 0 race, 1 arena, 2 lucky (anything else counts as race)
::std::vector<PPEventInfo* > FeGameDatabaseHelpers::GetAllMatchMakingEvents(unsigned int kind)
{
	::std::vector<PPEventInfo* > events;
	if (kind > ::cASNProfile::kMatchmaking_LuckyDip)
	{
		kind = ::cASNProfile::kMatchmaking_Race;
	}
	unsigned int count = GameDatabase::m_uNumOPRaceEvents;
	if (kind == ::cASNProfile::kMatchmaking_Battle)
	{
		count = GameDatabase::m_uNumOPArenaEvents;
	}
	else if (kind == ::cASNProfile::kMatchmaking_LuckyDip)
	{
		count = GameDatabase::m_uNumOPLuckyEvents;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		PPEventInfo* event = 0;
		if (kind == ::cASNProfile::kMatchmaking_Race)
		{
			event = &GameDatabase::m_pOPRaceEventsInfo[i];
		}
		else if (kind == ::cASNProfile::kMatchmaking_Battle)
		{
			event = &GameDatabase::m_pOPArenaEventsInfo[i];
		}
		else if (kind == ::cASNProfile::kMatchmaking_LuckyDip)
		{
			event = &GameDatabase::m_pOPLuckyEventsInfo[i];
		}
		if (event != 0)
		{
			events.push_back(event);
		}
	}
	return events;
}

PPEventInfo* FeGameDatabaseHelpers::GetMatchMakingEventByIndex(unsigned int type, unsigned int index)
{
	const ::std::vector<PPEventInfo* > events = GetAllMatchMakingEvents(type);
	return events[index];
}

// the fruit machine challenges that can be won with a number of players (0..3 = 1..4)
::std::vector< unsigned int* > FeGameDatabaseHelpers::GetValidWinFruitMachineChallenges(int players)
{
	::std::vector< unsigned int* > challenges;
	const unsigned int count = GameDatabase::m_uNumFruitMachineChallenges;
	for (unsigned int i = 0; i < count; ++i)
	{
		FruitMachineChallengeInfo* const challenge = &GameDatabase::m_pFruitMachineChallengesInfo[i];
		if (challenge->m_valid == 0)
		{
			continue;
		}
		bool available = true;
		switch (players)
		{
		case 0: available = challenge->m_levels[0] > 0; break;
		case 1: available = challenge->m_levels[1] > 0; break;
		case 2: available = challenge->m_levels[2] > 0; break;
		case 3: available = challenge->m_levels[3] > 0; break;
		}
		if (!available)
		{
			continue;
		}
		challenges.push_back(reinterpret_cast<unsigned int*>(challenge));
	}
	return challenges;
}

int FeGameDatabaseHelpers::GetGpsWon()
{
	const ::std::vector<GPInfo* > gps = GetAllGPs();
	int won = 0;
	for (unsigned int i = 0; i < gps.size(); ++i)
	{
		if (gps[i]->m_bestPositions[0] == 0 || gps[i]->m_bestPositions[1] == 0 || gps[i]->m_bestPositions[2] == 0 ||
			gps[i]->m_bestPositions[3] == 0)
		{
			++won;
		}
	}
	return won;
}

int FeGameDatabaseHelpers::GetMaxGpsWon()
{
	const ::std::vector<GPInfo* > gps = GetAllGPs();
	return static_cast<int>(gps.size());
}

void FeGameDatabaseHelpers::GetNumGpsWonString(char* text)
{
	const ::std::vector<GPInfo* > gps = GetAllGPs();
	int won = 0;
	for (unsigned int i = 0; i < gps.size(); ++i)
	{
		if (gps[i]->m_bestPositions[0] == 0 || gps[i]->m_bestPositions[1] == 0 || gps[i]->m_bestPositions[2] == 0 ||
			gps[i]->m_bestPositions[3] == 0)
		{
			++won;
		}
	}
	sprintf_s(text, kStringSize, "%d/%d", won, static_cast<unsigned int>(gps.size()));
}

int FeGameDatabaseHelpers::GetStarsEarnedInChapterIndex(unsigned int chapterIndex)
{
	const ::std::vector<WTBaseNodeInfo* > events = GetAllWTChaptersEventsByIndex(chapterIndex);
	int stars = 0;
	for (unsigned int i = 0; i < events.size(); ++i)
	{
		stars += events[i]->m_stars;
	}
	return stars;
}

// three stars per race event, four with the all-star class
int FeGameDatabaseHelpers::GetStarsPossibleInChapterIndex(unsigned int chapterIndex)
{
	const ::std::vector<WTBaseNodeInfo* > events = GetAllWTChaptersEventsByIndex(chapterIndex);
	int stars = 0;
	for (unsigned int i = 0; i < events.size(); ++i)
	{
		if (events[i]->m_islandType == Hash("Event"))
		{
			stars += (g_ASNProfile == 0 || static_cast<unsigned char>(g_ASNProfile->m_allStarClass) == 0) ? 3 : 4;
		}
	}
	return stars;
}

// every star of every chapter, plus the profile's bonus stars
int FeGameDatabaseHelpers::GetStarsEarned()
{
	const ::std::vector<WTChapterInfo* > chapters = GetAllWTChapters();
	int stars = 0;
	for (unsigned int c = 0; c < chapters.size(); ++c)
	{
		const ::std::vector<WTBaseNodeInfo* > events = GetAllWTChaptersEvents(chapters[c]->m_nameHash);
		for (unsigned int i = 0; i < events.size(); ++i)
		{
			stars += events[i]->m_stars;
		}
	}
	if (g_ASNProfile != 0)
	{
		stars += g_ASNProfile->m_bonusStars;
	}
	return stars;
}

// four stars for each race event of every chapter
int FeGameDatabaseHelpers::GetMaxStarsPossible()
{
	const ::std::vector<WTChapterInfo* > chapters = GetAllWTChapters();
	int stars = 0;
	for (unsigned int c = 0; c < chapters.size(); ++c)
	{
		WTChapterInfo* chapter = 0;
		for (unsigned int w = 0; w < GameDatabase::m_uNumWTChapters; ++w)
		{
			if (GameDatabase::m_pWTChapterInfo[w]->m_nameHash == chapters[c]->m_nameHash)
			{
				chapter = GameDatabase::m_pWTChapterInfo[w];
				break;
			}
		}
		if (chapter == 0)
		{
			continue;
		}
		int events = 0;
		for (unsigned int i = 0; i < chapter->m_numNodes; ++i)
		{
			if (chapter->m_nodes[i].m_islandType == Hash("Event"))
			{
				++events;
			}
		}
		if (events != 0)
		{
			stars += events * 4;
		}
	}
	return stars;
}

void FeGameDatabaseHelpers::GetStarsEarnedString(char* buffer, unsigned int stars)
{
	// 99 = the profile's total
	if (stars != 99)
	{
		sprintf_s(buffer, kStringSize, "%d", stars);
		return;
	}
	sprintf_s(buffer, kStringSize, "%d", GetStarsEarned());
}

// the staff ghost levels beaten over the unlocked tracks, normal and mirrored
int FeGameDatabaseHelpers::GetStaffGhostsBeaten()
{
	::std::vector<TrackInfo* > tracks = GetUnlockedNoneArenaTracks(false, false);
	int total = 0;
	unsigned int count = tracks.size();
	for (unsigned int i = 0, level = 0; i < count; ++i)
	{
		g_ASNProfile->ReadGhostStaffLevel(tracks[i]->m_nameHash, &level, false);
		if (tracks[i]->m_staffGhostsBeaten)
		{
			total += 4;
		}
		else if (level != 0)
		{
			total += level;
		}
	}
	tracks = GetUnlockedMirroredNoneArenaTracks(false);
	count = tracks.size();
	for (unsigned int i = 0, level = 0; i < count; ++i)
	{
		g_ASNProfile->ReadGhostStaffLevel(tracks[i]->m_nameHash, &level, true);
		if (tracks[i]->m_staffGhostsBeatenMirrored)
		{
			total += 4;
		}
		else if (level != 0)
		{
			total += level;
		}
	}
	return total;
}

int FeGameDatabaseHelpers::GetMaxStaffGhosts()
{
	const ::std::vector<TrackInfo* > tracks = GetAllNoneArenaTracks(false);
	return tracks.size() != 0 ? static_cast<int>(tracks.size() * kStaffGhostsPerTrack) : 0;
}

// "beaten/total": 99 means work out the beaten count (with the total given, or the maximum)
void FeGameDatabaseHelpers::GetStaffGhostsBeatenString(char* text, unsigned int beaten, unsigned int total)
{
	if (beaten != 99)
	{
		sprintf_s(text, 0x32, "%d/%d", beaten, GetMaxStaffGhosts());
		return;
	}
	if (total != 0)
	{
		sprintf_s(text, 0x32, "%d/%d", GetStaffGhostsBeaten(), total);
		return;
	}
	const int maximum = GetMaxStaffGhosts();
	sprintf_s(text, 0x32, "%d/%d", GetStaffGhostsBeaten(), maximum);
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetAllCharacters(bool sorted, bool noDlc)
{
	::std::vector<RacerInfo* > racers;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		if (racer->m_dlcPack == kDLCPack_MetalSonicAndOutrun && (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0 || noDlc))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_TimedCharacter && !cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsTimedDLCCharUnlocked(racer))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC3 && (GameDatabase::m_bDLC3Available == 0 || noDlc))
		{
			continue;
		}
		if (racer->m_dlcPack == kDLCPack_DLC4 && (GameDatabase::m_bDLC4Available == 0 || noDlc))
		{
			continue;
		}
		if (racer->m_availableInFrontEnd && racer->m_availableOnPc)
		{
			racers.push_back(racer);
		}
	}
	if (sorted)
	{
		return GetCharacterGridSortedOrder(racers);
	}
	return racers;
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetAllCharactersIncludingDLCEventIfNotGot(bool sorted)
{
	::std::vector<RacerInfo* > racers;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		if (racer->m_availableInFrontEnd && racer->m_availableOnPc)
		{
			racers.push_back(racer);
		}
	}
	if (sorted)
	{
		return GetCharacterGridSortedOrder(racers);
	}
	return racers;
}

// every character but the Metal Sonic / OutRun pack and the kind 3 pack (kind 2 when owned)
::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetAllCharactersExcludingDLC(bool sorted)
{
	::std::vector<RacerInfo* > racers;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = GameDatabase::GetRacerFromIndex(i);
		const unsigned int kind = racer->m_dlcPack;
		if (kind != 1 && (kind != 2 || cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsTimedDLCCharUnlocked(racer)) && racer->m_dlcPack != 3 &&
			racer->m_availableInFrontEnd && racer->m_availableOnPc)
		{
			racers.push_back(racer);
		}
	}
	if (sorted)
	{
		return GetCharacterGridSortedOrder(racers);
	}
	return racers;
}
::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetAllUnlockedCharacters(bool sorted, bool noDlc)
{
	unsigned char filter[4];
	filter[kFilter_Sorted] = sorted;
	filter[kFilter_PlayerUseable] = 1;
	filter[kFilter_AIUseable] = 0;
	filter[kFilter_NoDlc] = noDlc;
	return GetUnlockedCharactersInternal(filter);
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetPlayerUseableUnlockedCharacters(bool sorted)
{
	unsigned char filter[4];
	filter[kFilter_Sorted] = sorted;
	filter[kFilter_PlayerUseable] = 0;
	filter[kFilter_AIUseable] = 0;
	filter[kFilter_NoDlc] = 0;
	return GetUnlockedCharactersInternal(filter);
}

::std::vector<RacerInfo* > FeGameDatabaseHelpers::GetAIUseableUnlockedCharacters(bool sorted)
{
	unsigned char filter[4] = {};
	filter[kFilter_AIUseable] = 1;
	filter[kFilter_NoDlc] = 0;
	filter[kFilter_PlayerUseable] = 0;
	filter[kFilter_Sorted] = sorted;
	return GetUnlockedCharactersInternal(filter);
}

bool FeGameDatabaseHelpers::HaveAllCharactersModsBeenUnlocked()
{
	const ::std::vector<RacerInfo* > racers = GetAllCharacters(false, true);
	unsigned int complete = 0;
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		if (static_cast<unsigned char>(racers[i]->m_unlockedMods & RacerInfo::kMod_All) == RacerInfo::kMod_All)
		{
			++complete;
		}
	}
	return racers.size() == complete;
}

// "unlocked/total": 99 means count the unlocked characters (against the total given, or all)
void FeGameDatabaseHelpers::GetNumCharactersUnlockedString(char* text, unsigned int unlocked, unsigned int total)
{
	if (unlocked == 99)
	{
		if (total == 0)
		{
			sprintf_s(text, 0x32, "%d/%d", GetAllUnlockedCharacters(false, false).size(), GetAllCharacters(false, false).size());
		}
		else
		{
			sprintf_s(text, 0x32, "%d/%d", GetAllUnlockedCharacters(false, false).size(), total);
		}
		return;
	}
	sprintf_s(text, 0x32, "%d/%d", unlocked, GetAllCharacters(false, false).size());
}

int FeGameDatabaseHelpers::GetModsWon()
{
	const ::std::vector<RacerInfo* > racers = GetAllCharacters(false, false);
	int won = 0;
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		for (unsigned int mod = 1; mod < 7; ++mod)
		{
			if (HasCharacterGotModIndex(racers[i]->m_hash, mod))
			{
				++won;
			}
		}
	}
	return won;
}
int FeGameDatabaseHelpers::GetMaxModsWon()
{
	const ::std::vector<RacerInfo* > racers = GetAllCharacters(false, false);
	return static_cast<int>(racers.size()) * kModsPerCharacter;
}

void FeGameDatabaseHelpers::GetModsWonString(char* text)
{
	const ::std::vector<RacerInfo* > racers = GetAllCharacters(false, false);
	int won = 0;
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		for (unsigned int mod = 1; mod < 7; ++mod)
		{
			if (HasCharacterGotModIndex(racers[i]->m_hash, mod))
			{
				++won;
			}
		}
	}
	sprintf_s(text, 0x32, "%d/%d", won, racers.size() * kModsPerCharacter);
}

// the percentage of the game complete: grand prix wins by class, staff ghosts, world tour stars,
// the all-star mod of every character and all the stickers, each weighted by the spreadsheet
float FeGameDatabaseHelpers::GetGameCompletePercentage()
{
	// the weights: a grand prix by class (0..3), staff ghosts (4..7, per 40 ghosts), world tour stars (8..11),
	// all-star mods (12) and all stickers (13)
	const float* const weights = GameDatabase::GetGameCompleteInfo()->m_values;
	float total = 0.0f;
	const ::std::vector<GPInfo* > gpList = GetAllGPs();
	const float gps = static_cast<float>(gpList.size());
	const ::std::vector<GPInfo* > playedGPs = GetPlayedGPs();
	for (unsigned int i = 0; i < playedGPs.size(); ++i)
	{
		const GPInfo* const gp = playedGPs[i];
		if (static_cast<unsigned int>(gp->m_bestPositions[3]) < 3)
		{
			const float first = weights[0] / gps + total;
			total = weights[3] / gps + first;
		}
		else if (static_cast<unsigned int>(gp->m_bestPositions[2]) < 3)
		{
			const float first = weights[0] / gps + total;
			total = weights[2] / gps + first;
		}
		else if (static_cast<unsigned int>(gp->m_bestPositions[1]) < 3)
		{
			const float first = weights[0] / gps + total;
			total = weights[1] / gps + first;
		}
		else if (static_cast<unsigned int>(gp->m_bestPositions[0]) < 3)
		{
			total = weights[0] / gps + total;
		}
	}
	::std::vector<TrackInfo* > tracks = GetPlayedNoneArenaTracks(true);
	for (unsigned int i = 0; i < tracks.size(); ++i)
	{
		unsigned int level = 0;
		g_ASNProfile->ReadGhostStaffLevel(tracks[i]->m_nameHash, &level, false);
		if (tracks[i]->m_staffGhostsBeaten)
		{
			const float first = total + weights[4] / 40.0f;
			total = weights[7] / 40.0f + first;
		}
		else
		{
			switch (level)
			{
			case 1:
				total = weights[4] / 40.0f + total;
				break;
			case 2:
			{
				const float first = total + weights[4] / 40.0f;
				total = weights[5] / 40.0f + first;
				break;
			}
			case 3:
			{
				const float first = total + weights[4] / 40.0f;
				total = weights[6] / 40.0f + first;
				break;
			}
			}
		}
	}
	tracks = GetPlayedMirroredNoneArenaTracks(true);
	for (unsigned int i = 0; i < tracks.size(); ++i)
	{
		unsigned int level = 0;
		g_ASNProfile->ReadGhostStaffLevel(tracks[i]->m_nameHash, &level, true);
		if (tracks[i]->m_staffGhostsBeatenMirrored)
		{
			const float first = total + weights[4] / 40.0f;
			total = weights[7] / 40.0f + first;
		}
		else
		{
			switch (level)
			{
			case 1:
				total = weights[4] / 40.0f + total;
				break;
			case 2:
			{
				const float first = total + weights[4] / 40.0f;
				total = weights[5] / 40.0f + first;
				break;
			}
			case 3:
			{
				const float first = total + weights[4] / 40.0f;
				total = weights[6] / 40.0f + first;
				break;
			}
			}
		}
	}
	const float events = static_cast<float>(GetAllWTChaptersEventsForAllChapters().size());
	const ::std::vector<WTBaseNodeInfo* > playedEvents = GetAllPlayedWTChaptersEvents();
	for (unsigned int i = 0; i < playedEvents.size(); ++i)
	{
		const int stars = playedEvents[i]->m_stars;
		if (stars != 0)
		{
			total = weights[8] / events + total;
		}
		switch (stars)
		{
		case 2:
			total = weights[9] / events + total;
			break;
		case 3:
			total = weights[10] / events + total;
			break;
		case 4:
			total = weights[11] / events + total;
			break;
		}
	}
	const ::std::vector<RacerInfo* > racers = GetAllCharacters(false, true);
	const float count = static_cast<float>(racers.size());
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		if ((static_cast<unsigned char>(racers[i]->m_unlockedMods) & RacerInfo::kMod_LevelUp4) != 0)
		{
			total = weights[12] / count + total;
		}
	}
	GameManager* const manager = GameManager::ms_pSE_RTTI_SINGLETON;
	::User* const user = manager->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
	if (manager->CountAwardedStickers(user) == 100)
	{
		total = weights[13] + total;
	}
	return total;
}

void FeGameDatabaseHelpers::GetGameCompletePercentageString(char* buffer, float percentage)
{
	// -1 = the profile's own value
	if (percentage != -1.0f)
	{
		sprintf_s(buffer, kStringSize, "%d%%", static_cast<unsigned int>(percentage));
		return;
	}
	sprintf_s(buffer, kStringSize, "%d%%", static_cast<unsigned int>(GetGameCompletePercentage()));
}

// the name of the unlocked character played most (0 when none has been played)
int FeGameDatabaseHelpers::GetFavouriteCharacterHash()
{
	const ::std::vector<RacerInfo* > racers = GetAllUnlockedCharacters(false, false);
	unsigned int favourite = 0xFFFFFFFF;
	int most = -1;
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		const int played = racers[i]->m_progressValue;
		if (most < played)
		{
			favourite = i;
			most = played;
		}
	}
	if (favourite == 0xFFFFFFFF)
	{
		return 0;
	}
	if (racers[favourite]->m_progressValue == 0)
	{
		return 0;
	}
	return racers[favourite]->m_charSelectIconHash;
}

::std::vector<FruitMachineAwardInfo* > FeGameDatabaseHelpers::GetValidWinFruitMachineAwards(unsigned int pad, unsigned int tier)
{
	::std::vector<FruitMachineAwardInfo* > awards;
	const unsigned int count = GameDatabase::m_uNumFruitMachineAwards;
	unsigned int member = 0xFFFFFFFF;
	for (unsigned int i = 0; i <PartyManager::CountMemberNum(); ++i)
	{
		if (PartyManager::GetPadIndexByCount(i) == pad)
		{
			member = i;
			break;
		}
	}
	const RacerModsInfo* selected = 0;
	if (member != 0xFFFFFFFF && g_GameConfig.m_pRacerInfo[member] != 0 && RaceHandler::m_pCurrentGame != 0)
	{
		const RacerInfo* const racer = g_GameConfig.m_pRacerInfo[member];
		const RacerModsInfo* const mods[7] =
		{
			GameDatabase::GetRacerModsInfo(static_cast<unsigned int>(racer->m_defaultMod)),
			GameDatabase::GetRacerModsInfo(racer->m_challengeMod),
			GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[0]),
			GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[1]),
			GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[2]),
			GameDatabase::GetRacerModsInfo(racer->m_levelUpMods[3]),
			GameDatabase::GetRacerModsInfo(racer->m_superMod)
		};
		selected = mods[cCharacterSelectMulti::m_uiSelectedMod[pad]];
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		FruitMachineAwardInfo* const award = &GameDatabase::m_pFruitMachineAwardsInfo[i];
		if (award->m_valid == 0)
		{
			continue;
		}
		bool allowed = true;
		const unsigned int restriction = static_cast<unsigned int>(award->m_restrictions);
		if (restriction != Hash("None"))
		{
			if (restriction == Hash("AllStar") && RaceHandler::m_pCurrentGame != 0 && (RaceHandler::m_pCurrentGame->m_flags & 8) == 0)
			{
				allowed = false;
			}
			if (selected != 0)
			{
				int stat = 0;
				if (restriction == Hash("NoHandlingMod"))
				{
					stat = selected->m_handling;
				}
				else if (restriction == Hash("NoAccelerationMod"))
				{
					stat = selected->m_acceleration;
				}
				else if (restriction == Hash("NoAllStarMod"))
				{
					stat = selected->m_allStar;
				}
				else if (restriction == Hash("NoTopSpeed"))
				{
					stat = selected->m_speed;
				}
				if (0 < stat)
				{
					allowed = false;
				}
			}
		}
		const TrackInfo* const track = g_GameConfig.m_pTrack;
		if (track != 0)
		{
			// the award's track list: "any", or tokens naming tracks ("noarenas" for every arena)
			const SlStringT<char> tracks(award->m_tracks);
			if (!tracks.CompareCaseInsensitive("any"))
			{
				::std::vector<SlStringT<char> > tokens;
				{
					const SlStringT<char> delimiters(",");
					tracks.Tokenize(tokens, delimiters, 0);
				}
				for (::std::vector<SlStringT<char> >::const_iterator token = tokens.begin(); token != tokens.end(); ++token)
				{
					if (token->CompareCaseInsensitive("noarenas"))
					{
						if (track->m_arena != 0)
						{
							allowed = false;
						}
					}
					else if (Hash(token->AsChar()) == track->m_nameHash)
					{
						allowed = false;
					}
				}
			}
		}
		if (::stFrontEndExposedGlobals::GetInstance()->m_fruitMachineAwardTier[i] == tier && tier <= 3 && allowed)
		{
			awards.push_back(award);
		}
	}
	return awards;
}

// fills the licence screen's numbers
FeLicenceInfo* FeGameDatabaseHelpers::GetLicenceInfo()
{
	g_FeLicenceInfo.m_stickerIds[0] = g_ASNProfile->m_stickers[0];
	g_FeLicenceInfo.m_stickerIds[1] = g_ASNProfile->m_stickers[1];
	g_FeLicenceInfo.m_stickerIds[2] = g_ASNProfile->m_stickers[2];
	g_FeLicenceInfo.m_complete = GetGameCompletePercentage();
	g_FeLicenceInfo.m_charactersUnlocked = GetAllUnlockedCharacters(false, false).size();
	g_FeLicenceInfo.m_numCharacters = GetAllCharacters(false, false).size();
	g_FeLicenceInfo.m_stars = GetStarsEarned();
	g_FeLicenceInfo.m_modsWon = GetModsWon();
	g_FeLicenceInfo.m_maxMods = GetMaxModsWon();
	GameManager* const manager = GameManager::ms_pSE_RTTI_SINGLETON;
	::User* const user = manager->m_pUserManager->GetOrAddUser(cFrontEndManager::m_MasterPlayerDevice);
	g_FeLicenceInfo.m_stickersAwarded = manager->CountAwardedStickers(user);
	if (GameDatabase::m_bMetalSonicAndOutrunDLCAvailable == 0)
	{
		g_FeLicenceInfo.m_maxStickers = 100;
	}
	else
	{
		g_FeLicenceInfo.m_stickersAwarded += 0x14;
		g_FeLicenceInfo.m_maxStickers = 0x78;
	}
	g_FeLicenceInfo.m_gpsWon = GetGpsWon();
	g_FeLicenceInfo.m_staffGhostsBeaten = GetStaffGhostsBeaten();
	g_FeLicenceInfo.m_maxStaffGhosts = GetMaxStaffGhosts();
	g_FeLicenceInfo.m_timePlayed = g_ASNProfile == 0 ? 0.0f : g_ASNProfile->m_totalPlayTime;
	g_FeLicenceInfo.m_favouriteCharacter = static_cast<unsigned int>(GetFavouriteCharacterHash());
	return &g_FeLicenceInfo;
}
