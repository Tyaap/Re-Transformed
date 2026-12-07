#pragma once
#include "BehaviourBase.h"

class BehaviourDisabled : public BehaviourBase
{
public:
    virtual ~BehaviourDisabled(); // 0x00831110
    virtual void OnEnter() override; // 0x00830FB0
    virtual void OnUpdate() override; // 0x0083A100
    virtual void UpdateControls() override; // 0x00830FC0

    BehaviourDisabled();  // 0x00830F50

    char m_unknownBC[0x14]; // up to the class size 0xD0
};
