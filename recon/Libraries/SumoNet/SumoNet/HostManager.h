#pragma once
#include "SumoNetPacketManagerClasses.h"
#include "HostState.h"
#include "string.h"

namespace SumoNet { class NetPacketManager; }

namespace SumoNet
{
class HostManager
{
public:
	virtual ~HostManager(); // 0x004752D0

	void StartStateBuffer(unsigned int slot)
	{
		if (m_bufferedSlot == -1)
		{
			m_bufferedSlot = slot;
			m_bufferedCount = 0;
			m_packet.Reset();
		}
	}
	void SetStateSlot(unsigned int slot, SumoNet::HostState *state)
	{
		if (slot < 16 && m_pStates[slot] == 0)
		{
			m_pStates[slot] = state;
			state->m_pHostManager = this;
		}
	}
	bool IsSynced() const { return m_synced; }
	bool IsError() const { return m_error; }
	void RegisterSyncStatesCallback(SumoNet::HostSyncStatesCallback callback, void* data)
	{
		m_syncStatesCallback = callback;
		m_pSyncStatesData = data;
	}
	HostManager();
	void Reset()
	{
		m_channel = 0;
		memset(m_pStates, 0, sizeof(m_pStates));
		m_pPacketManager = 0;
		m_syncStatesCallback = 0;
		m_pSyncStatesData = 0;
		m_isHost = false;
		m_synced = false;
		m_error = false;
		m_reregisterCallback = false;
		m_bufferedSlot = -1;
		m_bufferedCount = 0;
		m_pHostPeer = 0;
	}

	void Init(SumoNet::NetPacketManager* packetManager, bool joining, void* hostPeer);  // 0x00475320
	void OnHostChanged(bool isHost, void* hostPeer);  // no body here; see NetMatch::OnHostChanged
	void StateChanged(unsigned int slot, unsigned int property, const SumoNet::NetOutPacket* extra);  // 0x00475380
	static void ChannelCallback(int, SumoNet::NetInPacket& packet, void* peer, void* data);  // 0x00475460
	void OnStateChange(SumoNet::NetInPacket& packet);  // 0x004754A0
	void SyncStates(void* peer);  // 0x004755A0
	void OnSyncStates(SumoNet::NetInPacket& packet);  // 0x004756B0
	void FlushStateBuffer(unsigned int slot);  // 0x00475760

	unsigned char m_channel; // +0x4
	SumoNet::HostState* m_pStates[16]; // +0x8
	SumoNet::NetPacketManager* m_pPacketManager; // +0x48
	SumoNet::HostSyncStatesCallback m_syncStatesCallback; // +0x4C
	void* m_pSyncStatesData; // +0x50
	SumoNet::NetSizedOutPacket<512> m_packet; // +0x54
	int m_bufferedSlot; // +0x264
	unsigned char m_bufferedCount; // +0x268
	bool m_isHost; // +0x269
	bool m_synced; // +0x26A
	bool m_error; // +0x26B
	bool m_reregisterCallback; // +0x26C
	void* m_pHostPeer; // +0x270
};
}
