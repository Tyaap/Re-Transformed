#pragma once
#include "Libraries/Race/Source/StateBase.h"

class GameState_PlayGame : public StateBase
{
public:
    virtual void OnEnter() override; // 0x0081E510
    virtual void OnUpdate() override; // 0x0081ECE0
    virtual void OnExit() override; // 0x0081E5E0

    GameState_PlayGame()
    {
        m_timeLimit = 0.0f;
        m_elapsedTime = 0.0f;
        m_startTimeLimit = 0.0f;
    }

    void BaseUpdate();  // 0x0081E670

    int m_resultState; // +0x10
    float m_timeLimit; // +0x14
    float m_elapsedTime; // +0x18
    float m_startTimeLimit; // +0x1C
    float m_steeringIdleTime; // +0x20
};
