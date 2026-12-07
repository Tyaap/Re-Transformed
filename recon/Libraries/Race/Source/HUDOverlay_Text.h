#pragma once
#include "CSizedStringGen.h"

namespace HUD {
class HUDOverlay_Text
{
public:
    virtual ~HUDOverlay_Text(); // 0x008C03E0

    // Guessed: the names. QueuedItem::m_state: free, queued (QueueString), scrolling (Update).
    enum
    {
        kItem_Free = 0,
        kItem_Queued = 1,
        kItem_Scrolling = 2
    };

    struct QueuedItem { QueuedItem(); CSizedStringGen m_text; float m_duration; int m_state; float m_x; float m_endX; float m_speed; };

    void Show();  // 0x008BFEB0
    void Hide();  // 0x008BFEE0
    void Reset();  // 0x008BFF10
    void Update(float);  // 0x008BFFB0 [fp-callees]
    void QueueString(const char*, float);  // 0x008C0280
    // ~HUDOverlay_Text();  // 0x008C0390
    HUDOverlay_Text();  // 0x008C03B0

    QueuedItem m_items[8]; // +0x4
    unsigned int m_current; // +0x144
    int m_next; // +0x148
    float m_fade; // +0x14C
    int m_hidden; // +0x150
};
}
