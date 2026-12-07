#pragma once
#include "HostState.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet {
class NetMatchState : public SumoNet::HostState
{
public:
    // NetMatch's state slot and the property numbers. Guessed: the names.
    enum
    {
        kSlot = 1,
        kProperty_StartRound = 0,
        kProperty_EndRound = 1,
        kProperty_LenientTimeouts = 2
    };

    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x0047EDD0
    virtual void Read(SumoNet::NetInPacket&) override; // 0x0047EE20
    virtual void WriteProperty(unsigned int, SumoNet::NetOutPacket&) const override; // 0x0047EE90
    virtual void ReadProperty(SumoNet::NetInPacket&) override; // 0x0047EF10
    virtual int CalculateChecksum() const override; // 0x0047EFC0

    void Reset() { m_startRound = 0; m_endRound = 0; m_lenientTimeouts = false; }
    NetMatchState() { Reset(); }

    void SetLenientTimeouts(bool);  // 0x0047ED70
    bool GetLenientTimeouts() const;  // 0x0047EDC0
    void StartRound();  // in line only (console build: NetMatchState::StartRound)
    void EndRound();  // in line only (console build: NetMatchState::EndRound)
    // a round under way: none ended yet (0xFF) at round 0, or the current round past the ended one
    bool IsNewRound() const { return (m_endRound == 0xFF && m_startRound == 0) || m_startRound > m_endRound; }  // in line only (console build: NetMatchState::IsNewRound)
    unsigned int GetRoundNum() const { return m_startRound; }  // in line only (console build: NetMatchState::GetRoundNum)

    unsigned char m_startRound; // +0x8
    unsigned char m_endRound; // +0x9
    bool m_lenientTimeouts; // +0xA
};
}
