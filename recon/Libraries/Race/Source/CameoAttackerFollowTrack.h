#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "Libraries/Race/Source/CameoAttackerRoute.h"
#include "Libraries/Race/Source/CameoBehaviourDropperFollowTrack.h"

class CameoBehaviourAttackerFollowTrack : public CameoBehaviourDropperFollowTrack
{
public:
    virtual ~CameoBehaviourAttackerFollowTrack(); // 0x0082DA60
    virtual void OnEnter() override; // 0x0082DAA0
    virtual void OnUpdate() override; // 0x0082CEB0

    void ResetAnimatorLocators(int);  // 0x0082CC60 [scored]
    CameoBehaviourAttackerFollowTrack();  // 0x0082D8F0
    // ~CameoBehaviourAttackerFollowTrack();  // 0x0082D980

    Se_TDataArray<AttackerRoute> m_routes; // +0x6E0
    char m_unknown6F8[0x8];
    float m_attackDuration; // +0x700
    float m_attackTimer; // +0x704
    float m_cooldown; // +0x708
    float m_cooldownTimer; // +0x70C
};
