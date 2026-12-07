#pragma once

namespace Siff {
namespace NavData {
class NavBlockerMesh
{
public:
    char m_unknown0[0x4];
    void * m_pData4; // +0x4
    char m_unknown8[0x8]; // up to the class size 0x10
};
}
}
