#pragma once
// Not from the original game: the ticks' time raced, until it makes whole seconds for the profile's total
// (cASNProfile::m_totalPlayTime, a float in the saved game). The original added each update's length to the total, which
// rounds it to the steps a float of that size can take: from some hours on the time raced counts too fast or too slow,
// and in the end not at all, the sooner the shorter the tick. Whole seconds are exact up to 2^24 of them, 194 days.

struct PlayTimeCounter
{
	float m_rest;  // the time not in the total yet, less than a second

	void Clear()
	{
		m_rest = 0.0f;
	}

	void Add(float& total, float dt)
	{
		m_rest += dt;
		if (m_rest >= 1.0f)
		{
			const float whole = static_cast<float>(static_cast<int>(m_rest));
			total += whole;
			m_rest -= whole;
		}
	}
};
