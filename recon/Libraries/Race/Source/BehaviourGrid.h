#pragma once
#include "BehaviourBase.h"

class BoostStart;
class Message;

class BehaviourGrid : public BehaviourBase
{
public:
    virtual ~BehaviourGrid(); // 0x0083CCD0
    virtual void OnMsg(Message*) override; // 0x0083C680
    virtual void OnEnter() override; // 0x0083C760
    virtual void OnUpdate() override; // 0x0083A100
    virtual void OnExit() override; // 0x0083C820
    virtual void UpdateControls() override; // 0x0083C880

    BehaviourGrid();  // 0x0083C620
    // ~BehaviourGrid();  // 0x0083C6C0

    BoostStart * m_pBoostStart; // +0xBC
    SlSimdMath::SlMatrix4 m_startTransform; // +0xC0
};
