#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAIPlaneTrack.h"

class BoostStart;

class BehaviourRollingStartPlane : public BehaviourAIPlaneTrack
{
public:
    virtual ~BehaviourRollingStartPlane(); // 0x0082FE50
    virtual void OnEnter() override; // 0x0082FA40
    virtual void OnUpdate() override; // 0x0082FB40
    virtual void OnExit() override; // 0x0082FD00
    virtual void UpdateControls() override; // 0x0082FD80
    virtual void UpdateSteeringTarget() override; // 0x0082FBC0
    virtual void UpdateSpeed() override; // 0x0082FB70

    BehaviourRollingStartPlane();  // 0x0082F9A0
    // ~BehaviourRollingStartPlane();  // 0x0082FC60

    BoostStart * m_pBoostStart; // +0x3E0
    unsigned int m_firstSpeedFix; // +0x3E4
    float m_lineOffset; // +0x3E8
    float m_unknown3EC; // +0x3EC
};
