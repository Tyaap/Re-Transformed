// The destructor is a deleting destructor that belongs to another file, so it is not defined here.
// Unlike NetMessage_RacerCollision, this message always identifies the object by its 16-bit
// UID (no 32-bit phantom id path), and Read leaves m_pCollidable untouched when there is no
// RaceNetworkManager.
// Identifiers that are not from the matched symbols are
// descriptive guesses: m_pCollidable, the k* constants,
// RaceNetworkManager::ms_pSE_RTTI_SINGLETON and all locals.
// The constructor's parameter is RaceNetMessageFactory::EMessageType (the matched symbols).
#include "NetCollisionManager.h"
#include "NetMessage_GenericCollidable.h"
#include "RaceNetworkManager.h"
#include "NetCollidableObject.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/WeaponFx.h"

namespace
{
	// RaceNetworkManager keeps its NetCollisionManager as a member (read raw:
	// the RaceNetworkManager header has no member there yet).

	// the collidable type travels as a ranged value 0..4, the UID as 16 plain bits
	const int kCollidableType_Max = 4;
	const int kUidBits = 16;
}

NetMessage_GenericCollidable::NetMessage_GenericCollidable(RaceNetMessageFactory::EMessageType messageType)
	: SumoNet::NetMessage(static_cast<unsigned char>(messageType))
{
	m_pCollidable = 0;
}

void NetMessage_GenericCollidable::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_pCollidable->m_type, 0, kCollidableType_Max);
	packet.Write(m_pCollidable->m_uid.m_value, kUidBits);
}

void NetMessage_GenericCollidable::Read(SumoNet::NetInPacket& packet)
{
	const int type = packet.Read(0, kCollidableType_Max);
	NetCollidable::NetCollidableUID uid;
	uid.m_value = static_cast<unsigned short>(packet.Read(kUidBits));

	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		NetCollisionManager* const collisionManager = &RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager;

		m_pCollidable = collisionManager->FindCollidableObjectFromUID(static_cast<NetCollidable::ENetCollidableType>(type), uid);
	}
}

// the object the message is about
void NetMessage_GenericCollidable::SetObject(NetCollidable::NetCollidableObject* object)
{
	m_pCollidable = object;
}

NetCollidable::NetCollidableObject* NetMessage_GenericCollidable::GetObject()
{
	return m_pCollidable;
}

NetMessage_GenericCollidable::~NetMessage_GenericCollidable()
{
}
