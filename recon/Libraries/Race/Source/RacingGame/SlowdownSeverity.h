#pragma once
// Hand-written. A racer slowdown's severity (Types.h only forward declares the class): one 32-bit
// value, passed by value as a single dword (Racer::StartRacerSlowDown, RacerSlowdownService,
// the game types and weapons). The values the game uses: -1 none (no slowdown running), 0 light ... 2 heavy (the hit results'
// "SlowdownSeverity" setting).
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
