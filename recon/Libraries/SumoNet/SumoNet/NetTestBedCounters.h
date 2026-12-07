#pragma once
// Hand-written: one channel's counters in the network test bed: g_NetTestBed_Reliable (indexed by
// packet type) and g_NetTestBed_Unreliable (indexed by packet type - 1).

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

	unsigned int m_sent;        // +0x00
	unsigned int m_out;         // +0x04
	unsigned int m_received;    // +0x08
	unsigned int m_in;          // +0x0C
	bool m_id;                  // +0x10, set: "in" adds the value times the packet count (a bool: InitChannel takes its low bit)
	unsigned char m_pad[3];
};

extern NetTestBedCounters g_NetTestBed_Reliable[5];     // 0x00EC1B30
extern NetTestBedCounters g_NetTestBed_Unreliable[5];   // 0x00EC1AC8
