#pragma once

class NavRacingLineTracker;

namespace Siff {
namespace NavData {
class NavSpatialGroup
{
public:
    unsigned int m_itemCount; // +0x0
    void ** m_pItems; // +0x4
    NavRacingLineTracker * m_pFirstTracker; // +0x8
    int m_visitPass; // +0xC
};
}
}
