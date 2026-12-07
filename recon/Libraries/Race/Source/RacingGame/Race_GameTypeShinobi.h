#pragma once
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "Race_GameTypeArenaBase.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"

class Finisher;
class RacePosition;
class Racer;
class ShinobiUI;
namespace HUD { class Minimap_Item; }

class Race_GameTypeShinobi : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeShinobi(); // 0x00791750
    virtual void Init() override; // 0x0078FAD0
    virtual void LoadedInit() override; // 0x008A9F60
    virtual void OnNetMessage_Respot(Racer*) override; // 0x00793500
    virtual void Reset() override; // 0x007911D0
    virtual void StartSetupLoad() override; // 0x00791290
    virtual void SetupLoadInit() override; // 0x007914D0
    virtual void SetupGameModeUI(unsigned int) override; // 0x00791980
    virtual void OnPostIntegrate(float) override; // 0x007921C0
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x0078FAE0
    virtual void UpdateGameOverCheck() override; // 0x0078FFD0
    virtual int EnableGameNodes(unsigned int) override; // 0x00793960
    virtual void RaceEventInterface(int, int, int, void*) override; // 0x007934B0
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x0078FE60
    virtual int GetInterestedInVehicularCollision() override; // 0x007A3F40
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x00793360
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x00790070
    virtual void GetMiniMapIconScale(int, float&) override; // 0x00790940
    virtual void GetMiniMapTargetRacer(int, int&) override; // 0x00790950
    virtual float GetMiniMapClipRadius() override; // 0x00790960
    virtual void GetRacerMarkerEnabled(unsigned int, unsigned int, int, unsigned int&) override; // 0x00790490
    virtual int GetJumboMapMode() override; // 0x0045FC10
    virtual void SortFinalPositions(Finisher*, int) override; // 0x00790050
    virtual void ModeUpdate(float) override; // 0x00792840

    void AddCapturePoints(unsigned int);  // 0x0078FC60 [file-fp]
    void AddSurvivePoints();  // 0x0078FD50 [file-fp]
    void HUDUpdate(float);  // 0x007900F0
    void SetCentralString(char*);  // 0x00790500 [file-fp]
    void ShowTargetedMessage(int);  // 0x00790590
    Race_GameTypeShinobi();  // 0x00790F10 [scored]
    // ~Race_GameTypeShinobi();  // 0x00791030
    void ActiveReset();  // 0x00791790
    void MarkPlayer(int);  // 0x00791870
    void StartGame();  // 0x007919F0
    void CaptureRacer(int, int);  // 0x00791E00
    void CreateEntities();  // 0x00793520

    GameEffectParticleSystem m_bursts[6]; // +0x120
    GameEffectParticleSystem m_glows[6]; // +0x660
    float m_burstTimers[6]; // +0xBA0
    ArenaObject m_racerObjects[5]; // +0xBC0
    ArenaObject m_bonusObjects[12]; // +0x13E0
    ArenaObject m_goalObject[1]; // +0x2760
    float m_bonusTimers[12]; // +0x2900
    unsigned int m_capturedMask; // +0x2930
    float m_roundTimer; // +0x2934
    int m_unknown2938; // +0x2938
    int m_unknown293C; // +0x293C
    unsigned char m_started; // +0x2940
    int m_targetRacer; // +0x2944
    float m_startTime; // +0x2948
    int m_clockOn; // +0x294C
    int m_resetRequest; // +0x2950
    int m_lastCaptor; // +0x2954
    unsigned char m_captureCounts[5]; // +0x2958
    ShinobiUI * m_pUI; // +0x2960
    int m_openPanel; // +0x2964
    int m_modeState; // +0x2968
    char m_unknown296C[0x4];
    int m_resultState; // +0x2970
    float m_resultTimer; // +0x2974
};

class ShinobiUI : public SecondaryScreenManager::TouchCallback
{
public:
    virtual ~ShinobiUI(); // 0x00791250
    virtual void OnTouch(unsigned int, float, float, int) override; // 0x00790EE0

    void Reset();  // 0x00790970
    void InitDRC();  // 0x00790AB0
    void UpdateDRC();  // 0x00790BC0

    Race_GameTypeShinobi * m_pMode; // +0x4
};
