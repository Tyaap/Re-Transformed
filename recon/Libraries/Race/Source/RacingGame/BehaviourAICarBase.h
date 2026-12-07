#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/BehaviourAIBase.h"

class CarControls;
class Message;
namespace SlSimdMath { class SlVector4; }

class BehaviourAICarBase : public BehaviourAIBase
{
public:
    virtual ~BehaviourAICarBase(); // 0x0083A1E0
    virtual void OnMsg(Message*) override; // 0x00838480
    virtual void OnEnter() override; // 0x0083A080
    virtual void OnUpdate() override; // 0x0083A100
    virtual void OnExit() override; // 0x0083A0E0
    virtual void UpdateControls() override; // 0x0083A110
    virtual float GetSteering() override; // 0x008302F0
    virtual float GetThrottle() override; // 0x0082FEF0
    virtual float GetBrake() override; // 0x00830300
    virtual void UpdateSteering(); // 0x0083A270
    virtual void UpdateSpeed(); // 0x00837320
    virtual void UpdateSteeringTarget(); // 0x0075B850

    BehaviourAICarBase();  // 0x00839FB0
    // ~BehaviourAICarBase();  // 0x0083A010

    CarControls * m_pCarControls; // +0x160
    SlSimdMath::SlVector4 m_targetPoint; // +0x170
    float m_throttle; // +0x180
    float m_brake; // +0x184
    float m_steering; // +0x188
    float m_unknown18C; // +0x18C
    float m_speedLimit; // +0x190
    float m_steeringAngle; // +0x194
};
