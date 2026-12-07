#pragma once
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_RaceModeComplex : public SumoNet::NetMessage
{
public:
    // Guessed: the names. The kind of the message, in m_kind (written in 3 bits): a chao dropped, a chao transferred, just created.
    enum { kComplex_ChaoDropped = 0, kComplex_ChaoTransferred = 1, kComplex_Created = 2 };
    virtual ~NetMessage_RaceModeComplex(); // 0x00852DC0
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00852A50
    virtual void Read(SumoNet::NetInPacket&) override; // 0x00852BB0

    NetMessage_RaceModeComplex();  // 0x00852A30 [vtable-ref]
    void SetChaoDropped(const SlSimdMath::SlVector4&, float, int);  // 0x00852CF0
    void GetChaoDropped(SlSimdMath::SlVector4&, float&, int&) const;  // 0x00852D40
    void SetChaoTransferred(int, int);  // 0x00852D80
    void GetChaoTransferred(int&, int&) const;  // 0x00852DA0

    int m_kind; // +0x8
    int m_racer; // +0xC
    union { float m_speed; int m_toRacer; }; // +0x10
    float m_dropPoint[3]; // +0x14
};
