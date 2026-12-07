#pragma once
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "ServiceBase.h"

class GameEffectAllStar;
class Inventory;
class Racer;
class SeInstanceAnimationStreamNode;
class SeInstanceAnimatorNode;
class SlXMLAttribute;
class SeInstanceCameraNode;
class SeInstanceNode;
namespace AllStar { class AllStarSetup; }
namespace SlSimdMath { class SlMatrix4; }

namespace AllStar {
// Wii U: the enum AllStar::State (SwitchState__Q2_7AllStar17RacerAllStarPowerFQ2_7AllStar5State); Guessed: the enumerator names, after the UpdateState_* function each runs (Wii U names). The step of a racer's All-Star power in m_state; UpdateService runs one UpdateState_* per state.
enum State
{
    State_Init = 0,
    State_Inactive = 1,
    State_InitTrigger = 2,
    State_Trigger = 3,
    State_Intro = 4,
    State_Active = 5,
    State_OutroStage1 = 6,
    State_OutroStage2 = 7,
};

class RacerAllStarPower : public ServiceBase
{
public:
    virtual ~RacerAllStarPower(); // 0x006D0D30
    virtual void InitialiseService(); // 0x006CF9E0
    virtual void SetServiceObject(void*); // 0x00609E60
    virtual void UpdateService(float); // 0x006D1400
    virtual void OnGameStop(); // 0x006D0D70

    void SwitchState(AllStar::State state);  // no PC copy
    int CalcCurrentQuart(unsigned int segment);  // no PC copy

    void UpdateState_Inactive(float);  // 0x006CF100
    void Start();  // 0x006CF130
    void SetCurrentDriveMode(::eDriveMode);  // 0x006CF150 [callers2]
    int StopCameraAnim();  // 0x006CF1A0
    float GetTopSpeedMul() const;  // 0x006CF200 [file-fp]
    void ApplyModelOffset(SlSimdMath::SlMatrix4&) const;  // 0x006CF290
    unsigned int CalcSegementPoints();  // 0x006CF400
    unsigned int GetCurrentSegment();  // 0x006CF440 [file-fp]
    void UpdateState_InitTrigger(float);  // 0x006CFAD0
    void UpdateState_Intro(float);  // 0x006CFC80
    void UpdateAutoBraking(float);  // 0x006CFD50 [scored]
    void Enable();  // 0x006CFEE0 [const]
    void StopAllStarSounds(unsigned int);  // 0x006CFF90
    void UpdateAwardAllStar(float);  // 0x006D0070 [file-fp]
    void SetupAllStarSegments();  // 0x006D0140
    void UpdateState_Active(float);  // 0x006D0310 [callers2]
    int StartCameraAnim();  // 0x006D03F0 [file-fp]
    void ResetAfterStop();  // 0x006D04B0
    void ExitAllStarDriveMode(unsigned int);  // 0x006D0540
    int CheckAwardAllStar(float);  // 0x006D0640
    void StartRace(unsigned int);  // 0x006D0750
    RacerAllStarPower();  // 0x006D07B0 [file-fp]
    void UpdateState_Trigger(float);  // 0x006D09A0 [callers2]
    void UpdateState_OutroStage1(float);  // 0x006D0B20
    void UpdateState_OutroStage2(float);  // 0x006D0BD0
    void Stop(unsigned int);  // 0x006D0C40
    int CreateCameraAnim();  // 0x006D0D90
    void UpdateState_Init(float);  // 0x006D13C0

    const AllStar::AllStarSetup * m_pSetup; // +0x14
    Racer * m_pOwner; // +0x18
    int m_valid; // +0x1C
    float m_duration; // +0x20
    float m_runTime; // +0x24
    float m_stateTime; // +0x28
    AllStar::State m_state; // +0x2C
    unsigned int m_previousDriveMode; // +0x30
    unsigned int m_driveMode; // +0x34
    int m_autoDriving; // +0x38
    SePtr<SeInstanceNode > m_animScene; // +0x3C
    SePtr<SeInstanceCameraNode > m_animCamera; // +0x44
    SePtr<SeInstanceAnimatorNode > m_animAnimator; // +0x4C
    SePtr<SeInstanceAnimationStreamNode > m_anim; // +0x54
    int m_animCreated; // +0x5C
    int m_animPlaying; // +0x60
    float m_brakeSpeedLimit; // +0x64
    float m_brakeStrength; // +0x68
    float m_brakeTime; // +0x6C
    int m_planeWeaponGiven; // +0x70
    GameEffectAllStar * m_pEffect; // +0x74
    Inventory * m_pInventory; // +0x78
    float m_baseSpeed; // +0x7C
    float m_introTopSpeed; // +0x80
    unsigned int m_unknown84; // +0x84
    int m_stickerGiven; // +0x88
    int m_startRequested; // +0x8C
    int m_numRacersAtStart; // +0x90
    unsigned int m_unknown94; // +0x94
    int m_raceStarted; // +0x98
    int m_startPoints; // +0x9C
    int m_points; // +0xA0
    int m_pointsPending; // +0xA4
    int m_pointsNew; // +0xA8
    float m_segmentBounds[15]; // +0xAC
    int m_lastSegment; // +0xE8
    int m_lastQuarter; // +0xEC
    int m_musicStarted; // +0xF0
    int m_sound; // +0xF4
};
}
namespace AllStar
{
	void SerialiseSetup(SlXMLAttribute* parent, unsigned int flags);
}
