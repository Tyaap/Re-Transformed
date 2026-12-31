#pragma once
// One channel's counters in the network test bed: reliableChannels (indexed by
// packet type) and unreliableChannels (indexed by packet type - 1).

struct NetTestBedCounters
{
	NetTestBedCounters()
	{
		m_sent = 0;
		m_out = 0;
		m_in = 0;
		m_received = 0;
		m_id = false;
	}

	unsigned int m_sent; // +0x00
	unsigned int m_out; // +0x04
	unsigned int m_received; // +0x08
	unsigned int m_in; // +0x0C
	bool m_id; // +0x10, set: "in" adds the value times the packet count (a bool: InitChannel takes its low bit)
	unsigned char m_pad[3];
};

extern NetTestBedCounters reliableChannels[5];  // 0x00EC1B30
extern NetTestBedCounters unreliableChannels[5];  // 0x00EC1AC8
