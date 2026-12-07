#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "NetCompressedVector.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlAABBCE.h"

class Track;
namespace SlSimdMath { class SlVector4; }
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class RacerCompressedPosition
{
public:
    virtual ~RacerCompressedPosition(); // 0x0075C7A0

    bool SetVector(const SlSimdMath::SlVector4 &vector, unsigned int waypoint);  // 0x0075CA90 (the waypoint-relative form tried first)
    static int ms_allowRelative;  // 0x00C4007C
    static int ms_trackSetup;  // 0x00C40080
    static SlAABB_CE ms_absoluteBox;  // 0x00C400D0
    static unsigned int ms_absoluteBitsX;  // 0x00C40078
    static unsigned int ms_absoluteBitsY;  // 0x00C40074
    static unsigned int ms_absoluteBitsZ;  // 0x00C40070
    bool CompressAbsolute(const SlSimdMath::SlVector4 &vector);

    // ~RacerCompressedPosition();  // 0x0075C5F0
    void Initialise();  // 0x0075C650
    void Write(SumoNet::NetOutPacket&) const;  // 0x0075C670 [callgraph2]
    int GetPacketSize() const;  // 0x0075C6D0 [file-fp]
    RacerCompressedPosition(unsigned int);  // 0x0075C700
    int CompressRelative(const SlSimdMath::SlVector4&, unsigned int);  // 0x0075C830
    SlSimdMath::SlVector4 GetVector() const;  // 0x0075C920 [callgraph3]
    void SetAbsoluteConstraints();  // 0x0075C9B0
    void SetVector(const SlSimdMath::SlVector4&);  // 0x0075CA10
    // SetVector(const SlSimdMath::SlVector4&, unsigned int);  // 0x0075CA90
    void Read(SumoNet::NetInPacket&);  // 0x0075CB30 [callgraph3]
    static void OnTrackSetup(Track*);  // 0x0075CB90

    unsigned int m_relativeAllowed; // +0x4
    int m_relative; // +0x8
    unsigned int m_waypoint; // +0xC
    NetCompressedVector m_relativeVector; // +0x10
    NetCompressedVector m_worldVector; // +0x4C
};
