#pragma once
#include "HUDQueuedTextItem.h"

namespace HUD { class HUDQueuedTextCallback; }

namespace HUD {
class HUDQueuedText
{
public:
    void NextItem();  // 0x00719420
    ~HUDQueuedText();  // 0x00719E80
    void Reset();  // 0x00719E90 [callgraph3]
    void QueueString(const char*, float, HUD::HUDQueuedTextCallback*, unsigned int);  // 0x00719F50
    HUDQueuedText();  // 0x0071A0A0 [callgraph2]

    HUD::HUDQueuedTextItem m_items[8]; // +0x0
    unsigned int m_readIndex; // +0x160
    unsigned int m_writeIndex; // +0x164
};
}
