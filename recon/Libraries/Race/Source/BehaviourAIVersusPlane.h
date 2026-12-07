#pragma once
#include "Libraries/Race/Source/RacingGame/BehaviourAIPlaneTrack.h"

class BehaviourAIVersusPlane : public BehaviourAIPlaneTrack
{
public:
    virtual ~BehaviourAIVersusPlane(); // 0x00830870
    virtual void OnEnter() override; // 0x00830820
    virtual void OnUpdate() override; // 0x00830750
    virtual void OnExit() override; // 0x00830740
    virtual void UpdateControls() override; // 0x008307B0

    BehaviourAIVersusPlane();  // 0x008306E0
};

class BehaviourAIVersusPlaneStart : public BehaviourAIPlaneTrack
{
public:
    virtual ~BehaviourAIVersusPlaneStart(); // 0x00830900
    virtual void OnEnter() override; // 0x00830820
    virtual void OnUpdate() override; // 0x008348B0
    virtual void OnExit() override; // 0x00830740
    virtual void UpdateControls() override; // 0x00830830

    BehaviourAIVersusPlaneStart();  // 0x008307C0
};
