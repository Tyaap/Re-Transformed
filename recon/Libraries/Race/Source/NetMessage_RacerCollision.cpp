// The destructor belongs to another file, so it is not defined here.
// Notes on Read:
// - Two functions are called on the NetCollisionManager inside RaceNetworkManager, like FindCollidableObjectFromUID.
// - The 16-bit UID local is only written on the non-phantom path, but it is read on both
// paths when no object was found; on the phantom path the "already handled" test therefore
// works on a stale value (nothing writes it; only the debug print
// depends on it). Here the UID starts at 0: an uninitialised local traps /RTCu in the debug
// build (b358).
// - The 16-bit UID is passed to FindCollidableObjectFromUID zero-extended.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_racerId, m_pCollidable, the k*
// constants, RaceNetworkManager::ms_pSE_RTTI_SINGLETON, RaceNetDebugPrintf,
// NetCollisionManager::FindCollidablePhantomObjectFromID / GetNextUIDIndex and all locals.
// The constructor's parameter is RaceNetMessageFactory::EMessageType (the matched symbols).
#include "NetMessage_RacerCollision.h"
#include "NetCollisionManager.h"
#include "NetCollidableObject.h"
#include "RaceNetworkManager.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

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

		if (m_pCollidable == 0)
		{
			// UID = per-owner index << 4 | owner. An index below the owner's next free index
			// has been handed out before, so the object existed and is already gone.
			const unsigned int owner = uid.m_value & 0xF;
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
