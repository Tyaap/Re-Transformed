// Guessed: m_racerId, m_pCollidable, the k* constants, RaceNetDebugPrintf and
// NetCollisionManager::FindCollidablePhantomObjectFromID / GetNextUIDIndex.
#include "NetMessage_RacerCollision.h"
#include "NetCollisionManager.h"
#include "NetCollidableObject.h"
#include "RaceNetworkManager.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "NetworkLogFileEvent.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "VehicleAudioTweaks.h"

NetMessage_RacerCollision::NetMessage_RacerCollision(RaceNetMessageFactory::EMessageType messageType)
	: SumoNet::NetMessage(static_cast<unsigned char>(messageType))
{
	m_racerId = 0;
	m_pCollidable = 0;
}

void NetMessage_RacerCollision::SetParameters(int racerId, NetCollidable::NetCollidableObject* pCollidable)
{
	m_pCollidable = pCollidable;
	m_racerId = racerId;
}

void NetMessage_RacerCollision::GetParameters(int& racerId, NetCollidable::NetCollidableObject*& pCollidable)
{
	pCollidable = m_pCollidable;
	racerId = m_racerId;
}

void NetMessage_RacerCollision::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racerId, 0, RaceHandler::kMaxRacers);
	packet.Write(m_pCollidable->m_type, 0, 4);

	const NetCollidable::NetCollidableObject* const collidable = m_pCollidable;
	if (collidable->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD || collidable->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER)
	{
		packet.Write(collidable->m_phantomId, 32);
	}
	else
	{
		packet.Write(static_cast<unsigned int>(collidable->m_uid.m_value), 16);
	}
}

void NetMessage_RacerCollision::Read(SumoNet::NetInPacket& packet)
{
	m_racerId = packet.Read(0, RaceHandler::kMaxRacers);

	const int type = packet.Read(0, 4);
	const bool isPhantom = type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD || type == NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER;

	unsigned int phantomId = 0;
	NetCollidable::NetCollidableUID uid;
	uid.m_value = 0;
	if (isPhantom)
	{
		phantomId = packet.Read(32);
	}
	else
	{
		uid.m_value = static_cast<unsigned short>(packet.Read(16));
	}

	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		NetCollisionManager* const collisionManager = &RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager;

		if (isPhantom)
		{
			m_pCollidable = collisionManager->FindCollidablePhantomObjectFromID(type, phantomId);
		}
		else
		{
			m_pCollidable = collisionManager->FindCollidableObjectFromUID(static_cast<NetCollidable::ENetCollidableType>(type), uid);
		}

		if (m_pCollidable == 0 && !isPhantom)  // not in the original: a phantom has no uid
		{
			// UID = per-owner index << 4 | owner. An index below the owner's next free index
			// has been handed out before, so the object existed and is already gone.
			const unsigned int owner = uid.m_value & NetCollidable::NetCollidableUID::kOwnerMask;
			const unsigned int index = static_cast<unsigned int>(uid.m_value) >> 4;
			if (index < collisionManager->GetNextUIDIndex(owner))
			{
				RaceNetDebugPrintf("WARNING: Collision with this object has already been handled!\n");
			}
		}
	}
}

NetMessage_RacerCollision::~NetMessage_RacerCollision()
{
}
