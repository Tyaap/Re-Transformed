#pragma once
// Hand-written. The event game-type hashes (the game type of an event; GetEventType maps each to its flag
// bit): each HASH_<name> = SumoHash("<name>"). Names: exe strings and the
// Race_GameType* class names; HotLapWT is the World Tour hot lap. Enumerators like the other HASH_ tables;
// the enum's own name is not known.
//
// Known: names, values. Assumed: enumerators of one enum.
enum
{
	HASH_AllStarsMechanic = 0x3090325A,
	HASH_Barriers = 0x1BA42A41,
	HASH_BattleArena = 0x447473BC,
	HASH_BattleRace = 0xE64B5DD8,
	HASH_BillyHatcher = 0x6C185712,
	HASH_BoostChallenge = 0x3CBA89B4,
	HASH_BoostRace = 0x61FF5D42,
	HASH_CaptureTheChao = 0xCCB41574,
	HASH_CheckpointChallenge = 0xD7C48066,
	HASH_CrazyConga = 0xBADAB159,
	HASH_DeRez = 0x6D9C13C2,
	HASH_Destruction = 0xD552E743,
	HASH_DriftChallenge = 0xB06F818B,
	HASH_GoldenAxe = 0xC80941F4,
	HASH_GrandPrixRace = 0x091F29F4,
	HASH_HotLap = 0x79E12D5C,
	HASH_HotLapWT = 0x77E95ADC,
	HASH_ItemCollect = 0x450FB4C7,
	HASH_JetSetTag = 0xC9AD6D26,
	HASH_Knockout = 0x83B1D3FB,
	HASH_Overtake = 0x9FBFB99B,
	HASH_OvertakeDestruction = 0xCAC26A98,
	HASH_Panza = 0x3F18B72B,
	HASH_Pursuit = 0xBC7C19CF,
	HASH_Race = 0x4AFC561D,
	HASH_RingRace = 0xAD538D8D,
	HASH_Shinobi = 0xA10A2D77,
	HASH_SingleRace = 0x5508FFC7,
	HASH_SingleRaceNoIntro = 0xE74AB3FF,
	HASH_SkiesOfArcadia = 0xF4BC22AC,
	HASH_Swag = 0x74E09814,
	HASH_TargetSmash = 0xC17A3014,
	HASH_Tilt = 0x85D3BBB9,
	HASH_TimeTrial = 0x34E63ED5,
	HASH_Versus = 0xEC587062,
	HASH_WiiUPursuit = 0xE71B222F,
};
