#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/PLAYBACKTYPE.h"

class RacerInfo;
class SceneManager;

// SceneHelper.cpp: its free functions
const char* CreateStringFromTimeMS(float time, bool hideZeroMinutes, bool thousandths);  // 0x00859380
const char* CreateStringFromTimeOffsetMS(float time);                                    // 0x008594B0
unsigned int HashSceneObjectName(const char* scene, const char* object);                 // 0x00859570
void ReleaseFocus(unsigned int& focus);                                                  // 0x00859600
bool InputSkip(unsigned int device, unsigned int controllers, unsigned int playSound);   // 0x00859650
void CaptureFocus(unsigned int& focus);                                                  // 0x008598E0

SceneManager* GetSceneManager();           // 0x0066F5C0
RacerInfo* GetRacerInfoForCar(int index);  // 0x008595D0

class CSizedStringGen;
class TimeTrialPlayer;
namespace HUD { class DisplayListNode; }

class CSceneHelper
{
public:
    void SetTimeTrialStats(const char *, const char *, const char *, const char *, const char *, const char *, unsigned int, CSizedStringGen **, int);
    void SetObjectColour(unsigned int, const unsigned char*);  // 0x008596A0
    bool ObjectAnimFinished();  // 0x00859700
    bool ObjectAnimFinished(unsigned int);  // 0x00859720
    void SortPlayersForGandPrixStandings();  // 0x00859790
    void PopulatePlayerData();  // 0x00859890
    bool CreateScene(const char*, bool, unsigned int);  // 0x00859930 [callgraph2]
    void SetRacerTimes(const char*, CSizedStringGen**, int);  // 0x008599A0
    void SetRacerTimesForStandings(const char*, CSizedStringGen**, int);  // 0x00859B90
    void SetRacerNames(const char*, CSizedStringGen**, int);  // 0x00859C90
    void SetRacerImage(const char*, bool);  // 0x00859D70
    void SetRacerDelta(const char*);  // 0x00859E90
    void SetRacerPoints(const char*, CSizedStringGen**, int);  // 0x0085A050
    void SetRacerPointsTotal(const char*, CSizedStringGen**, int);  // 0x0085A1D0
    void SetRacerOnlinePoints(const char*, CSizedStringGen**, int);  // 0x0085A300
    void SetRacerSticker(const char*, int);  // 0x0085A430
    void SetRacerSecondaryGoalOutcomes(const char*);  // 0x0085A570
    void SetRacerSecondaryGoalOutcomesAllRounds(const char*);  // 0x0085A680
    void SetAIPlayerObjectColour(const char*, const unsigned char*);  // 0x0085A7C0
    void SetPlayerObjectColour(const char*, int, const unsigned char*, int, int);  // 0x0085A910
    void SetObjectColour(const char*, const unsigned char*);  // 0x0085AA30
    void ShowObject(const char*, bool);  // 0x0085AB00
    void HideObject(const char*, bool);  // 0x0085AB90
    void HideEmptyRows(const char*);  // 0x0085AC20
    void HideNonHumanRacerObjects(const char*);  // 0x0085AD00
    void HideNonMainHumanRacerObjects(const char*);  // 0x0085AE00
    void PlayObjectAnim(const char*, const char*, const char*, PLAYBACKTYPE, bool);  // 0x0085AF10
    void PlayObjectAnim(const char*, const char*, const char*, const char*, PLAYBACKTYPE, int, bool);  // 0x0085AFD0
    void WaitObjectAnim(const char*);  // 0x0085B0B0
    void SetObjectKeyframe(const char*, const char*, const char*, float, bool);  // 0x0085B120
    void ChangeObjectString(const char*, unsigned int);  // 0x0085B1E0
    void ChangeObjectString(const char*, unsigned int, unsigned int);  // 0x0085B270 [callgraph3]
    void ChangeObjectString(const char*, CSizedStringGen*);  // 0x0085B310
    void ChangeObjectStringToPlayerName(const char*, int, CSizedStringGen*, int);  // 0x0085B3A0
    void ChangeObjectStringToCharacterName(const char*, int, CSizedStringGen*, int);  // 0x0085B3E0
    void SetNewTexture(const char*, const char*);  // 0x0085B440
    void SetNewTexture(const char*, const char*, const char*);  // 0x0085B4E0
    void SetNewTexture(const char*, unsigned int);  // 0x0085B590 [callgraph2]
    void SetNewTexture(const char*, unsigned int, unsigned int);  // 0x0085B620
    void SetTrackName(const char*, CSizedStringGen*, int);  // 0x0085B6C0 [fp-callees]
    void SetBestCurrentTimeTrialTime(const char*, CSizedStringGen*, int);  // 0x0085B700 [fp-callees]
    void SetOldBestCurrentTimeTrialTime(const char*, CSizedStringGen*, int);  // 0x0085B7A0
    void SetTimeTrialTime(const char*, const TimeTrialPlayer&, unsigned int, CSizedStringGen*, int);  // 0x0085B840
    void SetTimeTrialCharacterImage(const char*, const TimeTrialPlayer&, unsigned int);  // 0x0085B900
    void SetTimeTrialMedalIcon(const char*, int);  // 0x0085B9A0
    void SetTimeTrialLocalPosition(const char*, unsigned int);  // 0x0085BA50
    void LockElement(const char*);  // 0x0085BBA0
    void UnlockElement(const char*);  // 0x0085BC20
    void Hide();  // 0x0085BCA0
    void Show();  // 0x0085BCE0
    void Release();  // 0x0085BD20 [callgraph3]
    void SetTimeTrialSplitTime(const char*, unsigned int, const TimeTrialPlayer&, unsigned int, CSizedStringGen*, int);  // 0x0085BD90
    // SetTimeTrialStats(const char*, const char*, const char*, const char*, const char*, const char*, unsigned int, CSizedStringGen**, int);  // 0x0085BEF0
    CSceneHelper();  // 0x0085C470
    ~CSceneHelper();  // 0x0085C4A0
    bool CreateDisplayList(const char*, unsigned int);  // 0x0085C510 [callgraph2]

    SlStringT<char> m_name; // +0x0
    unsigned int m_waitObject; // +0x20
    SePtr<HUD::DisplayListNode > m_pDisplayList; // +0x24
    int m_order[10]; // +0x2C
    int m_unknown54; // +0x54
    int m_unknown58; // +0x58
};
