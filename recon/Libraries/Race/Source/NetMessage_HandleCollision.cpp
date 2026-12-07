// The destructor belongs to another file, so it is not defined here.
// This class has no SetParameters / GetParameters of its own.
// Notes:
// - Write works out for both objects whether they are "phantom" types before it writes anything.
// - In Read, NetCollisionManager::FindCollidablePhantomObjectFromID is called on the
// NetCollisionManager inside RaceNetworkManager, like FindCollidableObjectFromUID.
// - The 16-bit UID is passed to FindCollidableObjectFromUID zero-extended.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_pCollidableA, m_pCollidableB, the k*
// constants, RaceNetworkManager::ms_pSE_RTTI_SINGLETON,
// NetCollisionManager::FindCollidablePhantomObjectFromID and all locals.
// The constructor's parameter is RaceNetMessageFactory::EMessageType (the matched symbols).
#include "NetMessage_HandleCollision.h"
#include "NetCollisionManager.h"
#include "NetCollidableObject.h"
#include "RaceNetworkManager.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/WeaponFx.h"

NetMessage_HandleCollision::NetMessage_HandleCollision(RaceNetMessageFactory::EMessageType messageType)
	: SumoNet::NetMessage(static_cast<unsigned char>(messageType))
{
	m_pCollidableA = 0;
	m_pCollidableB = 0;
}

void NetMessage_HandleCollision::Write(SumoNet::NetOutPacket& packet) const
{
	const int typeA = m_pCollidableA->m_type;
	const bool isPhantomA = typeA == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD || typeA == NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER;
	const bool isPhantomB = m_pCollidableB->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD || m_pCollidableB->m_type == NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER;

	packet.Write(typeA, 0, 4);
	if (isPhantomA)
	{
		packet.Write(m_pCollidableA->m_phantomId, 32);
	}
	else
	{
		packet.Write(static_cast<unsigned int>(m_pCollidableA->m_uid.m_value), 16);
	}

	packet.Write(m_pCollidableB->m_type, 0, 4);
	if (isPhantomB)
	{
		packet.Write(m_pCollidableB->m_phantomId, 32);
	}
	else
	{
		packet.Write(static_cast<unsigned int>(m_pCollidableB->m_uid.m_value), 16);
	}
}

void NetMessage_HandleCollision::Read(SumoNet::NetInPacket& packet)
{
	unsigned int phantomIdA = 0;
	unsigned int phantomIdB = 0;
	NetCollidable::NetCollidableUID uidA;      // only set (and only used) for a non-phantom type
	NetCollidable::NetCollidableUID uidB;

	const int typeA = packet.Read(0, 4);
	const bool isPhantomA = typeA == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD || typeA == NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER;
	if (isPhantomA)
	{
		phantomIdA = packet.Read(32);
	}
	else
	{
		uidA.m_value = static_cast<unsigned short>(packet.Read(16));
	}

	const int typeB = packet.Read(0, 4);
	const bool isPhantomB = typeB == NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON_POD || typeB == NetCollidable::NET_COLLIDABLE_PHANTOM_TRIGGER;
	if (isPhantomB)
	{
		phantomIdB = packet.Read(32);
	}
	else
	{
		uidB.m_value = static_cast<unsigned short>(packet.Read(16));
	}

	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		NetCollisionManager* const collisionManager = &RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager;

		if (isPhantomA)
		{
			m_pCollidableA = collisionManager->FindCollidablePhantomObjectFromID(typeA, phantomIdA);
		}
		else
		{
			m_pCollidableA = collisionManager->FindCollidableObjectFromUID(static_cast<NetCollidable::ENetCollidableType>(typeA), uidA);
		}

		if (isPhantomB)
		{
			m_pCollidableB = collisionManager->FindCollidablePhantomObjectFromID(typeB, phantomIdB);
		}
		else
		{
			m_pCollidableB = collisionManager->FindCollidableObjectFromUID(static_cast<NetCollidable::ENetCollidableType>(typeB), uidB);
		}
	}
}

// the two objects that collided
void NetMessage_HandleCollision::SetObjects(NetCollidable::NetCollidableObject* objectA, NetCollidable::NetCollidableObject* objectB)
{
	m_pCollidableA = objectA;
	m_pCollidableB = objectB;
}

void NetMessage_HandleCollision::GetParameters(NetCollidable::NetCollidableObject*& a, NetCollidable::NetCollidableObject*& b)
{
	a = m_pCollidableA;
	b = m_pCollidableB;
}

NetMessage_HandleCollision::~NetMessage_HandleCollision()
{
}
