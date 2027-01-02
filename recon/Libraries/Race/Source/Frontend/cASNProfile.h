#pragma once
#include "Libraries/Race/Source/RacingGame/ASNProfileSave.h"
#include "Libraries/Race/Source/PlayTimeCounter.h"

class SeMemoryCardSave
{
public:
	virtual ~SeMemoryCardSave() {} // 0x006E9060
	virtual void * GetSaveDataPtr() = 0;
	virtual int GetSaveDataSize() = 0;
};

// m_saveVersion: the version, bit 0 the novice pilot option. Guessed: the names.
enum
{
	SaveVersion_NovicePilot = 1,
	SaveVersion_Current = 6
};

class cASNProfile : public SeMemoryCardSave
{
public:
	// m_nextTip: the loading screens show the help tips TIP_11 .. TIP_46 in turn. Guessed: the names.
	enum
	{
		kFirstTip = 10,
		kLastTip = 45
	};
	// m_matchmakingStats: a list (Network_GetMatchmakingGameIndex; in order) of five counts.
	// Guessed: the names.
	enum
	{
		kMatchmaking_Race = 0,
		kMatchmaking_Battle = 1,
		kMatchmaking_LuckyDip = 2
	};
	enum
	{
		kOnlineStats_Rating = 0,
		kOnlineStats_Rank = 1,
		kOnlineStats_Wins = 2,
		kOnlineStats_Games = 3,
		kOnlineStats_TopThree = 4
	};

	// not in the original: the part of a second not in m_totalPlayTime yet; not saved
	static PlayTimeCounter ms_playTime;

	virtual void* GetSaveDataPtr() override; // 0x004844A0
	virtual int GetSaveDataSize() override; // 0x006E7670

	static void ReInitialiseGamedatabase();  // 0x006E7680
	void SetBrightness(unsigned int brightness, bool store);  // 0x006E78B0
	bool WriteGhostData(unsigned int track, float time, unsigned int character, void* data, unsigned int size, bool mirrored);  // 0x006E78E0
	bool ReadGhostData(unsigned int track, void* buffer, unsigned int size, bool mirrored);  // 0x006E79B0
	bool GetGhostTime(unsigned int track, float& time, bool mirrored);  // 0x006E7A30
	bool GetGhostCharacter(unsigned int track, unsigned int& character, bool mirrored);  // 0x006E7A90
	bool ReadGhostLeaderboardRank(unsigned int track, unsigned int& rank, bool mirrored);  // 0x006E7AF0
	bool WriteGhostLeaderboardRank(unsigned int track, unsigned int rank, bool mirrored);  // 0x006E7B50
	bool WriteGhostStaffLevel(unsigned int track, unsigned int level, bool mirrored);  // 0x006E7BB0
	bool ReadGhostStaffLevel(unsigned int track, unsigned int* level, bool mirrored);  // 0x006E7C30
	void OnLoad();  // 0x006E7C90
	void InitialiseOptions();  // 0x006E89F0
	void InitialisePlayerGameOptions(unsigned int keepDatabase);  // 0x006E8DD0
	void Reset();  // 0x006E8F40
	cASNProfile();  // 0x006E8FD0
	void OnSave();  // 0x006E90A0

	char m_unknown4[sizeof(void*)]; // +0x4 (the saved data starts at a multiple of 8 in 64-bit too: m_progressFlags stays where it is in the file)
	char m_saveData; // +0x8
	char m_pad9[0x3];
	char m_unknownC[0x4];
	unsigned int m_unlockedChapters[8]; // +0x10
	unsigned int m_playedChapters[8]; // +0x30
	unsigned int m_newChapters[8]; // +0x50
	unsigned int m_unlockedEvents[192]; // +0x70
	unsigned int m_playedEvents[192]; // +0x370
	unsigned int m_newEvents[192]; // +0x670
	ProfileSavedPair m_eventStars[192]; // +0x970
	int m_retries; // +0xF70
	int m_starsSeen; // +0xF74
	char m_unknownF78[0x4];
	int m_bonusStars; // +0xF7C
	unsigned int m_difficulty; // +0xF80
	char m_allStarClass; // +0xF84
	char m_allStarDifficultyUnlocked; // +0xF85
	char m_allStarsSeen; // +0xF86
	ProfileSavedPair m_unlockedCharacters[35]; // +0xF88
	unsigned int m_playedCharacters[35]; // +0x10A0
	unsigned int m_newCharacters[35]; // +0x112C
	ProfileSavedPair m_characterLevels[35]; // +0x11B8
	unsigned int m_unlockedTracks[50]; // +0x12D0
	unsigned int m_playedTracks[50]; // +0x1398
	unsigned int m_newTracks[50]; // +0x1460
	unsigned int m_trackFlagsA[50]; // +0x1528
	unsigned int m_trackFlagsB[50]; // +0x15F0
	unsigned int m_unlockedMirroredTracks[50]; // +0x16B8
	unsigned int m_playedMirroredTracks[50]; // +0x1780
	unsigned int m_newMirroredTracks[50]; // +0x1848
	unsigned int m_unlockedGPs[12]; // +0x1910
	unsigned int m_playedGPs[12]; // +0x1940
	unsigned int m_newGPs[12]; // +0x1970
	ProfileSavedGP m_gpResults[12]; // +0x19A0
	ProfileSavedPair m_gpTimes[12]; // +0x1A90
	unsigned int m_unlockedGameModes[48]; // +0x1AF0
	int m_pushToTalk; // +0x1BB0
	int m_communication; // +0x1BB4
	unsigned int m_playedGameModes[48]; // +0x1BB8
	char m_unknown1C78[0x4];
	int m_microphoneVolume; // +0x1C7C
	unsigned int m_newGameModes[48]; // +0x1C80
	char m_unknown1D40[0x4];
	int m_optionsSet; // +0x1D44
	unsigned int m_nextTip; // +0x1D48
	int m_racesFinished; // +0x1D4C
	int m_racesSucceeded; // +0x1D50
	unsigned int m_characterXP[35]; // +0x1D54
	float m_totalPlayTime; // +0x1DE0
	char m_unknown1DE4[0x4];
	unsigned int m_experience; // +0x1DE8
	unsigned int m_stickers[3]; // +0x1DEC
	int m_stickerStats[120]; // +0x1DF8
	unsigned int m_sFXVolume; // +0x1FD8
	unsigned int m_musicVolume; // +0x1FDC
	unsigned int m_announcerVolume; // +0x1FE0
	unsigned int m_audienceVolume; // +0x1FE4
	unsigned int m_brightness; // +0x1FE8
	int m_altControl; // +0x1FEC
	int m_lastPlayers; // +0x1FF0
	int m_difficulty2; // +0x1FF4
	unsigned char m_unknown1FF8; // +0x1FF8
	unsigned char m_userFlags; // +0x1FF9
	unsigned char m_invertFlight; // +0x1FFA
	unsigned char m_advanced; // +0x1FFB
	unsigned char m_tiltOn; // +0x1FFC
	unsigned char m_invertStunts; // +0x1FFD
	unsigned char m_flightAssist; // +0x1FFE
	char m_altControlSet; // +0x1FFF
	int m_matchmakingStats[3][5]; // +0x2000
	ProfileGhost m_ghosts[48]; // +0x203C
	ProfileStaffGhost m_staffGhosts[48]; // +0x923FC
	char m_unknown9263C[0x4];
	union { unsigned __int64 m_progressFlags; unsigned int m_progressWords[2]; }; // +0x92640
	signed char m_userLuck; // +0x92648
	unsigned char m_userSecond; // +0x92649
	float m_fruitLuck; // +0x9264C
	unsigned char m_savedUserFlag; // +0x92650
	unsigned int m_saveVersion; // +0x92654
};
