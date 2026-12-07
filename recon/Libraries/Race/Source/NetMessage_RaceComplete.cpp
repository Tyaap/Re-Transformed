// The destructor is a deleting destructor that belongs to another file, so it is not defined here.
// Identifiers that are not from the matched symbols
// (m_gameResult, m_forceRacersToFinish, the k* constants) are descriptive guesses. The member
// meanings come from RaceHandler::SendNetMessage_RaceComplete(eGameResult, unsigned int) and
// RaceHandler::OnNetMessage_RaceComplete (result 3 = time out; second value non-zero calls
// ForceRacersToFinish).
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_RaceComplete.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// highest eGameResult value sent on the wire
	const int kGameResult_Max = 4;
}

NetMessage_RaceComplete::NetMessage_RaceComplete()
	: SumoNet::NetMessage(RaceNetMessageFactory::kMessage_RaceComplete)
{
	m_gameResult = 0;
	m_forceRacersToFinish = 0;
}

void NetMessage_RaceComplete::Write(SumoNet::NetOutPacket& packet) const
{
	packet.Write(m_gameResult, 0, kGameResult_Max);
	packet.WriteBool(m_forceRacersToFinish == 1);
}

void NetMessage_RaceComplete::Read(SumoNet::NetInPacket& packet)
{
	m_gameResult = packet.Read(0, kGameResult_Max);
	m_forceRacersToFinish = packet.ReadBool();
}

// folded on PC with NetMessage_RaceModeEvent0::SetParameters (0x00852680)
void NetMessage_RaceComplete::SetParameters(::eGameResult result, unsigned int all)
{
	m_gameResult = static_cast<int>(result);
	m_forceRacersToFinish = all;
}

// folded on PC with NetMessage_RaceModeEvent0::GetParameters (0x007AFE60)
void NetMessage_RaceComplete::GetParameters(::eGameResult& result, unsigned int& all)
{
	result = static_cast<::eGameResult>(m_gameResult);
	all = m_forceRacersToFinish;
}

NetMessage_RaceComplete::~NetMessage_RaceComplete()
{
}
