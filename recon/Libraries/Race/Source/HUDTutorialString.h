#pragma once
#include "CSizedStringGen.h"

namespace HUD {
class HUDTutorialString
{
public:
    HUDTutorialString();  // 0x00719D70
    ~HUDTutorialString();  // 0x0071A020

    int m_row; // +0x0
    CSizedStringGen m_text; // +0x4
};
}
