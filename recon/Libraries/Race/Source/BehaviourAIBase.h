#pragma once
#include "Libraries/Race/Source/RacingGame/AIArmMessage.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "AIProfileTypes.h"
#include "Libraries/Race/Source/RacingGame/AIWobbleParams.h"
#include "BehaviourBase.h"

class Message;
namespace SlSimdMath { class SlVector4; }

// Guessed: the names. The drift steps of the track AI (BehaviourAICarTrack / BoatTrack / PlaneTrack::UpdateDrift).
enum AIDriftState
{
    AIDriftState_None = 0,      // looking for a drift marker
    AIDriftState_TurnIn = 1,    // steering to the side until the vehicle leans into it
    AIDriftState_Start = 2,     // drift held until the drift direction is the side's
    AIDriftState_Drifting = 3,  // drifting until an end marker, a low speed or a new side
    AIDriftState_Release = 4,   // drift let go, waiting for it to end
    AIDriftState_Hold = 5       // drift held (no step sets it)
};

class BehaviourAIBase : public BehaviourBase
{
public:
    virtual void OnMsg(Message*) override; // 0x0088D940
    virtual void OnEnter() override; // 0x0088E300
    virtual void UpdateControls() override; // 0x0088E1C0
    virtual float GetSteering() { return 0.0f; } // 0x005937E0
    virtual float GetPitch() { return 0.0f; } // 0x005937E0
    virtual float GetThrottle() { return 1.0f; } // 0x006A7760
    virtual float GetBrake() { return 0.0f; } // 0x005937E0
    virtual void SetDriftAllowed(int) {} // 0x0068CB30

    bool TargetInView(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float);  // 0x008378F0
    void UpdateTakeOverCheck();  // 0x0088D9A0 [fp-callees]
    BehaviourAIBase();  // 0x0088E120

    int m_armed; // +0xBC
    AIArmMessage m_armMessage; // +0xC0
    AIProfile_VehicleHandling * m_pProfile; // +0xE4
    NavRacingLineLocation m_lineLocation; // +0xF0
    const AIWobbleParams * m_pAimTarget; // +0x140
    float m_nextA; // +0x144
    float m_nextB; // +0x148
    float m_rollDelay; // +0x14C
    float m_drawn; // +0x150
    float m_wobbleTimer; // +0x154
    int m_lineOffsetDirty; // +0x158
    float m_rollSpeed; // +0x15C
};
