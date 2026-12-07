#pragma once
#include "CameoBehaviourAnimatedHazard.h"

class Message;

class CameoBehaviourDropper : public CameoBehaviourAnimatedHazard
{
public:
    virtual ~CameoBehaviourDropper(); // 0x0082E3A0
    virtual void OnMsg(Message*) override; // 0x0082EA80
    virtual void OnEnter() override; // 0x0082E360
    virtual void OnUpdate() override; // 0x0082E480
    virtual void Reset() override; // 0x0082E980
    virtual void UpdateSplinePosition() override; // 0x0082E380

    CameoBehaviourDropper();  // 0x0082E320
    // ~CameoBehaviourDropper();  // 0x0082E340
    void BeginMovement();  // 0x0082E3E0 [file-fp]
    void DropItem();  // 0x0082E6E0

    int m_resumeState; // +0x500
    unsigned int m_nextDropItem; // +0x504
};
