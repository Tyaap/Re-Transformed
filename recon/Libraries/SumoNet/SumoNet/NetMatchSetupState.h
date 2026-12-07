#pragma once
#include "NetId.h"
#include "SumoNetCharacter.h"
#include "HostState.h"

namespace SumoNet { class NetMatchPeer; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet {
class NetMatchSetupState : public SumoNet::HostState
{
public:
    // NetMatch's state slot and the property numbers. Guessed: the names.
    enum
    {
        kSlot = 3,
        kProperty_SetPlayer = 0,        // player id and character
        kProperty_SetComPlayer = 1,     // character, player id cleared
        kProperty_SetCharacter = 2,     // character only
        kProperty_ClearPlayer = 3       // both cleared
    };

    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x0047E120
    virtual void Read(SumoNet::NetInPacket&) override; // 0x0047E1A0
    virtual void WriteProperty(unsigned int, SumoNet::NetOutPacket&) const override; // 0x0047E280
    virtual void ReadProperty(SumoNet::NetInPacket&) override; // 0x0047E2A0
    virtual int CalculateChecksum() const override; // 0x0047E3D0

    bool IsPeerPlayerPresent(const SumoNet::NetMatchPeer*) const;  // 0x0047DA50
    void ClearPlayer(int slot, int localUser);
    void SetCharacter(int slot, int localUser, const SumoNet::NetCharacter &character);  // 0x0047DE70
    void SetHumanPlayer(int slot, int localUser, const SumoNet::NetId &id, const SumoNet::NetCharacter &character);
    void SetComPlayer(int slot, int localUser, const SumoNet::NetCharacter &character);
    NetMatchSetupState() { Reset(); }
    void Reset() { for (int i = 0; i < 10; ++i) { m_playerIds[i][0].m_uData = 0; m_characters[i][0].m_data = 0; } }

    // IsPeerPlayerPresent(const SumoNet::NetMatchPeer*) const;  // 0x0047DA50
    // ClearPlayer(int, int);  // 0x0047DAA0
    // SetHumanPlayer(int, int, const SumoNet::NetId&, const SumoNet::NetCharacter&);  // 0x0047DBA0
    // SetComPlayer(int, int, const SumoNet::NetCharacter&);  // 0x0047DD20
    // SetCharacter(int, int, const SumoNet::NetCharacter&);  // 0x0047DE70
    int GetTotalPlayerNumber() const;  // 0x0047DFB0
    int GetHumanPlayerNumber() const;  // 0x0047DFD0
    bool IsPlayer(const SumoNet::NetId&) const;  // 0x0047E000
    bool IsPlayer(const SumoNet::NetId&, int&, int&) const;  // 0x0047E020
    bool IsHumanPlayer(int, int) const;  // 0x0047E080
    bool IsComPlayer(int, int) const;  // 0x0047E0B0
    const SumoNet::NetId & GetPlayerId(int, int) const;  // 0x0047E0E0
    const SumoNet::NetCharacter & GetCharacter(int, int) const;  // 0x0047E100

    SumoNet::NetId m_playerIds[10][1]; // +0x8
    SumoNet::NetCharacter m_characters[10][1]; // +0x1C
};
}
