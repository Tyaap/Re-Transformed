#pragma once
// Hand-written. The pursuit boss attacks with a slowdown level (the original's RoundInfo::pursuitAttacks,
// Race_GameTypePursuit::GetWeaponSlowdownLevel's argument): the index of the levels read from the XML values
// Slowdown_Mine, Slowdown_Barrier and Slowdown_Impulse (Race_GameType_Pursuit.cpp; the sweeper passes Impulse). The pursuit
// game type switches RegisterWeaponShot / Hit on them too. The enumerator names follow those values; the original names are unknown.
namespace RoundInfo
{
	enum pursuitAttacks
	{
		pursuitAttack_Mine = 0,
		pursuitAttack_Barrier = 1,
		pursuitAttack_Impulse = 2,
		pursuitAttack_Tank = 6,  // Guessed: the tank shot / hit case of RegisterWeaponShot / Hit
	};
}
