#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/BehaviourAIPlaneBase.h"

class Message;
namespace SlSimdMath { class SlVector4; }

class BehaviourAIPlaneNights : public BehaviourAIPlaneBase
{
public:
    virtual ~BehaviourAIPlaneNights(); // 0x00831FC0
    virtual void OnMsg(Message*) override; // 0x00832820
    virtual void OnEnter() override; // 0x008329D0
    virtual void OnUpdate() override; // 0x00832BB0
    virtual void UpdateControls() override; // 0x00831EC0
    virtual void UpdateSteering(float&, float&) override; // 0x008320B0
    virtual void UpdateSteeringTarget() override; // 0x00832E40
    virtual void UpdateSpeed() override; // 0x00832050

    void ChangeRacingLineOffsets();

    BehaviourAIPlaneNights();  // 0x00831E40

    float m_lookAhead; // +0x190
    int m_newLine; // +0x194
    unsigned int m_hold; // +0x198
    char m_unknown19C[0x4];
    float m_sideOffset; // +0x1A0
    float m_heightOffset; // +0x1A4
    char m_unknown1A8[0x8];
    int m_reactionPending; // +0x1B0
    float m_reactionTime; // +0x1B4
    float m_offsetChangeTimer; // +0x1B8
    SlSimdMath::SlVector4 m_flightVelocity; // +0x1C0
    SlSimdMath::SlVector4 m_unknown1D0; // +0x1D0
    char m_flying; // +0x1E0
};
