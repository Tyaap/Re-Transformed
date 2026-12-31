#pragma once
#include "AllStarMechanicTypes.h"

class ASMMechanic
{
public:
	// the faults: bit numbers of AllStarMechanicRacerFaults::m_given. Guessed: None (no fault / the selected one), All
	// (FixFault: every fault of the racer), AllRacers (FixDamage: every fault of every racer), kNumFaults.
	enum ASMFault
	{
		kFault_None = -1,
		kFault_Drift = 0,
		kFault_View = 1,
		kFault_Steering = 2,
		kFault_Weapons = 3,
		kFault_All = 4,
		kFault_AllRacers = 5,
		kNumFaults = 4
	};

	signed char GetMechanicRacerID(signed char index) { return m_order.m_racers[index]; }  // no PC copy (inlined)
	signed char GetMechanicRacerIndex() { return m_mechanicRacerIndex; }  // no PC copy (inlined)
	void FixFault(int racer, int fault);  // 0x007AB950
	void ResetAll();  // 0x007ABA30
	int AddDamage(int racer, bool force, unsigned int fault);  // 0x007ACB30

	signed char m_mechanicRacerIndex; // +0x0
	int m_selectedFault; // +0x4
	AllStarMechanicFaultOrder m_order; // +0x8
	AllStarMechanicRacerFaults m_racers[10]; // +0xC
};
