#pragma once
#include "FeUnlock.h"
#include <vector>

class WTBaseNodeInfo;
class WTChapterInfo;

namespace cProgressUnlockHelpers
{
	std::vector<UnlockStruct*> GetWTEventsUnlockedList();
	std::vector<UnlockStruct*> GetGPUnlockedList();
	std::vector<UnlockStruct*> GetTrackUnlockedList();
	std::vector<UnlockStruct*> GetGameModeUnlockedList();
	std::vector<UnlockStruct*> GetCharactersWhichHaveJustBeenUnlocked();
	int GetWorldTourXpPointsEarned(unsigned int);  // 0x007FC5C0
	int GetGrandPrixSingleRacePartyPlayXpPointsEarned(unsigned int);  // 0x007FC640
	int GetOnlineXpPointsEarned(unsigned int);  // 0x007FC750
	int GetTimeAttackXpPointsEarned(unsigned int);  // 0x007FC7E0
	int GetWorldTourPrimaryGoalValue(unsigned int);  // 0x007FC950
	char* GetWorldTourPrimaryGoalString(unsigned int);  // 0x007FC9D0
	char* GetWorldTourPrimaryGoalText(unsigned int);  // 0x007FCA50
	int GetTrophyCoinType(unsigned int);  // 0x007FCB30
	int GetGPTrophyCoinType(unsigned int);  // 0x007FCC70
	bool HaveWeCompletedAllGpsInExpert();  // 0x007FCD00
	bool HaveWePassedAllGpsInExpert();  // 0x007FCD60
	bool HaveWeUnlockedSpecialMod(unsigned int);  // 0x007FCDC0
	void AddToUnlock(unsigned int, unsigned int, unsigned int, unsigned int);  // 0x007FCE10
	void ClearUnlocks();  // 0x007FCE80
	int GetNumberOfFrontendUnlocks();  // 0x007FCEA0
	bool IsEventInUnlockList(unsigned int);  // 0x007FCEB0
	bool HasACharacterBeenUnlocked();  // 0x007FCEE0
	bool HasATrackBeenUnlocked();  // 0x007FCF20
	int GetAmountOfTracksUnlocked();  // 0x007FCF80
	bool HasAGameModeBeenUnlocked();  // 0x007FCFD0
	bool HasAWTEventBeenUnlocked();  // 0x007FD010
	bool HasAGPChapterBeenUnlocked();  // 0x007FD050
	UnlockStruct* GetNextFeUnlock();  // 0x007FD090
	void UpdateOnlineStats();  // 0x007FD0B0
	void UpdatePartyPlayStats();  // 0x007FD190
	int GetInGameXpPointsEarned(unsigned int);  // 0x007FD370
	unsigned int GetAllXpEarned(unsigned int);  // 0x007FD420
	void SetCurrentPlayersPlayed();  // 0x007FD4E0
	void SetCurrentWorldTourEventDifficultyAchieved(bool);  // 0x007FD520
	bool UnlockSpecialMod(unsigned int, bool, bool);  // 0x007FD5A0
	bool UnlockAllStarDifficulty(bool, bool);  // 0x007FD700
	void AddXPPointsEarned();  // 0x007FD780
	void SetCurrentGPPlayed();  // 0x007FDA50
	bool UnlockGameMode(unsigned int, bool, bool);  // 0x007FDAB0
	bool UnlockCharacter(unsigned int, bool, bool);  // 0x007FDC70
	bool UnlockTrack(unsigned int, bool, bool, bool);  // 0x007FDE30
	void SetPlayedWhatWeNeedTo();  // 0x007FE0C0
	void UnlockNextGPEvent();  // 0x007FE130
	bool CheckWTUnlock(unsigned int, unsigned int, WTChapterInfo*, WTBaseNodeInfo, bool, bool);  // 0x007FE450
	bool UnlockNextWorldTourItems(bool, bool, bool);  // 0x007FF0E0
	bool CheckEventsUnlocksHaveBeenUnlocked(unsigned int, unsigned int, bool);  // 0x007FF220
	void UpdateAllProgression();  // 0x007FFA70

	extern UnlockStruct* m_FeUnlocks[40];  // 0x00C4E090
	extern UnlockStruct* m_IngameUnlocks[40];  // 0x00C4E130
	extern UnlockStruct UnlockList[40];  // 0x00C4E1D0
	extern unsigned int UnlockListCount;  // 0x00C4E3B0
	extern unsigned int IgGetter;  // 0x00C4E3B4
	extern unsigned int FeGetter;  // 0x00C4E3B8
	extern unsigned int IgSetter;  // 0x00C4E3BC
	extern unsigned int FeSetter;  // 0x00C4E3C0
}
