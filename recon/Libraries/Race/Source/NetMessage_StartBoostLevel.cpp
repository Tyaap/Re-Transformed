#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_StartBoostLevel.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"

namespace
{
	const int kLevelBits = 3;
}

NetMessage_StartBoostLevel::NetMessage_StartBoostLevel()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_StartBoostLevel)
{
	m_racerId = 0;
	m_levelPlusOne = 0;
}

void NetMessage_StartBoostLevel::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racerId, 0, RaceHandler::kMaxRacers - 1);
	packet.Write(static_cast<unsigned int>(m_levelPlusOne), kLevelBits);
}

void NetMessage_StartBoostLevel::Read(SumoNet::NetInPacket& packet)
{
	m_racerId = packet.Read(0, RaceHandler::kMaxRacers - 1);
	m_levelPlusOne = packet.Read(kLevelBits);
}

void NetMessage_StartBoostLevel::SetBoostLevel(int level)
{
	m_levelPlusOne = level + 1;
}

NetMessage_StartBoostLevel::~NetMessage_StartBoostLevel()
{
}
