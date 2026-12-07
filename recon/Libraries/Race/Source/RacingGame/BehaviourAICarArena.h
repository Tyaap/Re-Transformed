#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "BehaviourAICarBase.h"

class Message;

class BehaviourAICarArena : public BehaviourAICarBase
{
public:
    // Guessed: the names (UpdateSteeringTarget's steering state)
    enum
    {
        kSteer_None = 0,
        kSteer_Direct = 1,
        kSteer_Path = 2,
        kSteer_NewTarget = 3
    };
    virtual ~BehaviourAICarArena(); // 0x008382E0
    virtual void OnMsg(Message*) override; // 0x0068CB30
    virtual void OnEnter() override; // 0x00837950
    virtual void OnUpdate() { BehaviourAICarBase::OnUpdate(); } // 0x00837860
    virtual void Reset() override; // 0x00837C10
    virtual void UpdateControls() override; // 0x00837C50
    virtual void UpdateSteering() override; // 0x00837940
    virtual void UpdateSteeringTarget() override; // 0x00837F50

    void SetPedalsForSpeed(float targetSpeed, float &throttle, float &brake);
    bool SkipPassedNode(float fraction);

    // SetPedalsForSpeed(float, float&, float&);  // 0x00837870
    void AdjustSpeedForTarget(float&, float&);  // 0x008379D0 [scored]
    // SkipPassedNode(float);  // 0x00837CF0
    BehaviourAICarArena();  // 0x00837DB0

    float m_replanTimer; // +0x1A0
    Se_TDataArray<unsigned int> m_path; // +0x1A4
    char m_unknown1BC[0x8];
    unsigned int m_pathIndex; // +0x1C4
    float m_reverseTimer; // +0x1C8
    float m_nodeDistance; // +0x1CC
    float m_stuckTimer; // +0x1D0
    int m_steerState; // +0x1D4
};
