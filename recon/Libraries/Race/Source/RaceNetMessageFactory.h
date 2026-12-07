#pragma once
#include "INetMessageFactory.h"

namespace SumoNet { class NetMessage; }

class RaceNetMessageFactory : public SumoNet::INetMessageFactory
{
public:
    // the race message types (the type name is in the matched symbols; Guessed: the enumerator names, from the
    // classes the factory creates and the RaceNetworkManager::OnRecvNetMessage handlers they go to)
    enum EMessageType
    {
        kMessage_FillWater = 0x00,  // a plain SumoNet::NetMessage
        kMessage_LaunchWeapon = 0x01,
        kMessage_DestroyWeapon = 0x02,
        kMessage_ContinualFiring = 0x03,
        kMessage_EndContinualFiring = 0x04,
        kMessage_RacerEvent = 0x05,
        kMessage_HandleCollision = 0x06,
        kMessage_PhantomRacerCollision = 0x07,
        kMessage_RacerWeaponPodCollision = 0x08,
        kMessage_RaceModeEvent0 = 0x09,
        kMessage_RaceModeEvent1 = 0x0A,
        kMessage_RaceModeEvent2 = 0x0B,
        kMessage_RaceModeComplex = 0x0C,
        kMessage_Score = 0x0D,
        kMessage_NextWeapon = 0x0E,
        kMessage_WeaponEffect = 0x0F,
        kMessage_EnableAllStar = 0x10,
        kMessage_StartAllStar = 0x11,
        kMessage_StopAllStar = 0x12,
        kMessage_CancelAllStar = 0x13,
        kMessage_RacerFinished = 0x14,
        kMessage_RaceComplete = 0x15,
        kMessage_RespotRacer = 0x16,
        kMessage_EvadeWeapon = 0x17,
        kMessage_RacerChangeNavLine = 0x18,
        kMessage_WeaponChangeNavLine = 0x19,
        kMessage_WeaponChangeTarget = 0x1A,
        kMessage_BeginWeaponPodAttract = 0x1B,
        kMessage_EndWeaponPodAttract = 0x1C,
        kMessage_PerformStunt = 0x1D,
        kMessage_DetonateWeapon = 0x1E,
        kMessage_CameoHitRacer = 0x1F,
        kMessage_StartBoostLevel = 0x20,

        kMessageTypeCount = 0x21
    };

    virtual ~RaceNetMessageFactory(); // 0x0070F7C0
    virtual SumoNet::NetMessage * CreateMessage(unsigned char) override; // 0x0070F300
    virtual void DestroyMessage(SumoNet::NetMessage*) override; // 0x0070F630

    struct MessageSlot { void *m_pMemory; bool m_inUse; char _pad[3]; };

    // ~RaceNetMessageFactory();  // 0x0070F260
    void ResetBuffers();  // 0x0070F2E0
    RaceNetMessageFactory();  // 0x0070F690

    MessageSlot m_slots[33]; // +0x4
};
