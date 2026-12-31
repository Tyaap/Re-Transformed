#pragma once

namespace SumoNet
{
class NetPacketFlowControl
{
public:
	void RegisterPeer(void* peer) { m_pPeers[m_numPeers] = peer; ++m_numPeers; }
	void* GetNextPeer()
	{
		if (m_numPeers == 0 || m_rounds >= m_maxRounds || m_credit < 0.0f)
		{
			return 0;
		}
		void* const peer = m_pPeers[m_next];
		m_next = m_next + 1 >= m_numPeers ? 0 : m_next + 1;
		if (m_next == m_roundStart)
		{
			++m_rounds;
		}
		return peer;
	}
	void Reset() { m_bandwidth = 0; }
	NetPacketFlowControl() { Reset(); }
	void Init(int bandwidth, int maxRounds, int updateRate, int granularity, int maxPacketBytes);  // 0x00475B90
	void Update();  // 0x00475BF0
	void UnregisterPeer(const void* peer);  // 0x00475CC0
	int GetPacketByteSize(int headerBytes);  // 0x00475D40

	unsigned int m_bandwidth; // +0x0
	float m_credit; // +0x4
	unsigned char m_maxRounds; // +0x8
	unsigned char m_rounds; // +0x9
	unsigned char m_updateRate; // +0xA
	unsigned char m_granularity; // +0xB
	unsigned short m_maxPacketBytes; // +0xC
	unsigned short m_numPeers; // +0xE
	void* m_pPeers[15]; // +0x10
	unsigned short m_next; // +0x4C
	unsigned short m_roundStart; // +0x4E
	unsigned int m_lastTime; // +0x50
};
}
