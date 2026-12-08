#pragma once
// One racer's record in the barriers mode. The other words are only ever cleared, so their meaning is unknown.
struct BarrierScore
{
	int m_score; // +0x00
	int m_unknown4; // +0x04
	int m_unknown8; // +0x08
	char m_unknownC[0x4];
	int m_unknown10; // +0x10
	char m_unknown14[0x4];
	unsigned char m_finished; // +0x18
	char m_pad19[0x3];
};
