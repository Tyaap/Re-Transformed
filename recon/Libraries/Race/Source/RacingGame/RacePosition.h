#pragma once

// a place in the race: the racer and what the places are sorted by (a distance or a score; the time
// trial's is whole)
class RacePosition
{
public:
	int m_racer;  // +0x0
	union
	{
		float m_key;              // +0x4
		unsigned int m_keyWhole;  // +0x4
	};
};
