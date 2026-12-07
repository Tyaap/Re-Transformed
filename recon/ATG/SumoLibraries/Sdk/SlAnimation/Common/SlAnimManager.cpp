#include "SlMemory/Common/SlMemory.h"
#include "SlAnimation/Common/SlAnimAllocator.h"
#include "SlAnimEvaluateSumo.h"
#include "SlAnimManager.h"
#include "SlAnimRegistration.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlEngineInitParams.h"
#include <intrin.h>
#include <new>
#include <stdio.h>
#include <windows.h>
#include "SlFile/Common/SlHeapAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimManagerState.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimCompletion.h"
#include <stdlib.h>
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlCore.h"

class SlAnimBlendBranch;
class SlAnimBlendLeaf;
class SlSkeletonPose;

// The animation manager evaluates skeleton poses, on the calling thread or on up to two worker
// threads. A queued evaluation (a job of six words in the per-frame temporary heap) goes into a
// ring of slots (state word, job); the caller's completion word holds the slot and a tag so a
// waiter can find, claim and run a job that no worker has taken yet. A semaphore counted in
// software guards the ring; a gate bank wakes the workers and the frame sync. Three evaluators
// (0x0C bytes each) serve the immediate evaluations, one per caller, chosen from a free bit mask.
// The state's member names are descriptive guesses.

int SlAnimManager::ms_nMaxThreads = 2;                                  // 0x00B0AF1C

SlThread_Platform SlAnimManager::ms_tThread[2];                                          // 0x00BC4310 (two threads of 0x18 bytes)
SlAnimEvaluateSumo SlAnimManager::ms_Evaluator[3];                                 // 0x00BC4340 (three evaluators of 0x0C bytes)

SlAnimManager::State SlAnimManager::ms_State;                              // 0x00BC4368 the job queue

namespace
{
	// a ring slot's state: free, being retired, claimed by a waiter, or holding a tagged job (4 << n)
	const long kSlot_Free = 0;
	const long kSlot_Taken = 1;
	const long kSlot_Claimed = 2;
	const long kSlot_Queued = 3;
	// the sync state: inside a frame's sync, open for jobs, or closing
	const long kSync_Open = 1;
	const long kSync_Closing = 2;
	const unsigned int kCompletion_Done = 7;

	// the evaluation a job carries (the order the queue stores it in)
	struct Job
	{
		SlSkeletonPose* pose;
		SlAnimCompletion* completion;
		unsigned int count2;
		SlAnimBlendBranch* branch;
		unsigned int count;
		SlAnimBlendLeaf* leaf;
	};
}

// a ring slot: its state word (constructed 0, kSlot_Free) and the job it holds
struct SlAnimManager::State::Slot
{
	SlInterlockedS32 m_state;
	Job* m_pJob;
};

// The pose evaluated now, on this thread, with a free evaluator (waiting for one when every
// evaluator is in use).
void SlAnimManager::EvaluateImmediate(SlSkeletonPose* pose, unsigned int count, SlAnimBlendLeaf* leaf, unsigned int count2,
	SlAnimBlendBranch* branch, SlAnimCompletion* completion)
{
	int evaluator;
	unsigned int mask;
	do
	{
		mask = ms_State.m_freeEvaluators.Get();
		evaluator = SlHighestBit_Slow(mask);
		if (evaluator < 0)
		{
			break;
		}
	} while (static_cast<unsigned int>(ms_State.m_freeEvaluators.CompareExchange(~(1u << evaluator) & mask, mask)) != mask);
	while (evaluator < 0)
	{
		SlDebugPrintf(SlDebugLevel_Error, "EvaluateImmediate() failed - too many simultaneous evaluates without an anim queue");
		SwitchToThread();
		do
		{
			mask = ms_State.m_freeEvaluators.Get();
			evaluator = SlHighestBit_Slow(mask);
			if (evaluator < 0)
			{
				break;
			}
		} while (static_cast<unsigned int>(ms_State.m_freeEvaluators.CompareExchange(~(1u << evaluator) & mask, mask)) != mask);
	}
	ms_Evaluator[evaluator].Evaluate2(pose, count2, branch, count, leaf, completion);
	_InterlockedOr(&SlAnimManager::ms_State.m_freeEvaluators.m_value, 1 << evaluator);
}

// The frame's sync: every job of the frame finished, the temporary heap emptied, and the ring
// opened for the next frame's jobs.
void SlAnimManager::Sync()
{
	while (ms_State.m_busy.Get() > 0)
	{
		ms_State.m_gates.Wait(ms_nMaxThreads);
	}
	SlAnimAllocator::TempAllocReset();
	ms_State.m_busy.Increment();
	ms_State.m_syncState.Set(0);
	ms_State.m_semaphore.Signal();
}

// the next queued job, for a waiter that runs jobs while it waits (none when the ring is empty)
void* SlAnimManager::ExtractJob()
{
	for (;;)
	{
		long queued;
		long lower;
		do
		{
			queued = ms_State.m_jobsQueued.Get();
			lower = queued != 0 ? queued - 1 : 0;
		} while (queued != lower && ms_State.m_jobsQueued.CompareExchange(lower, queued) != queued);
		if (queued == 0)
		{
			return 0;
		}
		const long ringSize = ms_State.m_ringSize;
		long index;
		long step;
		do
		{
			index = ms_State.m_jobRead.Get();
			step = index + 1;
			if (step >= ringSize)
			{
				step -= ringSize;
			}
		} while (ms_State.m_jobRead.CompareExchange(step, index) != index);
		Job* job = ms_State.m_pRing[index].m_pJob;
		if (static_cast<unsigned long>(ms_State.m_pRing[index].m_state.Set(kSlot_Taken)) < kSlot_Queued)
		{
			job = 0;
		}
		// the taken slots behind the retire index freed
		for (;;)
		{
			const long retire = ms_State.m_jobRetire.Get();
			SlInterlockedS32& state = ms_State.m_pRing[retire].m_state;
			if (state.CompareExchange(kSlot_Free, kSlot_Taken) != kSlot_Taken)
			{
				break;
			}
			unsigned long next = retire + 1;
			if (next >= static_cast<unsigned long>(ms_State.m_ringSize))
			{
				next = 0;
			}
			if (ms_State.m_jobRetire.CompareExchange(next, retire) == retire)
			{
				ms_State.m_slotsFree.Increment();
			}
			else
			{
				state.CompareExchange(kSlot_Taken, kSlot_Free);
			}
		}
		if (job != 0)
		{
			return job;
		}
	}
}

// Until the evaluation is complete: without worker threads the caller just yields; with them,
// the job is claimed from its ring slot and run here if no worker took it yet, otherwise the
// caller runs other queued jobs (or yields) until it is.
void SlAnimManager::InternalWaitForComplete(SlAnimCompletion* completion)
{
	volatile long* const word = &completion->m_state;
	if (!ms_State.m_threaded)
	{
		if ((InterlockedExchangeAdd(word, 0) & kCompletion_Done) == 0)
		{
			do
			{
				SwitchToThread();
			} while ((InterlockedExchangeAdd(word, 0) & kCompletion_Done) == 0);
		}
		return;
	}
	const unsigned int value = InterlockedExchangeAdd(word, 0);
	const unsigned int index = (value >> 3) & ms_State.m_slotMask;
	const int shift = ms_State.m_tagShift;
	ms_State.m_semaphore.Wait();
	if ((InterlockedExchangeAdd(word, 0) & kCompletion_Done) != 0)
	{
		ms_State.m_semaphore.Signal();
		return;
	}
	const long tagged = static_cast<long>((value >> shift) * 4);
	SlAnimManager::State::Slot& slot = ms_State.m_pRing[index];
	Job* const job = slot.m_pJob;
	if (slot.m_state.CompareExchange(kSlot_Claimed, tagged) == tagged)
	{
		ms_State.m_semaphore.Signal();
		EvaluateImmediate(job->pose, job->count, job->leaf, job->count2, job->branch, job->completion);
		if (ms_State.m_busy.Decrement() == 0)
		{
			ms_State.m_gates.Signal(ms_nMaxThreads);
		}
		return;
	}
	ms_State.m_semaphore.Signal();
	while ((InterlockedExchangeAdd(word, 0) & kCompletion_Done) == 0)
	{
		Job* const other = static_cast<Job*>(ExtractJob());
		if (other == 0)
		{
			if ((InterlockedExchangeAdd(word, 0) & kCompletion_Done) != 0)
			{
				return;
			}
			SwitchToThread();
		}
		else
		{
			EvaluateImmediate(other->pose, other->count, other->leaf, other->count2, other->branch, other->completion);
			if (ms_State.m_busy.Decrement() == 0)
			{
				ms_State.m_gates.Signal(ms_nMaxThreads);
			}
		}
	}
}

// the state as it starts: no free evaluators, no ring, no semaphore and no gates (the members'
// own constructors)
SlAnimManager::State::State()
{
}

// The manager's end: any sync finished, the threads are told to exit and waited for; the ring, the
// evaluators (one per thread and the main thread's), the gates and the semaphore go.

void SlAnimManager::Shutdown()
{
	if (ms_State.m_syncState.CompareExchange(kSync_Closing, kSync_Open) == kSync_Open)
	{
		Sync();
	}
	ms_State.m_semaphore.Wait();
	ms_State.m_exiting = 1;
	ms_State.m_gates.SignalAll();
	ms_State.m_semaphore.Signal();
	for (int i = ms_nMaxThreads - 1; i >= 0; --i)
	{
		ms_tThread[i].Wait(-1);
	}
	if (ms_State.m_pRing != 0)
	{
		SlAnimAllocator::ms_tCpuAllocator.m_pFree(ms_State.m_pRing);
		ms_State.m_pRing = 0;
	}
	// The empty function called here is left out; its name is unknown.
	const int evaluators = ms_nMaxThreads + 1;
	for (int i = 0; i < evaluators; ++i)
	{
		ms_Evaluator[i].Shutdown();
	}
	ms_State.m_gates.Kill();
	ms_State.m_semaphore.Destroy();
	SlAnimAllocator::TempAllocShutdown();
}

// The frame's jobs end: the ring closes (syncing first if it was open), the frame's own busy
// count is dropped and the ring opens again; with auto sync the next frame's sync follows.
void SlAnimManager::EndSync()
{
	if (ms_State.m_syncState.CompareExchange(kSync_Closing, kSync_Open) == kSync_Open)
	{
		Sync();
	}
	ms_State.m_semaphore.Wait();
	if (ms_State.m_busy.Decrement() == 0)
	{
		ms_State.m_gates.Signal(ms_nMaxThreads);
	}
	ms_State.m_syncState.Set(kSync_Open);
	if (ms_State.m_autoSync)
	{
		Sync();
	}
}

// A worker thread: until the manager exits it waits on its gate for queued jobs and runs them
// with its own evaluator.
unsigned int SlAnimManager::AnimThread(void* thread)
{
	const int gate = static_cast<int>(static_cast<SlThread_Platform*>(thread) - ms_tThread);
	while (ms_State.m_exiting == 0)
	{
		// one job run, or one wait on the gate when nothing is queued (a woken worker counts the
		// queue down again before it touches the ring).
		for (;;)
		{
			long queued;
			long lower;
			do
			{
				queued = ms_State.m_jobsQueued.Get();
				lower = queued != 0 ? queued - 1 : 0;
			} while (queued != lower && ms_State.m_jobsQueued.CompareExchange(lower, queued) != queued);
			if (queued == 0)
			{
				ms_State.m_gates.Wait(gate);
				break;
			}
			const long ringSize = ms_State.m_ringSize;
			long index;
			long step;
			do
			{
				index = ms_State.m_jobRead.Get();
				step = index + 1;
				if (step >= ringSize)
				{
					step -= ringSize;
				}
			} while (ms_State.m_jobRead.CompareExchange(step, index) != index);
			Job* job = ms_State.m_pRing[index].m_pJob;
			if (static_cast<unsigned long>(ms_State.m_pRing[index].m_state.Set(kSlot_Taken)) < kSlot_Queued)
			{
				job = 0;
			}
			// the taken slots behind the retire index freed
			for (;;)
			{
				const long retire = ms_State.m_jobRetire.Get();
				SlInterlockedS32& state = ms_State.m_pRing[retire].m_state;
				if (state.CompareExchange(kSlot_Free, kSlot_Taken) != kSlot_Taken)
				{
					break;
				}
				unsigned long next = retire + 1;
				if (next >= static_cast<unsigned long>(ms_State.m_ringSize))
				{
					next = 0;
				}
				if (ms_State.m_jobRetire.CompareExchange(next, retire) == retire)
				{
					ms_State.m_slotsFree.Increment();
				}
				else
				{
					state.CompareExchange(kSlot_Taken, kSlot_Free);
				}
			}
			if (job != 0)
			{
				// evaluator 0 is the immediate one; worker `gate` owns the next
				ms_Evaluator[gate + 1].Evaluate2(job->pose, job->count2, job->branch, job->count, job->leaf, job->completion);
				if (ms_State.m_busy.Decrement() == 0)
				{
					ms_State.m_gates.Signal(ms_nMaxThreads);
				}
				break;
			}
		}
	}
	return 0;
}

// room for `count` jobs in the temporary heap (once any frame sync in progress is done)
void* SlAnimManager::AllocJobs(unsigned int count, unsigned int alignment)
{
	long state = ms_State.m_syncState.CompareExchange(kSync_Closing, kSync_Open);
	if (state == kSync_Open)
	{
		Sync();
	}
	else
	{
		while (state == kSync_Closing)
		{
			SwitchToThread();
			state = ms_State.m_syncState.Get();
		}
	}
	return SlAnimAllocator::TempAlloc(count * sizeof(Job), alignment);
}

// The pose evaluated by a worker thread: the job is queued in the next ring slot, the caller's
// completion word gets the slot and tag, and the workers are woken. Without workers, without a
// completion word, while exiting, or with the ring or heap full, it is evaluated now.
void SlAnimManager::Evaluate2(SlSkeletonPose* pose, unsigned int count, SlAnimBlendLeaf* leaf, unsigned int count2,
	SlAnimBlendBranch* branch, SlAnimCompletion* completion)
{
	volatile long* const word = &completion->m_state;
	if (ms_nMaxThreads == 0 || completion == 0 || ms_State.m_exiting != 0)
	{
		EvaluateImmediate(pose, count, leaf, count2, branch, completion);
		return;
	}
	InterlockedExchange(word, 0);
	if (ms_State.m_syncState.CompareExchange(kSync_Closing, kSync_Open) == kSync_Open)
	{
		Sync();
	}
	ms_State.m_semaphore.Wait();
	long queued;
	long lower;
	do
	{
		queued = ms_State.m_slotsFree.Get();
		lower = queued != 0 ? queued - 1 : 0;
	} while (queued != lower && ms_State.m_slotsFree.CompareExchange(lower, queued) != queued);
	if (queued == 0)
	{
		ms_State.m_semaphore.Signal();
		EvaluateImmediate(pose, count, leaf, count2, branch, completion);
		return;
	}
	Job* const job = static_cast<Job*>(AllocJobs(1, 0x10));
	if (job == 0)
	{
		ms_State.m_slotsFree.Increment();
		ms_State.m_semaphore.Signal();
		EvaluateImmediate(pose, count, leaf, count2, branch, completion);
		return;
	}
	ms_State.m_busy.Increment();
	job->pose = pose;
	job->completion = completion;
	job->count2 = count2;
	job->branch = branch;
	job->count = count;
	job->leaf = leaf;
	const long ringSize = ms_State.m_ringSize;
	long index;
	long step;
	do
	{
		index = ms_State.m_jobWrite.Get();
		step = index + 1;
		if (step >= ringSize)
		{
			step -= ringSize;
		}
	} while (ms_State.m_jobWrite.CompareExchange(step, index) != index);
	if (index == 0)
	{
		ms_State.m_tag += 2u << ms_State.m_tagShift;
	}
	InterlockedExchange(word, index * 8 | ms_State.m_tag);
	SlAnimManager::State::Slot& slot = ms_State.m_pRing[index];
	slot.m_pJob = job;
	slot.m_state.Set(static_cast<long>((ms_State.m_tag >> ms_State.m_tagShift) * 4));
	ms_State.m_jobsQueued.Increment();
	ms_State.m_semaphore.Signal();
	ms_State.m_gates.SignalMask((1u << ms_nMaxThreads) - 1);
}

// The manager set up from its parameters: the allocator functions, up to two worker threads, the
// temporary heap, the resource handlers, the ring (a power of two of slots, at least the job
// count asked for), the semaphore, the gates and an evaluator per thread plus one.
void SlAnimManager::Init(SlAnimManagerInitParams* params)
{
	const SlAllocator::HeapAllocator* const allocator = params->m_pAllocator;
	if (allocator != 0)
	{
		SlAnimAllocator::ms_tCpuAllocator = *allocator;
	}
	const int threads = params->m_threadCount;
	if (threads < 0)
	{
		ms_nMaxThreads = 0;
	}
	else
	{
		ms_nMaxThreads = threads <= 2 ? threads : 2;
	}
	SlAnimAllocator::TempAllocInit(params->m_tempAllocSize);
	SlAnimRegistration::Init();
	const unsigned int jobs = params->m_jobCount;
	int bits = 8;
	if (static_cast<int>(jobs) > 0)
	{
		bits = SlHighestBit_Slow(jobs);
		if (bits > 0 && (jobs & (1u << (bits - 1))) != 0)
		{
			++bits;
		}
	}
	const unsigned long size = 1u << bits;
	ms_State.m_jobWrite.Set(0);
	ms_State.m_jobRead.Set(0);
	ms_State.m_jobRetire.Set(0);
	ms_State.m_jobsQueued.Set(0);
	ms_State.m_slotsFree.Set(size);
	ms_State.m_slotMask = size - 1;
	ms_State.m_tagShift = bits + 3;
	ms_State.m_ringSize = size;
	ms_State.m_ringBits = bits;
	ms_State.m_busy.Set(1);
	ms_State.m_autoSync = params->m_noAutoSync == 0;
	ms_State.m_threaded = params->m_threaded != 0;
	ms_State.m_freeEvaluators.Set(1);
	ms_State.m_tag = 1u << ms_State.m_tagShift;
	ms_State.m_semaphore.Create(1, 1);
	ms_State.m_gates.Init(ms_nMaxThreads + 1);
	for (int i = 0; i < ms_nMaxThreads + 1; ++i)
	{
		ms_Evaluator[i].Init(params);
	}
	if (ms_nMaxThreads <= 0)
	{
		ms_State.m_ringSize = 0;
		ms_State.m_slotsFree.Set(0);
		ms_State.m_threaded = false;
		return;
	}
	// each slot constructed in place (the original tests every slot's address: 0x0057B9B0)
	SlAnimManager::State::Slot* const ring = static_cast<SlAnimManager::State::Slot*>(SlAnimAllocator::ms_tCpuAllocator.m_pAllocLow(size * 8, 0x10));
	if (ring != 0)
	{
		for (unsigned long i = 0; i < size; ++i)
		{
			new (&ring[i]) SlAnimManager::State::Slot;
		}
	}
	ms_State.m_pRing = ring;
	for (int i = 0; i < ms_nMaxThreads; ++i)
	{
		char name[0x20];
		sprintf_s(name, sizeof(name), "SlAnimManager#%d", i);
		SlThread_Platform* const thread = &SlAnimManager::ms_tThread[i];
		SlThreadCreationParams creation = { &SlAnimManager::AnimThread, thread, 0, name,
											  params->m_threadPriority,
											  params->m_threadAffinity };
		thread->m_pEntry = &SlAnimManager::AnimThread;
		thread->m_pData = thread;
		thread->Run(creation);
	}
}
