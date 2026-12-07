// the blast effect's parameters, copied from the blast weapon when it hits (WeaponEffect_Blast +0x10C)
#pragma once

struct BlastParameters
{
	float m_timeRemaining;      // +0x00
	unsigned int m_allStar;     // +0x04
	float m_radiusMin;          // +0x08
	float m_radiusMax;          // +0x0C
	float m_strengthMin;        // +0x10
	float m_strengthMax;        // +0x14
};
