#pragma once

namespace Siff { namespace NavData { class NavTrafficRouteNode; }}

namespace Siff {
namespace NavData {
class NavTrafficRoute
{
public:
    int m_nodeCount; // +0x0
    Siff::NavData::NavTrafficRouteNode * m_pNodes; // +0x4
    char m_unknown8[0x8]; // up to the class size 0x10
};
}
}
