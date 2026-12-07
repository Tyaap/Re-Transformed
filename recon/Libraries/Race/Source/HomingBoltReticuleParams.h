#pragma once
#include "Point.h"

namespace HUD {
class HomingBoltReticuleParams
{
public:
    char m_unknown0[0x8];
    unsigned int m_hasTarget; // +0x8
    unsigned int m_numLocks; // +0xC
    HUD::Point m_points[5]; // +0x10
    unsigned int m_lockCounts[5]; // +0x38
};
}
