#pragma once

class SlXMLAttribute;

class WeaponHitResult
{
public:
	// m_slowdownSeverity: the SlowdownSeverity one up (the getters subtract 1; 0 = none). Guessed: the names.
	enum
	{
		kSlowdown_None = 0,
		kSlowdown_Light = 1,
		kSlowdown_Medium = 2,
		kSlowdown_Heavy = 3
	};

	WeaponHitResult() : m_slowdownSeverity(kSlowdown_None), m_numCoinsToDrop(0) {}
	void SerialiseSlowdownSeverity(SlXMLAttribute* attribute, const char* name, unsigned int flags);  // 0x007F3F60
	void SerialiseNumCoinsToDrop(SlXMLAttribute* attribute, const char* name, unsigned int flags);  // 0x007F3F80

	int m_slowdownSeverity; // +0x0
	unsigned int m_numCoinsToDrop; // +0x4
};
