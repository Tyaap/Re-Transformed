#pragma once
// Hand-written. One racer's record in the barriers mode. Known: the size (0x1C, eight of them held by
// Race_GameTypeBarriers), that the game ends when no racer still has m_finished clear, and m_score
// (Wii U Race_GameTypeBarriers::PlayerAddScore adds the points and CalcBonus to it; the PC build never
// calls it). The other words are only ever cleared, so their meaning is unknown.
struct BarrierScore
{
	int m_score;                  // +0x00
	int m_unknown4;               // +0x04
	int m_unknown8;               // +0x08
	char m_unknownC[0x4];
	int m_unknown10;              // +0x10
	char m_unknown14[0x4];
	unsigned char m_finished;       // +0x18
	char m_pad19[0x3];
};
