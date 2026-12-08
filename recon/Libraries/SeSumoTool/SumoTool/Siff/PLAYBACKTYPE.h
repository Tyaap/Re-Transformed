#pragma once
// How a Sumo Tool (Siff) object animation moves between its key frames (CKeyFrameEntry::GetKeyFrameFromIndex reads it
// per object): linearly, or eased in and out along half a cosine wave. Guessed: the enumerator names.
enum PLAYBACKTYPE
{
	PLAYBACK_LINEAR = 0,
	PLAYBACK_SMOOTH = 1,
};
