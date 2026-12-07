#pragma once
#include "Libraries/Race/Source/BehaviourAIPlaneBase.h"

class Message;

class BehaviourAIPlanePanza : public BehaviourAIPlaneBase
{
public:
    virtual ~BehaviourAIPlanePanza(); // 0x00832D50
    virtual void OnMsg(Message*) override; // 0x00832820
    virtual void OnEnter() override; // 0x008330D0
    virtual void OnUpdate() override; // 0x00832BB0
    virtual void UpdateControls() override; // 0x00832C60
    virtual void UpdateSteering(float&, float&) override; // 0x0079C370
    virtual void UpdateSteeringTarget() override; // 0x00832E40
    virtual void UpdateSpeed() override; // 0x00832DE0

    void ChangeRacingLineOffsets();  // 0x00832730
    BehaviourAIPlanePanza();  // 0x00832C00

    float m_lookAhead; // +0x190
    int m_flightMode; // +0x194
    unsigned int m_hold; // +0x198
    char m_unknown19C[0x4];
    float m_sideOffset; // +0x1A0
    float m_heightOffset; // +0x1A4
    char m_unknown1A8[0x8];
    int m_reactionPending; // +0x1B0
    float m_reactionTime; // +0x1B4
    float m_offsetChangeTimer; // +0x1B8
};
