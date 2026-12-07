#pragma once
#include "NetId.h"

namespace SumoNet {
namespace NetBoardsRankingsWrite {
class Player
{
public:
    Player();
    // Player();  // 0x00482040

    char m_unknown0[0x2];
    SumoNet::NetId m_id; // +0x2
    char m_unknown4[0x134]; // up to the class size 0x138
};
}
}
