#pragma once
// Hand-written. Who caused a racer slowdown (SlowdownOriginator: Racer::StartRacerSlowDown,
// RacerSlowdownService::ActivateSlowdown, WeaponEffect_Base::SetSlowdownSeverity). The hit weapon passes 0 without an
// attacker, 1 for an AI or remote AI attacker and 2 for any other (a human) (WeaponObject); collisions, stunts and the
// game types pass 0. A non-zero originator makes the racer immune to further hits for the setup's ImmunityDuration, the
// human one when it is 2.
// The enumerator names follow those uses; the original names are unknown.
enum SlowdownOriginator
{
	SlowdownOriginator_None = 0,
	SlowdownOriginator_AI = 1,
	SlowdownOriginator_Human = 2,
};
