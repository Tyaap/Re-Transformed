#pragma once
#include "Libraries/Race/Source/RacingGame/CameoBehaviourAnimatedHazard.h"

class CameoBehaviourAttackerStatic : public CameoBehaviourAnimatedHazard
{
public:
    virtual ~CameoBehaviourAttackerStatic(); // 0x0082C6F0
    virtual void OnEnter() override; // 0x0082C730
    virtual void OnUpdate() override; // 0x0082C810
    virtual void OnExit() override; // 0x0082C6C0

    CameoBehaviourAttackerStatic();  // 0x0082C690

    int m_attackCount; // +0x500
    unsigned int m_attacks[8]; // +0x504
};
