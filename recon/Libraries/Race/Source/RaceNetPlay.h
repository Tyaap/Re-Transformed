#pragma once
#include "RaceNetTurnFlags.h"
#include "Libraries/SumoNet/SumoNet/NetPlay.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetMatch; }
namespace SumoNet { class NetOutPacket; }

class RaceNetPlay : public SumoNet::NetPlay
{
public:
    // m_networkMethod: how the remote racers are predicted (RacerNetworkService::InitNetworkMethod), named after the
    // NetworkMethod class each creates. Guessed: None.
    enum
    {
        kMethod_None = -1,
        kMethod_LinearLeastSquares = 0,
        kMethod_Linear = 1,
        kMethod_LinearNew = 2
    };

    virtual void Init(SumoNet::NetMatch*) override; // 0x0070F0E0
    virtual void Reset() override; // 0x0070E740
    virtual void Update() override; // 0x0070E770
    virtual void WriteTurnPacket(SumoNet::NetOutPacket&) override; // 0x0070E780
    virtual void ReadTurnPacket(SumoNet::NetInPacket&, int) override; // 0x0070E8D0
    virtual unsigned char IsTurnOutCome() const override; // 0x0070EAB0
    virtual void WriteTurnOutComePacket(SumoNet::NetOutPacket&) const override; // 0x0068CB30
    virtual void ReadTurnOutComePacket(SumoNet::NetInPacket&) override; // 0x0068CB30

    void RandomiseGridPositions();  // 0x0070F170
    void RequestResults();

    RaceNetPlay(int, int, int);  // 0x0070E700 [vtable-ref]
    void SetRaceTime(int, float);  // 0x0070E9D0
    bool AllResultsReceived();  // 0x0070EA00 [file-fp]
    unsigned char AreResultsSynced() const;  // 0x0070EA40
    void ApplySyncResults();  // 0x0070EA50 [file-fp]
    unsigned char GetGridPosition(unsigned int);  // 0x0070EAA0
    void SetNetworkMethod(int);  // 0x0070EAC0
    int GetNetworkMethod() const;  // 0x0070EAD0
    void SendHostMyResults();  // 0x0070EB20
    // RequestResults();  // 0x0070EDF0
    void SendSyncResults();  // 0x0070EF50
    // RandomiseGridPositions();  // 0x0070F170

    unsigned char m_localIndex; // +0x88
    float m_raceTimes[10]; // +0x8C
    RaceNetTurnFlags m_turnFlags; // +0xB4
    int m_networkMethod; // +0xB8
    int m_nextRacer; // +0xBC
    unsigned char m_gridPositions[10]; // +0xC0
};
