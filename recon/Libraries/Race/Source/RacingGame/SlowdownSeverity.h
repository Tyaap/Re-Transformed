#pragma once
// A racer slowdown's severity: one 32-bit value, passed by value (Racer::StartRacerSlowDown,
// RacerSlowdownService, the game types and weapons). The values the game uses: -1 none (no slowdown
// running), 0 light, 1 medium, 2 heavy (the hit results' "SlowdownSeverity" setting).
class SlowdownSeverity
{
public:
	// Guessed: the names.
	enum
	{
		kSeverity_None = -1,
		kSeverity_Light = 0,
		kSeverity_Medium = 1,
		kSeverity_Heavy = 2
	};

	int m_value;
};
