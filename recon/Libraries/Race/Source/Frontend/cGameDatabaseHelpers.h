#pragma once
#include "Libraries/Race/Source/GameModeInformation.h"
#include <vector>

struct FeLicenceInfo;

class EventInfo;
class FruitMachineAwardInfo;
class GPEventInfo;
class GPInfo;
class PPEventInfo;
class RacerInfo;
class TrackInfo;
class WTBaseNodeInfo;
class WTChapterInfo;

namespace FeGameDatabaseHelpers
{
    ::std::vector<RacerInfo * > GetCharacterGridSortedOrder(::std::vector<RacerInfo * > racers);
    unsigned int GetCharacterModsOwned(unsigned int);  // 0x00707C90
    void SetCharacterModsBits(unsigned int, unsigned int);  // 0x00707CB0
    bool HasCharacterGotMod(unsigned int, unsigned int);  // 0x00707CD0
    bool HasCharacterGotModIndex(unsigned int, unsigned int);  // 0x00707D00 [callgraph2]
    unsigned int GetModTextureHash(RacerInfo*, unsigned int);  // 0x00707DA0
    unsigned int GetSuperModTextureHash(unsigned int);  // 0x00707EC0 [fp-callees]
    unsigned int GetModNameHash(RacerInfo*, unsigned int);  // 0x00707F50
    bool IsGPUnlockedByIndex(unsigned int);  // 0x00708140
    bool IsGPNewByIndex(unsigned int);  // 0x00708160 [callgraph3]
    int GetGpBestPositionByIndex(unsigned int, unsigned int);  // 0x00708180
    float GetGpBestTimeByIndex(unsigned int);  // 0x007081A0
    unsigned int GetGPIndex(unsigned int);  // 0x007081C0
    unsigned int GetTrackIndex(unsigned int);  // 0x007081F0 [file-fp]
    int GetNumRealUnlockedButNewEventsInChapter(unsigned int);  // 0x00708220 [file-fp]
    int GetNumRealEventsCompletedInChapterIndex(int);  // 0x007082A0
    int GetNumRealEventsInChapterIndex(int);  // 0x007082F0
    const WTBaseNodeInfo * GetWTEventInChapter(unsigned int, unsigned int);  // 0x00708340
    bool IsWTChapterCompleted(unsigned int);  // 0x00708390
    PPEventInfo * GetPartyPlayEventForGameModeAndTrack(unsigned int, unsigned int, bool);  // 0x007083C0 [callgraph3]
    unsigned int GetPartyPlayEventIndex(PPEventInfo*);  // 0x00708410
    PPEventInfo * GetPartyPlayEventByIndex(unsigned int);  // 0x00708440
    void GetTimePlayedString(char*, float);  // 0x00708460
    unsigned int GetModTitle(RacerInfo*, unsigned int);  // 0x00708520
    // GetCharacterGridSortedOrder(std::vector<RacerInfo*>) static;  // 0x00708F10
    ::std::vector<RacerInfo * > GetUnlockedCharactersInternal(const unsigned char*);  // 0x007091D0
    ::std::vector<RacerInfo * > GetPlayedCharacters(bool);  // 0x007093E0
    ::std::vector<RacerInfo * > GetLockedCharacters(bool);  // 0x007095E0
    ::std::vector< unsigned int > GetModFlags();  // 0x007097E0
    ::std::vector<TrackInfo * > GetAllTracks();  // 0x00709930
    ::std::vector<TrackInfo * > GetAllUnlockedDLCTracks();  // 0x00709A30
    ::std::vector<TrackInfo * > GetAllUnlockedNewDLCTracks();  // 0x00709AE0
    ::std::vector<TrackInfo * > GetAllNoneArenaTracks(bool);  // 0x00709B90
    ::std::vector<TrackInfo * > GetUnlockedTracks();  // 0x00709C40
    ::std::vector<TrackInfo * > GetUnlockedNoneArenaTracks(bool, bool);  // 0x00709CF0
    ::std::vector<TrackInfo * > GetPlayedTracks(bool);  // 0x00709DD0
    ::std::vector<TrackInfo * > GetPlayedNoneArenaTracks(bool);  // 0x00709E80
    ::std::vector<TrackInfo * > GetNewNoneArenaTracks();  // 0x00709F30
    ::std::vector<TrackInfo * > GetUnlockedMirroredTracks();  // 0x00709FE0
    ::std::vector<TrackInfo * > GetUnlockedMirroredNoneArenaTracks(bool);  // 0x0070A090
    ::std::vector<TrackInfo * > GetPlayedMirroredTracks(bool);  // 0x0070A140
    ::std::vector<TrackInfo * > GetPlayedMirroredNoneArenaTracks(bool);  // 0x0070A1F0
    ::std::vector<GPInfo * > GetAllGPs();  // 0x0070A2A0
    ::std::vector<GPInfo * > GetUnlockedGPs();  // 0x0070A3F0
    ::std::vector<GPInfo * > GetPlayedGPs();  // 0x0070A560
    ::std::vector<GPInfo * > GetNewGPs();  // 0x0070A6D0
    ::std::vector<GPEventInfo * > GetAllGPEvents(unsigned int);  // 0x0070A7B0
    ::std::vector< class WTChapterInfo * > GetAllWTChapters();  // 0x0070A910
    ::std::vector<RacerInfo * > GetWTChapterCharacterUnlocks(unsigned int, bool);  // 0x0070AA60
    ::std::vector< class WTChapterInfo * > GetUnlockedWTChapters();  // 0x0070AB20
    ::std::vector< class WTChapterInfo * > GetPlayedWTChapters();  // 0x0070AC90
    ::std::vector< class WTBaseNodeInfo * > GetAllWTChaptersEvents(unsigned int);  // 0x0070AE00 [fp-callers]
    ::std::vector< class WTBaseNodeInfo * > GetAllWTChaptersEventsByIndex(unsigned int);  // 0x0070AF90
    int GetNumberofRealWTEventsNew();  // 0x0070B100
    ::std::vector< class WTBaseNodeInfo * > GetUnlockedWTChaptersEvents(unsigned int);  // 0x0070B1C0
    ::std::vector< class WTBaseNodeInfo * > GetPlayedWTChaptersEvents(unsigned int);  // 0x0070B350
    ::std::vector< class WTBaseNodeInfo * > GetAllWTChaptersEventsForAllChapters();  // 0x0070B4E0
    ::std::vector< class WTBaseNodeInfo * > GetAllPlayedWTChaptersEvents();  // 0x0070B690
    ::std::vector< class WTBaseNodeInfo * > GetAllNewWTChaptersEvents();  // 0x0070B850
    ::std::vector<EventInfo * > GetAllAvailableGameModes();  // 0x0070BA30
    ::std::vector<EventInfo * > GetAllUnlockedGameModes();  // 0x0070BAE0
    ::std::vector<EventInfo * > GetAllPlayedGameModes();  // 0x0070BB90
    ::std::vector<EventInfo * > GetAllNewGameModes();  // 0x0070BC40
    ::std::vector<PPEventInfo * > GetAllPartyPlayEvents();  // 0x0070BD00
    ::std::vector<PPEventInfo * > GetAllPartyPlayEventsForGameMode(unsigned int);  // 0x0070BE60
    ::std::vector<PPEventInfo * > GetAllMatchMakingEvents(unsigned int);  // 0x0070BFD0 [callgraph2]
    PPEventInfo * GetMatchMakingEventByIndex(unsigned int, unsigned int);  // 0x0070C1A0
    ::std::vector< unsigned int * > GetValidWinFruitMachineChallenges(int);  // 0x0070C200
    int GetGpsWon();  // 0x0070C330 [file-fp]
    int GetMaxGpsWon();  // 0x0070C3B0 [file-fp]
    void GetNumGpsWonString(char*);  // 0x0070C410 [callgraph2]
    int GetStarsEarnedInChapterIndex(unsigned int);  // 0x0070C4B0 [file-fp]
    int GetStarsPossibleInChapterIndex(unsigned int);  // 0x0070C550 [fp-callees]
    int GetStarsEarned();  // 0x0070C640 [callgraph3]
    int GetMaxStarsPossible();  // 0x0070C770 [callgraph3]
    void GetStarsEarnedString(char*, unsigned int);  // 0x0070C8A0 [callgraph3]
    int GetStaffGhostsBeaten();  // 0x0070C8E0 [scored]
    int GetMaxStaffGhosts();  // 0x0070CAD0 [file-fp]
    void GetStaffGhostsBeatenString(char*, unsigned int, unsigned int);  // 0x0070CB40 [callgraph3]
    ::std::vector<RacerInfo * > GetAllCharacters(bool, bool);  // 0x0070CBC0
    ::std::vector<RacerInfo * > GetAllCharactersIncludingDLCEventIfNotGot(bool);  // 0x0070CDD0
    ::std::vector<RacerInfo * > GetAllCharactersExcludingDLC(bool);  // 0x0070CFD0
    ::std::vector<RacerInfo * > GetAllUnlockedCharacters(bool, bool);  // 0x0070D1A0 [file-fp]
    ::std::vector<RacerInfo * > GetPlayerUseableUnlockedCharacters(bool);  // 0x0070D1E0
    ::std::vector<RacerInfo * > GetAIUseableUnlockedCharacters(bool);  // 0x0070D210
    bool HaveAllCharactersModsBeenUnlocked();  // 0x0070D250
    void GetNumCharactersUnlockedString(char*, unsigned int, unsigned int);  // 0x0070D350 [callgraph3]
    int GetModsWon();  // 0x0070D4A0
    int GetMaxModsWon();  // 0x0070D5F0
    void GetModsWonString(char*);  // 0x0070D650 [callgraph2]
    float GetGameCompletePercentage();  // 0x0070D7C0
    void GetGameCompletePercentageString(char*, float);  // 0x0070DE30 [callgraph3]
    int GetFavouriteCharacterHash();  // 0x0070DEC0 [callgraph2]
    ::std::vector<FruitMachineAwardInfo * > GetValidWinFruitMachineAwards(unsigned int, unsigned int);  // 0x0070E020
    FeLicenceInfo * GetLicenceInfo();  // 0x0070E560 [callers2]
}
