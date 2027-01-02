
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "cASNProfile.h"
#include "cWorldTourSelectEvent.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/StatManager/Common/Source/StatManager.h"
#include "Libraries/StatManager/Common/Source/StatSimple.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "SeCore/Common/SeApp.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoNet/SumoNet/SoundInputMgr.h"
#include "SlCore/Common/SlStringT.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlGamepad.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>
#include <vector>

// The player's save data ("ASN profile"): 0x92650 bytes. Used here: the difficulty, 48 ghost slots of 0x3014 bytes
// (track hash, flags, time, character, leaderboard rank, then up to 0x3000 bytes of ghost data; flag bit 0 = mirrored
// track, bits 1..8 = the format version, 8 here), and the option words near the end. Resetting the profile also puts
// every "current" flag of the game data base back to its spreadsheet value (each such flag is stored twice: current,
// then default).

template class std::vector<void*>;

void (*g_cASNProfile_BrightnessHook)(unsigned int);  // 0x00BD07A4

namespace
{
	const unsigned int kSaveDataSize = 0x92650;
	const unsigned int kGhostSize = 12308;
	const unsigned int kNumGhosts = 48;
	const unsigned int kGhostDataMax = 12288;

	// the save data's progress tables (offsets in the profile object)

	const unsigned int kNumSavedCharacters = 35;
	const unsigned int kNumSavedTracks = 50;
	const unsigned int kNumSavedChapters = 8;
	const unsigned int kNumSavedChapterEvents = 192;
	const unsigned int kNumSavedGPs = 12;
	const unsigned int kNumSavedGameModes = 48;

	// kept: the chapter event record (0xBC bytes) of a hash, or 0. Both platforms have this double loop at
	// all four OnLoad sites, each leaving both loops at the first match (no null test after it): an inline
	// lookup, not a loop written at each site (that needs a goto).
	WTBaseNodeInfo* FindChapterEvent(unsigned int hash)
	{
		for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
		{
			WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[c];
			for (unsigned int e = 0; e < chapter->m_numNodes; ++e)
			{
				WTBaseNodeInfo* const event = &chapter->m_nodes[e];
				if (event->m_nameHash == hash)
				{
					return event;
				}
			}
		}
		return 0;
	}
}

PlayTimeCounter cASNProfile::ms_playTime = { 0.0f };

int cASNProfile::GetSaveDataSize()
{
	return kSaveDataSize;
}

void cASNProfile::ReInitialiseGamedatabase()
{
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const racer = &GameDatabase::m_pRacerInfo[i];
		if (racer != 0)
		{
			racer->m_unlockedMods = racer->m_savedUnlockedMods;
			racer->m_unlocked = racer->m_savedUnlocked;
			racer->m_played = racer->m_savedPlayed;
			racer->m_new = racer->m_savedNew;
			racer->m_progressValue = racer->m_savedProgressValue;
		}
	}
	for (unsigned int i = 0; i < GameDatabase::m_uNumTracks; ++i)
	{
		TrackInfo* const track = &GameDatabase::m_pTrackData[i];
		if (track != 0)
		{
			track->m_availableInFrontEnd = track->m_availableInFrontEndDefault;
			track->m_unlocked = track->m_unlockedDefault;
			track->m_played = track->m_playedDefault;
			track->m_new = track->m_newDefault;
			track->m_mirrorUnlocked = track->m_mirrorUnlockedDefault;
			track->m_mirrorPlayed = track->m_mirrorPlayedDefault;
			track->m_mirrorNew = track->m_mirrorNewDefault;
			track->m_staffGhostLevel = track->m_staffGhostLevelDefault;
			track->m_staffGhostLevelMirrored = track->m_staffGhostLevelMirroredDefault;
			track->m_staffGhostsBeaten = track->m_staffGhostsBeatenDefault;
			track->m_staffGhostsBeatenMirrored = track->m_staffGhostsBeatenMirroredDefault;
		}
	}
	for (unsigned int i = 0; i < GameDatabase::m_uNumWTChapters; ++i)
	{
		WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[i];
		if (chapter != 0)
		{
			chapter->m_unlocked = chapter->m_unlockedDefault;
			chapter->m_new = chapter->m_newDefault;
			chapter->m_played = chapter->m_playedDefault;
			// its 24 nodes
			for (unsigned int node = 0; node < 24; ++node)
			{
				WTBaseNodeInfo& info = chapter->m_nodes[node];
				info.m_unlocked = info.m_initialUnlocked;
				info.m_played = info.m_initialPlayed;
				info.m_new = info.m_initialNew;
				info.m_stars = info.m_initialStars;
			}
		}
	}
	for (unsigned int i = 0; i < GameDatabase::m_uNumGPS; ++i)
	{
		GPInfo* const grandPrix = GameDatabase::m_pGPInfo[i];
		if (grandPrix != 0)
		{
			grandPrix->m_unlocked = grandPrix->m_unlockedDefault;
			grandPrix->m_played = grandPrix->m_playedDefault;
			grandPrix->m_new = grandPrix->m_newDefault;
			grandPrix->m_bestPositions[0] = grandPrix->m_bestPositionsDefault[0];
			grandPrix->m_bestPositions[1] = grandPrix->m_bestPositionsDefault[1];
			grandPrix->m_bestPositions[2] = grandPrix->m_bestPositionsDefault[2];
			grandPrix->m_bestPositions[3] = grandPrix->m_bestPositionsDefault[3];
			grandPrix->m_bestTime = grandPrix->m_bestTimeDefault;
		}
	}
	for (unsigned int i = 0; i < GameDatabase::m_uNumEvents; ++i)
	{
		EventInfo* const event = &GameDatabase::m_pEventData[i];
		if (event != 0)
		{
			event->m_unlocked = event->m_unlockedDefault;
			event->m_played = event->m_playedDefault;
			event->m_new = event->m_newDefault;
			event->m_availableInFrontEnd = event->m_availableInFrontEndDefault;
			event->m_availableInCustomGame = event->m_availableInCustomGameDefault;
			event->m_wiiUOnly = event->m_wiiUOnlyDefault;
		}
	}
}

void cASNProfile::SetBrightness(unsigned int brightness, bool store)
{
	if (store)
	{
		m_brightness = brightness;
	}
	if (g_cASNProfile_BrightnessHook != 0)
	{
		g_cASNProfile_BrightnessHook(brightness);
	}
}

// stores a ghost in the slot of the same track / mirror setting, or else in the first free slot
bool cASNProfile::WriteGhostData(unsigned int track, float time, unsigned int character, void* data, unsigned int size, bool mirrored)
{
	if (size < kGhostDataMax)
	{
		for (unsigned int i = 0; i < kNumGhosts; ++i)
		{
			ProfileGhost& slot = m_ghosts[i];
			if ((track == slot.m_track && (static_cast<unsigned char>(slot.m_flags) & kGhostFlag_Mirrored) == static_cast<unsigned char>(mirrored)) || slot.m_track == 0)
			{
				const unsigned int rank = m_ghosts[i].m_rank;
				memset(&m_ghosts[i], 0, kGhostSize);
				m_ghosts[i].m_track = track;
				m_ghosts[i].m_time = time;
				m_ghosts[i].m_character = character;
				m_ghosts[i].m_flags = (static_cast<unsigned int>(mirrored) & kGhostFlag_Mirrored) |
					(m_ghosts[i].m_flags & ~(kGhostFlag_Mirrored | (kGhostFlag_FormatMask & ~kGhostFlag_Format))) | kGhostFlag_Format;
				m_ghosts[i].m_rank = rank;
				memcpy(m_ghosts[i].m_data, data, size);
				return true;
			}
		}
	}
	return false;
}

// copies the stored ghost of the track into the buffer (when it holds 0x3000 bytes)
bool cASNProfile::ReadGhostData(unsigned int track, void* buffer, unsigned int size, bool mirrored)
{
	if (size >= kGhostDataMax)
	{
		for (unsigned int i = 0; i < kNumGhosts; ++i)
		{
			if (track == m_ghosts[i].m_track && (static_cast<unsigned char>(m_ghosts[i].m_flags) & kGhostFlag_Mirrored) == static_cast<unsigned char>(mirrored) && (m_ghosts[i].m_flags & kGhostFlag_FormatMask) == 8)
			{
				memcpy(buffer, m_ghosts[i].m_data, kGhostDataMax);
				return true;
			}
		}
	}
	return false;
}

bool cASNProfile::GetGhostTime(unsigned int track, float& time, bool mirrored)
{
	for (unsigned int i = 0; i < kNumGhosts; ++i)
	{
		if (track == m_ghosts[i].m_track && (static_cast<unsigned char>(m_ghosts[i].m_flags) & kGhostFlag_Mirrored) == static_cast<unsigned char>(mirrored) &&
			(m_ghosts[i].m_flags & kGhostFlag_FormatMask) == 8)
		{
			time = m_ghosts[i].m_time;
			return true;
		}
	}
	return false;
}

bool cASNProfile::GetGhostCharacter(unsigned int track, unsigned int& character, bool mirrored)
{
	for (unsigned int i = 0; i < kNumGhosts; ++i)
	{
		if (track == m_ghosts[i].m_track && (static_cast<unsigned char>(m_ghosts[i].m_flags) & kGhostFlag_Mirrored) == static_cast<unsigned char>(mirrored) &&
			(m_ghosts[i].m_flags & kGhostFlag_FormatMask) == 8)
		{
			character = m_ghosts[i].m_character;
			return true;
		}
	}
	return false;
}

void* cASNProfile::GetSaveDataPtr()
{
	return &m_saveData;
}

bool cASNProfile::ReadGhostLeaderboardRank(unsigned int track, unsigned int& rank, bool mirrored)
{
	for (unsigned int i = 0; i < kNumGhosts; ++i)
	{
		const ProfileGhost& slot = m_ghosts[i];
		if (track == slot.m_track && (static_cast<unsigned char>(slot.m_flags) & kGhostFlag_Mirrored) == static_cast<unsigned char>(mirrored) &&
			(slot.m_flags & kGhostFlag_FormatMask) == 8)
		{
			rank = m_ghosts[i].m_rank;
			return 1;
		}
	}
	return 0;
}

// the leaderboard rank of the ghost slot of a track (or the first free slot)
bool cASNProfile::WriteGhostLeaderboardRank(unsigned int track, unsigned int rank, bool mirrored)
{
	unsigned int i = 0;
	while ((track != m_ghosts[i].m_track || (static_cast<unsigned char>(m_ghosts[i].m_flags) & kGhostFlag_Mirrored) != static_cast<unsigned char>(mirrored)) &&
		m_ghosts[i].m_track != 0)
	{
		++i;
		if (i >= 48)
		{
			return 0;
		}
	}
	m_ghosts[i].m_rank = rank;
	return 1;
}

// the staff ghost level beaten on a track (stored in the record of the ghost slot's index, or the
// first free one)
bool cASNProfile::WriteGhostStaffLevel(unsigned int track, unsigned int level, bool mirrored)
{
	for (unsigned int i = 0; i < 48; ++i)
	{
		if ((track == m_staffGhosts[i].m_track && (static_cast<unsigned char>(m_ghosts[i].m_flags) & kGhostFlag_Mirrored) == static_cast<unsigned char>(mirrored)) ||
			m_staffGhosts[i].m_track == 0)
		{
			m_staffGhosts[i] = ProfileStaffGhost();
			m_staffGhosts[i].m_track = track;
			m_staffGhosts[i].m_level = level;
			m_staffGhosts[i].m_mirrored = mirrored;
			return 1;
		}
	}
	return 0;
}

bool cASNProfile::ReadGhostStaffLevel(unsigned int track, unsigned int* level, bool mirrored)
{
	for (unsigned int i = 0; i < kNumGhosts; ++i)
	{
		if (track == m_staffGhosts[i].m_track && (static_cast<unsigned char>(m_ghosts[i].m_flags) & kGhostFlag_Mirrored) == static_cast<unsigned char>(mirrored))
		{
			*level = m_staffGhosts[i].m_level;
			return 1;
		}
	}
	return 0;
}

// puts the saved progress back: characters, tracks (with the ghost results), chapters, chapter
// events, grands prix and game modes; then the DLC characters' mods, the sticker statistics, the
// alternative control, the volumes, communication, microphone and user options; an old save's
// track results are cleared
void cASNProfile::OnLoad()
{
	ms_playTime.Clear();
	for (unsigned int i = 0; i < kNumSavedCharacters; ++i)
	{
		const unsigned int hash = m_unlockedCharacters[i].m_hash;
		if (hash != 0)
		{
			RacerInfo* const racer = GameDatabase::GetRacer(hash);
			if (racer != 0)
			{
				racer->m_progressValue = m_unlockedCharacters[i].m_value;
				racer->m_unlocked = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedCharacters; ++i)
	{
		const unsigned int hash = m_playedCharacters[i];
		if (hash != 0)
		{
			RacerInfo* const racer = GameDatabase::GetRacer(hash);
			if (racer != 0)
			{
				racer->m_played = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedCharacters; ++i)
	{
		const unsigned int hash = m_newCharacters[i];
		if (hash != 0)
		{
			RacerInfo* const racer = GameDatabase::GetRacer(hash);
			if (racer != 0)
			{
				racer->m_new = false;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedCharacters; ++i)
	{
		const unsigned int hash = m_characterLevels[i].m_hash;
		if (hash != 0)
		{
			RacerInfo* const racer = GameDatabase::GetRacer(hash);
			if (racer != 0)
			{
				racer->m_unlockedMods = m_characterLevels[i].m_value;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_unlockedTracks[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_unlocked = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_playedTracks[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_played = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_newTracks[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_new = false;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_unlockedMirroredTracks[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_mirrorUnlocked = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_playedMirroredTracks[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_mirrorPlayed = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_newMirroredTracks[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_mirrorNew = false;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_trackFlagsA[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_staffGhostsBeaten = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedTracks; ++i)
	{
		const unsigned int hash = m_trackFlagsB[i];
		if (hash != 0)
		{
			TrackInfo* const track = GameDatabase::GetTrack(hash);
			if (track != 0)
			{
				track->m_staffGhostsBeatenMirrored = true;
			}
		}
	}

	// each track's ghost results (normal and mirrored), 4 when the track's flag says it is complete
	for (unsigned int t = 0; t < kNumSavedTracks; ++t)
	{
		TrackInfo* const track = GameDatabase::GetTrackFromIndex(t);
		if (track == 0)
		{
			continue;
		}
		for (unsigned int g = 0; g < 48; ++g)
		{
			if (track->m_nameHash == m_staffGhosts[g].m_track && (static_cast<unsigned char>(m_ghosts[g].m_flags) & kGhostFlag_Mirrored) == 0)
			{
				int result = m_staffGhosts[g].m_level;
				if (track->m_staffGhostsBeaten)
				{
					result = 4;
				}
				track->m_staffGhostLevel = result;
				break;
			}
		}
		for (unsigned int g = 0; g < 48; ++g)
		{
			if (track->m_nameHash == m_staffGhosts[g].m_track && (static_cast<unsigned char>(m_ghosts[g].m_flags) & kGhostFlag_Mirrored) == 1)
			{
				int result = m_staffGhosts[g].m_level;
				if (track->m_staffGhostsBeatenMirrored)
				{
					result = 4;
				}
				track->m_staffGhostLevelMirrored = result;
				break;
			}
		}
	}

	for (unsigned int i = 0; i < kNumSavedChapters; ++i)
	{
		const unsigned int hash = m_unlockedChapters[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
		{
			if (GameDatabase::m_pWTChapterInfo[c]->m_nameHash == hash)
			{
				GameDatabase::m_pWTChapterInfo[c]->m_unlocked = true;
				break;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedChapters; ++i)
	{
		const unsigned int hash = m_playedChapters[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
		{
			if (GameDatabase::m_pWTChapterInfo[c]->m_nameHash == hash)
			{
				GameDatabase::m_pWTChapterInfo[c]->m_played = true;
				break;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedChapters; ++i)
	{
		const unsigned int hash = m_newChapters[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int c = 0; c < GameDatabase::m_uNumWTChapters; ++c)
		{
			if (GameDatabase::m_pWTChapterInfo[c]->m_nameHash == hash)
			{
				GameDatabase::m_pWTChapterInfo[c]->m_new = false;
				break;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedChapterEvents; ++i)
	{
		const unsigned int hash = m_unlockedEvents[i];
		if (hash == 0)
		{
			continue;
		}
		WTBaseNodeInfo* const event = FindChapterEvent(hash);
		if (event != 0)
		{
			event->m_unlocked = true;
		}
	}
	for (unsigned int i = 0; i < kNumSavedChapterEvents; ++i)
	{
		const unsigned int hash = m_playedEvents[i];
		if (hash == 0)
		{
			continue;
		}
		WTBaseNodeInfo* const event = FindChapterEvent(hash);
		if (event != 0)
		{
			event->m_played = true;
		}
	}
	for (unsigned int i = 0; i < kNumSavedChapterEvents; ++i)
	{
		const unsigned int hash = m_newEvents[i];
		if (hash == 0)
		{
			continue;
		}
		WTBaseNodeInfo* const event = FindChapterEvent(hash);
		if (event != 0)
		{
			event->m_new = false;
		}
	}
	for (unsigned int i = 0; i < kNumSavedChapterEvents; ++i)
	{
		const unsigned int hash = m_eventStars[i].m_hash;
		if (hash == 0)
		{
			continue;
		}
		WTBaseNodeInfo* const event = FindChapterEvent(hash);
		if (event != 0)
		{
			event->m_stars = m_eventStars[i].m_value;
		}
	}

	for (unsigned int i = 0; i < kNumSavedGPs; ++i)
	{
		const unsigned int hash = m_unlockedGPs[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int g = 0; g < GameDatabase::m_uNumGPS; ++g)
		{
			if (GameDatabase::m_pGPInfo[g]->m_nameHash == hash)
			{
				GameDatabase::m_pGPInfo[g]->m_unlocked = true;
				break;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedGPs; ++i)
	{
		const unsigned int hash = m_playedGPs[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int g = 0; g < GameDatabase::m_uNumGPS; ++g)
		{
			if (GameDatabase::m_pGPInfo[g]->m_nameHash == hash)
			{
				GameDatabase::m_pGPInfo[g]->m_played = true;
				break;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedGPs; ++i)
	{
		const unsigned int hash = m_newGPs[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int g = 0; g < GameDatabase::m_uNumGPS; ++g)
		{
			if (GameDatabase::m_pGPInfo[g]->m_nameHash == hash)
			{
				GameDatabase::m_pGPInfo[g]->m_new = false;
				break;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedGPs; ++i)
	{
		GPInfo* const gp = GameDatabase::m_pGPInfo[i];
		const int hash = m_gpResults[i].m_hash;
		if (hash != 0 && gp != 0 && gp->m_nameHash == static_cast<unsigned int>(hash))
		{
			gp->m_bestPositions[0] = m_gpResults[i].m_results[0];
			gp->m_bestPositions[1] = m_gpResults[i].m_results[1];
			gp->m_bestPositions[2] = m_gpResults[i].m_results[2];
			gp->m_bestPositions[3] = m_gpResults[i].m_results[3];
		}
	}
	for (unsigned int i = 0; i < kNumSavedGPs; ++i)
	{
		GPInfo* const gp = GameDatabase::m_pGPInfo[i];
		const int hash = m_gpTimes[i].m_hash;
		if (hash != 0 && gp != 0 && gp->m_nameHash == static_cast<unsigned int>(hash))
		{
			gp->m_bestTime = m_gpTimes[i].m_time;
		}
	}

	for (unsigned int i = 0; i < kNumSavedGameModes; ++i)
	{
		const unsigned int hash = m_unlockedGameModes[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int e = 0; e < GameDatabase::m_uNumEvents; ++e)
		{
			EventInfo* const event = &GameDatabase::m_pEventData[e];
			if (event != 0 && event->m_nameHash == hash)
			{
				event->m_unlocked = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedGameModes; ++i)
	{
		const unsigned int hash = m_playedGameModes[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int e = 0; e < GameDatabase::m_uNumEvents; ++e)
		{
			EventInfo* const event = &GameDatabase::m_pEventData[e];
			if (event != 0 && event->m_nameHash == hash)
			{
				event->m_played = true;
			}
		}
	}
	for (unsigned int i = 0; i < kNumSavedGameModes; ++i)
	{
		const unsigned int hash = m_newGameModes[i];
		if (hash == 0)
		{
			continue;
		}
		for (unsigned int e = 0; e < GameDatabase::m_uNumEvents; ++e)
		{
			EventInfo* const event = &GameDatabase::m_pEventData[e];
			if (event != 0 && event->m_nameHash == hash)
			{
				event->m_new = false;
			}
		}
	}

	// the DLC characters always have every mod
	FeGameDatabaseHelpers::SetCharacterModsBits(Hash("metalsonic"), 0x7F);
	FeGameDatabaseHelpers::SetCharacterModsBits(Hash("yogscast"), 0x7F);
	FeGameDatabaseHelpers::SetCharacterModsBits(Hash("dragon"), 0x7F);

	unsigned int rows = 0;
	const Worksheet* const sheet = GameDatabase::m_StickersExcelData.GetWorksheet("Sheet1");
	if (sheet != 0)
	{
		rows = sheet->m_columnCount;
	}
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetUser(cFrontEndManager::m_MasterPlayerDevice);
	if (user != 0)
	{
		for (unsigned int i = 0; i < rows; ++i)
		{
			Stat_Base* const stat = user->m_stats.GetByIndex(i);
			if (stat != 0)
			{
				static_cast<StatSimple*>(stat)->m_params.m_value = m_stickerStats[i];
			}
		}
	}

	// the command line can force tilt or touch; without a touch screen neither
	if (SeApp::ms_pSingleton->FindCommandLineArg("tilt") != 0)
	{
		m_tiltOn = 1;
		m_altControl = UserControlOptions::kAltControl_Tilt;
	}
	else if (SeApp::ms_pSingleton->FindCommandLineArg("touch") != 0)
	{
		m_tiltOn = 0;
		m_altControl = UserControlOptions::kAltControl_Touch;
	}
	if (g_pTouchScreenDevice == 0)
	{
		m_tiltOn = 0;
		m_altControl = UserControlOptions::kAltControl_Pad;
	}

	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_SFX").AsChar(), static_cast<float>(m_sFXVolume), 0xFFFFFFFF);
	SetSoundEffectsVolume(m_sFXVolume / 100.0f);
	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Music").AsChar(), static_cast<float>(m_musicVolume), 0xFFFFFFFF);
	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Announcer").AsChar(), static_cast<float>(m_announcerVolume), 0xFFFFFFFF);
	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Audience").AsChar(), static_cast<float>(m_audienceVolume), 0xFFFFFFFF);
	if (m_optionsSet == 0)
	{
		m_optionsSet = 1;
		m_communication = 1;
		m_microphoneVolume = 75;
		m_pushToTalk = 1;
	}
	SumoPlatform* const platform = SumoPlatform::GetInstance();
	const int communication = m_communication != 0;
	platform->m_userManager.GetMasterUser()
		->SetAllowedCommunication(communication);
	SoundInputMgr* const microphone = SoundInputMgr::Instance();
	microphone->SetVolume(static_cast<float>(static_cast<unsigned int>(m_microphoneVolume)));
	SlGamepad::ms_bDisableRumble = m_userFlags == 0;
	user->m_controlOptions.m_invertFlight = m_invertFlight;
	user->m_controlOptions.m_rumble = m_userFlags;
	user->m_controlOptions.m_invertStunts = m_invertStunts;
	user->m_controlOptions.m_flightAssist = m_flightAssist;
	user->m_controlOptions.m_tiltOn = m_tiltOn;
	user->m_controlOptions.m_altControl = m_altControl;
	user->m_controlOptions.m_advanced = m_advanced != 0;
	user->m_progressFlags = m_progressFlags;
	user->m_ratedGames = m_savedUserFlag;
	user->m_weightedRating = m_userLuck;
	user->m_rating = m_userSecond;
	if (g_cASNProfile_BrightnessHook != 0)
	{
		g_cASNProfile_BrightnessHook(m_brightness);
	}
	user->m_novicePilot = m_saveVersion & SaveVersion_NovicePilot;
	if ((m_saveVersion & 0xFFFFFFFE) != 6)
	{
		// a save from before the track results were kept: they start again
		memset(m_matchmakingStats, 0, sizeof(m_matchmakingStats));
		memset(m_staffGhosts, 0, sizeof(m_staffGhosts));
		for (unsigned int t = 0; t < kNumSavedTracks; ++t)
		{
			TrackInfo* const track = GameDatabase::GetTrackFromIndex(t);
			if (track != 0)
			{
				track->m_staffGhostsBeaten = false;
				track->m_staffGhostsBeatenMirrored = false;
				track->m_staffGhostLevel = 0;
				track->m_staffGhostLevelMirrored = 0;
			}
		}
	}
}

// the options' defaults (volumes, brightness and microphone at 75, communication on), with the
// alternative control from the command line, sent to the audio and the master user
void cASNProfile::InitialiseOptions()
{
	m_sFXVolume = 75;
	m_musicVolume = 75;
	m_announcerVolume = 75;
	m_audienceVolume = 75;
	m_optionsSet = 1;
	m_communication = 1;
	m_microphoneVolume = 75;
	m_pushToTalk = 1;
	m_brightness = 75;
	m_invertStunts = 0;
	m_flightAssist = 0;
	m_unknown1FF8 = 0;
	m_userFlags = 1;
	m_invertFlight = 0;
	m_advanced = 0;
	m_altControlSet = 0;
	m_lastPlayers = 1;
	m_difficulty2 = 2;
	m_tiltOn = 0;
	m_altControl = UserControlOptions::kAltControl_Pad;
	if (SeApp::ms_pSingleton->FindCommandLineArg("tilt") != 0)
	{
		m_tiltOn = 1;
		m_altControl = UserControlOptions::kAltControl_Tilt;
	}
	else if (SeApp::ms_pSingleton->FindCommandLineArg("touch") != 0)
	{
		m_tiltOn = 0;
		m_altControl = UserControlOptions::kAltControl_Touch;
	}
	if (g_pTouchScreenDevice == 0)
	{
		m_tiltOn = 0;
		m_altControl = UserControlOptions::kAltControl_Pad;
	}
	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_SFX").AsChar(), static_cast<float>(m_sFXVolume), 0xFFFFFFFF);
	SetSoundEffectsVolume(m_sFXVolume / 100.0f);
	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Music").AsChar(), static_cast<float>(m_musicVolume), 0xFFFFFFFF);
	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Announcer").AsChar(), static_cast<float>(m_announcerVolume), 0xFFFFFFFF);
	SlAudio_Wwise::SetRTPCValue(SlStringT<char>("Slider_Audience").AsChar(), static_cast<float>(m_audienceVolume), 0xFFFFFFFF);
	SlGamepad::ms_bDisableRumble = m_userFlags == 0;
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetUser(cFrontEndManager::m_MasterPlayerDevice);
	user->m_controlOptions.m_invertFlight = m_invertFlight;
	user->m_controlOptions.m_rumble = m_userFlags;
	user->m_controlOptions.m_invertStunts = m_invertStunts;
	user->m_controlOptions.m_flightAssist = m_flightAssist;
	user->m_controlOptions.m_tiltOn = m_tiltOn;
	user->m_controlOptions.m_altControl = m_altControl;
	user->m_controlOptions.m_advanced = m_advanced != 0;
	if (g_cASNProfile_BrightnessHook != 0)
	{
		g_cASNProfile_BrightnessHook(m_brightness);
	}
	m_saveVersion = (m_saveVersion & SaveVersion_NovicePilot) | SaveVersion_Current;
}

void cASNProfile::InitialisePlayerGameOptions(unsigned int keepDatabase)
{
	if (keepDatabase == 0)
	{
		ReInitialiseGamedatabase();
	}
	for (int i = 0; i < 10; ++i)
	{
		cWorldTourSelectEvent::m_uiSelectedEvent[i] = -1;
	}
	InitialiseOptions();

	m_totalPlayTime = 0.0f;
	ms_playTime.Clear();
	m_allStarClass = 0;
	m_fruitLuck = 1.0f;
	m_userLuck = 50;
	m_userSecond = 50;
	m_savedUserFlag = 0;
	m_experience = 5;
	m_progressFlags = 0;
	m_difficulty = 1;
	m_retries = 0;
	m_stickers[0] = 999;
	m_stickers[1] = 999;
	m_stickers[2] = 999;
	memset(m_matchmakingStats, 0, sizeof(m_matchmakingStats));
	for (unsigned int i = 0; i < kNumGhosts; ++i)
	{
		memset(&m_ghosts[i], 0, kGhostSize);
		m_ghosts[i].m_rank = 0xFFFFFFFF;
	}
	memset(m_staffGhosts, 0, sizeof(m_staffGhosts));
	m_saveVersion = SaveVersion_Current | SaveVersion_NovicePilot;

	// the bonus characters come with every mod
	FeGameDatabaseHelpers::SetCharacterModsBits(Hash("metalsonic"), 0x7F);
	FeGameDatabaseHelpers::SetCharacterModsBits(Hash("yogscast"), 0x7F);
	FeGameDatabaseHelpers::SetCharacterModsBits(Hash("dragon"), 0x7F);
}

void cASNProfile::Reset()
{
	memset(&m_saveData, 0, kSaveDataSize);
	InitialisePlayerGameOptions(0);
}

cASNProfile::cASNProfile()
{
	memset(&m_saveData, 0, kSaveDataSize);
	SeMemoryCardManager::ms_pSE_RTTI_SINGLETON->Initialise(this);
	InitialisePlayerGameOptions(1);
	if (g_cASNProfile_BrightnessHook != 0)
	{
		g_cASNProfile_BrightnessHook(m_brightness);
	}
}

// stores which characters, tracks, chapters, events, grands prix and game modes are unlocked,
// played and new, the sticker statistics and the master user's settings
void cASNProfile::OnSave()
{
	{
		std::vector<RacerInfo*> racers = FeGameDatabaseHelpers::GetAllUnlockedCharacters(false, false);
		for (unsigned int i = 0; i < racers.size(); ++i)
		{
			m_unlockedCharacters[i].m_hash = racers[i]->m_hash;
			m_unlockedCharacters[i].m_value = static_cast<unsigned int>(racers[i]->m_progressValue);
		}
		racers = FeGameDatabaseHelpers::GetPlayedCharacters(false);
		for (unsigned int i = 0; i < racers.size(); ++i)
		{
			m_playedCharacters[i] = racers[i]->m_hash;
		}
		racers = FeGameDatabaseHelpers::GetAllUnlockedCharacters(false, false);
		unsigned int count = 0;
		for (unsigned int i = 0; i < racers.size(); ++i)
		{
			if (racers[i]->m_new == 0)
			{
				m_newCharacters[count] = racers[i]->m_hash;
				++count;
			}
		}
		racers = FeGameDatabaseHelpers::GetAllCharactersIncludingDLCEventIfNotGot(false);
		for (unsigned int i = 0; i < racers.size(); ++i)
		{
			m_characterLevels[i].m_hash = racers[i]->m_hash;
			m_characterLevels[i].m_value = racers[i]->m_unlockedMods;
		}
	}
	{
		std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetUnlockedTracks();
		for (unsigned int i = 0; i < tracks.size(); ++i)
		{
			m_unlockedTracks[i] = tracks[i]->m_nameHash;
		}
		tracks = FeGameDatabaseHelpers::GetPlayedTracks(false);
		for (unsigned int i = 0; i < tracks.size(); ++i)
		{
			m_playedTracks[i] = tracks[i]->m_nameHash;
		}
		tracks = FeGameDatabaseHelpers::GetUnlockedTracks();
		unsigned int count = 0;
		for (unsigned int i = 0; i < tracks.size(); ++i)
		{
			if (tracks[i]->m_new == 0)
			{
				m_newTracks[count] = tracks[i]->m_nameHash;
				++count;
			}
		}
		std::vector<TrackInfo*> mirrored = FeGameDatabaseHelpers::GetUnlockedMirroredTracks();
		for (unsigned int i = 0; i < mirrored.size(); ++i)
		{
			m_unlockedMirroredTracks[i] = mirrored[i]->m_nameHash;
		}
		mirrored = FeGameDatabaseHelpers::GetPlayedMirroredTracks(false);
		for (unsigned int i = 0; i < mirrored.size(); ++i)
		{
			m_playedMirroredTracks[i] = mirrored[i]->m_nameHash;
		}
		mirrored = FeGameDatabaseHelpers::GetUnlockedMirroredTracks();
		count = 0;
		for (unsigned int i = 0; i < mirrored.size(); ++i)
		{
			if (mirrored[i]->m_new == 0)
			{
				m_newMirroredTracks[count] = mirrored[i]->m_nameHash;
				++count;
			}
		}
		mirrored = FeGameDatabaseHelpers::GetUnlockedTracks();
		for (unsigned int i = 0; i < mirrored.size(); ++i)
		{
			if (mirrored[i]->m_staffGhostsBeaten != 0)
			{
				m_trackFlagsA[i] = mirrored[i]->m_nameHash;
			}
		}
		mirrored = FeGameDatabaseHelpers::GetUnlockedMirroredTracks();
		for (unsigned int i = 0; i < mirrored.size(); ++i)
		{
			if (mirrored[i]->m_staffGhostsBeatenMirrored != 0)
			{
				m_trackFlagsB[i] = mirrored[i]->m_nameHash;
			}
		}
	}
	{
		std::vector<WTChapterInfo*> chapters = FeGameDatabaseHelpers::GetUnlockedWTChapters();
		for (unsigned int i = 0; i < chapters.size(); ++i)
		{
			m_unlockedChapters[i] = chapters[i]->m_nameHash;
		}
		chapters = FeGameDatabaseHelpers::GetPlayedWTChapters();
		for (unsigned int i = 0; i < chapters.size(); ++i)
		{
			m_playedChapters[i] = chapters[i]->m_nameHash;
		}
		chapters = FeGameDatabaseHelpers::GetUnlockedWTChapters();
		unsigned int count = 0;
		for (unsigned int i = 0; i < chapters.size(); ++i)
		{
			if (chapters[i]->m_new == 0)
			{
				m_newChapters[count] = chapters[i]->m_nameHash;
				++count;
			}
		}

		std::vector<WTChapterInfo*> unlocked = FeGameDatabaseHelpers::GetUnlockedWTChapters();
		count = 0;
		for (unsigned int c = 0; c < unlocked.size(); ++c)
		{
			std::vector<WTBaseNodeInfo*> events = FeGameDatabaseHelpers::GetUnlockedWTChaptersEvents(unlocked[c]->m_nameHash);
			for (unsigned int e = 0; e < events.size(); ++e)
			{
				m_unlockedEvents[(count + e)] = events[e]->m_nameHash;
			}
			count += events.size();
		}
		unlocked = FeGameDatabaseHelpers::GetPlayedWTChapters();
		count = 0;
		for (unsigned int c = 0; c < unlocked.size(); ++c)
		{
			std::vector<WTBaseNodeInfo*> events = FeGameDatabaseHelpers::GetPlayedWTChaptersEvents(unlocked[c]->m_nameHash);
			for (unsigned int e = 0; e < events.size(); ++e)
			{
				m_playedEvents[(count + e)] = events[e]->m_nameHash;
			}
			count += events.size();
		}
		unlocked = FeGameDatabaseHelpers::GetUnlockedWTChapters();
		count = 0;
		for (unsigned int c = 0; c < unlocked.size(); ++c)
		{
			std::vector<WTBaseNodeInfo*> events = FeGameDatabaseHelpers::GetPlayedWTChaptersEvents(unlocked[c]->m_nameHash);
			for (unsigned int e = 0; e < events.size(); ++e)
			{
				if (events[e]->m_new == 0)
				{
					m_newEvents[count] = events[e]->m_nameHash;
					++count;
				}
			}
		}
		unlocked = FeGameDatabaseHelpers::GetUnlockedWTChapters();
		count = 0;
		for (unsigned int c = 0; c < unlocked.size(); ++c)
		{
			std::vector<WTBaseNodeInfo*> events = FeGameDatabaseHelpers::GetUnlockedWTChaptersEvents(unlocked[c]->m_nameHash);
			for (unsigned int e = 0; e < events.size(); ++e)
			{
				m_eventStars[(count + e)].m_hash = events[e]->m_nameHash;
				m_eventStars[(count + e)].m_value = events[e]->m_stars;
			}
			count += events.size();
		}
	}
	{
		std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetUnlockedGPs();
		for (unsigned int i = 0; i < gps.size(); ++i)
		{
			m_unlockedGPs[i] = gps[i]->m_nameHash;
		}
		gps = FeGameDatabaseHelpers::GetPlayedGPs();
		for (unsigned int i = 0; i < gps.size(); ++i)
		{
			m_playedGPs[i] = gps[i]->m_nameHash;
		}
		gps = FeGameDatabaseHelpers::GetUnlockedGPs();
		unsigned int count = 0;
		for (unsigned int i = 0; i < gps.size(); ++i)
		{
			if (gps[i]->m_new == 0)
			{
				m_newGPs[count] = gps[i]->m_nameHash;
				++count;
			}
		}
		gps = FeGameDatabaseHelpers::GetUnlockedGPs();
		for (unsigned int i = 0; i < gps.size(); ++i)
		{
			m_gpResults[i].m_hash = gps[i]->m_nameHash;
			m_gpResults[i].m_results[0] = gps[i]->m_bestPositions[0];
			m_gpResults[i].m_results[1] = gps[i]->m_bestPositions[1];
			m_gpResults[i].m_results[2] = gps[i]->m_bestPositions[2];
			m_gpResults[i].m_results[3] = gps[i]->m_bestPositions[3];
		}
		gps = FeGameDatabaseHelpers::GetUnlockedGPs();
		for (unsigned int i = 0; i < gps.size(); ++i)
		{
			m_gpTimes[i].m_hash = gps[i]->m_nameHash;
			m_gpTimes[i].m_time = gps[i]->m_bestTime;
		}
	}
	{
		std::vector<EventInfo*> modes = FeGameDatabaseHelpers::GetAllUnlockedGameModes();
		for (unsigned int i = 0; i < modes.size(); ++i)
		{
			m_unlockedGameModes[i] = modes[i]->m_nameHash;
		}
		modes = FeGameDatabaseHelpers::GetAllPlayedGameModes();
		for (unsigned int i = 0; i < modes.size(); ++i)
		{
			m_playedGameModes[i] = modes[i]->m_nameHash;
		}
		modes = FeGameDatabaseHelpers::GetAllUnlockedGameModes();
		unsigned int count = 0;
		for (unsigned int i = 0; i < modes.size(); ++i)
		{
			if (!modes[i]->m_new)
			{
				m_newGameModes[count] = modes[i]->m_nameHash;
				++count;
			}
		}
	}

	// the sticker statistics of the master user (one per row of the stickers sheet)
	unsigned int rows = 0;
	const Worksheet* const sheet = GameDatabase::m_StickersExcelData.GetWorksheet("Sheet1");
	if (sheet != 0)
	{
		rows = sheet->m_columnCount;
	}
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetUser(cFrontEndManager::m_MasterPlayerDevice);
	if (user != 0)
	{
		for (unsigned int i = 0; i < rows; ++i)
		{
			Stat_Base* const stat = user->m_stats.GetByIndex(i);
			if (stat != 0)
			{
				int value;
				stat->m_pParams->GetValue(&value);
				m_stickerStats[i] = value;
			}
		}
	}
	// the user's settings
	m_invertFlight = user->m_controlOptions.m_invertFlight != 0;
	m_userFlags = user->m_controlOptions.m_rumble != 0;
	m_invertStunts = user->m_controlOptions.m_invertStunts != 0;
	m_flightAssist = user->m_controlOptions.m_flightAssist != 0;
	m_tiltOn = (user->m_controlOptions.m_tiltOn != 0 || user->m_controlOptions.m_altControl != UserControlOptions::kAltControl_Pad) ? 1 : 0;
	m_altControlSet = 1;
	m_advanced = user->m_controlOptions.m_advanced != 0;
	m_progressWords[1] = user->m_progressWords[1];   // the two halves, high first
	m_progressWords[0] = user->m_progressWords[0];
	m_savedUserFlag = user->m_ratedGames;
	m_userLuck = user->m_weightedRating;
	m_userSecond = user->m_rating;
	m_saveVersion = (static_cast<unsigned int>(user->m_novicePilot) & SaveVersion_NovicePilot) | SaveVersion_Current;
}
