// GetStunt is also called by RaceNetworkManager on the type 0x20 message
// (NetMessage_StartBoostLevel).
// The destructor calls the non-deleting ~NetMessage, which only stores the
// SumoNet::NetMessage vtable.
// Identifiers that are not from the matched symbols
// (GetStunt, m_stuntPlusOne, the k* constants) are descriptive guesses.
#include "SlMemory/Common/SlMemory.h"
#include "NetMessage_PerformStunt.h"
#include "Libraries/SumoNet/SumoNet/NetInPacket.h"
#include "Libraries/SumoNet/SumoNet/NetOutPacket.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"

namespace
{
	// the stunt is sent as a plain unsigned value of this many bits
	const int kStuntBits = 3;
}

NetMessage_PerformStunt::NetMessage_PerformStunt()
	: NetMessage_GenericRacer(RaceNetMessageFactory::kMessage_PerformStunt)
{
	m_stuntPlusOne = 0;
}

void NetMessage_PerformStunt::Write(SumoNet::NetOutPacket& packet) const
{
	NetMessage_GenericRacer::Write(packet);
	packet.Write(static_cast<unsigned int>(m_stuntPlusOne), kStuntBits);
}

void NetMessage_PerformStunt::Read(SumoNet::NetInPacket& packet)
{
	NetMessage_GenericRacer::Read(packet);
	m_stuntPlusOne = packet.Read(kStuntBits);
}

// the value is stored one higher than the stunt it stands for, so -1 fits the unsigned field
int NetMessage_PerformStunt::GetStunt() const
{
	return m_stuntPlusOne - 1;
}

NetMessage_PerformStunt::~NetMessage_PerformStunt()
{
}
