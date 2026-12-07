#pragma once

namespace Siff {
namespace NavData {
class NavTrafficRouteNode
{
public:
    char m_unknown0[0x10];
    float m_length; // +0x10
    float m_distance; // +0x14
    char m_unknown18[0x8]; // up to the class size 0x20
};
}
}
