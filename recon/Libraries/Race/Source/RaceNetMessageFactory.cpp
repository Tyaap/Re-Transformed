// The factory owns one preallocated block per message type and hands it out again each time:
// a message of a given type can only exist once until it is given back with DestroyMessage.
//
// Identifiers that are not from the matched symbols are
// descriptive guesses: MessageSlot, m_slots, m_pMemory, m_inUse, the kMessage_* names,
// kMessageTypeCount, kNetMessageSize and all locals. The kMessage_* names are
// taken from the class each value constructs; RaceNetMessageFactory::EMessageType itself has no
// declaration yet, so the values are plain constants here.
// Whether the constructor's sizes were written as sizeof(class) is a guess; the values are the
// binary's (each equals the size of the class CreateMessage constructs for that type).
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_ChangeNavLine.h"
#include "NetMessage_ContinualFiring.h"
#include "NetMessage_DestroyWeapon.h"
#include "NetMessage_DetonateWeapon.h"
#include "NetMessage_EvadeWeapon.h"
#include "NetMessage_GenericCollidable.h"
#include "NetMessage_GenericRacer.h"
#include "NetMessage_HandleCollision.h"
#include "NetMessage_LaunchWeapon.h"
#include "NetMessage_PerformStunt.h"
#include "NetMessage_RaceComplete.h"
#include "NetMessage_RaceModeComplex.h"
#include "NetMessage_RaceModeEvent0.h"
#include "NetMessage_RaceModeEvent1.h"
#include "NetMessage_RaceModeEvent2.h"
#include "NetMessage_RacerCollision.h"
#include "NetMessage_RacerEvent.h"
#include "NetMessage_RacerFinished.h"
#include "NetMessage_RacerWeaponPodCollision.h"
#include "NetMessage_RespotRacer.h"
#include "NetMessage_Score.h"
#include "NetMessage_StartBoostLevel.h"
#include "NetMessage_WeaponEffect.h"
#include "RaceNetMessageFactory.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include <new>
#include "SlCore/Common/SlMemoryFunctions.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Real size of SumoNet::NetMessage (vtable, then the type byte, padded). The generated NetMessage
	// header has no member for the type byte yet and so reports 4.
	const unsigned int kNetMessageSize = 0x8;
}

// ResetBuffers: every message slot is free again (the memory stays).
void RaceNetMessageFactory::ResetBuffers()
{
	for (int i = 0; i < 33; ++i)
	{
		m_slots[i].m_inUse = false;
	}
}

SumoNet::NetMessage* RaceNetMessageFactory::CreateMessage(unsigned char messageType)
{
	SumoNet::NetMessage* message = 0;
	MessageSlot& slot = m_slots[messageType];

	if (!slot.m_inUse)
	{
		void* const memory = slot.m_pMemory;
		if (memory != 0)
		{
			// a type outside the enum gets the raw block back (no such slot has a block)
			message = static_cast<SumoNet::NetMessage*>(memory);

			switch (messageType)
			{
			case kMessage_FillWater:
				message = new (memory) SumoNet::NetMessage(messageType);
				break;
			case kMessage_LaunchWeapon:
				message = new (memory) NetMessage_LaunchWeapon();
				break;
			case kMessage_DestroyWeapon:
				message = new (memory) NetMessage_DestroyWeapon();
				break;
			case kMessage_ContinualFiring:
				message = new (memory) NetMessage_ContinualFiring();
				break;
			case kMessage_EndContinualFiring:
			case kMessage_NextWeapon:
			case kMessage_EnableAllStar:
			case kMessage_StartAllStar:
			case kMessage_StopAllStar:
			case kMessage_CancelAllStar:
			case kMessage_CameoHitRacer:
				message = new (memory) NetMessage_GenericRacer(static_cast<EMessageType>(messageType));
				break;
			case kMessage_RacerEvent:
				message = new (memory) NetMessage_RacerEvent();
				break;
			case kMessage_HandleCollision:
				message = new (memory) NetMessage_HandleCollision(kMessage_HandleCollision);
				break;
			case kMessage_PhantomRacerCollision:
			case kMessage_WeaponChangeTarget:
			case kMessage_BeginWeaponPodAttract:
				message = new (memory) NetMessage_RacerCollision(static_cast<EMessageType>(messageType));
				break;
			case kMessage_RacerWeaponPodCollision:
				message = new (memory) NetMessage_RacerWeaponPodCollision();
				break;
			case kMessage_RaceModeEvent0:
				message = new (memory) NetMessage_RaceModeEvent0();
				break;
			case kMessage_RaceModeEvent1:
				message = new (memory) NetMessage_RaceModeEvent1();
				break;
			case kMessage_RaceModeEvent2:
				message = new (memory) NetMessage_RaceModeEvent2();
				break;
			case kMessage_RaceModeComplex:
				message = new (memory) NetMessage_RaceModeComplex();
				break;
			case kMessage_Score:
				message = new (memory) NetMessage_Score();
				break;
			case kMessage_WeaponEffect:
				message = new (memory) NetMessage_WeaponEffect();
				break;
			case kMessage_RacerFinished:
				message = new (memory) NetMessage_RacerFinished();
				break;
			case kMessage_RaceComplete:
				message = new (memory) NetMessage_RaceComplete();
				break;
			case kMessage_RespotRacer:
				message = new (memory) NetMessage_RespotRacer();
				break;
			case kMessage_EvadeWeapon:
				message = new (memory) NetMessage_EvadeWeapon();
				break;
			case kMessage_RacerChangeNavLine:
			case kMessage_WeaponChangeNavLine:
				message = new (memory) NetMessage_ChangeNavLine(static_cast<EMessageType>(messageType));
				break;
			case kMessage_EndWeaponPodAttract:
				message = new (memory) NetMessage_GenericCollidable(kMessage_EndWeaponPodAttract);
				break;
			case kMessage_PerformStunt:
				message = new (memory) NetMessage_PerformStunt();
				break;
			case kMessage_DetonateWeapon:
				message = new (memory) NetMessage_DetonateWeapon();
				break;
			case kMessage_StartBoostLevel:
				message = new (memory) NetMessage_StartBoostLevel();
				break;
			}

			if (message != 0)
			{
				slot.m_inUse = true;
			}
		}
	}

	return message;
}

void RaceNetMessageFactory::DestroyMessage(SumoNet::NetMessage* message)
{
	// the message is not destructed; its block is only marked free again
	if (message != 0)
	{
		m_slots[message->m_type].m_inUse = false;
	}
}

SumoNet::INetMessageFactory::~INetMessageFactory()
{
}

RaceNetMessageFactory::RaceNetMessageFactory()
{
	MessageSlot* slot = m_slots;
	for (int messageType = 0; messageType < kMessageTypeCount; ++messageType, ++slot)
	{
		slot->m_inUse = false;
		slot->m_pMemory = 0;

		switch (messageType)
		{
		case kMessage_FillWater:
			slot->m_pMemory = MemAlloc(kNetMessageSize);
			break;
		case kMessage_LaunchWeapon:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_LaunchWeapon));
			break;
		case kMessage_DestroyWeapon:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_DestroyWeapon));
			break;
		case kMessage_ContinualFiring:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_ContinualFiring));
			break;
		case kMessage_EndContinualFiring:
		case kMessage_NextWeapon:
		case kMessage_EnableAllStar:
		case kMessage_StartAllStar:
		case kMessage_StopAllStar:
		case kMessage_CancelAllStar:
		case kMessage_CameoHitRacer:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_GenericRacer));
			break;
		case kMessage_RacerEvent:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RacerEvent));
			break;
		case kMessage_HandleCollision:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_HandleCollision));
			break;
		case kMessage_PhantomRacerCollision:
		case kMessage_WeaponChangeTarget:
		case kMessage_BeginWeaponPodAttract:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RacerCollision));
			break;
		case kMessage_RacerWeaponPodCollision:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RacerWeaponPodCollision));
			break;
		case kMessage_RaceModeEvent0:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RaceModeEvent0));
			break;
		case kMessage_RaceModeEvent1:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RaceModeEvent1));
			break;
		case kMessage_RaceModeEvent2:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RaceModeEvent2));
			break;
		case kMessage_RaceModeComplex:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RaceModeComplex));
			break;
		case kMessage_Score:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_Score));
			break;
		case kMessage_WeaponEffect:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_WeaponEffect));
			break;
		case kMessage_RacerFinished:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RacerFinished));
			break;
		case kMessage_RaceComplete:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RaceComplete));
			break;
		case kMessage_RespotRacer:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_RespotRacer));
			break;
		case kMessage_EvadeWeapon:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_EvadeWeapon));
			break;
		case kMessage_RacerChangeNavLine:
		case kMessage_WeaponChangeNavLine:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_ChangeNavLine));
			break;
		case kMessage_EndWeaponPodAttract:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_GenericCollidable));
			break;
		case kMessage_PerformStunt:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_PerformStunt));
			break;
		case kMessage_DetonateWeapon:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_DetonateWeapon));
			break;
		case kMessage_StartBoostLevel:
			slot->m_pMemory = MemAlloc(sizeof(NetMessage_StartBoostLevel));
			break;
		}
	}
}

RaceNetMessageFactory::~RaceNetMessageFactory()
{
	for (int messageType = 0; messageType < kMessageTypeCount; ++messageType)
	{
		MessageSlot& slot = m_slots[messageType];
		slot.m_inUse = false;
		if (slot.m_pMemory != 0)
		{
			MemFree(slot.m_pMemory);
			slot.m_pMemory = 0;
		}
	}
}
