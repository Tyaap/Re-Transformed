#pragma once

namespace SumoNet { class NetMatchPeer; }

namespace SumoNet {
class NetMigrateAck
{
public:
    SumoNet::NetMatchPeer * m_pPeer; // +0x0
    bool m_accepted; // +0x4
};
}
