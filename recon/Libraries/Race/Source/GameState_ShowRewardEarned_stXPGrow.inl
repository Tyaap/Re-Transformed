// One XP award shown on a player's bar (the original's symbols: GameState_ShowRewardEarned::stXPGrow, queued by
// StaticQueue<stXPGrow, 32>): the goal string (and its argument), the XP target, the XP counted so far,
// a timer and how long the item shows, whether it counts XP up, and a text prefix for the target.
// Not verified against the running game. Member names are descriptive.
class stXPGrow
{
public:
	stXPGrow()
		: m_uGoalString(0), m_uArgument(0), m_uTarget(0xFFFFFFFF), m_fCounted(0.0f), m_fTimer(0.0f), m_fDuration(0.0f),
		m_bCounts(1)
	{
		strcpy_s(m_szPrefix, sizeof(m_szPrefix), "");
	}

	// the word StaticQueue<stXPGrow, 32> fills its items with when it clears them (0x0081F510)
	friend int StaticQueueFill(const stXPGrow& empty)
	{
		return static_cast<int>(empty.m_uTarget);
	}

	unsigned int m_uGoalString;  // +0x00 string id
	unsigned int m_uArgument;    // +0x04 the goal string's argument (0: none)
	unsigned int m_uTarget;      // +0x08 XP
	float m_fCounted;            // +0x0C XP counted so far
	float m_fTimer;              // +0x10
	float m_fDuration;           // +0x14
	int m_bCounts;               // +0x18 counts XP up (else shows for its duration)
	char m_szPrefix[0x10];       // +0x1C
};
