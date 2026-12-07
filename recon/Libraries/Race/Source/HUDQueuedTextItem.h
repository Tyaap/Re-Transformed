#pragma once
#include "CSizedStringGen.h"

namespace HUD { class HUDQueuedTextCallback; }

namespace HUD {
class HUDQueuedTextItem
{
public:
    // Guessed: the names (the old file-local consts of HUDObject_ScoringMoveText.cpp). The state of a queued text, in m_state: new, animating in, shown, animating out, idle again.
    enum { kState_Idle = 0, kState_New = 1, kState_In = 2, kState_Out = 3, kState_Shown = 4 };
    HUDQueuedTextItem();  // 0x00719CD0
    ~HUDQueuedTextItem();  // 0x00719E10

    CSizedStringGen m_text; // +0x0
    float m_time; // +0x14
    int m_state; // +0x18
    float m_value; // +0x1C
    float m_target; // +0x20
    HUD::HUDQueuedTextCallback * m_callback; // +0x24
    unsigned int m_data; // +0x28
};
}
