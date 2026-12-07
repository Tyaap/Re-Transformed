#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "BehaviourAICarBase.h"

class Message;

class BehaviourAICarTrack : public BehaviourAICarBase
{
public:
    virtual ~BehaviourAICarTrack(); // 0x008389C0
    virtual void OnMsg(Message*) override; // 0x00839CD0
    virtual void OnEnter() override; // 0x00838F90
    virtual void OnUpdate() override; // 0x00838580
    virtual void UpdateControls() override; // 0x00839DC0
    virtual void SetDriftAllowed(int) override; // 0x00830310
    virtual void UpdateSteering() override; // 0x00839C40
    virtual void UpdateSpeed() override; // 0x008385A0
    virtual void UpdateSteeringTarget() override; // 0x00839520
    virtual void UpdateStuck(); // 0x00838A60

    BehaviourAICarTrack();  // 0x00838490
    // ~BehaviourAICarTrack();  // 0x00838500
    void UpdateDrift();  // 0x00838620 [fp-callees]
    void UpdateSteeringDrift();  // 0x00838B10 [scored]
    void UpdateFlippyEffect();  // 0x00839140 [file-fp]
    void UpdateStunts();  // 0x008392F0 [scored]

    float m_lookAhead; // +0x1A0
    int m_driftAllowed; // +0x1A4
    int m_boost; // +0x1A8
    int m_stuntsA; // +0x1AC
    int m_stuntsB; // +0x1B0
    AIDriftState m_driftState; // +0x1B4
    char m_unknown1B8[0x14];
    Siff::NavData::TurnType m_driftSide; // +0x1CC
    float m_rejoinAcross; // +0x1D0
    float m_lineChangeTimer; // +0x1D4
    float m_airTime; // +0x1D8
    float m_stuntCoolDown; // +0x1DC
    float m_offTrackTimer; // +0x1E0
    int m_offTrack; // +0x1E4
    float m_lastDriftAngle; // +0x1E8
    int m_forceDriftEnd; // +0x1EC
    NavRacingLineTracker m_rejoinTracker; // +0x1F0
    float m_stuckTimer; // +0x3C0
    char m_unknown3C4[0x1C]; // up to the class size 0x3E0
};
