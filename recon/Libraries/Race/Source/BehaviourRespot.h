#pragma once
#include "BehaviourBase.h"

class BehaviourRespot : public BehaviourBase
{
public:
    virtual ~BehaviourRespot(); // 0x00831340
    virtual void OnEnter() override; // 0x00831AB0
    virtual void OnUpdate() override; // 0x00831BE0
    virtual void OnExit() override; // 0x00831B10
    virtual void UpdateControls() override; // 0x008312D0

    void ChangeSubState(int);

    BehaviourRespot();  // 0x00831240
    unsigned int GetSceneHash();  // 0x008313D0
    unsigned int GetAnimHash();  // 0x00831520 [callgraph2]
    // ChangeSubState(int);  // 0x00831670

    int m_subState; // +0xBC
    float m_timer; // +0xC0
    unsigned char m_flag; // +0xC4
    char m_screenShown; // +0xC5
    unsigned int m_reason; // +0xC8
    unsigned int m_driveMode; // +0xCC
    int m_point; // +0xD0
    int m_animPlayed; // +0xD4
    unsigned int m_weaponsWereOn; // +0xD8
};
