#pragma once
// Hand-written. The race events RaceHandler::RaceEventInterface hands the game types that are neither racer
// events (eRacerEvent.h) nor game-type hashes (GameEventTypeHashes.h): hashes, from the code that sends them.
// Known: the values and the senders. Guessed: the names (no strings found for them).
enum
{
	kRaceEvent_LapDone = 0x01CCDCF9,       // a racer finished a lap (CarRaceStats)
	kRaceEvent_BarrierShot = 0x4A13DADF,   // a phantom barrier was shot (AllStarsMechanic, PanzaEnemy, PursuitBarriers)
	kRaceEvent_BarrierHit = 0xBB43ED0E,    // a barrier trigger was hit (Racer, from the trigger)
	kRaceEvent_WeaponHit = 0x8CD52F25      // a weapon hit the racer (WeaponObject)
};
