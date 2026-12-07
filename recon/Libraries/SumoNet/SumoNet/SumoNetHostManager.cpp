// The host manager keeps the host's states in slots (a HostState per slot) and syncs them on its
// channel of the packet manager. The host peer's first packet is the full sync of every state;
// later ones are changes to one state's properties, each checked by the state's checksum. Changes
// to one slot can be buffered and sent together.
#include "SlMemory/Common/SlMemory.h"
#include "HostManager.h"
#include "HostState.h"
#include "NetInPacket.h"
#include "NetOutPacket.h"
#include <string.h>
#include "Libraries/Race/Source/NetworkLogFileEvent.h"

namespace
{
	const int kNoSlot = -1;
	const unsigned int kNumSlots = 16;
}

SumoNet::HostManager::HostManager()
{
	m_channel = 0;
	memset(m_pStates, 0, sizeof(m_pStates));
	m_pPacketManager = 0;
	m_syncStatesCallback = 0;
	m_pSyncStatesData = 0;
	m_bufferedSlot = kNoSlot;
	m_bufferedCount = 0;
	m_isHost = false;
	m_synced = false;
	m_error = false;
	m_pHostPeer = 0;
}

SumoNet::HostManager::~HostManager()
{
}

void SumoNet::HostManager::Init(SumoNet::NetPacketManager* packetManager, bool joining, void* hostPeer)
{
	m_pPacketManager = packetManager;
	m_channel = 0;
	packetManager->InitChannel(SumoNet::NetPacketManager::DeliveryType_Reliable, 0, true, true);
	m_pPacketManager->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, m_channel, &ChannelCallback, this);
	m_isHost = !joining;
	m_synced = !joining;
	m_error = false;
	m_reregisterCallback = false;
	m_pHostPeer = hostPeer;
}

// a new host: the channel callback registered again when asked, my host flag and the host peer
void SumoNet::HostManager::OnHostChanged(bool isHost, void* hostPeer)
{
	if (m_reregisterCallback)
	{
		m_pPacketManager->RegisterCallback(SumoNet::NetPacketManager::DeliveryType_Reliable, m_channel, &ChannelCallback, this);
	}
	m_reregisterCallback = false;
	m_isHost = isHost;
	m_pHostPeer = hostPeer;
}

// a state slot changed: outside a buffer (or for the buffered slot) the change is written to the
// change packet (a new packet first: the slot, 4 bits, and a 0 bit), with the extra data appended,
// and sent when not buffering (with the state's checksum); a change for another slot while
// buffering is an error
void SumoNet::HostManager::StateChanged(unsigned int slot, unsigned int property, const SumoNet::NetOutPacket* extra)
{
	const int buffered = m_bufferedSlot;
	if (buffered != kNoSlot && buffered != static_cast<int>(slot))
	{
		m_error = true;
		return;
	}
	if (m_pStates[slot] == 0)
	{
		return;
	}
	if (buffered == kNoSlot)
	{
		m_packet.Reset();
		m_packet.Write(slot, 4);
		m_packet.WriteBool(false);
	}
	m_pStates[slot]->WriteProperty(property, m_packet);
	if (extra != 0)
	{
		SumoNet::NetInPacket data(*extra);
		m_packet.Write(data);
	}
	if (m_bufferedSlot == kNoSlot)
	{
		m_packet.Write(m_pStates[slot]->CalculateChecksum(), 0x20);
		m_pPacketManager->BroadcastReliable(m_packet, m_channel, SumoNet::NetReliable::PriorityType_Default, 0, 0);
		return;
	}
	++m_bufferedCount;
}

// the host peer's packets: the full sync until synced, then changes
void SumoNet::HostManager::ChannelCallback(int, SumoNet::NetInPacket& packet, void* peer, void* data)
{
	SumoNet::HostManager* const manager = static_cast<SumoNet::HostManager*>(data);
	if (peer != 0 && manager != 0 && peer == manager->m_pHostPeer)
	{
		if (!manager->IsSynced())
		{
			manager->OnSyncStates(packet);
			return;
		}
		manager->OnStateChange(packet);
	}
}

// a change: the slot, then one property (a 0 bit) or a count of them, then the state's checksum
void SumoNet::HostManager::OnStateChange(SumoNet::NetInPacket& packet)
{
	const unsigned int slot = packet.Read(4);
	if (m_pStates[slot] == 0)
	{
		RaceNetDebugPrintf("OnStateChange State %d doesn't exist!\n", slot);
		m_error = true;
		return;
	}
	unsigned char count = 1;
	if (packet.Read(1) != 0)
	{
		count = static_cast<unsigned char>(packet.Read(8));
	}
	for (unsigned int i = count; i != 0; --i)
	{
		m_pStates[slot]->ReadProperty(packet);
	}
	const unsigned int checksum = packet.Read(0x20);
	const unsigned int mine = m_pStates[slot]->CalculateChecksum();
	if (checksum != mine)
	{
		m_error = true;
		RaceNetDebugPrintf("OnStateChange invalid checksum for state %d (%d, %d)\n", slot, mine, checksum);
	}
}

// every state to a peer (a bit for each slot, the state when there is one), then the sum of
// their checksums; not while buffering
void SumoNet::HostManager::SyncStates(void* peer)
{
	if (m_bufferedSlot != kNoSlot)
	{
		m_error = true;
		return;
	}
	int checksum = 0;
	m_packet.Reset();
	for (unsigned int i = 0; i < kNumSlots; ++i)
	{
		m_packet.WriteBool(m_pStates[i] != 0);
		if (m_pStates[i] != 0)
		{
			m_pStates[i]->Write(m_packet);
			checksum += m_pStates[i]->CalculateChecksum();
		}
	}
	m_packet.Write(checksum, 0x20);
	m_pPacketManager->ReliableSend(peer, m_packet, m_channel, SumoNet::NetReliable::PriorityType_Default, 0, 0);
}

// the full sync: synced from now on, the sync callback told
void SumoNet::HostManager::OnSyncStates(SumoNet::NetInPacket& packet)
{
	m_synced = true;
	int checksum = 0;
	for (unsigned int i = 0; i < kNumSlots; ++i)
	{
		if (packet.ReadBool() && m_pStates[i] != 0)
		{
			m_pStates[i]->Read(packet);
			checksum += m_pStates[i]->CalculateChecksum();
		}
	}
	if (packet.Read(0x20) != checksum)
	{
		m_error = true;
	}
	if (m_syncStatesCallback != 0)
	{
		m_syncStatesCallback(m_pSyncStatesData);
	}
}

// the buffered changes of a slot sent together (the slot, a 1 bit and their count first)
void SumoNet::HostManager::FlushStateBuffer(unsigned int slot)
{
	if (m_bufferedSlot != static_cast<int>(slot))
	{
		return;
	}
	if (m_bufferedCount > 0)
	{
		SumoNet::NetSizedOutPacket<512> packet;
		packet.Write(slot, 4);
		packet.WriteBool(true);
		packet.Write(m_bufferedCount, 8);
		SumoNet::NetInPacket data(m_packet);
		packet.Write(data);
		packet.Write(m_pStates[slot]->CalculateChecksum(), 0x20);
		m_pPacketManager->BroadcastReliable(packet, m_channel, SumoNet::NetReliable::PriorityType_Default, 0, 0);
	}
	m_bufferedSlot = kNoSlot;
}
