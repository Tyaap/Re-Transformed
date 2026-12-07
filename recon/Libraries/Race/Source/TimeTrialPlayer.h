// A row of the time trial tables: who, where, how fast and on which character.
#pragma once
#include "SlCore/Common/SlStringT.h"
#include <float.h>

class TimeTrialPlayer
{
public:
	TimeTrialPlayer() : m_time(FLT_MAX)
	{
		m_name = "Unknown";
		m_position = -1;
		m_racer = 0xFFFFFFFF;
		m_valid = 0;
	}

	SlStringT<char> m_name;   // +0x0
	int m_position;             // +0x20 from 1; -1 for none
	float m_time;               // +0x24
	unsigned int m_racer;       // +0x28 the racer's hash; -1 for none
	int m_valid;                // +0x2C
};
