#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "Libraries/Race/Source/RacingGame/BehaviourAIBoatBase.h"

class Message;

class BehaviourAIBoatArena : public BehaviourAIBoatBase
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
    virtual ~BehaviourAIBoatArena(); // 0x008356B0
    virtual void OnMsg(Message*) override; // 0x0068CB30
    virtual void OnEnter() override; // 0x00834CF0
    virtual void OnUpdate() override; // 0x00837860
    virtual void Reset() { BehaviourAIBoatBase::Reset(); m_path.DestroyAll(); m_replanTimer = 0.0f; m_stuckTimer = 0.0f; m_pathIndex = 0; m_reverseTimer = 0.0f; m_steerState = kSteer_None; }  // 0x00837C10, a header inline (the destructor 0x008351E0 has it in line), folded with BehaviourAICarArena::Reset
    virtual void UpdateControls() override; // 0x00834FB0
    virtual void UpdateSteering() override; // 0x00834CE0
    virtual void UpdateSteeringTarget() override; // 0x008352C0

    void AdjustSpeedForTarget(float&, float&);  // 0x00834D70
    bool SkipPassedNode(float);  // 0x00835050
    BehaviourAIBoatArena();  // 0x00835120

    float m_replanTimer; // +0x1A0
    Se_TDataArray<unsigned int> m_path; // +0x1A4
    char m_unknown1BC[0x8];
    unsigned int m_pathIndex; // +0x1C4
    float m_reverseTimer; // +0x1C8
    float m_nodeDistance; // +0x1CC
    float m_stuckTimer; // +0x1D0
    int m_steerState; // +0x1D4
};
