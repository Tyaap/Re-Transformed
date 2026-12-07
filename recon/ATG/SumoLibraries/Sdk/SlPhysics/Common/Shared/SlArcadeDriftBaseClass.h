#pragma once
// Hand-written. The arcade drifts' base (the original's SlArcadeDriftBase, SlArcadeDriftBase.cpp): the
// extra rate, the stick rate, whether a player steers and why the last
// drift ended. Derived (base rows): CarArcadeDrift, SlAeroplaneDrift
// , BoatDrift.
// Known: the scalar deleting destructor (shared by the derived classes, whose destructors are empty)
// and Reset; the base destructor only puts the vtable back. The constructor builds the two rates,
// sets whether a player steers to 1 and why the drift ended to 0, and resets.
// Guessed: the names of those two fields (from their uses in Racer.cpp). Not verified against the
// running game.
#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"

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

	virtual ~SlArcadeDriftBase();           // 0x004A5810 (+ the unwind copy 0x004A6080)
	virtual void Reset();                   // 0x004A5200

	static float GetPowerToKeepDefaultTheSame(float, float, float, float);  // 0x004A5820

	// the two rates back to their start
	void InternalReset()
	{
		m_stickRate.Reset();
		m_extraRate.Reset();
	}

	SlArcadeDriftExtraRate m_extraRate;   // +0x04
	SlArcadeDriftStickRate m_stickRate;   // +0x08
	unsigned int m_playerControlled;        // +0x2C
	unsigned int m_exitReason;              // +0x30 SlArcadeDriftBase::eExitReason
};
