#pragma once
#include "RacerCompressedPosition.h"
#include "NetCompressedVector.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"

class WeaponLaunchProperties;
namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

class NetMessage_LaunchWeapon : public SumoNet::NetMessage
{
public:
    virtual ~NetMessage_LaunchWeapon(); // 0x007FB190
    virtual void Write(SumoNet::NetOutPacket&) const override; // 0x007FAC40
    virtual void Read(SumoNet::NetInPacket&) override; // 0x007FADA0

    NetMessage_LaunchWeapon();  // 0x007FAB30 [fp-callees]
    void SetParameters(const WeaponLaunchProperties*);  // 0x007FAEE0 [fp-callees]
    void GetParameters(WeaponLaunchProperties*);  // 0x007FAFF0 [scored]

    int m_direction; // +0x8
    int m_type; // +0xC
    int m_surface; // +0x10
    int m_racer; // +0x14
    int m_launcher; // +0x18
    int m_alternate; // +0x1C
    RacerCompressedPosition m_position; // +0x20
    unsigned int m_flags; // +0xA8
    int m_targetIndex; // +0xAC
    int m_target; // +0xB0
    int m_direction2; // +0xB4
    NetCompressedVector m_vectorA; // +0xB8
    NetCompressedVector m_vectorB; // +0xF4
    RacerCompressedPosition m_targetPosition; // +0x130
    int m_other; // +0x1B8
    int m_ids[4]; // +0x1BC
};
