#pragma once
#include "BehaviourAIPlaneBase.h"

class Message;

class BehaviourAIPlaneArena : public BehaviourAIPlaneBase
{
public:
    virtual ~BehaviourAIPlaneArena(); // 0x008332D0
    virtual void OnMsg(Message*) override; // 0x0068CB30
    virtual void OnEnter() override; // 0x00833230
    virtual void OnUpdate() { BehaviourAIPlaneBase::OnUpdate(); } // 0x00837860
    virtual void UpdateControls() override; // 0x00833240
    virtual void UpdateSteering(float&, float&) override; // 0x008332B0

    BehaviourAIPlaneArena();  // 0x008331D0
};
