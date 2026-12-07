#pragma once
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Frontend/HotLapGhostData.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTrackBase.h"

class RacerInfo;

int MakeCharacterFilename(SlStringT<char> folder, RacerInfo* racer, SlStringT<char>& out);  // 0x0079A3C0
void GetRacerFilenameFromHash(unsigned int hash, SlStringT<char>& out);                         // 0x0079A510

struct HotLapFriendTime;
extern HotLapFriendTime g_online_friend_times[10];                           // 0x00C53138  friends faster than the player

class ExcelData;
class Finisher;
class RacePosition;
class Racer;
class SlXMLAttribute;
namespace HUD { class Minimap_Item; }
namespace SlSimdMath { class SlVector4; }

class Race_GameTypeHotLap : public Race_GameTypeTrackBase
{
public:
    virtual ~Race_GameTypeHotLap(); // 0x007996E0
    virtual void Init() override; // 0x00799830
    virtual void LoadedInit() override; // 0x0079B8A0
    virtual int GetWTCriteria(int) override; // 0x00799560
    virtual void Reset() override; // 0x0079A800
    virtual void StartSetupLoad() override; // 0x00799720
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x007984F0
    virtual int EnableGameNodes(unsigned int) override; // 0x00798CA0
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x0079A940
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x00798DB0
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x00799090
    virtual unsigned int Succeeded(int) override; // 0x007986B0
    virtual void SortFinalPositions(Finisher*, int) override; // 0x00798590
    virtual void DoModeTutorial() override; // 0x00798BB0
    virtual void ModeUpdate(float) override; // 0x0079BC20

    static float m_Frequency;  // 0x00B8AA2C
    static unsigned int m_UpdateAlways;  // 0x00C4B498

    static void SerialiseModeXmlSheet(SlXMLAttribute*, unsigned int);  // 0x00798400 [scored]
    static void SerialiseModeXmlData(SlXMLAttribute*, unsigned int);  // 0x00798460 [fp-callees]
    void PopulateSetup(ExcelData*, const char*, unsigned int);  // 0x007984A0
    void ShowBeatenMessage(const char*, int);  // 0x007985B0 [const]
    void Completed(int);  // 0x00798650
    void ResetSplitTimes(int);  // 0x00798750
    SlSimdMath::SlMatrix4 GetSpectreStaffMatrix(Racer*);  // 0x007987A0
    const char * GetSpectreStaffName(Racer*);  // 0x00798830 [const]
    RacerInfo * GetSpectreStaffRacerInfo(Racer*);  // 0x00798910
    int GetSpectreStaffActive(Racer*);  // 0x00798950
    SlSimdMath::SlMatrix4 GetSpectreMatrix(Racer*);  // 0x00798990
    const char * GetSpectreName(Racer*);  // 0x00798A10 [const]
    RacerInfo * GetSpectreRacerInfo(Racer*);  // 0x00798A40
    int GetSpectreActive(Racer*);  // 0x00798A60
    SlSimdMath::SlMatrix4 GetSpectreLeaderboardMatrix(Racer*);  // 0x00798A80
    const char * GetSpectreLeaderboardName(Racer*);  // 0x00798B10
    RacerInfo * GetSpectreLeaderboardRacerInfo(Racer*);  // 0x00798B30
    int GetSpectreLeaderboardActive(Racer*);  // 0x00798B70
    // ~Race_GameTypeHotLap();  // 0x00798BD0
    void ResetLaps();  // 0x00798DE0
    void ChangeDoppelgangerCharacter();  // 0x00799010
    void PickRacingLineForSpectre(unsigned int, const SlSimdMath::SlVector4&);  // 0x00799280
    int GetSpectreVehicleMode(Racer*);  // 0x00799540
    void ConjureGhosts();  // 0x00799F50
    void LoadSpectreResource(unsigned int);  // 0x0079A740
    void StartActual(int);  // 0x0079B350
    void UpdateSplitTimes(Racer*, float);  // 0x0079B400
    Race_GameTypeHotLap();  // 0x0079B810 [fp-callees]

    int m_finalLevels; // +0x120
    float m_lapRecords[10][5]; // +0x124
    int m_started[10]; // +0x1EC
    int m_stickers[10]; // +0x214
    int m_stickerCriteria; // +0x23C
    unsigned int m_staffLevel; // +0x240
    unsigned int m_leaderboardGhost; // +0x244
    unsigned int m_friendLevel; // +0x248
    int m_laps[10]; // +0x24C
    int m_lives; // +0x274
    int m_raceMessageSent; // +0x278
    int m_allSucceeded; // +0x27C
    HotLapSplits m_splits[10]; // +0x280
    NavRacingLineTracker m_spectreTracker; // +0x370
    float m_trackLength; // +0x540
    int m_timing; // +0x544
    unsigned int m_staffGhostRacer; // +0x548
    unsigned int m_doppelgangerCharacter; // +0x54C
    unsigned int m_doppelgangerExtra; // +0x550
    ResourceList m_resources; // +0x554
    int m_resourcesLoaded; // +0x558
    int m_resourcesToLoad; // +0x55C
    float m_nearest[10]; // +0x560
    float m_fraction[10]; // +0x588
};
