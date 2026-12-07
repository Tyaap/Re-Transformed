#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAICarTrack.h"

class BoostStart;

class BehaviourRollingStart : public BehaviourAICarTrack
{
public:
    virtual ~BehaviourRollingStart(); // 0x008306A0
    virtual void OnEnter() override; // 0x00830320
    virtual void OnUpdate() override; // 0x00830430
    virtual void OnExit() override; // 0x00830640
    virtual void UpdateControls() override; // 0x00830460
    virtual void UpdateSpeed() override; // 0x00830490
    virtual void UpdateSteeringTarget() override; // 0x00830500

    BehaviourRollingStart();  // 0x00830290
    // ~BehaviourRollingStart();  // 0x008305A0

    BoostStart * m_pBoostStart; // +0x3E0
    unsigned int m_firstSpeedFix; // +0x3E4
    float m_lineOffset; // +0x3E8
    float m_unknown3EC; // +0x3EC
};
