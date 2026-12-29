#pragma once
// The kind of object a NavObjectInfo describes (NavObjectInfo::Setup, m_type): NavRacingLineLocation indexes the
// cluster's m_typeMasks[16] by it to pick which trackers see the object; None (the tracker's default) is never seen.
// Racer: racers' and other racing line drivers' trackers (Racer, the hot lap spectre, DeRez / pursuit vehicles);
// CameoAttacker: CameoAttackerFollowTrack's routes; CarPod/BoatPod/PlanePod: WeaponPodNode by its waypoint's
// line flags (the drive modes that may pick it up); CarOnly/BoatOnly/PlaneOnly: no tracker is set up with them, the AI
// behaviours of the other two modes leave them out; Rejoin: the AI track behaviours' rejoin tracker (its type mask is the racer's own bit). Guessed:
// the names.
enum eNavObjectType
{
	eNavObjectType_None = -1,
	eNavObjectType_Racer = 0,
	eNavObjectType_CameoAttacker = 1,
	eNavObjectType_CarPod = 2,
	eNavObjectType_BoatPod = 3,
	eNavObjectType_PlanePod = 4,
	eNavObjectType_CarOnly = 5,
	eNavObjectType_BoatOnly = 6,
	eNavObjectType_PlaneOnly = 7,
	eNavObjectType_Rejoin = 15,
};
