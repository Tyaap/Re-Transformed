#pragma once
// The arcade drifts' base: the extra rate, the stick rate, whether a player steers and why the last drift ended.
// Derived: CarArcadeDrift, SlAeroplaneDrift, BoatDrift. The constructor sets whether a player steers to 1 and why the
// drift ended to 0, then resets. Guessed: the names of those two fields (from their uses in Racer.cpp).
#include "SlArcadeDriftBase.h"
#include "SlMemory/Common/SlMemory.h"

class SlArcadeDriftBase
{
public:
	SlArcadeDriftBase()
	{
		m_playerControlled = 1;
		m_exitReason = 0;
		InternalReset();
	}

	virtual ~SlArcadeDriftBase();  // 0x004A5810 (+ the unwind copy 0x004A6080)
	virtual void Reset();  // 0x004A5200

	static float GetPowerToKeepDefaultTheSame(float start, float target, float time, float end);  // 0x004A5820

	// the two rates back to their start
	void InternalReset()
	{
		m_stickRate.Reset();
		m_extraRate.Reset();
	}

	SlArcadeDriftExtraRate m_extraRate; // +0x04
	SlArcadeDriftStickRate m_stickRate; // +0x08
	unsigned int m_playerControlled; // +0x2C
	unsigned int m_exitReason; // +0x30 SlArcadeDriftBase::eExitReason
};
