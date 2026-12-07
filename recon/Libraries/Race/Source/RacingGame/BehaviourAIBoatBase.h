#pragma once
#include "Libraries/Race/Source/BehaviourAIBase.h"

class BoatControls;
class Message;
namespace SlSimdMath { class SlVector4; }

class BehaviourAIBoatBase : public BehaviourAIBase
{
public:
    virtual ~BehaviourAIBoatBase(); // 0x00837340
    virtual void OnMsg(Message* msg) { BehaviourAIBase::OnMsg(msg); } // 0x00838480
    virtual void OnEnter() override; // 0x00837250
    virtual void OnUpdate() override; // 0x0083A100
    virtual void UpdateControls() override; // 0x008372B0
    virtual float GetSteering() override; // 0x00830300
    virtual float GetThrottle() override; // 0x0082FEF0
    virtual float GetBrake() override; // 0x0082FF00
    virtual void UpdateSteering(); // 0x008373D0
    virtual void UpdateSpeed(); // 0x00837320
    virtual void UpdateSteeringTarget(); // 0x0075B850

    BehaviourAIBoatBase();  // 0x00837180
    // ~BehaviourAIBoatBase();  // 0x008371E0

    BoatControls * m_pBoatControls; // +0x160
    SlSimdMath::SlVector4 m_targetPoint; // +0x170
    float m_throttle; // +0x180
    float m_steer; // +0x184
    char m_unknown188[0x4];
    float m_speedLimit; // +0x18C
    float m_steerAngle; // +0x190
    float m_brake; // +0x194
};
