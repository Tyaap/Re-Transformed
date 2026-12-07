#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAIBoatTrack.h"

class BoostStart;

class BehaviourRollingStartBoat : public BehaviourAIBoatTrack
{
public:
    virtual ~BehaviourRollingStartBoat(); // 0x00830250
    virtual void OnEnter() override; // 0x00830110
    virtual void OnUpdate() override; // 0x0082FF20
    virtual void OnExit() override; // 0x008301F0
    virtual void UpdateControls() override; // 0x0082FF50
    virtual void UpdateSpeed() override; // 0x0082FF80
    virtual void UpdateSteeringTarget() override; // 0x0082FFD0

    BehaviourRollingStartBoat();  // 0x0082FE90
    // ~BehaviourRollingStartBoat();  // 0x00830070

    BoostStart * m_pBoostStart; // +0x3C0
    SlSimdMath::SlMatrix4 m_startMatrix; // +0x3D0
    unsigned int m_firstSpeedFix; // +0x410
    float m_lineOffset; // +0x414
    float m_startTimer; // +0x418
};
