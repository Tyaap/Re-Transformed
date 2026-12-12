// SaveData.cpp: the save file: the profile's data (cASNProfile from its saved data on, kSaveDataSize bytes) is written and
// read back as it is, with the ghost recordings in it, which are also shared online (ZeitgeistFile).
// Changing one of these sizes or member offsets breaks reading that data.

#include <stddef.h>

#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/ASNProfileSave.h"
#include "Libraries/Race/Source/RacingGame/ZeitgeistTypes.h"
#include "Libraries/Race/Source/ZeitgeistFile.h"
#include "SlMaths/Common/SlQuaternion.h"

// Libraries/Race/Source/Frontend/cASNProfile.h
static_assert(sizeof(SeMemoryCardSave) == 0x4, "layout of SeMemoryCardSave");
static_assert(sizeof(cASNProfile) == 0x92658, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknown4) == 0x4, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_saveData) == 0x8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_pad9) == 0x9, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknownC) == 0xC, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unlockedChapters) == 0x10, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_playedChapters) == 0x30, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_newChapters) == 0x50, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unlockedEvents) == 0x70, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_playedEvents) == 0x370, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_newEvents) == 0x670, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_eventStars) == 0x970, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_retries) == 0xF70, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_starsSeen) == 0xF74, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknownF78) == 0xF78, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_bonusStars) == 0xF7C, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_difficulty) == 0xF80, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_allStarClass) == 0xF84, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_allStarDifficultyUnlocked) == 0xF85, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_allStarsSeen) == 0xF86, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unlockedCharacters) == 0xF88, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_playedCharacters) == 0x10A0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_newCharacters) == 0x112C, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_characterLevels) == 0x11B8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unlockedTracks) == 0x12D0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_playedTracks) == 0x1398, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_newTracks) == 0x1460, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_trackFlagsA) == 0x1528, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_trackFlagsB) == 0x15F0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unlockedMirroredTracks) == 0x16B8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_playedMirroredTracks) == 0x1780, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_newMirroredTracks) == 0x1848, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unlockedGPs) == 0x1910, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_playedGPs) == 0x1940, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_newGPs) == 0x1970, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_gpResults) == 0x19A0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_gpTimes) == 0x1A90, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unlockedGameModes) == 0x1AF0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_pushToTalk) == 0x1BB0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_communication) == 0x1BB4, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_playedGameModes) == 0x1BB8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknown1C78) == 0x1C78, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_microphoneVolume) == 0x1C7C, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_newGameModes) == 0x1C80, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknown1D40) == 0x1D40, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_optionsSet) == 0x1D44, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_nextTip) == 0x1D48, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_racesFinished) == 0x1D4C, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_racesSucceeded) == 0x1D50, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_characterXP) == 0x1D54, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_totalPlayTime) == 0x1DE0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknown1DE4) == 0x1DE4, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_experience) == 0x1DE8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_stickers) == 0x1DEC, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_stickerStats) == 0x1DF8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_sFXVolume) == 0x1FD8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_musicVolume) == 0x1FDC, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_announcerVolume) == 0x1FE0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_audienceVolume) == 0x1FE4, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_brightness) == 0x1FE8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_altControl) == 0x1FEC, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_lastPlayers) == 0x1FF0, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_difficulty2) == 0x1FF4, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknown1FF8) == 0x1FF8, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_userFlags) == 0x1FF9, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_invertFlight) == 0x1FFA, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_advanced) == 0x1FFB, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_tiltOn) == 0x1FFC, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_invertStunts) == 0x1FFD, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_flightAssist) == 0x1FFE, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_altControlSet) == 0x1FFF, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_matchmakingStats) == 0x2000, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_ghosts) == 0x203C, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_staffGhosts) == 0x923FC, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_unknown9263C) == 0x9263C, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_progressFlags) == 0x92640, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_progressWords) == 0x92640, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_userLuck) == 0x92648, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_userSecond) == 0x92649, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_fruitLuck) == 0x9264C, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_savedUserFlag) == 0x92650, "layout of cASNProfile");
static_assert(offsetof(cASNProfile, m_saveVersion) == 0x92654, "layout of cASNProfile");

// Libraries/Race/Source/RacingGame/ASNProfileSave.h
static_assert(sizeof(ProfileGhost) == 0x3014, "layout of ProfileGhost");
static_assert(offsetof(ProfileGhost, m_track) == 0x0, "layout of ProfileGhost");
static_assert(offsetof(ProfileGhost, m_flags) == 0x4, "layout of ProfileGhost");
static_assert(offsetof(ProfileGhost, m_time) == 0x8, "layout of ProfileGhost");
static_assert(offsetof(ProfileGhost, m_character) == 0xC, "layout of ProfileGhost");
static_assert(offsetof(ProfileGhost, m_rank) == 0x10, "layout of ProfileGhost");
static_assert(offsetof(ProfileGhost, m_data) == 0x14, "layout of ProfileGhost");
static_assert(sizeof(ProfileSavedGP) == 0x14, "layout of ProfileSavedGP");
static_assert(offsetof(ProfileSavedGP, m_hash) == 0x0, "layout of ProfileSavedGP");
static_assert(offsetof(ProfileSavedGP, m_results) == 0x4, "layout of ProfileSavedGP");
static_assert(sizeof(ProfileSavedPair) == 0x8, "layout of ProfileSavedPair");
static_assert(offsetof(ProfileSavedPair, m_hash) == 0x0, "layout of ProfileSavedPair");
static_assert(offsetof(ProfileSavedPair, m_value) == 0x4, "layout of ProfileSavedPair");
static_assert(offsetof(ProfileSavedPair, m_time) == 0x4, "layout of ProfileSavedPair");
static_assert(sizeof(ProfileStaffGhost) == 0xC, "layout of ProfileStaffGhost");
static_assert(offsetof(ProfileStaffGhost, m_track) == 0x0, "layout of ProfileStaffGhost");
static_assert(offsetof(ProfileStaffGhost, m_mirrored) == 0x4, "layout of ProfileStaffGhost");
static_assert(offsetof(ProfileStaffGhost, m_level) == 0x8, "layout of ProfileStaffGhost");

// Libraries/Race/Source/RacingGame/ZeitgeistTypes.h
static_assert(sizeof(ZeitgeistModeChange) == 0x8, "layout of ZeitgeistModeChange");
static_assert(offsetof(ZeitgeistModeChange, m_time) == 0x0, "layout of ZeitgeistModeChange");
static_assert(offsetof(ZeitgeistModeChange, m_driveMode) == 0x4, "layout of ZeitgeistModeChange");
static_assert(sizeof(ZeitgeistSample) == 0x20, "layout of ZeitgeistSample");
static_assert(offsetof(ZeitgeistSample, m_position) == 0x0, "layout of ZeitgeistSample");
static_assert(offsetof(ZeitgeistSample, m_rotation) == 0x10, "layout of ZeitgeistSample");

// Libraries/Race/Source/ZeitgeistFile.h
static_assert(sizeof(ZeitgeistFileHeader) == 0x28, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_numEvents) == 0x0, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_numSamples) == 0x4, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_compressedSize) == 0x8, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_rawSize) == 0xC, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_characterHash) == 0x10, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_packedRate) == 0x14, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_packedLength) == 0x18, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_reserved) == 0x1C, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_bigEndian) == 0x24, "layout of ZeitgeistFileHeader");
static_assert(offsetof(ZeitgeistFileHeader, m_pad) == 0x25, "layout of ZeitgeistFileHeader");
static_assert(sizeof(ZeitgeistPackedSample) == 0xC, "layout of ZeitgeistPackedSample");
static_assert(offsetof(ZeitgeistPackedSample, m_direction) == 0x0, "layout of ZeitgeistPackedSample");
static_assert(offsetof(ZeitgeistPackedSample, m_rotation) == 0x4, "layout of ZeitgeistPackedSample");
static_assert(offsetof(ZeitgeistPackedSample, m_length) == 0x8, "layout of ZeitgeistPackedSample");
static_assert(offsetof(ZeitgeistPackedSample, m_pad) == 0xA, "layout of ZeitgeistPackedSample");

// SlMaths/Common/SlQuaternion.h
static_assert(sizeof(SlSimdMath::SlQuaternion) == 0x10, "layout of SlSimdMath::SlQuaternion");
