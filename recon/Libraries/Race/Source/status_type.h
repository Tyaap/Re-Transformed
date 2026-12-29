#pragma once

// A racer status (StatusController::SetStatus / ClearStatus / GetTimeLeft; a set of bits). The weapon bits are named by
// the weapon effect WeaponObject::GetWeaponEffectHash returns for them (the Hash of "EFFECT_<name>", reversed;
// GenHashTable_ServiceHashes.h). 0x20, 0x10000000 and 0x80000000 have no name yet; 0x4000, 0x8000000, 0x20000000
// and 0x40000000 are Guessed: (from their users). Guessed: the other names (from their users).
enum status_type
{
	status_None = 0x00000000,
	status_Incoming = 0x00000001,  // WeaponObject_Rocket: on its target while the rocket homes in
	status_1stPlaceAttack = 0x00000002,  // weapon effect EFFECT_1STPLACEATTACK
	status_WavePush = 0x00000004,  // weapon effect EFFECT_WAVEPUSH
	status_Shield = 0x00000008,  // WeaponObject_Shield clears it
	status_AllStar = 0x00000040,  // RacerAllStarPower: while the all star power runs
	status_SpinOut = 0x00000080,
	status_WeaponBoost = 0x00000100,  // WeaponObject_Boost
	status_Targeted = 0x00000200,  // TargetingSystem
	status_IceCannon = 0x00000400,
	status_Stun = 0x00000800,
	status_Explosion = 0x00001000,
	status_HomingMissile = 0x00002000,
	status_AutoPilot = 0x00004000,  // Guessed: Racer: while the AI drives a finished human racer (no HUD, no inventory)
	status_UFO = 0x00008000,
	status_Blast = 0x00010000,
	status_ChargeLaser = 0x00020000,  // weapon effect EFFECT_CHARGELASER
	status_Warp = 0x00040000,
	status_Flippy = 0x00100000,
	status_Squash = 0x00200000,
	status_SlowdownShunt = 0x00400000,
	status_Immune = 0x01000000,  // RacerLives: for the life loss time after losing a life
	status_Ghost = 0x02000000,  // the game modes' ghosted racers
	status_Eliminated = 0x04000000,  // the game modes' eliminated racers
	status_GameModeFlag = 0x08000000,  // Guessed: the mode's own state (Battle / Versus frozen, CaptureChao carrier, Shinobi bomb)
	status_RecentlyHit = 0x20000000,  // Guessed: ScoringMoveService, for 1 s after a hit; Race_GameTypeBase marks them
	status_NoFlash = 0x40000000,  // Guessed: Racer: no blink while immune
	status_WeaponEffects = status_1stPlaceAttack | status_WavePush | status_SpinOut | status_IceCannon | status_Stun | status_Explosion | status_HomingMissile
		| status_UFO | status_Blast | status_ChargeLaser | status_Flippy | status_Squash | status_SlowdownShunt,  // Guessed: a weapon's hit being shown
};
