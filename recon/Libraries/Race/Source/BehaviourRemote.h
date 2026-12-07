#pragma once
#include "BehaviourBase.h"

class BehaviourRemote : public BehaviourBase
{
public:
    virtual void OnEnter() override; // 0x00830FB0
    virtual void OnUpdate() override; // 0x0083A100
    virtual void UpdateControls() override; // 0x008311C0

    BehaviourRemote();  // 0x008311A0 [vtable-ref]
};
