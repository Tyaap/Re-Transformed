#pragma once
#include "StateBase.h"

class GameState_PostResults : public StateBase
{
public:
    // Guessed: the names (Writing / NotPosted / Done the old file-local consts of GameStatePostResults.cpp, the rest after OnUpdate). The stage of the post, in m_stage.
    enum
    {
        kStage_Idle = 0,
        kStage_Writing = 1,
        kStage_Written = 2,
        kStage_WritingAttachment = 3,
        kStage_Posted = 4,
        kStage_NotPosted = 5,
        kStage_Done = 6,
        kStage_Failed = 7,
        kStage_TimedOut = 8,
        kStage_Popup = 9,
    };
    virtual void OnEnter() override; // 0x0083CF00
    virtual void OnUpdate() override; // 0x0083D170
    virtual void OnExit() override; // 0x00818520

    GameState_PostResults();  // 0x0083CEC0 [vtable-ref]

    float m_timeout; // +0x10
    int m_stage; // +0x14
    float m_resetTimeout; // +0x18
    float m_elapsed; // +0x1C
    float m_limit; // +0x20
    void * m_pRecording; // +0x24
};
