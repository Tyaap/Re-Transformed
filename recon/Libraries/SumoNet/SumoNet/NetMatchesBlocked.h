#pragma once
#include "SumoNetMatchId.h"

namespace SumoNet {
class NetMatchesBlocked
{
public:
    bool IsBlocked(const SumoNet::NetMatchId&) const;  // 0x004884A0

    SumoNet::NetMatchId m_ids[10]; // +0x0
    unsigned char m_count; // +0x50
    unsigned char m_dirty; // +0x51
    char m_pad52[0x2];
    char m_unknown54[0x4]; // up to the class size 0x58
};
}
