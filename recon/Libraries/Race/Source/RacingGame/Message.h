#pragma once
#include "WeaponMessagePayloads.h"
#include "Libraries/Race/Source/MsgID.h"

class MessageReceiver;

class Message
{
public:
    ::MsgID m_id; // +0x0
    unsigned int m_dueFrame; // +0x4
    union { void * m_pData; Racer * m_pRacer; }; // +0x8
    MessageReceiver * m_pTarget; // +0xC
    unsigned int m_broadcastMask; // +0x10
    Message * m_pNext; // +0x14
    union { unsigned int m_payload[18]; WeaponLockPayload m_weaponLock; IncomingWeaponPayload m_incomingWeapon; float m_payloadFloat; Racer * m_pPayloadRacer; CatchupPayload m_catchup; RacerHitPayload m_racerHit; }; // +0x18
};
