#pragma once
#include "CSizedStringGen.h"

namespace HUD {
class HUDTextObject
{
public:
    HUDTextObject();  // 0x00715770

    int m_objectId; // +0x0
    CSizedStringGen m_text; // +0x4
};
}
