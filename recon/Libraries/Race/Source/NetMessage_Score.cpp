// The destructor is a deleting destructor that belongs to another file, so it is not defined here.
// Identifiers that are not from the matched symbols
// (m_racerId, m_score, the k* constants) are descriptive guesses. The member meanings come from
// Racer::SendNetMessage_Score, which stores a racer's id and the score change.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_Score.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"

namespace
{
	// range of the score value on the wire
	const int kScore_Min = -2000;
	const int kScore_Max = 14500;
}

NetMessage_Score::NetMessage_Score()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_Score)
{
	m_racerId = 0;
	m_score = 0;
}

void NetMessage_Score::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_racerId, 0, RaceHandler::kMaxRacers);
	packet.Write(m_score, kScore_Min, kScore_Max);
}

void NetMessage_Score::Read(SumoNet::NetInPacket& packet)
{
	m_racerId = packet.Read(0, RaceHandler::kMaxRacers);
	m_score = packet.Read(kScore_Min, kScore_Max);
}

NetMessage_Score::~NetMessage_Score()
{
}
