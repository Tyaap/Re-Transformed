#pragma once
#include "Libraries/Race/Source/GameManager.h"
#include "StateBase.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"

class GameCameraChase;
class SlXMLAttribute;

// base ITouchMenu at +0x10
// base IMouseMenu at +0x14
class GameState_ShowCountdown : public StateBase, public ITouchMenu, public IMouseMenu
{
public:
    virtual ~GameState_ShowCountdown(); // 0x00705150
    virtual void OnEnter() override; // 0x00803CD0
    virtual void OnUpdate() override; // 0x00804B90
    virtual void OnExit() override; // 0x00803DC0

    virtual void TouchMenu_AreaReleased(unsigned int) override;
    static float ms_fBlackTime;  // 0x00B96BE0
    static float ms_fFadeDownTime;  // 0x00B96BD8
    static float ms_fFadeUpTime;  // 0x00B96BDC
    static float ms_fDelayStart;  // 0x00B96BE4
    static float ms_fPanBlendPower;  // 0x00B96BEC
    static float ms_fPrematureFinish;  // 0x00B96BE8

    GameState_ShowCountdown() {}  // 0x00704830
    void EnableRollingStartCameras();  // 0x00803E40
    void UpdateGridStartCamera(GameCameraChase*, int);  // 0x00803EC0 [file-fp]
    void TriggerCountDownAnim();  // 0x008041D0
    float GetTotalTimeRemaining();  // 0x00804480
    static void Serialise(SlXMLAttribute*, unsigned int);  // 0x008044E0
    int TakeRevRequest();  // 0x00804A20
    void UpdateRollingStartCamera(GameCameraChase*, int);  // 0x00804A30 [file-fp]
    void UpdateCamera();  // 0x00804B10 [fp-callees]

    char m_sceneCreated; // +0x18
    int m_count; // +0x1C
    StateTimer m_countTimer; // +0x20
    int m_step; // +0x2C
    int m_counting; // +0x30
    int m_fading; // +0x34
    int m_cameraStage[10]; // +0x38
    int m_flagManMoved; // +0x60
    int m_revRequest; // +0x64
};
