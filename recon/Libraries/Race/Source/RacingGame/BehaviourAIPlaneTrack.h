#pragma once
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "Libraries/Race/Source/BehaviourAIPlaneBase.h"

class Message;
class Racer;
namespace SlSimdMath { class SlVector4; }

class BehaviourAIPlaneTrack : public BehaviourAIPlaneBase
{
public:
    virtual ~BehaviourAIPlaneTrack(); // 0x00833760
    virtual void OnMsg(Message*) override; // 0x00834490
    virtual void OnEnter() override; // 0x008346B0
    virtual void OnUpdate() override; // 0x00834800
    virtual void UpdateControls() override; // 0x00833800
    virtual void SetDriftAllowed(int) override; // 0x0082FA30
    virtual void UpdateSteering(float&, float&) override; // 0x00834110
    virtual void UpdateSteeringTarget() override; // 0x00833B60
    virtual void UpdateSpeed() override; // 0x00832DE0

    BehaviourAIPlaneTrack();  // 0x00833360
    // ~BehaviourAIPlaneTrack();  // 0x008333D0
    void UpdateDrift();  // 0x00833450 [fp-callees]
    static float UpdateSteeringDrift(Racer*, const SlSimdMath::SlVector4&, float*, float*, unsigned int*);  // 0x00833880
    void ChangeRacingLineOffsets();  // 0x008343A0

    float m_lookAhead; // +0x190
    int m_lineChanged; // +0x194
    unsigned int m_aimFlag; // +0x198
    char m_unknown19C[0x4];
    float m_sideOffset; // +0x1A0
    float m_heightOffset; // +0x1A4
    char m_unknown1A8[0x8];
    unsigned int m_hesitating; // +0x1B0
    float m_hesitateTime; // +0x1B4
    float m_offsetChangeTimer; // +0x1B8
    int m_driftAllowed; // +0x1BC
    char m_unknown1C0[0x4];
    int m_boostAllowed; // +0x1C4
    AIDriftState m_driftState; // +0x1C8
    char m_unknown1CC[0x14];
    Siff::NavData::TurnType m_driftSide; // +0x1E0
    float m_rejoinAcross; // +0x1E4
    float m_rejoinTimer; // +0x1E8
    char m_unknown1EC[0x8];
    float m_unknown1F4; // +0x1F4
    char m_unknown1F8[0x8];
    int m_allStarDriveMode; // +0x200
    NavRacingLineTracker m_rejoinTracker; // +0x210
};
