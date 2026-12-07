#pragma once
// Hand-written. How a Sumo Tool (Siff) object animation moves between its key frames
// (CKeyFrameEntry::GetKeyFrameFromIndex reads it per object): linearly, or eased in and out
// along half a cosine wave.
// Known: the values (only 1 eases; every caller but SecondaryScreenManager plays linearly).
// Assumed: the enumerator names.
enum PLAYBACKTYPE
{
	PLAYBACK_LINEAR = 0,
	PLAYBACK_SMOOTH = 1,
};
