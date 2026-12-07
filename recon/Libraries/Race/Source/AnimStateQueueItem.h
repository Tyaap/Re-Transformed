#pragma once
// A requested animation state waiting in the Animator's queue (eight of them,
// 0xA0 bytes each): the state, the time it may still wait and a copy of the animation
// parameters it was requested with. Named from the original build (next to the Animator
// code). The destructor is declared (empty).
#include "RacerAnimParams.h"

class AnimationState;

class AnimStateQueueItem
{
public:
	AnimStateQueueItem();  // 0x007B06D0
	~AnimStateQueueItem() {}

	::AnimationState* m_state;      // +0x00
	float m_time;                   // +0x04, the time left before the request lapses
	RacerAnimParams m_params;     // +0x08
};
