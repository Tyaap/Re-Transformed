#pragma once

namespace Siff {
namespace NavData {
class NavTrafficSpawn
{
public:
    char m_unknown0[0x30];
    void * m_pData30; // +0x30
    char m_unknown34[0xC]; // up to the class size 0x40
};
}
}
