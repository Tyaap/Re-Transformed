#pragma once
// Hand-written. The kind of object a NavObjectInfo describes (NavObjectInfo::Setup, m_type):
// NavRacingLineLocation indexes the cluster's m_typeMasks[16] by it to pick which trackers see the object;
// None (the tracker's default) is never seen. Racer: racers' and other racing line drivers' trackers
// (Racer, the hot lap spectre, DeRez / pursuit vehicles); CameoAttacker: CameoAttackerFollowTrack's
// routes; Pod/TunnelPod/RoadPod: WeaponPodNode by its waypoint's road / tunnel line flags; Rejoin: the AI
// track behaviours' rejoin tracker (its type mask is the racer's own bit).
// Known: the values and who sets them. Assumed: the names.
enum eNavObjectType
{
	eNavObjectType_None = -1,
	eNavObjectType_Racer = 0,
	eNavObjectType_CameoAttacker = 1,
	eNavObjectType_Pod = 2,
	eNavObjectType_TunnelPod = 3,
	eNavObjectType_RoadPod = 4,
	eNavObjectType_Rejoin = 15,
};
