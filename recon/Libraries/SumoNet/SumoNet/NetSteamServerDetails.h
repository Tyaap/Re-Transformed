#pragma once
#include "NetMessage.h"

namespace SumoNet { class NetInPacket; }
namespace SumoNet { class NetOutPacket; }

namespace SumoNet
{
class NetSteamServerDetails : public SumoNet::NetMessage
{
public:
	virtual void Write(SumoNet::NetOutPacket&) const override; // 0x00488920
	virtual void Read(SumoNet::NetInPacket&) override; // 0x004889B0

	NetSteamServerDetails() : SumoNet::NetMessage(3), m_serverId(0), m_ownerId(0), m_secure(false) { m_name[0] = 0; }

	unsigned __int64 m_serverId; // +0x8
	unsigned __int64 m_ownerId; // +0x10
	bool m_secure; // +0x18
	char m_name[64]; // +0x19
	char m_pad59[0x3];
	char m_unknown5C[0x4]; // up to the class size 0x60
};
}
