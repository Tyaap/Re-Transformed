#pragma once
#include "PauseMenu.h"
#include "CSizedStringGen.h"

class Racer;

class PauseHandler
{
public:
    static int GetRenderListHash();  // 0x006A7620
    void Render();  // 0x00724200
    bool IsPaused();  // 0x00724230 [callgraph2]
    void AudioStartPause();  // 0x00724260
    void AudioEndPause();  // 0x007242D0 [scored]
    void ChangeInverseYValue(void*);  // 0x00724340
    void ChangeRumbleValue(void*);  // 0x00724380
    void ChangeStuntInverse(void*);  // 0x007243F0
    void ChangeFlightAssist(void*);  // 0x00724430
    void ShowControllerConfig(Racer*);  // 0x00724470
    void ChangeButtonPosition(void*);  // 0x00724570
    void ChangePilotAid(void*);  // 0x00724660
    void ChangeSoundEffectVolume(void*);  // 0x007246C0
    void ChangeMusicVolume(void*);  // 0x00724750
    void ChangeVoiceVolume(void*);  // 0x007247B0
    void ChangeCrowdVolume(void*);  // 0x00724810
    void ChangeMicrophoneVolume(void*);  // 0x00724870
    void ChangePushToTalk(void*);  // 0x007248A0
    void ChangeGamma(void*);  // 0x007248B0
    void OnAudioOptionInit(PauseMenu*, unsigned int);  // 0x007248E0
    void OnAudioOptionExit(PauseMenu*, unsigned int);  // 0x00724AC0
    void OnDisplayOptionInit(PauseMenu*, unsigned int);  // 0x00724D40
    void OnDisplayOptionExit(PauseMenu*, unsigned int);  // 0x00724DA0
    void DisplayGPInfo();  // 0x00724DF0
    void DisplaySRInfo();  // 0x00724FC0
    static unsigned int GetPauseRenderList();  // 0x007250F0
    ~PauseHandler();  // 0x00725400
    bool CanRacerPause(Racer*);  // 0x00725510 [callgraph2]
    static void StopTheClock();  // 0x00725620
    void StartTheClock();  // 0x00725640
    void StartLittlePause(unsigned int);  // 0x00725660 [callgraph2]
    void EndLittlePause(unsigned int);  // 0x00725730 [callers2]
    void StartPausePlatformCallback(int, unsigned int, unsigned int, unsigned int);  // 0x007257A0 [fp-callees]
    void EndPauseImmediately(unsigned int, unsigned int);  // 0x00725810
    void SetupControllers(unsigned int);  // 0x00725B40
    void EndPause(void*);  // 0x00725C50
    void RestartGP(void*);  // 0x00725EE0 [fp-callees]
    void QuitRace(void*);  // 0x00725F30
    void TimeTrialEnd(void*);  // 0x00725F90
    void ChangeConfiguration(void*);  // 0x00726030
    void OnControllerOptionExit(PauseMenu*, unsigned int);  // 0x00726160
    int GetPausingRacer();  // 0x00726890
    void StartPause(int, unsigned int, unsigned int);  // 0x00726910
    void HandlePause();  // 0x00726CD0 [fp-callees]
    void ChangeTiltValue(void*);  // 0x00726DC0
    void ChangeMicrophoneEnabled(void*);  // 0x00727050
    void OnControllerOptionInit(PauseMenu*, unsigned int);  // 0x007270E0
    void DisplayWTInfo();  // 0x007275C0
    void DisplayInfo();  // 0x00727CC0 [fp-callees]
    void SetDifficulty(unsigned int, bool);  // 0x00728770
    void Update();  // 0x00728BC0 [callers2]
    void RestartRace(void*);  // 0x00729160
    PauseHandler();  // 0x007295D0 [const]

    CSizedStringGen * m_pSubTitle; // +0x0
    unsigned int m_controllerLayout; // +0x4
    int m_difficulty; // +0x8
    int m_racer; // +0xC
    unsigned char m_allowed; // +0x10
    unsigned char m_forced; // +0x11
    unsigned char m_menuOpened; // +0x12
    int m_difficultyPressed; // +0x14
    int m_step; // +0x18
    int m_difficultyAnimDone; // +0x1C
    unsigned int m_savedFocus; // +0x20
    char m_unknown24[0x4];
    int m_fadeSoundPlayed; // +0x28
    float m_fadeLength; // +0x2C
    float m_fadeTime; // +0x30
    float m_fadeDelay; // +0x34
    PauseMenu m_controllerMenu; // +0x38
    PauseMenu m_displayMenu; // +0x358
    PauseMenu m_audioMenu; // +0x678
    PauseMenu m_optionsMenu; // +0x998
    PauseMenu m_cupMenu; // +0xCB8
    PauseMenu m_raceMenu; // +0xFD8
    PauseMenu m_networkMenu; // +0x12F8
    PauseMenu m_partyMenu; // +0x1618
    PauseMenu m_timeTrialMenu; // +0x1938
    PauseMenu * m_pActiveMenu; // +0x1C58
    PauseMenu * m_pModeMenus[6]; // +0x1C5C
    unsigned int m_soundEffectVolume; // +0x1C74
    unsigned int m_voiceVolume; // +0x1C78
    unsigned int m_crowdVolume; // +0x1C7C
    unsigned int m_musicVolume; // +0x1C80
    unsigned int m_pushToTalk; // +0x1C84
    unsigned int m_tiltTexts[3]; // +0x1C88
    unsigned int m_buttonPosTexts[3]; // +0x1C94
    unsigned int m_pilotAidTexts[3]; // +0x1CA0
    unsigned int m_configurationTexts[2]; // +0x1CAC
    CSizedStringGen * m_pPanelTexts[2]; // +0x1CB4
    int m_audioPaused; // +0x1CBC
    int m_requestPending; // +0x1CC0
    int m_requestRacer; // +0x1CC4
    unsigned int m_requestTakeFocus; // +0x1CC8
    unsigned int m_requestOpenMenu; // +0x1CCC
    unsigned int m_requestFocus; // +0x1CD0
    char m_unknown1CD4[0x4]; // up to the class size 0x1CD8
};
