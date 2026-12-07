#pragma once
#include "list"
#include "FeSceneEntry.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"
#include "FrontEndFruitMachine.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "SlInput/Common/SlSingleTouchTracker.h"

#include "Libraries/Race/Source/ErrorHandlingManager.h"

// base ITouchMenu at +0x4
class cFruitMachineCallback : public IMouseMenu, public ITouchMenu
{
public:
    virtual ~cFruitMachineCallback(); // 0x0068CBA0
    virtual void MouseMenu_AreaClicked(unsigned int) override; // 0x0068CB80

    virtual void TouchMenu_AreaPressed(unsigned int) override;

    // ~cFruitMachineCallback();  // 0x0068CB90
};

#include "Libraries/Race/Source/CSizedStringGen.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeManagerBaseTypes.h"
#include "Libraries/Race/Source/Vector3f.h"
#include "SeCore/Common/SePtr.h"
#include "OutputRouting.h"
#include "Libraries/Race/Source/SoftResetType.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/MemoryCard/Common/SeMemoryCardManager.h"

class FruitMachineAwardInfo;
class RacerInfo;
class SE_RTTI;
class SeAttribute;
class SeInstanceCameraNode;
class SeMenu;
class SlGamepad;
class SlInputDevice;
class TrackInfo;
class c3dManager;
class cButtonBar;
class cHeaderHelper;
class cMenuHelper;
class cMouseCursor;
class cNetwork;
class cVerticalMenuHelper;

// base SoftResetInterface at +0xD0
class cFrontEndManager : public SeManagerBase, public SoftResetInterface
{
public:
    // HandleNetworkFlow / HandleNetworkUpdate: the result (the network lost, carry on, the vote over, the game
    // running with this machine in it) and the mode (the lobby, the vote screen before the vote, voting).
    // Guessed: the names.
    enum
    {
        kNetFlow_Lost = 0,
        kNetFlow_Continue = 1,
        kNetFlow_VoteOver = 2,
        kNetFlow_InGame = 3,

        kNetMode_Lobby = 0,
        kNetMode_Vote = 1,
        kNetMode_Voting = 2
    };

    // m_fruitPadState: a member's fruit machine state (FruitMachineHandler): the intro, waiting for a coin, the
    // coin going in, spinning, the reels stopped, the prize shown, the popups closing, leaving. Guessed: the names.
    enum
    {
        kFruitPad_Intro = 0,
        kFruitPad_Ready = 1,
        kFruitPad_Coin = 2,
        kFruitPad_Spin = 3,
        kFruitPad_Stopped = 4,
        kFruitPad_Prize = 5,
        kFruitPad_Popup = 6,
        kFruitPad_Leave = 7
    };

    // the front-end music (PlayFEMusic, m_music); type from the Wii U, names from the AudioState each one sets
    // (None stops the music), prefix guessed
    enum FE_Music
    {
        FE_Music_None, FE_Music_Pause, FE_Music_Loading, FE_Music_Results, FE_Music_MainMenu,
        FE_Music_GP_Battle_Online, FE_Music_Options, FE_Music_TitleScreen, FE_Music_WorldTour, FE_Music_Credits,
        FE_Music_FruitMachine
    };
    // the bits of m_controllerState / m_heldDirections (UpdateDirections and the state builder map the pad
    // buttons, SlGamepadButton, to them). Guessed type and names: the Wii U passes them as
    // unsigned int (AddButtonPress__16cFrontEndManagerFUiT1); the names follow the button bar glyphs
    // (g_ButtonBar_KeyButtons).
    enum Button
    {
        Button_Up = 0x2,               // d-pad / left stick up
        Button_Down = 0x4,
        Button_Left = 0x8,
        Button_Right = 0x10,
        Button_Accept = 0x20,          // A (B when swapped); a pressed touch / mouse area
        Button_Cancel = 0x40,          // B (A when swapped)
        Button_X = 0x80,
        Button_Y = 0x100,
        Button_Start = 0x200,
        Button_LeftTrigger = 0x400,    // "UI_Button_360_LT" (pad bit 0x2000)
        Button_RightTrigger = 0x800,   // "UI_Button_360_RT" (pad bit 0x8000)
        Button_LeftShoulder = 0x1000,  // "UI_Button_360_LS"
        Button_RightShoulder = 0x2000, // "UI_Button_360_RS"
        Button_Back = 0x4000,          // the pad's Back button
        Button_LeftThumb = 0x8000      // "UI_Button_360_LS_Down_Press"
    };

    virtual ~cFrontEndManager(); // 0x00696130
    virtual void OnRegisterAttributes(SeAttribute*, SeMenu*) override; // 0x0079C370
    virtual int OnCreate() override; // 0x0068FE40
    virtual void OnDelete() override; // 0x0050CA90
    virtual void OnUpdate() override; // 0x00691820
    virtual void OnPostUpdate() override; // 0x00690090
    virtual void OnTrigger() override; // 0x00695DA0
    virtual void OnStopTrigger() override; // 0x0068FE80
    virtual SE_RTTI * GetSE_RTTI() const override; // 0x006917B0
    virtual SE_RTTI * GetSE_RTTIPtr() const override; // 0x006917B0
    virtual SeManagerBase * GetManager() const override; // 0x006917C0
    virtual int GetManagerListVisible() override; // 0x006917E0
    virtual unsigned int GetMetaFileSerialise() const override; // 0x006917F0
    virtual void SetMetaFileSerialise(unsigned int) override; // 0x00691800
    virtual int OnOpen() override; // 0x0067F970
    virtual void OnDeleteObjects() override; // 0x0075B850
    virtual void OnClose() override; // 0x006954E0
    virtual int OnTerminate() override; // 0x0068CDC0

    virtual int SoftReset();  // 0x00695620 (the SoftResetInterface slot 1, this at +0xD0)
    static unsigned int m_MasterPlayerDevice;  // 0x00BC7B68
    static int m_bIsAssetViewer;  // 0x00BC7B74
    static int m_bIsDemo;  // 0x00BC7B70
    static ::cFrontEndManager *ms_pSE_RTTI_SINGLETON;  // 0x00E9A410
    static SePtr<SeInstanceCameraNode> m_MainCamera;  // 0x00BC7BC8
    static SePtr<SeInstanceCameraNode> m_pDefaultViewportCamera;  // 0x00BC7BD0
    static SE_RTTI m_SE_RTTI;  // 0x00EA5DB8
    static int m_bIsCheatOn;  // 0x00BC7B78
    static bool m_bGoneThroughFrontEnd;  // 0x00BC7B7C
    bool IsTimedDLCCharUnlocked(RacerInfo *);  // 0x0068D5E0 folded into AnimationState::UpdateExitState on PC (always true; called by the FeGameDatabaseHelpers character lists)
    unsigned int GetNumFruitmachinePlayers();
    bool IsMainScreenMultiplayer();

    void StartTransition();  // 0x0068CBE0
    bool HasTransitionFinished();  // 0x0068CCF0 [callgraph3]
    void FinishTransition();  // 0x0068CD20 [callgraph3]
    void KillTransitionScene();  // 0x0068CD80 [callgraph3]
    void RemoveListener();  // 0x0068CEA0 [scored]
    void SetInFrontEnd(bool);  // 0x0068CEE0
    unsigned char IsInFrontEnd();  // 0x0068CF00 [callgraph3]
    void AddButtonPress(unsigned int, unsigned int);  // 0x0068CF10 [callgraph3]
    unsigned int GetControllerState(unsigned int);  // 0x0068CF30 [callgraph3]
    static void StartLoadingFESoundBank();  // 0x0068CF40
    static int IsLoadingFESoundBank();  // 0x0068CF60 [callgraph2]
    static void UnloadFESoundBank();  // 0x0068CF80
    char * GoalParse(char*, bool, unsigned int, char*);  // 0x0068CFA0
    const char * GetTuningSheet();  // 0x0068D2A0 [callgraph3]
    void SetTuningSheet(const char*);  // 0x0068D300
    int HandleNetworkUpdate(int);  // 0x0068D380
    void GetTimeStringFromFloat(float, char*, unsigned int);  // 0x0068D480
    int GetFruitMachineWinItemHash(unsigned int);  // 0x0068D5F0
    void SetupFruitMachineBackground(unsigned int, unsigned int, unsigned int);  // 0x0068D670
    void SpinReels(unsigned int);  // 0x0068D870
    void ReplaceTipText(unsigned char*, unsigned char*);  // 0x0068DB50 [callgraph2]
    unsigned char HasSelectedRandomCharacterByPadIndex(unsigned int);  // 0x0068DB80
    void PlayFEMusic(::cFrontEndManager::FE_Music, OutputRouting);  // 0x0068DB90 [callgraph2]
    void PlayJingle(unsigned int, OutputRouting);  // 0x0068DC90
    void UpdateJingleCheck();  // 0x0068DD20 [fp-callees]
    void CreateVoiceScene();  // 0x0068DD60
    void KillVoiceScene();  // 0x0068DE00
    static void SetMasterPlayer(unsigned int);  // 0x0068EC20
    int HasFinishedFruitMachine();  // 0x0068EC90
    void UpdateDirections(bool, SlGamepad*, unsigned int, bool, unsigned int);  // 0x0068EDC0
    void OverrideFruitMachineDetails(unsigned int, bool);  // 0x0068F110
    void HandleCursorMovement(unsigned int, bool, unsigned int, SlInputDevice*);  // 0x0068F730
    void UpdateControllers(unsigned int, bool);  // 0x0068FA00
    void SetCamera();  // 0x0068FB90
    void SetLights(bool);  // 0x0068FC70
    void RestoreCamera();  // 0x0068FFA0
    bool DoesSceneExist(const char*);  // 0x00690130
    ::cFrontEndScene * FindScene(const char*);  // 0x006901A0
    void PauseScene(const char*);  // 0x00690210
    void UnPauseScene(const char*);  // 0x00690260 [file-fp]
    int HandleNetworkFlow(int, bool);  // 0x006902B0
    void TurnOff3D();  // 0x00690B60
    void TurnOn3D();  // 0x00690C40
    cFrontEndManager();  // 0x00690D80
    void KillScene(const char*);  // 0x006919D0
    void KillAllScenes();  // 0x00691A90
    void SetupFruitMachineReelsForSinglePlayer(unsigned int, unsigned int);  // 0x00691B70
    void SetupFruitMachineReels();  // 0x00692D40 [fp-callees]
    int SetupFruitMachineScene();  // 0x006931D0
    void FruitMachineHandler();  // 0x006939A0
    ::cFrontEndScene * AddScene(const char*, ::cFrontEndScene*, unsigned int);  // 0x00695690
    // ~cFrontEndManager();  // 0x006957D0
    static void SoftResetCallBack(SoftResetType);  // 0x00695CF0 [callers2]
    void AddListener();  // 0x00696170

    unsigned char m_networkErrorShown; // +0xD4
    unsigned char m_networkInGame; // +0xD5
    std::list<FeSceneEntry *> m_scenes; // +0xD8
    int m_mode; // +0xE4
    unsigned char m_modeChosen; // +0xE8
    char * m_pCurrentSceneName; // +0xEC
    unsigned char m_firstStart; // +0xF0
    unsigned char m_fruitMachineActive; // +0xF1
    ::cButtonBar * m_pButtonBar; // +0xF4
    ::cMenuHelper * m_pMenu; // +0xF8
    ::cMouseCursor * m_pMouseCursor; // +0xFC
    ::cTouchAreaList * m_pTouchAreaList; // +0x100
    ::cMouseMenuHelper * m_pMouseHelper; // +0x104
    ::cTouchMenuHelper * m_pTouchHelperPtr; // +0x108
    ::cTouchAreaList m_fruitAreaList; // +0x10C
    ::cMouseMenuHelper m_mouseHelper; // +0x1E10
    ::cTouchMenuHelper m_touchHelper; // +0x1E30
    SlSingleTouchTracker m_touchTracker; // +0x1E44
    ::cFruitMachineCallback m_fruitCallback; // +0x1E7C
    ::cVerticalMenuHelper * m_pVerticalMenu; // +0x1E84
    ::cHeaderHelper * m_pHeader; // +0x1E88
    ::c3dManager * m_p3dManager; // +0x1E8C
    unsigned int m_controllerState[12]; // +0x1E90
    unsigned int m_heldDirections[12]; // +0x1EC0
    float m_repeatTimer[12]; // +0x1EF0
    ::cNetwork * m_pNetwork; // +0x1F20
    char m_listenerOnCamera; // +0x1F24
    char m_sceneActive; // +0x1F25
    unsigned char m_waitingShown; // +0x1F26
    unsigned char m_votingWaitShown; // +0x1F27
    unsigned char m_saveWarned; // +0x1F28
    unsigned char m_inFrontEnd; // +0x1F29
    SlQuickRand32 m_shoutRandom; // +0x1F2C
    unsigned char m_pendingTrigger; // +0x1F30
    unsigned int m_introSound; // +0x1F34
    int m_cursorCreated; // +0x1F38
    unsigned int m_countdownLength; // +0x1F3C
    CSizedStringGen * m_pText1F40; // +0x1F40
    CSizedStringGen * m_pTexts1F44[10]; // +0x1F44
    CSizedStringGen * m_pTargetTexts[20]; // +0x1F6C
    CSizedStringGen * m_pGoalText; // +0x1FBC
    CSizedStringGen * m_pTexts1FC0[5]; // +0x1FC0
    CSizedStringGen * m_pGiftText; // +0x1FD4
    CSizedStringGen * m_pText1FD8; // +0x1FD8
    unsigned char m_inTransition; // +0x1FDC
    unsigned char m_shoutsPlayed[7]; // +0x1FDD
    char m_unknown1FE4[0x10];
    char m_tuningSheet[80]; // +0x1FF4
    int m_event; // +0x2044
    float m_repeatDelay[12]; // +0x2048
    CSizedStringGen * m_pCountdownText; // +0x2078
    unsigned int m_fruitHeld[5][27]; // +0x207C
    unsigned int m_fruitPadState[5]; // +0x2298
    int m_fruitPadDone[5]; // +0x22AC
    int m_fruitReelTexture[5]; // +0x22C0
    float m_fruitStateTimer; // +0x22D4
    int m_fruitWinState[5]; // +0x22D8
    FeFruitReelChoice m_fruitReelChoice[5]; // +0x22EC
    CSizedStringGen * m_pFruitTexts[10]; // +0x2314
    float m_fruitTimer; // +0x233C
    char m_unknown2340[0x14];
    int m_fruitGiftValue[5]; // +0x2354
    FruitMachineAwardInfo * m_pFruitWinItem[5]; // +0x2368
    unsigned int * m_pFruitWinGift[5]; // +0x237C
    unsigned char m_fruitPadFlags[5]; // +0x2390
    FeFruitReelMotion m_fruitReelMotion[5]; // +0x2398
    Vector3f m_fruitReelHold[5]; // +0x23C0
    unsigned char m_dlcTrackChosen; // +0x23FC
    bool m_dlcTrackMirrored; // +0x23FD
    TrackInfo * m_pDlcTrack; // +0x2400
    unsigned int m_controllerPad; // +0x2404
    unsigned char m_randomCharacter[5]; // +0x2408
    ::cFrontEndManager::FE_Music m_music; // +0x2410
    int m_jingle; // +0x2414
    ::cFrontEndManager::FE_Music m_musicAfterJingle; // +0x2418
    int m_resetPending; // +0x241C
    Se_TPointerArray<SeMessageHandlerBase > m_items; // +0x2420
};

class SlXMLAttribute;

class stFrontEndExposedGlobals
{
public:
    static ::stFrontEndExposedGlobals * GetInstance();  // 0x00492EC0
    void SerialiseStatics(SlXMLAttribute*, unsigned int);  // 0x0068DE60
    stFrontEndExposedGlobals();  // 0x0068EA30 [callgraph3]

    float m_percentChanceOfTensionOnWin; // +0x0
    float m_percentChanceOfTensionOnLose; // +0x4
    float m_startSpeed; // +0x8
    float m_fallOffOnWin; // +0xC
    float m_fallOffOnLose; // +0x10
    float m_minFallOff; // +0x14
    float m_shakeAmount; // +0x18
    float m_speed; // +0x1C
    float m_speedLossPercentPerBounce; // +0x20
    unsigned int m_amountOfBounces; // +0x24
    unsigned int m_enableJump; // +0x28
    float m_timeToWaitBeforeJump; // +0x2C
    float m_percentOfAnimationToJumpFromWin; // +0x30
    float m_speedOfJumpOnWin; // +0x34
    float m_percentOfAnimationToJumpToOnLose; // +0x38
    float m_speedOfJumpOnLose; // +0x3C
    float m_postAnimationDelay; // +0x40
    unsigned int m_unknown44[64]; // +0x44
    unsigned int m_fruitMachineAwardTier[64]; // +0x144
    float m_challengeGiftChances[4][4]; // +0x244
    float m_chance0Percentage; // +0x284
    float m_chance1Percentage; // +0x288
    float m_chance2Percentage; // +0x28C
    float m_chance3Percentage; // +0x290
    float m_maxChanceOfGift; // +0x294
    float m_minChanceOfGift; // +0x298
    float m_minChanceOfChallenge; // +0x29C
    float m_maxChanceOfChallenge; // +0x2A0
    float m_initialRating; // +0x2A4
    float m_maxVariancePerGame; // +0x2A8
    float m_minMaxVariancePerGame; // +0x2AC
    unsigned int m_varianceFalloffGames; // +0x2B0
    float m_minRatingForExpertChallenges; // +0x2B4
    float m_minRatingForHardChallenges; // +0x2B8
    float m_minRatingForMediumChallenges; // +0x2BC
    unsigned int m_wTCooldownEvents; // +0x2C0
    unsigned int m_tokenCost; // +0x2C4
    float m_chanceModifierAfterSomething; // +0x2C8
    float m_chanceModifierChangePerGame; // +0x2CC
    float m_maxChanceModifier; // +0x2D0
    float m_latestGameWeighting; // +0x2D4
    unsigned int m_maxCoinsEarnedPerRace; // +0x2D8
    unsigned int m_maxCoins; // +0x2DC
    float m_fMaxEarnedXP; // +0x2E0
    unsigned int m_customEventTrigger; // +0x2E4
};
