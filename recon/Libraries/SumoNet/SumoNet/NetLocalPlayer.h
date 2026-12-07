#pragma once
#include "SumoNetCharacter.h"
#include "SumoNetLocalPlayerData.h"

namespace SumoNet {
class NetLocalPlayer
{
public:
    enum { kFlag_Guest = 1 };  // m_flags: a guest of a signed-in user
    NetLocalPlayer();  // 0x004794F0

    unsigned char m_padIndex; // +0x0
    unsigned char m_flags; // +0x1
    char m_pad2[0x2];
    char m_unknown4[0x4];
    SumoNet::NetLocalPlayerData m_data; // +0x8
    SumoNet::NetCharacter m_character; // +0x38
    char m_pad39[0x3];
    char m_unknown3C[0x4]; // up to the class size 0x40
};
}
