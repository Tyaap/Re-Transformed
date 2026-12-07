#pragma once
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlStringT.h"
#include "SeAudio_Wwise/Common/SeGameResult.h"
#include "Libraries/Race/Source/PauseHandler.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlInput/Common/SlInputEvent.h"
#include "SlInput/Common/SlInputEventHandler.h"

class SlRenderContext;

class Column;
class SE_RTTI;
class SeAttribute;
class SeInstanceEntityNode;
class SeMenu;
class SeMessageBase;
class User;
class UserManager;
class Worksheet;

// base SoftResetInterface at +0xD0
// base SlInputEventHandler at +0xD4
class GameManager : public SeManagerBase, public SoftResetInterface, public SlInputEventHandler
{
public:
    // The state of the game manager, in m_state (the load, the race and the reset / shutdown steps); moved from GameManager.cpp.
    enum
    {
        kState_None = 0,                    // Guessed: the constructor's state, before any load
        kState_LoadGameData = 1,            // the game data pack asked for
        kState_GameDataLoading = 2,
        kState_DatabaseLoading = 3,
        kState_ConfigLoading = 4,
        kState_PackFilesAdded = 5,
        kState_SoundPackages = 6,
        kState_SoundWait = 7,
        kState_PreLoaded = 8,
        kState_LoadResident = 9,
        kState_ResidentLoading = 0xA,
        kState_InitBankLoading = 0xB,
        kState_BanksLoading = 0xD,
        kState_ResidentLoaded = 0x10,
        kState_Racing = 0x11,
        kState_Quitting = 0x12,
        kState_Stopping = 0x13,
        kState_WorldDestroyed = 0x14,
        kState_ResourcesUnloaded = 0x15,
        kState_GlobalsFlushed = 0x16,
        kState_SoftReset = 0x17
    };
    virtual ~GameManager(); // 0x006768C0
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x00675090
    virtual int OnCreate() override; // 0x00675000
    virtual void OnDelete() override; // 0x00675060
    virtual SeOnGameResult OnGameStart(unsigned int) override; // 0x00678480
    virtual SeOnGameResult OnGameStop(unsigned int) override; // 0x00676BD0
    virtual void OnRender() override; // 0x006757F0
    virtual void OnUpdate() override; // 0x006793E0
    virtual int OnReset() override; // 0x0066F540
    virtual void OnPostUpdate() override; // 0x00675790
    virtual void OnPreUpdate() override; // 0x006750A0
    virtual void OnTrigger() override; // 0x00678DF0
    virtual void OnMessage(SeMessageBase*) override; // 0x00675FB0
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x00675B30
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x00675B30
    virtual SeManagerBase * GetManager() const override; // 0x00675B40
    virtual int GetManagerListVisible() override; // 0x00675B60
    virtual unsigned int GetMetaFileSerialise() const override; // 0x00675B90
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00675BA0
    virtual int OnOpen() override; // 0x00674F10
    virtual void OnPostManagersInitialised() override; // 0x00677B10
    virtual void OnDeleteObjects() override; // 0x00676940
    virtual void OnClose() override; // 0x00675BD0
    virtual void OnSynchronisedUpdate() override; // 0x006757E0

    virtual void OnEvent(const SlInputDevice &, SlInputEvent::SlEventType, const SlStringT<char> &);  // 0x00677080 (the input event handler slot 1, this at +0xD4)
    virtual int SoftReset();  // 0x00676900 (the SoftResetInterface slot 1, this at +0xD0)
    static int m_bPassingTitleScreen;  // 0x00BC73C4
    static unsigned int m_sAnyAward;  // 0x00B63C28
    static unsigned int m_sNewAward;  // 0x00B63C24
    static unsigned int m_sNoRepeat;  // 0x00B63C20
    static unsigned int m_sThreshHit;  // 0x00B63C1C
    static GameManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A408
    static SE_RTTI m_SE_RTTI;  // 0x00EA7EF8
    static int m_bSoftResetToTitle;  // 0x00BC73C8
    static int m_bPastTitleScreen;  // 0x00BC73C0

    bool IsGameDataLoading() const;  // 0x004F3BE0
    unsigned int IsE3Demo();  // 0x006750F0
    void SetE3Demo(unsigned int);  // 0x00675100
    int CountAwardedStickers(::User*);  // 0x00675110
    unsigned int GetStickerValue(::User*, unsigned int);  // 0x00675190 [file-fp]
    int IsStickerAwardedByIndex(::User*, unsigned int);  // 0x006751E0
    Column * GetStickerSpreadsheetInfo(int);  // 0x00675230
    unsigned int GetJustAwardedStickerValueByIndex(::User*, unsigned int);  // 0x00675250 [fp-callees]
    int IsStickerNewByIndex(::User*, unsigned int);  // 0x006752E0 [file-fp]
    void SetStickerNotToBeNewAnyMoreByIndex(::User*, unsigned int);  // 0x00675340 [file-fp]
    void AwardAchievement(const char*, int);  // 0x006753A0
    int GetStickerCriteria(const char*);  // 0x00675430
    void StickersReset();  // 0x00675470 [callgraph2]
    void TutorialInit();  // 0x006754B0 [fp-callees]
    char * GetTutorialString(unsigned char, unsigned char);  // 0x006754F0
    void StatsInit();  // 0x00675550
    static void DLCUpdate();  // 0x006756C0 [fp-callees]
    int IsPreLoadComplete();  // 0x00675710
    void StartLoadResidentData();  // 0x00675730
    bool IsResidentDataLoaded();  // 0x00675740
    void ReturnToFrontEnd();  // 0x00675750 [fp-callees]
    void ChangeTagString(const char*);  // 0x00675810 [fp-callees]
    static int IsGameTournament();  // 0x00675870
    void InitTournamentRound(unsigned int);  // 0x00675890
    void InitNextTournamentRound();  // 0x006758C0
    // ~GameManager();  // 0x00675A80
    int WasJustAwarded(::User*, const char*);  // 0x00675C20
    void ZeroSticker(::User*, const char*);  // 0x00675CA0
    void ModifySticker(::User*, const char*, int, unsigned int);  // 0x00675D00 [callgraph3]
    void QuitGame();  // 0x00676020 [fp-callees]
    GameManager();  // 0x00676640 [callers2]
    void ConfigParse();  // 0x00676C10
    void TournamentSetRound(unsigned int);  // 0x00676DD0
    void TournamentProgressRound();  // 0x00677060 [file-fp]
    static int ValidateGame(SePtr<SeInstanceEntityNode >, SlStringT<char>*, unsigned int);  // 0x00677290
    void TriggerNextRound();  // 0x00679160 [callers2]

    int m_state; // +0xD8
    char m_unknownDC[0x4];
    PauseHandler m_pauseHandler; // +0xE0
    UserManager * m_pUserManager; // +0x1DB8
    Worksheet * m_pTutorialSheet; // +0x1DBC
    Worksheet * m_pStickerSheet; // +0x1DC0
    int m_numStickers; // +0x1DC4
    int m_numJustAwarded; // +0x1DC8
    char m_justAwarded[8]; // +0x1DCC
    unsigned int m_numTutorials; // +0x1DD4
    unsigned int m_e3Demo; // +0x1DD8
    int m_configuredDemo; // +0x1DDC
    int m_residentLoaded; // +0x1DE0
    int m_hideNetwork; // +0x1DE4
    int m_debug; // +0x1DE8
    int m_transformsLocked; // +0x1DEC
    int m_demoByFrontEndState; // +0x1DF0
    unsigned int m_startModelViewer; // +0x1DF4
    int m_carListFiltered; // +0x1DF8
    unsigned int m_unknown1DFC; // +0x1DFC
    int m_audioDebug; // +0x1E00
    int m_online; // +0x1E04
    int m_showTagLine; // +0x1E08
    int m_hudHidden; // +0x1E0C
    unsigned int m_unknown1E10; // +0x1E10
    unsigned int m_ssaoEnabled; // +0x1E14
    int m_giEnabled; // +0x1E18
    int m_noControllerScreen; // +0x1E1C
    unsigned int m_networkAltStart; // +0x1E20
    int m_takeover; // +0x1E24
    int m_noMusic; // +0x1E28
    unsigned int m_racingFlags; // +0x1E2C
    unsigned int m_unknown1E30; // +0x1E30
    unsigned int m_noReactions; // +0x1E34
    unsigned int m_battleArena; // +0x1E38
    int m_tutorialsOff; // +0x1E3C
    unsigned int m_unknown1E40; // +0x1E40
    int m_quitting; // +0x1E44
    int m_round; // +0x1E48
    int m_dynamicLods; // +0x1E4C
    char m_unknown1E50[0x10];
    int m_rightStickSteering; // +0x1E60
    unsigned int m_manualCameraMode; // +0x1E64
    int m_fewerCars; // +0x1E68
    float m_soundWaitDelay; // +0x1E6C
    float m_soundWaitTimer; // +0x1E70
    float m_soundWaitDuration; // +0x1E74
    unsigned int m_unknown1E78; // +0x1E78
    int m_tournamentRound; // +0x1E7C
    CSizedStringGen * m_pTagLine; // +0x1E80
    int m_voiceIconState; // +0x1E84
    float m_voiceIconTimer; // +0x1E88
    char m_unknown1E8C[0x4]; // up to the class size 0x1E90
};

void FrontEndRenderTask(SlRenderContext&, void*);          // 0x00675070

extern int g_SignInDebugDrawEnabled;                                        // 0x00BC7388 (GameManager.cpp)
extern int g_PresenceDebugDrawEnabled;                                      // 0x00BC7384 (GameManager.cpp)

class StateTimer
{
public:
    StateTimer() : m_fDuration(0.0f), m_fElapsed(0.0f), m_fLimit(0.0f) {}  // in line in every owner constructor (zeroed before the next member is constructed)
    bool HasExpired() const;  // 0x00674AF0

    float m_fDuration; // +0x0
    float m_fElapsed; // +0x4
    float m_fLimit; // +0x8
};

namespace SlSimdMath { class SlVector4; }

class TemporaryMathHelpers
{
public:
    static void SetRotationXYZ(const SlSimdMath::SlVector4&, SlSimdMath::SlMatrix4&);  // 0x00674C80
    static SlSimdMath::SlVector4 GetClosestPointOnLineSegment(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&);  // 0x00674E40
};
