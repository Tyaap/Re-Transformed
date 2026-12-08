#pragma once
// Per-pad records of the front end manager's fruit machine (cFrontEndManager): two words per pad, the pads' records side by side.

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
