// The network test bed prints the counters of its reliable and unreliable test channels (five
// of each: sent, out, received, in, with the channel's id; 0x14 bytes each) one line per channel,
// 1/59 of the screen apart, through the debug text call, which is an empty function.
#include "SlMemory/Common/SlMemory.h"
#include "NetTestBed.h"

#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "NetTestBedCounters.h"
#include <new>
#include "BitPacker.h"
#include "NetInPacket.h"
#include "NetMatch.h"
#include "NetMatchPeer.h"
#include "SumoNetSizedOutPacket.h"
#include "NetManager.h"
#include "NetQuickMatch.h"
#include "NetMatchOptionsState.h"
#include "NetLocals.h"
#include "Libraries/Race/Source/SumoNetMatchSearch.h"
#include "Libraries/SumoNet/SumoNet/SumoNetSupport.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeDebugRenderManager.h"

NetTestBedCounters g_NetTestBed_Reliable[5];                                 // 0x00EC1B30
NetTestBedCounters g_NetTestBed_Unreliable[5];                               // 0x00EC1AC8

void SumoNet::NetTestBed::UpdateReliableTest()
{
	SeDebugText(0.125f, 0.16949153f, 0xFFFFFFFF, "NetTestBed Reliable Test");
	int line = 12;
	for (int i = 0; i < 5; ++i, ++line)
	{
		const NetTestBedCounters& c = g_NetTestBed_Reliable[i];
		SeDebugText(0.15f, static_cast<float>(line) / 59.0f, 0xFFFFFFFF, "%d: S %4u, O %10u, R %4u, I %10u", c.m_id, c.m_sent, c.m_out, c.m_received, c.m_in);
	}
	--line;
	SeDebugText(0.125f, static_cast<float>(line + 3) / 59.0f, 0xFFFFFFFF, "NetTestBed Unreliable Test");
	line += 5;
	for (const NetTestBedCounters* c = g_NetTestBed_Unreliable; c < g_NetTestBed_Unreliable + 5; ++c, ++line)
	{
		SeDebugText(0.15f, static_cast<float>(line) / 59.0f, 0xFFFFFFFF, "%d: S %4u, O %10u, R %4u, I %10u", c->m_id, c->m_sent, c->m_out, c->m_received, c->m_in);
	}
}

unsigned short g_NetTestBed_Seed = 0xA5DE;                                     // 0x00BC1C00

namespace
{
	inline int NextTestRandom()
	{
		const unsigned short next = static_cast<unsigned short>(g_NetTestBed_Seed * 0x5E5 + 0x29);
		g_NetTestBed_Seed = next;
		return next;
	}

	inline void AddTestSent(NetTestBedCounters& counters, unsigned int value)
	{
		++counters.m_sent;
		counters.m_out += counters.m_id ? counters.m_sent * value : value;
	}
}

// The ack callback of the test packets: until a channel has sent a thousand, another random value of
// 1 to 32 bits goes out to the peer, both reliably (acknowledged here again) and unreliably on the next
// channel, at a random priority. The counters add up what was sent, multiplied by the count for a
// channel with an id.
void SumoNetStats_SendNextTest(int channel, SumoNet::NetInPacket&, void* peer, void* data)
{
	if (g_NetTestBed_Reliable[channel].m_sent >= 1000)
	{
		return;
	}
	const unsigned int low = NextTestRandom();
	const unsigned int high = NextTestRandom();
	const int bits = NextTestRandom() % 32 + 1;
	const unsigned int value = (high << 16 | low) & ((1 << bits) - 1);

	SumoNet::NetSizedOutPacket<256> packet;
	SumoNet::BitPacker::PackBits(value, bits, packet.m_pData, 0);
	packet.m_bitPos += bits;

	SumoNet::NetMatch* const match = static_cast<SumoNet::NetMatch*>(data);
	const SumoNet::NetId& to = static_cast<SumoNet::NetMatchPeer*>(peer)->m_id;
	match->ReliableSend(to, packet, channel, SumoNet::NetReliable::PriorityType_Default, SumoNetStats_SendNextTest, match);
	match->UnreliableSend(to, packet, channel + 1, static_cast<SumoNet::NetUnreliable::PriorityType>(NextTestRandom() % 3), 0);

	AddTestSent(g_NetTestBed_Reliable[channel], value);
	AddTestSent(g_NetTestBed_Unreliable[channel], value);
}

// The tests begin: the odd channels get their ids, every channel its callbacks, and each of the
// first two peers (other than this machine) five empty packets on every channel, reliably and
// unreliably. An acknowledged reliable packet sends the next one.

void SumoNetStats_StartTests()
{
	typedef void (*Callback)(int, SumoNet::NetInPacket&, void*, void*);
	SumoNet::NetMatch* const match = SumoNet::g_NetManager.GetMatch();
	for (int channel = 0; channel < 5; ++channel)
	{
		if ((channel & 1) != 0)
		{
			g_NetTestBed_Reliable[channel].m_id = true;
			g_NetTestBed_Unreliable[channel].m_id = true;
		}
		match->InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, channel, g_NetTestBed_Reliable[channel].m_id, true);
		match->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, channel, reinterpret_cast<Callback>(SumoNetStats_RecordReceived), 0);
		match->InitChannel(SumoNet::NetPacketManager::DeliveryType_Unreliable, channel + 1, g_NetTestBed_Unreliable[channel].m_id, false);
		match->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Unreliable, channel + 1, reinterpret_cast<Callback>(SumoNetStats_RecordSent), 0);
	}
	for (int i = 0; i < 2; ++i)
	{
		const SumoNet::NetMatchPeer* const peer = match->m_pPeers[i];
		if (peer == match->m_pMyPeer)
		{
			continue;
		}
		for (int channel = 0; channel < 5; ++channel)
		{
			for (int count = 0; count < 5; ++count)
			{
				SumoNet::NetSizedOutPacket<128> packet;
				match->ReliableSend(peer->m_id, packet, channel, SumoNet::NetReliable::PriorityType_Default, SumoNetStats_SendNextTest, match);
				++g_NetTestBed_Reliable[channel].m_sent;
				match->UnreliableSend(peer->m_id, packet, channel + 1, SumoNet::NetUnreliable::PriorityType_Medium, 0);
				++g_NetTestBed_Unreliable[channel].m_sent;
			}
		}
	}
	g_NetTestBed_Seed = 0;
}

void SumoNet::NetTestBed::UpdateReliableTestStartup()
{
	SeDebugText(0.125f, 0.16949153f, 0xFFFFFFFF, "NetTestBed Reliable Test Startup");
	SumoNet::NetManager& manager = SumoNet::g_NetManager;
	if (manager.m_pQuickMatch == 0)
	{
		manager.m_pQuickMatch = new (kMemAlloc) SumoNet::NetQuickMatch(manager.m_pMatchesBlocked, manager.m_pMatch);
	}
	if (manager.m_pQuickMatch->m_state == SumoNet::NetQuickMatch::StateType_Failed)
	{
		manager.m_pQuickMatch->Reset();
	}
	SumoNet::NetMatch* const match = manager.m_pMatch;
	switch (manager.m_pQuickMatch->m_state)
	{
	case SumoNet::NetQuickMatch::StateType_Idle:
	{
		SumoNet::NetMatchOptionsState options(false, true, 2, 0, 0, 0, 0, 0, 0, 0, "TestBed");
		SumoNet::NetLocals locals;
		SumoNet::NetMatchFilters filters;
		filters.m_bits = 0;
		filters.m_any = 1;
		filters.m_mode = 0;
		locals.Add(0, false);
		manager.m_pQuickMatch->Init(filters, options, locals);
		break;
	}
	case SumoNet::NetQuickMatch::StateType_Done:
		SeDebugText(0.15f, 0.20338982f, 0xFFFFFFFF, "Waiting for players");
		if (match->m_state == SumoNet::NetMatch::StateType_Error || match->m_state == SumoNet::NetMatch::StateType_Failed)
		{
			manager.m_pQuickMatch->Reset();
			match->Reset();
			return;
		}
		else if (match->m_numPeers == 2)
		{
			// both peers connected: neither idle (0) nor leaving (4) nor gone (5)
			bool first = true;
			const SumoNet::NetMatchPeer* const peer0 = match->m_pPeers[0];
			if (peer0->m_status == SumoNet::NetMatchPeer::kStatus_None || peer0->m_status == SumoNet::NetMatchPeer::kStatus_Kicked || peer0->m_status == SumoNet::NetMatchPeer::kStatus_Gone)
			{
				first = false;
			}
			const SumoNet::NetMatchPeer* const peer1 = match->m_pPeers[1];
			if (peer1->m_status != SumoNet::NetMatchPeer::kStatus_None && peer1->m_status != SumoNet::NetMatchPeer::kStatus_Kicked && peer1->m_status != SumoNet::NetMatchPeer::kStatus_Gone && first)
			{
				SumoNetStats_StartTests();
				m_state = StateType_ReliableTest;
				return;
			}
		}
		break;
	}
}
