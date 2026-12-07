#pragma once
// Hand-written. The bits of Racer::m_pendingEvents: the requests the racer handles on its update, and the
// racer events OnNetMessage_RacerEvent takes (it ORs the event in) and NetMessage_RacerEvent sends as an index
// (ConvertEventToIndex). The parameters stay int, as in the Wii U symbols (OnNetMessage_RacerEvent(int, int)).
// Known: the values (Racer::OnEvent, HandleTransformEvents, OnNetMessage_RacerEvent, BehaviourRespot,
// RacerLives, NetMessage_RacerEvent). Guessed: the names.
enum eRacerEvent
{
	eRacerEvent_TransformBoat = 0x1,
	eRacerEvent_TransformCar = 0x2,
	eRacerEvent_TransformPlane = 0x4,
	eRacerEvent_TransformAll = 0x7,
	eRacerEvent_Respot = 0x10,
	eRacerEvent_Ghost = 0x20,          // ghosted (immune, inventory reset)
	eRacerEvent_GhostHittable = 0x40,  // ghosted with a hit sphere
	eRacerEvent_Eliminated = 0x80,
	eRacerEvent_LoseLife = 0x100,
	eRacerEvent_GainLife = 0x200
};
