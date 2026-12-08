#pragma once
#include "SumoNetCoalescePacket.h"
#include "SumoNetAddr.h"
#include "NetPartyPlayer.h"
#include "NetLocals.h"
#include "NetInPacket.h"

namespace SumoNet { class NetOutCoalescePacket; }

namespace SumoNet
{
class NetPartyPeer
{
public:
	virtual ~NetPartyPeer(); // 0x00489940

	void ResetIdleTime();  // 0x00489DA0
	void ResetHeartBeatTime();  // 0x00489DF0
	typedef void (*DataChangedFn)(const SumoNet::NetOutPacket&, void*);
	void Reset();  // 0x00489A40
	void SetupLocals(const SumoNet::NetLocals& locals);  // 0x00489AC0
	void FlushPackets();  // 0x00489B20
	void StatusChanged();  // 0x00489C20
	// Guessed: the name.
	void SetDataChangedCallback(DataChangedFn callback, void* data)
	{
		m_pDataChangedCallback = callback;
		m_pDataChangedData = data;
	}
	void SendPing();  // 0x00489CC0
	void SendPacket(unsigned int type, const SumoNet::NetOutPacket& packet)
	{
		if (m_active != kStatus_None || type == 1 || type == 2 || type == 3)
		{
			m_outPacket.AddPacket(type, packet);
		}
	}
	void ReadPeerData(SumoNet::NetInPacket& packet);  // 0x00489E40
	// Guessed: the names. GetStatus / SetStatus (m_active): not joined, joined, in the party, gone.
	enum
	{
		kStatus_None = 0,
		kStatus_Joined = 1,
		kStatus_InParty = 2,
		kStatus_Gone = 3
	};

	int GetStatus() const;
	void SetStatus(int status);

	// Guessed: the enumerator names (ReadPeerData reads the same types: 3 is all of them). The type
	// and WritePeerData are the console build's names; WritePeerData is in line only here.
	enum EPeerDataType
	{
		kPeerData_Status = 0,
		kPeerData_NumPlayers = 1,
		kPeerData_Players = 2,
		kPeerData_All = 3
	};
	void WritePeerData(EPeerDataType type, SumoNet::NetOutPacket& packet);

	NetPartyPeer();  // 0x00489880

	DataChangedFn m_pDataChangedCallback; // +0x8
	void* m_pDataChangedData; // +0xC
	int m_id; // +0x10
	SumoNet::NetAddr m_addr; // +0x18
	SumoNet::NetOutCoalescePacket m_outPacket; // +0x28
	unsigned int m_idleTime; // +0x4F8
	unsigned int m_heartBeatTime; // +0x4FC
	bool m_visible; // +0x500
	unsigned int m_lastPingTime; // +0x504
	int m_active; // +0x508
	unsigned int m_numPlayers; // +0x50C
	SumoNet::NetPartyPlayer m_players[4]; // +0x510
};
}
