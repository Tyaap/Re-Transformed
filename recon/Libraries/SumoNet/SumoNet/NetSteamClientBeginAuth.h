#pragma once
#include "NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet
{
class NetSteamClientBeginAuth : public SumoNet::NetMessage
{
public:
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00488B00
	virtual void Read(SumoNet::NetInPacket&) override; // 0x00488B50

	NetSteamClientBeginAuth() : SumoNet::NetMessage(1), m_ticketLength(0) {}

	unsigned char m_ticket[1024]; // +0x8
	int m_ticketLength; // +0x408
};
}
