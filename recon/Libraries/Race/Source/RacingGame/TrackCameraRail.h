#pragma once
// Hand-written: a camera rail of the track (Track::InitCameraRails; 8 bytes each in the track, counted; the original's
// Track::GetNearCameraRail(float, int) looks a track distance up in them): the track distances of a rail start marker (type 0x2E)
// and of its end marker (type 0x2F). Assumed: the struct and member names.
struct TrackCameraRail
{
	float m_startDistance;                  // +0x0
	float m_endDistance;                    // +0x4
};
