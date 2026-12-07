#pragma once
#include "CameoFidgetRecord.h"
#include "Libraries/Race/Source/RacingGame/CameoBehaviourBase.h"

class Message;

class CameoBehaviourStaticFidget : public CameoBehaviourBase
{
public:
    virtual ~CameoBehaviourStaticFidget(); // 0x00705230
    virtual void OnMsg(Message*) override; // 0x0082AA20
    virtual void OnEnter() override; // 0x0082B240
    virtual void OnUpdate() override; // 0x0082AC20
    virtual void OnExit() override; // 0x0082C6C0
    virtual void Reset() { CameoBehaviourBase::Reset(); } // 0x0082AA10

    void PlayIdle();  // 0x0082AAB0
    void PlayFidget();  // 0x0082AB80
    CameoBehaviourStaticFidget();  // 0x0082B070
    // ~CameoBehaviourStaticFidget();  // 0x0082B0B0

    std::vector<CameoFidgetRecord> m_idles; // +0x430
    std::vector<CameoFidgetRecord> m_fidgets; // +0x440
    int m_state; // +0x450
    unsigned int m_loops; // +0x454
    float m_timer; // +0x458
    int m_visibilityDone; // +0x45C
};
