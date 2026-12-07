#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlDecompressStream.h"
#include "SlDecompressStreamManager.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlCore/PcDx9/SlThreadGateBank_Platform.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <windows.h>

#include "SlDecompressAllocator.h"

// the one manager
SlDecompressStreamManager SlDecompressStreamManager::ms_Instance;     // 0x00EBEDF8

// The manager.
SlDecompressStreamManager::SlDecompressStreamManager()
{
	m_pFreeBlocks = 0;
	m_enabled = 0;
	m_pFirstStream = 0;
	m_pLastStream = 0;
	m_blocksMade = 0;
	m_blocksToKeep = 0;
	m_blockSize = 0;
	m_pGate = 0;
	m_blocksInUse = 0;
	m_shuttingDown = 1;
}

// a block given back: with more blocks made than are kept it is freed, otherwise it goes back on
// the free list and the streams waiting for a block read on
void SlDecompressStreamManager::Retire(SlDecompressStreamBlock* block)
{
	if (--m_blocksInUse == 0)
	{
		SlThreadGateSlow* const gate = m_pGate;
		if (gate != 0 && InterlockedExchange(&gate->m_state, kGate_Signalled) == kGate_Waiting)
		{
			SetEvent(gate->m_event);
		}
	}
	if (m_blocksMade < m_blocksToKeep)
	{
		if (block != 0)
		{
			if (block->m_pData != 0)
			{
				g_SlDecompressAllocator.m_pFree(block->m_pData);
			}
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(block, 0);
		}
		return;
	}
	block->m_pNext = m_pFreeBlocks;
	m_pFreeBlocks = block;
	for (SlDecompressStream* stream = m_pFirstStream; stream != 0; stream = stream->m_pNewer)
	{
		if (stream->m_state != SlDecompressStreamState_WaitingForBlock)
		{
			continue;
		}
		stream->AddRef();
		if (stream->m_cancelled == 0)
		{
			stream->PerformTopUp();
		}
		if (stream->m_state != SlDecompressStreamState_WaitingForBlock && stream->m_cancelled == 0)
		{
			stream->Release();
			return;
		}
		stream->Release();
	}
}

void SlDecompressStreamManager::RemoveStream(SlDecompressStream* stream)
{
	if (m_enabled != 0)
	{
		m_lock.Lock();
	}
	SlDecompressStream* const older = stream->m_pOlder;
	SlDecompressStream* const newer = stream->m_pNewer;
	if (older != 0)
	{
		older->m_pNewer = newer;
	}
	else
	{
		m_pFirstStream = newer;
	}
	if (newer != 0)
	{
		newer->m_pOlder = older;
	}
	else
	{
		m_pLastStream = older;
	}
	SlThreadGateSlow* const gate = m_pGate;
	if (gate != 0 && InterlockedExchange(&gate->m_state, kGate_Signalled) == kGate_Waiting)
	{
		SetEvent(gate->m_event);
	}
	if (m_enabled != 0)
	{
		m_lock.Unlock();
	}
}

// A stream joins the manager's list when it is made and leaves it when it goes.
SlDecompressStream::SlDecompressStream()
{
	InterlockedExchange(&m_refCount, 0);
	m_state = SlDecompressStreamState_Idle;
	m_error = SlDecompressStreamError_None;
	m_pFile = 0;
	m_pBlock = 0;
	m_pClient = 0;
	m_maxBlocks = 0x7FFFFFFF;
	m_blocksOut = 0;
	m_cancelled = 0;
	InterlockedExchange(&m_refCount, 1);
	SlDecompressStreamManager::ms_Instance.m_lock.Lock();
	m_pNewer = 0;
	m_pOlder = SlDecompressStreamManager::ms_Instance.m_pLastStream;
	if (SlDecompressStreamManager::ms_Instance.m_pLastStream != 0)
	{
		SlDecompressStreamManager::ms_Instance.m_pLastStream->m_pNewer = this;
		SlDecompressStreamManager::ms_Instance.m_pLastStream = this;
		SlDecompressStreamManager::ms_Instance.m_lock.Unlock();
		return;
	}
	SlDecompressStreamManager::ms_Instance.m_pFirstStream = this;
	SlDecompressStreamManager::ms_Instance.m_pLastStream = this;
	SlDecompressStreamManager::ms_Instance.m_lock.Unlock();
}

SlDecompressStream::~SlDecompressStream()
{
	SlDecompressStreamManager::ms_Instance.RemoveStream(this);
}

// the deleting destructor frees through the global allocator
void SlDecompressStream::operator delete(void* memory)
{
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(memory, 0);
}

// the file opened for reading (mode 0x204) with the stream as its event handler; fails (1) when
// the manager is not running
int SlDecompressStream::OpenAndBegin(const SlStringT<char>& name, SlFileDevice device, unsigned int priority)
{
	SlDecompressStreamManager::ms_Instance.m_lock.Lock();
	m_error = SlDecompressStreamError_None;
	m_state = SlDecompressStreamState_Opening;
	if (SlDecompressStreamManager::ms_Instance.m_shuttingDown != 0 || SlDecompressStreamManager::ms_Instance.m_enabled == 0 ||
		(m_pFile = SlFile::OpenBinary(name, 0x204, device, priority, this)) == 0)
	{
		m_error = SlDecompressStreamError_OpenFailed;
		m_state = SlDecompressStreamState_Idle;
	}
	const int error = m_error;
	SlDecompressStreamManager::ms_Instance.m_lock.Unlock();
	return error;
}

// the first error is kept; the client hears of the failure (reason 2) and the stream is cancelled
void SlDecompressStream::SetError(SlDecompressStreamError error)
{
	if (m_error == SlDecompressStreamError_None)
	{
		m_error = error;
	}
	SlDecompressStreamClient* const client = m_pClient;
	m_pClient = 0;
	if (client != 0)
	{
		const SlDecompressStreamState state = m_state;
		m_state = SlDecompressStreamState_InCallback;
		client->StreamCallback(this, SlDecompressStreamClient::Reason_Failed, 0);
		m_state = state;
	}
	Cancel();
}

// reading on: the next block is taken from the free list and filled from the file; with the
// file all read the client is told (no block) and the file closed; without a free block the
// stream waits for one; with too many blocks out it stops
void SlDecompressStream::PerformTopUp()
{
	if (m_cancelled != 0)
	{
		m_state = SlDecompressStreamState_Stopping;
		Cancel();
		return;
	}
	if (m_position >= m_fileSize)
	{
		if (m_state == SlDecompressStreamState_WaitingForBlock)
		{
			return;
		}
		SlDecompressStreamClient* const client = m_pClient;
		m_state = SlDecompressStreamState_InCallback;
		m_pClient = 0;
		if (client->StreamCallback(this, SlDecompressStreamClient::Reason_End, 0) != 0)
		{
			m_pClient = 0;
			m_state = SlDecompressStreamState_Stopping;
			SetError(SlDecompressStreamError_EndRefused);
			return;
		}
		m_state = SlDecompressStreamState_Closing;
		m_pFile->Close(0, 0);
		return;
	}
	if (m_blocksOut >= m_maxBlocks)
	{
		if (m_state != SlDecompressStreamState_WaitingForBlock)
		{
			m_state = SlDecompressStreamState_Stopping;
		}
		return;
	}
	SlDecompressStreamBlock* const block = SlDecompressStreamManager::ms_Instance.m_pFreeBlocks;
	if (block != 0)
	{
		SlDecompressStreamManager::ms_Instance.m_pFreeBlocks = block->m_pNext;
		++SlDecompressStreamManager::ms_Instance.m_blocksInUse;
	}
	m_pBlock = block;
	if (block == 0)
	{
		if (m_state != SlDecompressStreamState_WaitingForBlock)
		{
			m_state = SlDecompressStreamState_WaitingForBlock;
		}
		return;
	}
	unsigned int size = m_fileSize - m_position;
	if (block->m_capacity < size)
	{
		size = block->m_capacity;
	}
	block->m_size = size;
	m_state = SlDecompressStreamState_Reading;
	m_pFile->Read(m_pBlock->m_pData, size, 0, 0, 0);
}

// a block the client has finished with goes back to the manager; a stopped stream reads on
void SlDecompressStream::Dispose(SlDecompressStreamBlock* block)
{
	AddRef();
	SlDecompressStreamManager::ms_Instance.m_lock.Lock();
	--m_blocksOut;
	Release();
	SlDecompressStreamManager::ms_Instance.Retire(block);
	if (m_state == SlDecompressStreamState_Stopping)
	{
		PerformTopUp();
	}
	SlDecompressStreamManager::ms_Instance.m_lock.Unlock();
	Release();
}

// cancelling once tells the client (reason 1 in the callback slot) and, by state, cancels the
// file's pending jobs or closes the file
void SlDecompressStream::Cancel()
{
	AddRef();
	SlDecompressStreamManager::ms_Instance.m_lock.Lock();
	if (m_cancelled == 0)
	{
		SlDecompressStreamClient* const client = m_pClient;
		m_cancelled = 1;
		m_pClient = 0;
		if (client != 0)
		{
			const SlDecompressStreamState state = m_state;
			m_state = SlDecompressStreamState_InCallback;
			client->StreamCallback(this, SlDecompressStreamClient::Reason_Cancelled, 0);
			m_state = state;
		}
	}
	switch (m_state)
	{
	case SlDecompressStreamState_Opening:
	case SlDecompressStreamState_Reading:
		if (m_pFile != 0)
		{
			m_pFile->CancelJobs(false);
		}
		break;
	case SlDecompressStreamState_WaitingForBlock:
	case SlDecompressStreamState_Stopping:
		m_state = SlDecompressStreamState_Closing;
		m_pFile->Close(0, 0);
		break;
	}
	SlDecompressStreamManager::ms_Instance.m_lock.Unlock();
	Release();
}

// the file is let go (no more events; flag 0x100 lets it close), the stream is closed and the
// manager woken; the reference the open held goes
void SlDecompressStream::CloseComplete()
{
	if (m_pFile != 0)
	{
		m_pFile->SetEventHandler(0);
		m_pFile->m_flags |= 0x100;
		m_pFile = 0;
	}
	m_state = SlDecompressStreamState_Closed;
	SlThreadGateSlow* const gate = SlDecompressStreamManager::ms_Instance.m_pGate;
	if (gate != 0 && InterlockedExchange(&gate->m_state, kGate_Signalled) == kGate_Waiting)
	{
		SetEvent(gate->m_event);
	}
	Release();
}

void SlDecompressStream::OnEvent(SlAsyncFileJob* job)
{
	SlFileHandle* const file = job->GetOwnerPtr();
	AddRef();
	SlDecompressStreamManager::ms_Instance.m_lock.Lock();
	const int jobState = job->GetState();
	if (jobState == SlAsyncFileJob::State_Done || jobState == SlAsyncFileJob::State_Failed || jobState == SlAsyncFileJob::State_Cancelled)
	{
		const int error = file->GetLastStatus();
		int outcome = file->GetLastOperation();
		if (outcome == SlAsyncFileJob::Op_Cancel || jobState == SlAsyncFileJob::State_Cancelled)
		{
			switch (m_state)
			{
			case SlDecompressStreamState_Opening:
				outcome = SlAsyncFileJob::Op_Open;
				break;
			case SlDecompressStreamState_Reading:
				outcome = SlAsyncFileJob::Op_Read;
				break;
			case SlDecompressStreamState_Closing:
				outcome = SlAsyncFileJob::Op_Close;
				break;
			}
		}
		bool fail = false;
		switch (outcome)
		{
		case SlAsyncFileJob::Op_Open:
			if (m_state == SlDecompressStreamState_Opening)
			{
				if (m_pFile == 0)
				{
					m_pFile = file;
				}
				if (error == 0 && jobState == SlAsyncFileJob::State_Done)
				{
					m_fileSize = m_pFile->GetSize();
					m_position = 0;
					PerformTopUp();
				}
				else
				{
					CloseComplete();
					SetError(SlDecompressStreamError_OpenFailed);
				}
			}
			else
			{
				CloseComplete();
				fail = true;
			}
			break;
		case SlAsyncFileJob::Op_Close:
			if (m_state == SlDecompressStreamState_Closing)
			{
				CloseComplete();
			}
			else
			{
				fail = true;
			}
			break;
		case SlAsyncFileJob::Op_Read:
			if (m_state == SlDecompressStreamState_Reading)
			{
				++m_blocksOut;
				SlDecompressStreamBlock* const block = m_pBlock;
				m_pBlock = 0;
				m_position += block->m_size;
				AddRef();
				if (error != 0 || jobState != SlAsyncFileJob::State_Done)
				{
					m_state = SlDecompressStreamState_Stopping;
					SetError(SlDecompressStreamError_ReadFailed);
					Dispose(block);
				}
				else if (m_cancelled != 0)
				{
					m_state = SlDecompressStreamState_Stopping;
					Dispose(block);
				}
				else
				{
					m_state = SlDecompressStreamState_InCallback;
					if (m_pClient->StreamCallback(this, SlDecompressStreamClient::Reason_Block, block) == 0)
					{
						PerformTopUp();
					}
					else
					{
						m_pClient = 0;
						m_state = SlDecompressStreamState_Stopping;
						SetError(SlDecompressStreamError_BlockRefused);
					}
				}
			}
			else
			{
				fail = true;
			}
			break;
		default:
			if (m_error == SlDecompressStreamError_None)
			{
				m_error = SlDecompressStreamError_UnexpectedEvent;
			}
			SlDecompressStreamClient* const client = m_pClient;
			m_pClient = 0;
			if (client != 0)
			{
				const SlDecompressStreamState state = m_state;
				m_state = SlDecompressStreamState_InCallback;
				client->StreamCallback(this, SlDecompressStreamClient::Reason_Failed, 0);
				m_state = state;
			}
			Cancel();
			break;
		}
		if (fail)
		{
			SetError(SlDecompressStreamError_UnexpectedEvent);
		}
	}
	SlDecompressStreamManager::ms_Instance.m_lock.Unlock();
	Release();
}

// Shutting the manager down: no more opens; every open stream is cancelled and the manager waits
// (on its gate, made on demand) until all streams are idle or closed and no block is out; then the
// gate and the free blocks go and the lock is deleted.

void SlDecompressStreamManager::Kill()
{
	if (m_enabled == 0)
	{
		return;
	}
	m_lock.Lock();
	m_shuttingDown = 1;
	for (;;)
	{
		bool waiting = false;
		for (SlDecompressStream* stream = m_pFirstStream; stream != 0; stream = stream->m_pNewer)
		{
			if (stream->m_state != SlDecompressStreamState_Closed && stream->m_state != SlDecompressStreamState_Idle)
			{
				if (m_pGate == 0)
				{
					SlThreadGateSlow* const gate = new SlThreadGateSlow();
					m_pGate = gate;
					InterlockedExchange(&gate->m_state, kGate_Shut);
					if (gate->m_event == INVALID_HANDLE_VALUE)
					{
						gate->m_event = CreateEventW(0, FALSE, FALSE, 0);
					}
				}
				stream->Cancel();
				waiting = true;
			}
		}
		if (!waiting)
		{
			if (m_blocksInUse <= 0)
			{
				break;
			}
			if (m_pGate == 0)
			{
				SlThreadGateSlow* const gate = new SlThreadGateSlow();
				m_pGate = gate;
				InterlockedExchange(&gate->m_state, kGate_Shut);
				if (gate->m_event == INVALID_HANDLE_VALUE)
				{
					gate->m_event = CreateEventW(0, FALSE, FALSE, 0);
				}
			}
			waiting = true;
		}
		m_lock.Unlock();
		SlThreadGateSlow* const gate = m_pGate;
		if (InterlockedExchange(&gate->m_state, kGate_Waiting) == kGate_Shut)
		{
			if (WaitForSingleObject(gate->m_event, INFINITE) == WAIT_OBJECT_0 && InterlockedCompareExchange(&gate->m_state, kGate_Shut, kGate_Signalled) != kGate_Signalled
				&& WaitForSingleObject(gate->m_event, INFINITE) == WAIT_OBJECT_0)
			{
				InterlockedCompareExchange(&gate->m_state, kGate_Shut, kGate_Signalled);
			}
		}
		else
		{
			InterlockedCompareExchange(&gate->m_state, kGate_Shut, kGate_Waiting);
		}
		m_lock.Lock();
	}
	SlThreadGateSlow* const gate = m_pGate;
	if (gate != 0)
	{
		if (gate->m_event != INVALID_HANDLE_VALUE)
		{
			CloseHandle(gate->m_event);
			gate->m_event = INVALID_HANDLE_VALUE;
		}
		delete m_pGate;
		m_pGate = 0;
	}
	while (m_pFreeBlocks != 0)
	{
		SlDecompressStreamBlock* const block = m_pFreeBlocks;
		m_pFreeBlocks = block->m_pNext;
		if (block->m_pData != 0)
		{
			g_SlDecompressAllocator.m_pFree(block->m_pData);
		}
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(block, 0);
	}
	m_enabled = 0;
	m_lock.Unlock();
	m_lock.~SlMutex();
}
