// The flow control shares a send budget between its peers, taking turns. The credit (bits) grows
// with the bandwidth over the time passed, capped at every peer's largest packet for each round
// allowed per update; a peer's packet is its share of a second's bandwidth per update, within the
// credit and the largest packet, in whole steps of the granularity.
#include "SlMemory/Common/SlMemory.h"
#include "NetPacketFlowControl.h"
#include "SumoNetTime.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include <string.h>

void SumoNet::NetPacketFlowControl::Init(int bandwidth, int maxRounds, int updateRate, int granularity, int maxPacketBytes)
{
	m_bandwidth = bandwidth;
	m_credit = 0.0f;
	m_maxRounds = static_cast<unsigned char>(maxRounds);
	m_rounds = 0;
	m_updateRate = static_cast<unsigned char>(updateRate);
	m_granularity = static_cast<unsigned char>(granularity);
	m_maxPacketBytes = static_cast<unsigned short>(maxPacketBytes);
	m_numPeers = 0;
	m_next = 0;
	m_roundStart = 0;
	m_lastTime = SumoNet::GetNetTime();
}

void SumoNet::NetPacketFlowControl::Update()
{
	const unsigned int now = SumoNet::GetNetTime();
	m_credit += static_cast<float>(((now - m_lastTime) * m_bandwidth)) / 1000.0f;
	const float most = static_cast<float>(m_numPeers * m_maxPacketBytes * m_maxRounds * 8);
	if (most < m_credit)
	{
		m_credit = most;
	}
	m_rounds = 0;
	m_roundStart = m_next;
	m_lastTime = now;
}

// a peer taken out closes the gap; the cursors past it move back with it
void SumoNet::NetPacketFlowControl::UnregisterPeer(const void* peer)
{
	const int count = m_numPeers;
	int index = 0;
	for (; index < m_numPeers; ++index)
	{
		if (m_pPeers[index] == peer)
		{
			break;
		}
	}
	if (index == count)
	{
		RaceNetDebugPrintf("NetPacketFlowControl::UnregisterPeer warning: peer not found\n");
		return;
	}
	memmove(&m_pPeers[index], &m_pPeers[index + 1], (count - index) * sizeof(void*) - sizeof(void*));
	if (--m_numPeers == 0)
	{
		return;
	}
	if (index < m_next)
	{
		--m_next;
	}
	if (index < m_roundStart)
	{
		--m_roundStart;
	}
}

// a peer's packet (bytes, the header's included): its share of the bandwidth, but no more than the
// largest packet; the credit is used when it lies between the two
int SumoNet::NetPacketFlowControl::GetPacketByteSize(int headerBytes)
{
	const float credit = m_credit * 0.125f;
	const int maxBytes = m_maxPacketBytes;
	int bytes = static_cast<int>(m_bandwidth >> 3) / m_updateRate / m_numPeers - headerBytes;
	if (bytes > maxBytes)
	{
		bytes = maxBytes;
	}
	if (maxBytes < credit)
	{
		return maxBytes / m_granularity * m_granularity;
	}
	if (credit < bytes)
	{
		return bytes / m_granularity * m_granularity;
	}
	return static_cast<int>(credit) / m_granularity * m_granularity;
}
