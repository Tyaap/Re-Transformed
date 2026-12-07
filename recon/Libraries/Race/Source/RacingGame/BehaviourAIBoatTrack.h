#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "BehaviourAIBoatBase.h"

class Message;

class BehaviourAIBoatTrack : public BehaviourAIBoatBase
{
public:
    virtual ~BehaviourAIBoatTrack(); // 0x00835CA0
    virtual void OnMsg(Message*) override; // 0x00836E60
    virtual void OnEnter() override; // 0x008357E0
    virtual void OnUpdate() override; // 0x00837860
    virtual void UpdateControls() override; // 0x00836F40
    virtual void SetDriftAllowed(int) override; // 0x0082FF10
    virtual void UpdateSteering() override; // 0x00836DB0
    virtual void UpdateSpeed() override; // 0x008358B0
    virtual void UpdateSteeringTarget() override; // 0x00836610

    BehaviourAIBoatTrack();  // 0x008356F0
    // ~BehaviourAIBoatTrack();  // 0x00835760
    void UpdateDrift();  // 0x00835980 [fp-callees]
    void UpdateSteeringDrift();  // 0x00835D40 [scored]
    void UpdateFlippyEffect();  // 0x00836150 [file-fp]
    void UpdateStunts();  // 0x00836300

    float m_lineOffset; // +0x1A0
    float m_lookAhead; // +0x1A4
    int m_canDrift; // +0x1A8
    int m_fullThrottle; // +0x1AC
    unsigned int m_noOvertake; // +0x1B0
    int m_noOvertakeLatched; // +0x1B4
    AIDriftState m_driftState; // +0x1B8
    char m_unknown1BC[0x14];
    Siff::NavData::TurnType m_driftSide; // +0x1D0
    float m_trackSide; // +0x1D4
    float m_lineChangeTimer; // +0x1D8
    float m_timer; // +0x1DC
    float m_offLineTimer; // +0x1E0
    int m_offTrack; // +0x1E4
    float m_lastDriftAngle; // +0x1E8
    NavRacingLineTracker m_rejoinTracker; // +0x1F0
};
