// The decompression threads' batch queue: a list under one lock (ms_BatchMutex) from the first batch to the last (a batch's
// previous and next pointers and a queued flag). Adding a batch takes a reference and wakes the sleeping threads (the wake
// mask on the gate bank). Cancelling a queued batch (with threads running and the flag at 1) marks it cancelled and tells it
// so (Batch_Cancelling, with the lock); a batch nobody is working on leaves the queue at once and is told it was removed
// (Batch_RemovedFromQueue); one in use wakes its thread instead.
#include "ATG/SumoLibraries/Sdk/SlDecompress/Common/SlDecompBatchClasses.h"
#include "SlDecompress.h"
#include "SlCore/PcDx9/SlThreadGateBank_Platform.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include <windows.h>

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlDecompressAllocator.h"
SlThread_Platform SlDecompress::ms_Threads[2];                            // 0x00EBEE38 (descriptive name; only constructed)
SlDecompBatch_Base* SlDecompress::ms_pFirstBatch;                 // 0x00E9A450
SlDecompBatch_Base* SlDecompress::ms_pLastBatch;                  // 0x00E9A454
unsigned int SlDecompress::ms_uiWakeyMask;                                  // 0x00E9A458
SlThreadGateBank_Platform SlDecompress::ms_ThreadGates;                   // 0x00EBEE68
SlMutex SlDecompress::ms_BatchMutex;                              // 0x00EBEE70
int SlDecompress::ms_nInitialised;                                          // 0x00E9A460

void SlDecompress::AddBatch(SlDecompBatch_Base* batch)
{
	ms_BatchMutex.Lock();
	unsigned int wake = 0;
	if (batch->m_queued == 0)
	{
		InterlockedIncrement(&batch->m_refCount);
		batch->m_pNext = ms_pLastBatch;
		batch->m_pPrevious = 0;
		if (ms_pLastBatch != 0)
		{
			ms_pLastBatch->m_pPrevious = batch;
		}
		else
		{
			ms_pFirstBatch = batch;
		}
		ms_pLastBatch = batch;
		batch->m_queued = 1;
		wake = ms_uiWakeyMask;
	}
	ms_BatchMutex.Unlock();
	if (wake != 0)
	{
		ms_ThreadGates.SignalMask(wake);
	}
}

void SlDecompress::CancelBatch(SlDecompBatch_Base* batch)
{
	if (batch == 0)
	{
		return;
	}
	InterlockedIncrement(&batch->m_refCount);
	if (batch->m_cancelled == 0)
	{
		if (ms_nInitialised == 1)
		{
			bool removed = false;
			ms_BatchMutex.Lock();
			if (batch->m_queued != 0)
			{
				batch->m_cancelResult = 0;
				batch->m_cancelled = 1;
				batch->Batch_Cancelling(&SlDecompress::ms_BatchMutex);
			}
			if (batch->m_queued != 0)
			{
				if (InterlockedExchangeAdd(&batch->m_workers, 0) == 0)
				{
					SlDecompBatch_Base* const next = batch->m_pNext;
					SlDecompBatch_Base* const previous = batch->m_pPrevious;
					if (next != 0)
					{
						next->m_pPrevious = previous;
					}
					else
					{
						ms_pFirstBatch = previous;
					}
					if (previous != 0)
					{
						previous->m_pNext = next;
					}
					else
					{
						ms_pLastBatch = next;
					}
					batch->m_pNext = 0;
					batch->m_pPrevious = 0;
					batch->m_removed = 1;
					batch->m_queued = 0;
					batch->Release();
					removed = true;
				}
				else
				{
					WakeSleepingThreads(batch);
				}
			}
			ms_BatchMutex.Unlock();
			if (removed)
			{
				batch->Batch_RemovedFromQueue(0);
			}
		}
		else
		{
			batch->m_cancelResult = 0;
			batch->m_cancelled = 1;
		}
	}
	batch->Release();
}
