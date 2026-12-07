#pragma once
#include "SeCore/Common/Se_TDataArray.h"
#include "SlCore/Common/SlColourf.h"
#include "CameoBehaviourBase.h"

class Message;
class Racer;
class SeInstanceEntityNode;

class CameoBehaviourAnimatedHazard : public CameoBehaviourBase
{
public:
    // Guessed: the names (the old file-local ones; Dropping, Intro from behaviour). The hazard state, in
    // m_hazardState, shared by the subclasses: Dropping is a dropper's drop time line (then Moving), Intro an
    // attacker's intro time line (then Idle), IntoAttack / Attacking / OutOfAttack an attacker's attack.
    enum HazardState
    {
        kState_Start = 0,
        kState_Idle = 1,
        kState_ActiveStart = 2,
        kState_ActiveIdle = 3,
        kState_ActiveEnd = 4,
        kState_Moving = 5,
        kState_Exploded = 6,
        kState_Dropping = 7,
        kState_IntoAttack = 8,
        kState_OutOfAttack = 9,
        kState_Attacking = 10,
        kState_Intro = 11,
        kState_Waiting = 12
    };

    virtual ~CameoBehaviourAnimatedHazard(); // 0x0082F1E0
    virtual void OnMsg(Message*) override; // 0x0082F960
    virtual void OnEnter() override; // 0x0082EE40
    virtual void OnUpdate() override; // 0x0082F4E0
    virtual void OnExit() override; // 0x0082EC30
    virtual void Reset() override; // 0x0082EAD0
    virtual void UpdateVisibility(SeInstanceEntityNode*, SlColourf<0, 1, 2, 3>&) override; // 0x0082EAF0
    virtual void UpdateSplinePosition(); // 0x0082F070
    virtual float SetSplinePostion(float, unsigned int); // 0x0082EC00

    void UpdateFade();
    void UpdateBlink();

    // UpdateFade();  // 0x0082EB20
    // UpdateBlink();  // 0x0082EC90
    CameoBehaviourAnimatedHazard();  // 0x0082ED30
    // ~CameoBehaviourAnimatedHazard();  // 0x0082ED90
    void TriggerExplosion(SlSimdMath::SlMatrix4&);  // 0x0082EF50
    void TriggerExplosionWithRacer(Racer*, SlSimdMath::SlMatrix4&);  // 0x0082F220
    Racer * CheckForCollisionWithRacer(int, Racer*);  // 0x0082F340

    int m_hazardState; // +0x430
    char m_unknown434[0x4];
    float m_timer; // +0x438
    float m_splinePosition; // +0x43C
    float m_splineLength; // +0x440
    float m_splineSpeed; // +0x444
    Se_TDataArray<float> m_arcLengths; // +0x448
    char m_unknown460[0x8];
    float m_extraTime; // +0x468
    SlSimdMath::SlMatrix4 m_frame; // +0x470
    float m_fadeDuration; // +0x4B0
    float m_fadeTime; // +0x4B4
    SlColourf<0, 1, 2, 3> m_fadeFrom; // +0x4B8
    SlColourf<0, 1, 2, 3> m_fadeTo; // +0x4C8
    SlColourf<0, 1, 2, 3> m_colour; // +0x4D8
    int m_showPending; // +0x4E8
    int m_blinking; // +0x4EC
    float m_showTime; // +0x4F0
    int m_shown; // +0x4F4
};
