#pragma once
#include "HUDObject.h"

namespace HUD { class Point; }

// Base class given by hand (docs/Overrides.csv).
namespace HUD {
class HUDObject_LockOnReticule : public HUD::HUDObject
{
public:
    void SetPosition(const HUD::Point&);  // 0x00855380
    void SetNumLockons(unsigned int);  // 0x008553B0 [const]

    char m_unknown2C[0x4];
    int m_pipObjectRow; // +0x30
    unsigned int m_flashing; // +0x34
    float m_x; // +0x38
    float m_y; // +0x3C
    unsigned int m_numLockons; // +0x40
};
}
