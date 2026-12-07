#pragma once
// Hand-written. What gave a racer a boost (BoostService::RequestBoost): the type picks its
// BoostSystemSetup "Types" entry (GetDefaultLevel / GetTimeOverride / GetUseCameraEffects
// switch on it: StartLine, Drift, PickUp, Pad, AirRing, Stunt, BoatGate, Transform, TntBlast,
// NightsRing for 0-9).
// Known: the values (the XML type names). Assumed: the enumerator names.
enum BoostType
{
	BoostType_StartLine = 0,
	BoostType_Drift = 1,
	BoostType_PickUp = 2,
	BoostType_Pad = 3,
	BoostType_AirRing = 4,
	BoostType_Stunt = 5,
	BoostType_BoatGate = 6,
	BoostType_Transform = 7,
	BoostType_TntBlast = 8,
	BoostType_NightsRing = 9,
};
