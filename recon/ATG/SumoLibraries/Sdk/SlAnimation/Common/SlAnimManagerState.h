#pragma once
// Hand-written. SlAnimManager::State (PC SlAnimManager::ms_State): the animation manager's job queue -
// which evaluators are free, the ring of queued jobs with its read / write / retire indices, the light
// semaphore that guards it, the frame's sync state and the evaluator threads' gates.
// Known: the layout (SlAnimManager.cpp's uses), the constructor (InterlockedExchange 0 on the first
// two words, the semaphore's count and handle -1, the rest in order, then the gate bank's two words: the
// members' own constructors in declaration order) and the destructor (the gate bank killed when it has
// gates, then the semaphore closed).
// Assumed: the member names; that the exiting flag (nothing constructs it) belongs to the state.
// Not verified against the running game.
#include "SlAnimation/Common/SlAnimManager.h"
#include "SlCore/PcDx9/SlThreadGateBank_Platform.h"
#include "SlParticle/Common/SlInterlockedS32.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"

struct SlAnimManager::State
{
	State();

	struct Slot;

	SlInterlockedS32 m_freeEvaluators;    // +0x00 a bit per evaluator not working on a job
	SlInterlockedS32 m_jobWrite;          // +0x04 the next ring slot a job is queued in
	SlSemaphoreSlow m_semaphore;          // +0x08 taken while the queue is changed
	Slot* m_pRing;                          // +0x14 the job ring (8-byte slots: state, job)
	long m_ringSize;                        // +0x18 slots in the ring
	int m_ringBits;                         // +0x1C
	int m_tagShift;                         // +0x20
	unsigned int m_slotMask;                // +0x24
	unsigned int m_tag;                     // +0x28 the tag of this frame's jobs
	SlInterlockedS32 m_jobRead;           // +0x2C the next ring slot a job is taken from
	SlInterlockedS32 m_jobRetire;         // +0x30 the next ring slot retired
	SlInterlockedS32 m_jobsQueued;        // +0x34
	SlInterlockedS32 m_slotsFree;         // +0x38
	SlInterlockedS32 m_busy;              // +0x3C jobs (and the frame itself) not finished
	SlInterlockedS32 m_syncState;         // +0x40 0 in a sync, 1 open for jobs, 2 closing
	bool m_autoSync;                        // +0x44 the next frame's sync follows the end of one
	bool m_threaded;                        // +0x45
	char m_pad46[0x2];                      // (the generated gate bank header is packed: aligned by hand)
	SlThreadGateBank_Platform m_gates;   // +0x48 a gate per evaluator thread (and one more)
	int m_exiting;                          // +0x50 set by Shutdown: no more jobs
};
