// A message manager delivers messages to the receive callback (m_onRecv with m_recvData) and hands
// them back to the message factory (which frees one) afterwards; the send callback (m_onSent with
// m_sentData) hears of every message sent. Reliable messages wait in the pending queue (64
// {delay, message} pairs, m_numPending of them; when it is full the one due first is delivered at
// once) until Update has run their delay down. The plain manager loops messages back to itself:
// an unreliable one is delivered at once, a reliable one after a delay of 100.
// The online manager sends each message to every connected remote machine as a packet on its channel
// (m_channel): the delivery type (1 bit), for reliable messages a 13-bit sequence (one past the highest
// acknowledged sequence of the match's ready peers, plus the play's base), the message type (as many bits
// as m_maxMessages needs) and the message body; the packet goes to the first peer of each connected
// machine through the match's packet manager. A received packet (the channel callback) is read
// the same way: a reliable message waits for its sequence distance from the play's (wrapped to
// +-0x1000), an unreliable one is delivered at once.
// QueueMessage and DeliverPending take the manager in ESI,
// ReceiveMessage the manager in EAX and the packet in EDI, the packet manager's InitChannel the
// channel in ECX and RegisterCallback the packet manager in EAX (whole-program-optimised
// conventions): all are written with ordinary arguments. The names of the unnamed functions and of
// the match / peer offsets are descriptive.
#include "SlMemory/Common/SlMemory.h"
#include <string.h>
#include "SumoNetSizedOutPacket.h"
#include "NetMessageManager.h"

#include "NetMessageManagerOnline.h"
#include "NetMessage.h"
#include "NetOutPacket.h"
#include "NetInPacket.h"
#include "BitPacker.h"
#include "NetMatch.h"
#include "Libraries/Race/Source/INetMessageFactory.h"
#include "NetMatchPeer.h"
#include "NetPlay.h"

namespace
{
	const unsigned int kMaxPending = 0x40;
	const unsigned int kLoopbackDelay = 100;

	inline void Deliver(SumoNet::NetMessageManager* manager, SumoNet::NetMessage* message)
	{
		manager->m_onRecv(message, manager->m_recvData);
		manager->m_pFactory->DestroyMessage(message);
	}

	unsigned int TypeBits(unsigned int maxMessages)
	{
		unsigned int bits = 0;
		unsigned int range = maxMessages - 1;
		do
		{
			range >>= 1;
			++bits;
		} while (range != 0);
		return bits;
	}
}

SumoNet::NetMessageManager::NetMessageManager(unsigned int maxMessages, SumoNet::INetMessageFactory* factory, void (*onRecv)(const SumoNet::NetMessage*, const void*), void* recvData, void (*onSent)(const SumoNet::NetMessage*, const void*), void* sentData)
{
	m_maxMessages = maxMessages;
	m_sentData = sentData;
	m_pFactory = factory;
	m_onSent = onSent;
	m_numPending = 0;
	m_onRecv = onRecv;
	m_recvData = recvData;
	memset(m_pending, 0, sizeof(m_pending));
}

SumoNet::NetMessageManager::~NetMessageManager()
{
}

void SumoNet::NetMessageManager::SendMessage(SumoNet::NetMessage* message, int deliveryType)
{
	if (deliveryType == 0)
	{
		Deliver(this, message);
	}
	else
	{
		QueueMessage(message, kLoopbackDelay);
	}
	if (m_onSent != 0)
	{
		m_onSent(message, m_sentData);
	}
}

void SumoNet::NetMessageManager::QueueMessage(SumoNet::NetMessage* message, unsigned int delay)
{
	if (m_numPending == kMaxPending)
	{
		SumoNet::NetPendingMessage* first = &m_pending[0];
		for (unsigned int i = 0; i < kMaxPending; ++i)
		{
			if (first->m_delay > m_pending[i].m_delay)
			{
				first = &m_pending[i];
			}
		}
		Deliver(this, first->m_pMessage);
		--m_numPending;
		first->m_pMessage = m_pending[m_numPending].m_pMessage;
		first->m_delay = m_pending[m_numPending].m_delay;
		m_pending[m_numPending].m_pMessage = 0;
		m_pending[m_numPending].m_delay = 0;
	}
	m_pending[m_numPending].m_pMessage = message;
	m_pending[m_numPending].m_delay = delay;
	++m_numPending;
}

void SumoNet::NetMessageManager::DeliverPending(unsigned int elapsed)
{
	SumoNet::NetPendingMessage* entry = m_pending;
	for (int i = kMaxPending; i != 0; --i, ++entry)
	{
		SumoNet::NetMessage* const message = entry->m_pMessage;
		if (message == 0)
		{
			continue;
		}
		if (entry->m_delay > 0)
		{
			entry->m_delay -= elapsed;
			if (entry->m_delay > 0)
			{
				continue;
			}
		}
		Deliver(this, message);
		SumoNet::NetPendingMessage& last = m_pending[--m_numPending];
		entry->m_pMessage = last.m_pMessage;
		entry->m_delay = last.m_delay;
		last.m_pMessage = 0;
		last.m_delay = 0;
	}
}

void SumoNet::NetMessageManager::Update(unsigned int elapsed)
{
	DeliverPending(elapsed);
}

// the online manager

void SumoNet_NetMessageManagerOnline_OnPacket(int, SumoNet::NetInPacket& packet, void*, void* data);

SumoNet::NetMessageManagerOnline::NetMessageManagerOnline(unsigned int maxMessages, SumoNet::INetMessageFactory* factory, void (*onRecv)(const SumoNet::NetMessage*, const void*), void* recvData, int channel, SumoNet::NetMatch* match, SumoNet::NetPlay* play, void (*onSent)(const SumoNet::NetMessage*, const void*), void* sentData)
	: NetMessageManager(maxMessages, factory, onRecv, recvData, onSent, sentData)
{
	m_channel = static_cast<unsigned char>(channel);
	m_pMatch = match;
	m_pPlay = play;
	if (!match->IsChannelInitialised(SumoNet::NetPacketManager::DeliveryType_Reliable, channel, true, false))
	{
		match->InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, channel, true, false);
	}
	match->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, channel, SumoNet_NetMessageManagerOnline_OnPacket, this);
}

SumoNet::NetMessageManagerOnline::~NetMessageManagerOnline()
{
	// NetPacketManager::UnregisterCallback (inlined): the channel's callback and every peer's
	// channel state go
	m_pMatch->UnregisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, m_channel);
}

void SumoNet::NetMessageManagerOnline::SendMessage(SumoNet::NetMessage* message, int deliveryType)
{
	SumoNet::NetSizedOutPacket<256> packet;
	unsigned int value = deliveryType;
	SumoNet::BitPacker::PackBits(value, 1, packet.m_pData, packet.m_bitPos);
	++packet.m_bitPos;
	unsigned int highest = 0;
	SumoNet::NetMatch* const match = m_pMatch;
	if (deliveryType == 1)
	{
		const unsigned int peers = match->m_numPeers;
		for (unsigned int i = 0; i < peers; ++i)
		{
			const SumoNet::NetMatchPeer* const peer = match->m_pPeers[i];
			const int state = peer->m_status;
			if ((state == SumoNet::NetMatchPeer::kStatus_Waiting || state == SumoNet::NetMatchPeer::kStatus_Playing) && !peer->m_flags.m_lobbyReturn
				&& peer != match->m_pMyPeer && highest < peer->m_latency)
			{
				highest = peer->m_latency;
			}
		}
		value = (highest + m_pPlay->m_sequenceBase) & 0x1FFF;
		SumoNet::BitPacker::PackBits(value, 13, packet.m_pData, packet.m_bitPos);
		packet.m_bitPos += 13;
	}
	const unsigned int typeBits = TypeBits(m_maxMessages);
	value = message->m_type;
	SumoNet::BitPacker::PackBits(value, typeBits, packet.m_pData, packet.m_bitPos);
	packet.m_bitPos += typeBits;
	message->Write(packet);
	for (int i = 0; i < static_cast<int>(m_pMatch->m_numPeers); ++i)
	{
		SumoNet::NetMatchPeer* const peer = m_pMatch->m_pPeers[i];
		if (peer == 0 || peer == m_pMatch->m_pMyPeer || peer->m_status != SumoNet::NetMatchPeer::kStatus_Playing)
		{
			continue;
		}
		const unsigned short machine = peer->m_id.m_uData & 0xFFF8;
		const unsigned int count = m_pMatch->m_numPeers;
		for (unsigned int j = 0; j < count; ++j)
		{
			SumoNet::NetMatchPeer* const first = m_pMatch->m_pPeers[j];
			if (first != 0 && first->m_id.m_uData == machine)
			{
				m_pMatch->m_packetManager.ReliableSend(first, packet, m_channel, SumoNet::NetReliable::PriorityType_Default, 0, 0);
				break;
			}
		}
	}
	if (deliveryType == 0)
	{
		Deliver(this, message);
	}
	else
	{
		QueueMessage(message, highest);
	}
	if (m_onSent != 0)
	{
		m_onSent(message, m_sentData);
	}
}

void SumoNet::NetMessageManagerOnline::ReceiveMessage(SumoNet::NetInPacket& packet)
{
	unsigned int reliable;
	SumoNet::BitPacker::UnPackBits(&reliable, 1, packet.m_pData, packet.m_bitPos);
	++packet.m_bitPos;
	int delay = 0;
	if (reliable == 1)
	{
		const unsigned int base = m_pPlay->m_sequenceBase;
		unsigned int sequence;
		SumoNet::BitPacker::UnPackBits(&sequence, 13, packet.m_pData, packet.m_bitPos);
		packet.m_bitPos += 13;
		delay = static_cast<int>(sequence) - static_cast<int>(base & 0x1FFF);
		if (delay < -0x1000)
		{
			delay += 0x2000;
		}
		else if (delay > 0x1000)
		{
			delay -= 0x2000;
		}
	}
	const unsigned int typeBits = TypeBits(m_maxMessages);
	unsigned int type;
	SumoNet::BitPacker::UnPackBits(&type, typeBits, packet.m_pData, packet.m_bitPos);
	packet.m_bitPos += typeBits;
	SumoNet::NetMessage* const message = m_pFactory->CreateMessage(static_cast<unsigned char>(type));
	message->Read(packet);
	if (reliable != 0)
	{
		QueueMessage(message, static_cast<unsigned int>(delay));
		return;
	}
	Deliver(this, message);
}

// the channel's packet callback: a packet for an online manager
void SumoNet_NetMessageManagerOnline_OnPacket(int, SumoNet::NetInPacket& packet, void* peer, void* data)
{
	if (peer != 0 && data != 0)
	{
		static_cast<SumoNet::NetMessageManagerOnline*>(data)->ReceiveMessage(packet);
	}
}
