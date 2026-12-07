#pragma once
// Hand-written. Per-pad records of the front end manager's fruit machine (cFrontEndManager
// +0x22EC, +0x2314, +0x2398), laid out from the PC build's reads in cFrontEndManager.cpp: two
// words per pad, the pads' records side by side. The names are descriptive.

// which reel set a pad's machine spins and for which player (-1: the single player machine)
struct FeFruitReelChoice
{
	int m_reelSet;
	int m_player;
};

// a pad's reel: where it is and how fast it turns
struct FeFruitReelMotion
{
	float m_position;
	float m_speed;
};
