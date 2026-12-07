// A file handle (abstract: its vtable holds only pure calls; GetSize) keeps a
// lock (an SlMutex), its flags (bit 0 wait for each job, 0x100 delete the handle
// with its last job, 0x200 tell its handler about cancelled jobs), its job priority
// (2 by default), its jobs (a std::list of job pointers made with the handle), its event
// handler, its position in the file and its file system.
// Handles are allocated through the file library's allocator hooks (size, alignment 16; free) and counted.
// Each operation takes a job of its kind from the library (Open 1, Close 2, Read 3, Write 4,
// Seek 5), fills it, marks it queued (state 2) and appends it to the handle's jobs; the first job of
// a handle is dispatched to the file thread at once, the next ones as the jobs before them retire.
// With flag bit 0 the caller waits until the handle's jobs are done.
// The job list functions are written with ordinary arguments.
#include "SlFile/Common/SlFileHandle.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlFile/Common/SlFile.h"
#include "SlMemory/Common/SlMemory.h"
#include <stdexcept>
#include <windows.h>

#include "SlFileJobList.h"

#include "SlHeapAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlParticle/Common/SlInterlockedS32.h"

class SlFileEventHandler;
SlInterlockedS32 g_SlFile_liveHandleCount;      // 0x00BC5E04

void SlFileHandle::SetEventHandler(SlFileEventHandler* handler)
{
	m_pEventHandler = handler;
}

SlFileSystem* SlFileHandle::GetFileSystem()
{
	return m_pFileSystem;
}

void SlFileHandle::SetFileSystem(SlFileSystem* fileSystem)
{
	m_pFileSystem = fileSystem;
}

void SlFileHandle::CancelJobs(bool wait)
{
	SlFile_CancelJobs(m_pJobs, wait);
}

unsigned int SlFileHandle::GetPositionInFile()
{
	return m_position;
}

// a position past the end of the file is ignored
void SlFileHandle::SetPositionInFile(unsigned int position)
{
	if (position <= GetSize())
	{
		m_position = position;
	}
}

SlFileEventHandler* SlFileHandle::GetEventHandler()
{
	return m_pEventHandler;
}

unsigned int SlFileHandle::GetNumJobs()
{
	m_lock.Lock();
	const unsigned int count = m_pJobs->size();
	m_lock.Unlock();
	return count;
}

void* SlFileHandle::operator new(unsigned int size)
{
	return g_SlFile_allocator.m_pAllocLow(size, 0x10);
}

void SlFileHandle::operator delete(void* memory)
{
	if (memory != 0)
	{
		g_SlFile_allocator.m_pFree(memory);
	}
}

SlFileHandle::SlFileHandle()
{
	m_flags = 0;
	m_priority = 2;
	m_lastOperation = 0;
	m_lastStatus = 0;
	m_pJobs = new SlFileJobList;
	m_pEventHandler = 0;
	m_position = 0;
	g_SlFile_liveHandleCount.Increment();
}

// until the handle has no job left (polled every 16 ms), then once through its lock
void SlFileHandle::WaitForJobs()
{
	for (;;)
	{
		SlFileJobList* const list = m_pJobs;
		SlFile::ms_ClassMutex.Lock();
		if (list->size() == 0)
		{
			SlFile::ms_ClassMutex.Unlock();
			break;
		}
		SlAsyncFileJob* const first = list->front();
		SlFile::ms_ClassMutex.Unlock();
		if (first == 0)
		{
			break;
		}
		Sleep(0x10);
	}
	m_lock.Lock();
	m_lock.Unlock();
}

// the job list emptied and freed, the handle uncounted and its lock deleted
SlFileHandle::~SlFileHandle()
{
	delete m_pJobs;
	m_pJobs = 0;
	g_SlFile_liveHandleCount.Decrement();
}

// 0x004DDBA0 folded into RacerNetworkService::GetUIntTime on PC (identical code)
unsigned int SlFileHandle::GetFlags()
{
	return m_flags;
}

// 0x007388C0 folded into CarTyreCurveSimple::OnCreate on PC (identical code)
void SlFileHandle::SetLastOperation(SlAsyncFileJob::SlAsyncFileJob_Op operation)
{
	m_lastOperation = operation;
}

// 0x007C6060 folded into RacerTransformService::SetServiceObject on PC (identical code)
void SlFileHandle::SetLastStatus(int status)
{
	m_lastStatus = status;
}

// 0x0041A620 folded into SlDecompressor_Deflate::GetBytesWritten on PC (identical code)
int SlFileHandle::GetLastStatus()
{
	return m_lastStatus;
}

// 0x008FF170 folded into CriMvEasyFileReaderMem::GetOpenStatus on PC (identical code)
int SlFileHandle::GetLastOperation()
{
	return m_lastOperation;
}

void SlFileJobList_PushBack(SlFileJobList* list, SlAsyncFileJob* job)
{
	const SlMutexLock lock(SlFile::ms_ClassMutex);
	list->push_back(job);
}

// Takes the first job out of a list; 0 if the list is empty (or its first entry is a null job).
SlAsyncFileJob* SlFileJobList_PopFront(SlFileJobList* list)
{
	const SlMutexLock lock(SlFile::ms_ClassMutex);

	if (list->size() != 0)
	{
		SlAsyncFileJob* const job = list->front();
		if (job != 0)
		{
			list->pop_front();
			return job;
		}
	}
	return 0;
}

void SlFileHandle::SetJobPriority(unsigned int priority)
{
	m_priority = priority;
}

// the handle's first job is done: it goes back to the library and the next one is dispatched;
// a handle marked for it is deleted with its last job
void SlFileHandle::RetireJob(SlAsyncFileJob*)
{
	bool deleteHandle = false;
	{
		const SlMutexLock lock(m_lock);
		SlAsyncFileJob* const done = SlFileJobList_PopFront(m_pJobs);
		SlFileJobList* const list = m_pJobs;
		SlFile::ms_ClassMutex.Lock();
		const unsigned int left = list->size();
		SlFile::ms_ClassMutex.Unlock();
		SlFile::RetireJob(done);
		if (left == 0)
		{
			if ((m_flags & kFlag_DeleteWhenDone) != 0)
			{
				deleteHandle = true;
			}
		}
		else
		{
			SlFileJobList* const jobs = m_pJobs;
			SlFile::ms_ClassMutex.Lock();
			if (jobs->size() == 0)
			{
				SlFile::ms_ClassMutex.Unlock();
			}
			else
			{
				SlAsyncFileJob* const next = jobs->front();
				SlFile::ms_ClassMutex.Unlock();
				if (next != 0)
				{
					SlFile::DispatchJob(next);
				}
			}
		}
	}
	if (deleteHandle)
	{
		SlFile::DeleteHandle(this);
	}
}

// the job queued on the handle: the first one goes to the file thread at once
void SlFileHandle::QueueJob(SlAsyncFileJob* job)
{
	const SlMutexLock lock(m_lock);
	job->SetState(SlAsyncFileJob::State_Queued);
	SlFileJobList_PushBack(m_pJobs, job);
	SlFile::IncrementJobsToProcess();
	if (m_pJobs->size() == 1)
	{
		SlFile::DispatchJob(job);
	}
}

void SlFileHandle::Open(unsigned int flags)
{
	SlAsyncFileJob* const job = static_cast<SlAsyncFileJob*>(SlFile::GetJobPtr(this, SlAsyncFileJob::Op_Open));
	m_flags = flags;
	QueueJob(job);
	if ((flags & kFlag_Wait) != 0)
	{
		WaitForJobs();
	}
}

void SlFileHandle::Read(void* buffer, unsigned int size, unsigned int chunkSize, unsigned int flags, void* userData)
{
	if (chunkSize == 0)
	{
		chunkSize = SlFile::GetDefaultChunkSize();
	}
	SlAsyncFileJob* const job = static_cast<SlAsyncFileJob*>(SlFile::GetJobPtr(this, SlAsyncFileJob::Op_Read));
	job->SetFlags(flags);
	job->SetDataPtr(buffer);
	job->SetMaxProcessSize(chunkSize);
	job->SetSizeOfData(size);
	job->SetUserDataPtr(userData);
	QueueJob(job);
	if ((flags & kFlag_Wait) != 0)
	{
		WaitForJobs();
	}
}

void SlFileHandle::Write(void* buffer, unsigned int size, unsigned int chunkSize, unsigned int flags, void* userData)
{
	if (chunkSize == 0)
	{
		chunkSize = SlFile::GetDefaultChunkSize();
	}
	SlAsyncFileJob* const job = static_cast<SlAsyncFileJob*>(SlFile::GetJobPtr(this, SlAsyncFileJob::Op_Write));
	job->SetFlags(flags);
	job->SetDataPtr(buffer);
	job->SetMaxProcessSize(chunkSize);
	job->SetSizeOfData(size);
	job->SetUserDataPtr(userData);
	QueueJob(job);
	if ((flags & kFlag_Wait) != 0)
	{
		WaitForJobs();
	}
}

void SlFileHandle::Seek(unsigned int position, unsigned int flags, void* userData)
{
	SlAsyncFileJob* const job = static_cast<SlAsyncFileJob*>(SlFile::GetJobPtr(this, SlAsyncFileJob::Op_Seek));
	job->SetSizeOfData(position);
	job->SetUserDataPtr(userData);
	QueueJob(job);
	if ((flags & kFlag_Wait) != 0)
	{
		WaitForJobs();
	}
}

void SlFileHandle::Close(unsigned int flags, void* userData)
{
	SlAsyncFileJob* const job = static_cast<SlAsyncFileJob*>(SlFile::GetJobPtr(this, SlAsyncFileJob::Op_Close));
	job->SetUserDataPtr(userData);
	QueueJob(job);
	if ((flags & kFlag_Wait) != 0)
	{
		WaitForJobs();
	}
}
