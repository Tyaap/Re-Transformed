#pragma once

struct WaveCar
{
	int m_row;
	int m_lane;         // 0..9 across the track
	int m_extra;
	int m_type;         // 1 weaver, 2 blocker
	int m_link;         // cars with the same link (> 2) are partners
};
