#pragma once
// Hand-written. The word an animation evaluation reports through: bits 0-2 its state (any set: the
// evaluation is done, InternalWaitForComplete returns), the rest the job's ring slot and tag. It is
// embedded where a pose is evaluated into (SeInstanceAnimatorNode +0x174) and set atomically.
//
// Known: the size and the atomic accesses (SlAnimManager::InternalWaitForComplete, the evaluation's
// completion, the animator's constructor). Assumed: the names. Not verified against the running game.
#include "SlRender/Common/SlInterlocked.h"

class SlAnimCompletion
{
public:
	volatile long m_state;      // +0x00

	// whether the evaluation that reports here is done
	bool IsDone() { return (InterlockedExchangeAdd(&m_state, 0) & 7) != 0; }
};
