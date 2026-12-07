#pragma once
// Hand-written.

// the item allocation overrides (WeaponPodManager::m_Setup, 0xC
// bytes), read from the weapon pod manager XML (SerialiseSetup). Not verified against the running game.
struct WeaponPodManagerSetup
{
	float m_swarmTimeTo100PerCentProb;       // +0x00 "SwarmTimeTo100PerCentProb"
	float m_aiAwardAllStarProbMod;           // +0x04 "AIAwardAllStarProbMod"
	float m_awardAllStarCooldownTime;        // +0x08 "AwardAllStarCooldownTime"
};
