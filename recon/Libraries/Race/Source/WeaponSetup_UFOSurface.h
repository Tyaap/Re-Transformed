#pragma once
// Hand-written: one surface's UFO setup (the console build's WeaponSetup_UFOSurface; its SerialiseHelper
// serialises the animation part, its base, among its own values): how long the UFO stays, its beam and
// its victims.
#include "WeaponSetup_UFOAnim.h"

class WeaponSetup_UFOSurface : public WeaponSetup_UFOAnim
{
public:
	// the abduction defaults, after the animation part's constructor
	WeaponSetup_UFOSurface()
		: m_life(10.0f), m_radius(2.0f), m_targetRange(200.0f), m_beamDelay(1.0f), m_beamTime(1.0f), m_maxVictims(3)
	{
		m_hitShares[0] = 100;
		m_hitShares[1] = 66;
		m_hitShares[2] = 33;
	}

	float m_life;                   // +0x3C
	float m_radius;                 // +0x40
	float m_targetRange;            // +0x44
	float m_beamDelay;              // +0x48
	float m_beamTime;               // +0x4C
	unsigned int m_maxVictims;      // +0x50
	unsigned int m_hitShares[3];    // +0x54 the share of a hit at each level
};
