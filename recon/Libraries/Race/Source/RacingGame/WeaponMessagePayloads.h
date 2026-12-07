#pragma once
// Payloads of the weapon messages a computer racer's weapon behaviours send (Message::m_payload,
// recon/Libraries/Race/Source/RacingGame/AIWeaponsManager.cpp). Known: the offsets and what is stored. Assumed: the names.
class Racer;
class WeaponObject_Rocket;
class AIProfile_Abilities;

// message 0x2B to the shooter: the lock-on shown on the HUD (no target: the lock is cleared)
struct WeaponLockPayload
{
	Racer* m_pTarget;             // +0x18 of the message
	unsigned int m_aimStraight;     // +0x1C
	float m_aimOffset;              // +0x20
};

// message 0x2C to the target: a weapon is coming
struct IncomingWeaponPayload
{
	Racer* m_pShooter;            // +0x18 of the message
	WeaponObject_Rocket* m_pRocket;   // +0x1C the rocket (WeaponObject_Rocket::Init_Rocket; the AI sends none)
};

// message 0x2A from the race director to a racer: its catch-up speed limit and flags, and the
// abilities of its opponent profile
struct CatchupPayload
{
	float m_speedLimit;             // +0x18 of the message
	unsigned int m_flags;           // +0x1C
	const AIProfile_Abilities* m_pAbilities;  // +0x20
};

// message 0x2D to the race director: a racer was hit by a weapon (WeaponObject::ApplyFullWeaponEffect)
struct RacerHitPayload
{
	unsigned int m_severity;        // +0x18 of the message, the SlowdownSeverity
	Racer* m_pVictim;             // +0x1C
	Racer* m_pAttacker;           // +0x20 zero when no racer fired
};
