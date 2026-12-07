#include "ATG/SumoLibraries/Sdk/SlDecompress/Common/SlDecompBatchClasses.h"
#include "SlDecompBufferSet.h"
#include "SlDecompress.h"
#include "SlDecompressStream.h"
#include "SlDemux.h"

#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <windows.h>

extern "C" long __cdecl _InterlockedOr(long volatile* destination, long value);
#pragma intrinsic(_InterlockedOr)

#include "SlDecompressAllocator.h"
#include "SlCore/PcDx9/SlThreadGateBank_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kFlag_ReadDone = 1,
		kFlag_Dequeued = 2,
		kFlag_DemuxDone = 4,
		kFlag_Cleanup = 8,
		kFlag_Ended = 0x10,
		kFlag_Finished = 0x20
	};

	const int kDemuxState_Closed = 2;
}

// Construction and destruction.
SlDecompBatch_MuxFile::SlDecompBatch_MuxFile()
{
	InterlockedExchange(&m_result, 0);
	InterlockedExchange(&m_decompError, 0);
	InterlockedExchange(&m_streamError, 0);
	InterlockedExchange(&m_blocksWaiting, 0);
	InterlockedExchange(&m_flags, 0);
	m_pStream = 0;
	m_pDemux = 0;
	m_pBufferSet = 0;
	m_ringSize = 4;
	m_ringWrite = 0;
	m_pCompletion = 0;
	m_unknown7C = 0;
	m_pWaitGate = 0;
	m_nextBlock = 0;
	InterlockedExchange(&m_blocksWaiting, 0);
	m_busyDecompressors = 0;
	m_reading = 0;
	m_installCallback = true;
	m_performInstall = false;
	m_started = false;
	m_device = SlFileDevice_Disk;
	m_priority = 2;
}

SlDecompBatch_MuxFile::~SlDecompBatch_MuxFile()
{
	SlDecompressStream* const stream = m_pStream;
	if (stream != 0)
	{
		stream->Release();
	}
	delete m_pDemux;
	SlDecompBufferSet* const set = m_pBufferSet;
	if (set != 0)
	{
		m_pBufferSet = 0;
		set->Release();
	}
}

// Waiting for the batch: with no thread to wait on yet, a gate (an 8-byte event) is made and the
// caller blocks on it until the batch has both finished bits (0x3F) set, then the gate goes. A
// second waiter only polls every 100 ms.
void SlDecompBatch_MuxFile_DeleteGate(SlThreadGateSlow* gate)
{
	gate->~SlThreadGateSlow();
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(gate, 0);
}

void SlDecompBatch_MuxFile::Wait()
{
	if ((InterlockedExchangeAdd(&m_flags, 0) & 0x1F) == 0x1F)
	{
		return;
	}
	if (m_pWaitGate != 0)
	{
		while ((InterlockedExchangeAdd(&m_flags, 0) & 0x1F) != 0x1F)
		{
			Sleep(100);
		}
		return;
	}
	SlThreadGateSlow* const gate = new SlThreadGateSlow();
	InterlockedExchange(&gate->m_state, kGate_Shut);
	if (gate->m_event == INVALID_HANDLE_VALUE)
	{
		gate->m_event = CreateEventW(0, FALSE, FALSE, 0);
	}
	m_pWaitGate = gate;
	while ((InterlockedExchangeAdd(&m_flags, 0) & 0x3F) != 0x3F)
	{
		long expected;
		if (InterlockedExchange(&gate->m_state, kGate_Waiting) == kGate_Shut)
		{
			if (WaitForSingleObject(gate->m_event, INFINITE) != WAIT_OBJECT_0
				|| InterlockedCompareExchange(&gate->m_state, kGate_Shut, kGate_Signalled) == kGate_Signalled
				|| WaitForSingleObject(gate->m_event, INFINITE) != WAIT_OBJECT_0)
			{
				continue;
			}
			expected = kGate_Signalled;
		}
		else
		{
			expected = kGate_Waiting;
		}
		InterlockedCompareExchange(&gate->m_state, kGate_Shut, expected);
	}
	m_pWaitGate = 0;
	if (gate->m_event != INVALID_HANDLE_VALUE)
	{
		CloseHandle(gate->m_event);
		gate->m_event = INVALID_HANDLE_VALUE;
	}
	if (gate != 0)
	{
		SlDecompBatch_MuxFile_DeleteGate(gate);
	}
}

// Starting: the buffer set to fill is kept (counted), the results cleared, the file named. Started
// straight away (immediately) the batch opens its stream now and is queued only if that worked;
// otherwise it is queued and opens when a thread first warms it up (Batch_WarmUpInput).
int SlDecompBatch_MuxFile::Start(bool immediately, SlDecompBufferSet* set, const SlStringT<char>& name, bool performInstall, SlFileDevice device, unsigned int priority)
{
	m_pBufferSet = set;
	InterlockedIncrement(&set->m_refCount);
	InterlockedExchange(&m_result, 0);
	InterlockedExchange(&m_decompError, 0);
	InterlockedExchange(&m_streamError, 0);
	m_started = immediately;
	SlStringT<char>& ownName = m_name;
	if (&ownName != &name)
	{
		SlStringT<char>::IntAssign(ownName, name.m_pData, name.m_uLength);
	}
	m_performInstall = performInstall;
	m_device = device;
	m_priority = priority;
	if (immediately)
	{
		const int error = InternalStart(3);
		if (error == 0)
		{
			SlDecompress::AddBatch(this);
		}
		return error;
	}
	SlDecompress::AddBatch(this);
	return 0;
}

int SlDecompBatch_MuxFile::Batch_WarmUpInput(SlMutex* mutex)
{
	if (m_started)
	{
		return 0;
	}
	m_started = true;
	mutex->Unlock();
	const int error = InternalStart(1);
	mutex->Lock();
	return error;
}

// the demux (cleaned and reset onto the buffer set) and the stream are made and the file opened
// with them; when that fails the error is kept and the event runs with the given bits
int SlDecompBatch_MuxFile::InternalStart(int bits)
{
	// the demux: constructed and reset onto the buffer set (both inlined on the PC)
	m_pDemux = new SlDemux();
	m_pDemux->Reset(m_pBufferSet, m_performInstall, m_ringSize);

	void* const streamMemory = g_SlDecompressAllocator.m_pAllocHigh(0x38, 4);
	m_pStream = new (streamMemory) SlDecompressStream();
	m_pStream->m_pClient = this;
	m_pStream->m_maxBlocks = m_ringSize;
	m_pStream->AddRef();
	const int error = m_pStream->OpenAndBegin(m_name, m_device, m_priority);
	if (error == 0)
	{
		return 0;
	}
	InterlockedCompareExchange(&m_streamError, error, 0);
	InterlockedExchange(&m_result, 5);
	m_pStream->Release();
	InterlockedIncrement(&m_refCount);
	Event(static_cast<unsigned int>(bits));
	Release();
	return error;
}

// The state machine: the first time a bit is set, the batch reacts to the new combination of the
// reading (1) and dequeued (2) bits: dequeued only, the stream is cancelled (or, without a stream,
// the reading side is marked done); both, the demux side finishes once (4) and, when everything up to
// End (0xF) is in, End runs once (0x10). Cleanup (8) drops the extra reference it took.
void SlDecompBatch_MuxFile::Event(unsigned int bit)
{
	const unsigned int old = static_cast<unsigned int>(_InterlockedOr(&m_flags, static_cast<long>(bit)));
	if ((bit & old) != 0)
	{
		return;
	}
	InterlockedIncrement(&m_refCount);
	if (bit == kFlag_Cleanup && InterlockedDecrement(&m_refCount) == 0)
	{
		this->~SlDecompBatch_MuxFile();
		g_SlDecompressAllocator.m_pFree(this);
	}
	const unsigned int combined = (old | bit) & (kFlag_ReadDone | kFlag_Dequeued);
	if (combined == kFlag_Dequeued)
	{
		if (m_pStream == 0)
		{
			Event(kFlag_ReadDone);
		}
		else
		{
			m_pStream->Cancel();
		}
	}
	else if (combined == (kFlag_ReadDone | kFlag_Dequeued))
	{
		if ((static_cast<unsigned int>(_InterlockedOr(&m_flags, static_cast<long>(kFlag_DemuxDone))) & kFlag_DemuxDone) == 0)
		{
			InstallProcessCompleted(this);
		}
		else if (InterlockedExchangeAdd(&m_flags, 0) == (kFlag_ReadDone | kFlag_Dequeued | kFlag_DemuxDone | kFlag_Cleanup))
		{
			if ((static_cast<unsigned int>(_InterlockedOr(&m_flags, static_cast<long>(kFlag_Ended))) & kFlag_Ended) == 0)
			{
				End();
			}
		}
	}
	Release();
}

void __stdcall SlDecompBatch_MuxFile::InstallProcessCompleted(SlDecompBatch_MuxFile* batch)
{
	for (long waiting = InterlockedExchange(&batch->m_blocksWaiting, 0); waiting > 0; --waiting)
	{
		batch->m_pStream->Dispose(batch->m_pDemux->m_pRecords[batch->m_nextBlock].m_pBlock);
		if (++batch->m_nextBlock >= batch->m_ringSize)
		{
			batch->m_nextBlock = 0;
		}
	}
	SlDemux* const demux = batch->m_pDemux;
	if (demux != 0)
	{
		batch->m_pDemux = 0;
		delete demux;
	}
	InterlockedIncrement(&batch->m_refCount);
	if (InterlockedExchangeAdd(&batch->m_result, 0) != 0)
	{
		if (batch->m_pBufferSet != 0)
		{
			batch->m_pBufferSet->FreeSet();
		}
	}
	else
	{
		if (batch->m_pBufferSet != 0 && batch->m_pBufferSet->m_pTypes != 0 && batch->m_installCallback)
		{
			const SlMuxFileTypeGroup::InstallFn install = batch->m_pBufferSet->m_pTypes->m_pInstall;
			if (install != 0)
			{
				InterlockedIncrement(&batch->m_pBufferSet->m_refCount);
				int error = -0x66;
				if (InterlockedCompareExchange(&batch->m_pBufferSet->m_installing, 1, 0) == 0)
				{
					error = install(batch, batch->m_pBufferSet);
					if (error == 0)
					{
						return;
					}
				}
				InterlockedCompareExchange(&batch->m_result, error, 0);
				batch->m_pBufferSet->FreeSet();
				batch->m_pBufferSet->Release();
			}
		}
	}
	batch->Event(kFlag_Cleanup);
}

// the buffer set is told the install finished and dropped, the completion
// callback runs, the batch is marked finished and a waiter woken
void SlDecompBatch_MuxFile::End()
{
	if (m_pBufferSet != 0)
	{
		const SlMuxFileTypeGroup* const types = m_pBufferSet->m_pTypes;
		if (types != 0 && types->m_pDone != 0)
		{
			types->m_pDone(this, InterlockedExchangeAdd(&m_result, 0));
		}
		SlDecompBufferSet* const set = m_pBufferSet;
		m_pBufferSet = 0;
		set->Release();
	}
	if (m_pCompletion != 0)
	{
		m_pCompletion(this, InterlockedExchangeAdd(&m_result, 0));
	}
	static_cast<unsigned int>(_InterlockedOr(&m_flags, static_cast<long>(kFlag_Finished)));
	SlThreadGateSlow* const gate = m_pWaitGate;
	if (gate != 0)
	{
		if (InterlockedExchange(&gate->m_state, kGate_Signalled) == kGate_Waiting)
		{
			SetEvent(gate->m_event);
		}
	}
}

// Picking the next piece of work: from the waiting records (oldest first) the first with a
// decompressor that no thread is busy with; of its idle decompressors, the one furthest behind.
int __stdcall SlDecompBatch_MuxFile::Pick_FastThread(SlDecompBatch_MuxFile* batch, int& record)
{
	int index = batch->m_nextBlock;
	unsigned int idle = ~batch->m_busyDecompressors;
	for (long waiting = InterlockedExchangeAdd(&batch->m_blocksWaiting, 0); waiting > 0; --waiting)
	{
		const SlDemuxBuffer& entry = batch->m_pDemux->m_pRecords[index];
		const unsigned int working = entry.m_working;
		const unsigned int candidates = working & idle;
		if (candidates != 0)
		{
			const int* const positions = entry.m_pFirstFragment;
			record = index;
			const unsigned int decompressors = batch->m_pDemux->m_decompressors;
			int best = -1;
			int bestPosition = 0;
			if (decompressors == 0)
			{
				return -1;
			}
			for (unsigned int d = 0; d < decompressors; ++d)
			{
				if ((candidates & (1 << d)) != 0 && (best < 0 || positions[d] < bestPosition))
				{
					best = static_cast<int>(d);
					bestPosition = positions[d];
				}
			}
			return best;
		}
		idle &= ~working;
		if (++index >= batch->m_ringSize)
		{
			index = 0;
		}
	}
	record = -1;
	return -1;
}

// one step of work on a decompression thread (the batch lock held): finished records are given
// back first; then a decompressor runs its next fragment (outside the lock), the record's
// position moves to the decompressor's next fragment, and a record nobody needs any more is given
// back too. Answers 0 when there is nothing to do while reading, 2 when nothing is ready, 1 after
// an error, 4 after a step.
int SlDecompBatch_MuxFile::Batch_DoWork(int thread, SlMutex* mutex)
{
	while (InterlockedExchangeAdd(&m_blocksWaiting, 0) > 0)
	{
		const SlDemuxBuffer& entry = m_pDemux->m_pRecords[m_nextBlock];
		if (entry.m_working != 0 || m_pStream == 0)
		{
			break;
		}
		SlDecompressStreamBlock* const block = entry.m_pBlock;
		if (++m_nextBlock >= m_ringSize)
		{
			m_nextBlock = 0;
		}
		InterlockedDecrement(&m_blocksWaiting);
		SlDecompressStream* const stream = m_pStream;
		stream->AddRef();
		mutex->Unlock();
		stream->Dispose(block);
		mutex->Lock();
		stream->Release();
	}
	if (m_reading != 0 && InterlockedExchangeAdd(&m_blocksWaiting, 0) == 0)
	{
		return 0;
	}
	int recordIndex;
	const int decompressor = Pick_FastThread(this, recordIndex);
	if (decompressor < 0)
	{
		return 2;
	}
	SlDemuxBuffer& entry = m_pDemux->m_pRecords[recordIndex];
	int* const positions = entry.m_pFirstFragment;
	int position = positions[decompressor];
	const unsigned int bit = 1u << decompressor;
	m_busyDecompressors |= bit;
	mutex->Unlock();
	const int error = m_pDemux->Dispatch(&entry, static_cast<unsigned int>(position));
	if (error != 0)
	{
		InterlockedCompareExchange(&m_decompError, error, 0);
		InterlockedCompareExchange(&m_result, 1, 0);
	}
	mutex->Lock();
	const int fragments = static_cast<int>(entry.m_count);
	for (++position; position < fragments; ++position)
	{
		if (entry.m_pFragments[position].m_slot == static_cast<unsigned int>(decompressor))
		{
			break;
		}
	}
	positions[decompressor] = position;
	SlDecompressStreamBlock* give = 0;
	if (position >= fragments)
	{
		entry.m_working &= ~bit;
		if (entry.m_working == 0 && m_nextBlock == recordIndex)
		{
			give = entry.m_pBlock;
			if (++m_nextBlock >= m_ringSize)
			{
				m_nextBlock = 0;
			}
			InterlockedDecrement(&m_blocksWaiting);
		}
	}
	m_busyDecompressors &= ~bit;
	if (give != 0 && m_pStream != 0)
	{
		SlDecompressStream* const stream = m_pStream;
		stream->AddRef();
		mutex->Unlock();
		stream->Dispose(give);
		mutex->Lock();
		stream->Release();
	}
	(void)thread;
	return error != 0 ? 1 : 4;
}

int SlDecompBatch_MuxFile::StreamCallback(SlDecompressStream* stream, SlDecompressStreamClient::EReasonCode reason, SlDecompressStreamBlock* block)
{
	switch (reason)
	{
	case SlDecompressStreamClient::Reason_Block:
	{
		InterlockedIncrement(&m_refCount);
		SlDemuxBuffer* buffer = 0;
		const int error = m_pDemux->ProcessBuffer(&buffer, block->m_pData, block->m_size, static_cast<unsigned int>(m_ringWrite));
		if (error == 0)
		{
			buffer->m_pBlock = block;
			if (++m_ringWrite >= m_ringSize)
			{
				m_ringWrite = 0;
			}
			InterlockedIncrement(&m_blocksWaiting);
			SlDecompress::ms_BatchMutex.Lock();
			SlDecompress::WakeSleepingThreads(this);
			SlDecompress::ms_BatchMutex.Unlock();
			Release();
			return 0;
		}
		stream->Dispose(block);
		InterlockedCompareExchange(&m_streamError, error, 0);
		InterlockedCompareExchange(&m_result, 2, 0);
		Event(kFlag_ReadDone);
		SlDecompress::CancelBatch(this);
		Release();
		return error;
	}
	case SlDecompressStreamClient::Reason_End:
	{
		InterlockedIncrement(&m_refCount);
		SlDemux* const demux = m_pDemux;
		demux->m_headerRead = kDemuxState_Closed;
		int result = 0;
		if (demux->m_chunksDone != demux->m_chunks)
		{
			result = 3;
			InterlockedCompareExchange(&m_streamError, 3, 0);
			InterlockedCompareExchange(&m_result, 3, 0);
		}
		Event(kFlag_ReadDone);
		m_reading = 1;
		if (result == 0)
		{
			SlDecompress::ms_BatchMutex.Lock();
			SlDecompress::WakeSleepingThreads(this);
			SlDecompress::ms_BatchMutex.Unlock();
		}
		else
		{
			SlDecompress::CancelBatch(this);
		}
		Release();
		return result;
	}
	case SlDecompressStreamClient::Reason_Failed:
	{
		return 0;
	}
	case SlDecompressStreamClient::Reason_Cancelled:
	{
		InterlockedIncrement(&m_refCount);
		Event(kFlag_ReadDone);
		SlDecompress::CancelBatch(this);
		Release();
		break;
	}
	}
	return 0;
}

// The queue's removal notice: a batch removed before it finished (reason 0) has failed
// (result 6, the decompression error -1); either way it counts as dequeued.
void SlDecompBatch_MuxFile::Batch_RemovedFromQueue(unsigned int reason)
{
	if (reason == 0)
	{
		InterlockedCompareExchange(&m_result, 6, 0);
		InterlockedCompareExchange(&m_decompError, -1, 0);
	}
	Event(kFlag_Dequeued);
}

// nothing tracked here
void SlDecompBatch_MuxFile::SetProgress(SlJobProgress*)
{
}

void SlDecompBatch_MuxFile::SetInstallCallback(bool run)
{
	m_installCallback = run;
}

// every step's bit is set (and the one for leaving the queue, when asked)
bool SlDecompBatch_MuxFile::IsDone(bool dequeued) const
{
	const unsigned int mask = (dequeued ? 0x20u : 0u) + 0x1F;
	return (static_cast<unsigned int>(InterlockedExchangeAdd(const_cast<long volatile*>(&m_flags), 0)) & mask) == mask;
}

unsigned __int64 SlJobProgress::GetCompleted() const
{
	const long upper = InterlockedExchangeAdd(&m_completed[1].m_value, 0);
	const long lower = InterlockedExchangeAdd(&m_completed[0].m_value, 0);
	return static_cast<unsigned __int64>(static_cast<__int64>(upper) * 0x400 + (lower & 0x3FF));
}

unsigned __int64 SlJobProgress::GetQueued() const
{
	const long upper = InterlockedExchangeAdd(&m_queued[1].m_value, 0);
	const long lower = InterlockedExchangeAdd(&m_queued[0].m_value, 0);
	return static_cast<unsigned __int64>(static_cast<__int64>(upper) * 0x400 + (lower & 0x3FF));
}
