// The destructor lives in NetMessage_RaceModeEvent.cpp in decomp/; it is not part of this file's function list.
// Identifiers that are not from the matched symbols are descriptive guesses: m_racerId, m_navLineIndex, m_pCollidable, the k* constants,
// RaceNetworkManager::ms_pSE_RTTI_SINGLETON and all locals.
// The constructor's parameter is RaceNetMessageFactory::EMessageType (the matched symbols).
#include "NetCollisionManager.h"
#include "NetMessage_ChangeNavLine.h"
#include "RaceNetworkManager.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/WeaponFx.h"

NetMessage_ChangeNavLine::NetMessage_ChangeNavLine(RaceNetMessageFactory::EMessageType messageType)
	: SumoNet::NetMessage(static_cast<unsigned char>(messageType))
{
	m_racerId = 0;
	m_navLineIndex = 0;
	m_linePoint = 0;
	m_pCollidable = 0;
}

void NetMessage_ChangeNavLine::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(static_cast<unsigned int>(m_navLineIndex), 8);

	switch (m_type)
	{
	case RaceNetMessageFactory::kMessage_RacerChangeNavLine:
		packet.Write(m_racerId, 0, RaceHandler::kMaxRacers);
		packet.Write(static_cast<unsigned int>(m_linePoint), 10);
		break;
	case RaceNetMessageFactory::kMessage_WeaponChangeNavLine:
		packet.Write(m_pCollidable->m_type, 0, 4);
		packet.Write(static_cast<unsigned int>(m_pCollidable->m_uid.m_value), 16);
		break;
	}
}

void NetMessage_ChangeNavLine::Read(SumoNet::NetInPacket& packet)
{
	m_navLineIndex = packet.Read(8);

	switch (m_type)
	{
	case RaceNetMessageFactory::kMessage_RacerChangeNavLine:
		m_racerId = packet.Read(0, RaceHandler::kMaxRacers);
		m_linePoint = packet.Read(10);
		break;
	case RaceNetMessageFactory::kMessage_WeaponChangeNavLine:
	{
		const int type = packet.Read(0, 4);
		NetCollidable::NetCollidableUID uid;
		uid.m_value = static_cast<unsigned short>(packet.Read(16));

		if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
		{
			NetCollisionManager* const collisionManager = &RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager;
			m_pCollidable = collisionManager->FindCollidableObjectFromUID(static_cast<NetCollidable::ENetCollidableType>(type), uid);
		}
		break;
	}
	}
}

void NetMessage_ChangeNavLine::SetNavLineIndex(int navLineIndex)
{
	m_navLineIndex = navLineIndex;
}

// the getters are called out of line (each is a shared, folded field getter in the PC build)
int NetMessage_ChangeNavLine::GetNavLineIndex()
{
	return m_navLineIndex;
}

int NetMessage_ChangeNavLine::GetLinePoint()
{
	return m_linePoint;
}

NetCollidable::NetCollidableObject* NetMessage_ChangeNavLine::GetWeapon()
{
	return m_pCollidable;
}
