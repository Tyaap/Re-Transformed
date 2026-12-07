#pragma once
#include "NetLocalPlayer.h"

namespace SumoNet {
class NetLocals
{
public:
    const NetBoardsUserId *GetPlayerDataA(int);
    const char *GetPlayerDataActive(int);
    void Reset() { m_count = 0; }
    NetLocals();  // 0x004794D0
    bool Add(int, bool);  // 0x00479500
    int GetPadIndex(int) const;  // 0x004796F0 [callgraph2]
    // GetPlayerDataA(int);  // 0x00479710
    // GetPlayerDataActive(int);  // 0x00479730
    int GetPlayerIndexFromPadIndex(int) const;  // 0x00479750 [callgraph2]
    // in line only (console build names)
    int GetNumLocals() const { return m_count; }
    bool IsGuest(const SumoNet::NetLocalPlayer &local) const { return (local.m_flags & SumoNet::NetLocalPlayer::kFlag_Guest) != 0 && local.m_data.m_guest != 0; }
    bool IsGuest(int index) const { return IsGuest(m_players[index]); }

    unsigned char m_count; // +0x0
    char m_pad1[0x3];
    char m_unknown4[0x4];
    SumoNet::NetLocalPlayer m_players[4]; // +0x8
};
}
