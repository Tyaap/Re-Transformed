#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "BehaviourAIBase.h"

class Message;
namespace SlSimdMath { class SlVector4; }

class BehaviourAIPlaneBase : public BehaviourAIBase
{
public:
    virtual ~BehaviourAIPlaneBase(); // 0x00834B70
    virtual void OnMsg(Message* msg) { BehaviourAIBase::OnMsg(msg); } // 0x00838480
    virtual void OnEnter() override; // 0x00834A30
    virtual void OnUpdate() override; // 0x0083A100
    virtual void OnExit() override; // 0x00834A80
    virtual void UpdateControls() override; // 0x00834AB0
    virtual float GetSteering() override; // 0x0082FA00
    virtual float GetPitch() override; // 0x0082FA10
    virtual float GetThrottle() override; // 0x0082FA20
    virtual void UpdateSteering(float&, float&); // 0x00834C00
    virtual void ApplySteeringDamping(float&, float&); // 0x00834B30
    virtual void UpdateSteeringTarget(); // 0x0075B850
    virtual void UpdateSpeed(); // 0x00834AA0

    BehaviourAIPlaneBase();  // 0x00834960
    // ~BehaviourAIPlaneBase();  // 0x008349C0

    SlSimdMath::SlVector4 m_steeringTarget; // +0x160
    float m_throttle; // +0x170
    float m_targetSpeed; // +0x174
    float m_stickX; // +0x178
    float m_stickY; // +0x17C
    float m_driftAngle; // +0x180
};
