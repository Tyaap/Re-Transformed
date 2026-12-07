#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileEventHandler.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlFileSystem.h"
#include "SlFileJobList.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"
#include "SlCore/Common/SlStringT.h"
#include <set>
#include <string.h>
#include "SlHeapAllocator.h"
#include <new>
#include "SlParticle/Common/SlInterlockedS32.h"
#include <algorithm>
#include <vector>
#include <list>
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlFile/PcDx9/SlFile_Platform.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"

// The file library: file systems are kept per device bank (five banks; up to 25 each as {file system,
// enabled}), searched newest first; bank 1 holds the directory file systems. Everything runs under the class
// lock; IsReady asks every file system under its own lock. A file system names it, is opened when added and says
// whether it may go while handles are open; files and directories are looked up through the file system's
// functions.
// The identifiers are the original's where they exist; the globals' names are descriptive.
// Handles and jobs. OpenBinary asks the device's file systems, newest first, to open the file. The handle that comes
// back is told its file system, recorded in the set of live handles, given its job priority and event handler and
// opened. DeleteHandle waits for the handle's jobs, forgets it and deletes it. GetJobPtr takes a job from the free
// list or the job allocator (0x28 bytes, 16 byte aligned) and sets it up for the handle and operation. The set's own
// bodies (equal_range, node buy, insert, erase) are library code.
// The standard library bodies of the file (the MSVC 2010 headers, instantiated here): the set of live handles
// (std::set<SlFileHandle*>, made by Init) and the name lists of the directory listing: the names every enabled
// directory file system (bank 1, newest first) gives through its file-name function, sorted, without repeats,
// appended to the caller's list. The sort compares the strings as `const char *` (the string converts to its text
// pointer), so it orders them by address; written as an operator< that does that.
// Init keeps the caller's heap allocator (allocate, free), makes the spare-job list, the five priority queues and
// the set of live handles in it, opens the two light semaphores (wake the file thread: at most 0x7FFFFFFF; the
// thread is done) and starts the file thread ("SlFile", the default priority -99999 and affinity). Shutdown waits
// for the file systems to be ready, cancels every handle's jobs, stops the thread and waits for it, frees the queued
// and spare jobs, reports and deletes the handles still alive, frees the lists and the set, shuts the platform layer
// down and removes every file system (deleting it).

SlMutex g_SlFile_isReadyLock;            // 0x00BC59E4  SlFile::ms_IsReadyClassMutex
SlMutex SlFile::ms_ClassMutex;            // 0x00BC59C8  the mutex guarding the job lists
unsigned int g_SlFile_defaultChunkSize;                                      // 0x00BC5998  SlFile::ms_uiDefaultChunkSize
unsigned int SlFile::ms_auiNumFileSystems[5];     // 0x00BC5984  SlFile::ms_auiNumFileSystems
std::set<SlFileHandle*>* SlFile::ms_pLiveFileHandles;                       // 0x00BC59B4  SlFile::ms_pLiveFileHandles (a std::set of handles)
SlFileEventHandler* g_SlFile_eventHandler;                                 // 0x00BC59B8  SlFile::ms_pEventHandler
SlAllocator::HeapAllocator g_SlFile_allocator;   // 0x00BC59BC  the library's copy of the heap allocator (SlFile::Init)

SlSemaphoreSlow g_SlFile_wakeSemaphore;                                   // 0x00BC5DEC  the file thread waits on it for jobs

SlFileJobList* SlFile::ms_pAsyncJobPool;                                          // 0x00BC59B0  the list of spare jobs

SlFileJobList* g_SlFile_jobQueues;                                          // 0x00BC5980  one list per job priority (12-byte entries)
SlSemaphoreSlow g_SlFile_doneSemaphore;                                   // 0x00BC5DF8  the file thread signals it when it ends
SlInterlockedS32 SlFile::ms_JobsToProcess;       // 0x00BC5DE8
unsigned long long g_SlFile_bytesRead;       // 0x00BC59A0  SlFile::GetBytesRead

typedef std::vector<SlStringT<char> > SlStringVectorT;

template class std::_Tree<std::_Tset_traits<SlFileHandle*, std::less<SlFileHandle*>, std::allocator<SlFileHandle*>, false> >;
template class std::set<SlFileHandle*>;
template class std::vector<SlStringT<char> >;   // _Tidy

extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);

SlFile::FileSystem SlFile::ms_aaFileSystems[5][25];    // 0x00BC5A00
int g_SlFile_running;                                                        // 0x00BC59A8
int g_SlFile_quit;                                                           // 0x00BC59AC
unsigned int Sl_File_Version = 0x22u;                                       // 0x00B12764  (the Wii U name)
SlThread_Platform g_SlFile_thread;         // 0x00B12780  the file thread

unsigned int g_SlFile_jobsProcessed;                // 0x00BC599C

int SlFile::GetDefaultChunkSize()
{
	return static_cast<int>(g_SlFile_defaultChunkSize);
}

// the newest enabled file system of a bank that finds the thing (the member function given)
bool SlFile::DoesThingExist(FileSystem* slots, unsigned int count, bool(SlFileSystem::* test)(const SlStringT<char>&) const,
	const SlStringT<char>& name)
{
	for (unsigned int i = 0; i < count; ++i)
	{
		const SlFile::FileSystem& slot = slots[count - 1 - i];
		if (slot.m_enabled && (slot.m_pFileSystem->*test)(name))
		{
			return true;
		}
	}
	return false;
}

void SlFile_SetFileSystemEnabledByName(int bank, const char* name, bool enabled)
{
	for (unsigned int i = 0; i < SlFile::ms_auiNumFileSystems[bank]; ++i)
	{
		if (strcmp(SlFile::ms_aaFileSystems[bank][i].m_pFileSystem->GetName(), name) == 0)
		{
			SlFile::ms_aaFileSystems[bank][i].m_enabled = enabled;
		}
	}
}

void SlFile_AddFileSystem(int bank, SlFileSystem* fileSystem)
{
	const SlMutexLock lock(SlFile::ms_ClassMutex);
	const unsigned int count = SlFile::ms_auiNumFileSystems[bank];
	for (unsigned int i = 0; i < count; ++i)
	{
		if (SlFile::ms_aaFileSystems[bank][i].m_pFileSystem == fileSystem)
		{
			return;
		}
	}
	if (count < 25)
	{
		SlFile::ms_aaFileSystems[bank][count].m_pFileSystem = fileSystem;
		SlFile::ms_aaFileSystems[bank][count].m_enabled = false;
		SlFile::ms_auiNumFileSystems[bank] = count + 1;
		fileSystem->OnAddFileSystem();
	}
}

bool SlFile_IsReady()
{
	if (g_bExitGameRequestReceived != 0)
	{
		return false;
	}
	const SlMutexLock lock(g_SlFile_isReadyLock);
	bool ready = true;
	for (unsigned int bank = 0; bank < 5; ++bank)
	{
		for (unsigned int i = 0; i < SlFile::ms_auiNumFileSystems[bank]; ++i)
		{
			if (!SlFile::ms_aaFileSystems[bank][i].m_pFileSystem->IsReady())
			{
				ready = false;
			}
		}
	}
	return ready;
}

bool SlFile::DoesDirectoryExist(const SlStringT<char>& name)
{
	const SlMutexLock lock(ms_ClassMutex);
	return DoesThingExist(ms_aaFileSystems[1], ms_auiNumFileSystems[1], &SlFileSystem::DoesDirectoryExist, name);
}

unsigned char SlFile::DoesFileExist(const SlStringT<char>& name, SlFileDevice device)
{
	const SlMutexLock lock(ms_ClassMutex);
	return DoesThingExist(ms_aaFileSystems[device], ms_auiNumFileSystems[device], &SlFileSystem::DoesFileExist, name);
}

// the named file system of a bank taken out, unless it must stay while one of its files is
// open; the file system, or null
SlFileSystem* SlFile_RemoveOneFileSystem(int bank, const char* name)
{
	const SlMutexLock lock(SlFile::ms_ClassMutex);
	unsigned int index = 0;
	SlFileSystem* fileSystem = 0;
	for (; index < SlFile::ms_auiNumFileSystems[bank]; ++index)
	{
		fileSystem = SlFile::ms_aaFileSystems[bank][index].m_pFileSystem;
		if (strcmp(fileSystem->GetName(), name) == 0)
		{
			break;
		}
	}
	if (index == SlFile::ms_auiNumFileSystems[bank])
	{
		return 0;
	}
	if (!fileSystem->CanRemoveWithHandlesLive() && SlFile::ms_pLiveFileHandles != 0)
	{
		for (std::set<SlFileHandle*>::const_iterator it = SlFile::ms_pLiveFileHandles->begin(); it != SlFile::ms_pLiveFileHandles->end(); ++it)
		{
			if ((*it)->m_pFileSystem == fileSystem)
			{
				return 0;
			}
		}
	}
	const unsigned int count = SlFile::ms_auiNumFileSystems[bank];
	for (unsigned int i = index + 1; i < count; ++i)
	{
		SlFile::ms_aaFileSystems[bank][i - 1] = SlFile::ms_aaFileSystems[bank][i];
	}
	SlFile::ms_auiNumFileSystems[bank] = count - 1;
	return fileSystem;
}

// every job of the list not yet finished (state 5) is cancelled and its event handlers (the file handle's and
// the global one) told unless the job is quiet (flag 0x80);
// waiting, until none is in a state other than 2, 4, 5 or 7
void SlFile_CancelJobs(SlFileJobList* jobs, bool wait)
{
	const SlMutexLock lock(SlFile::ms_ClassMutex);
	for (SlFileJobList::iterator it = jobs->begin(); it != jobs->end(); ++it)
	{
		SlAsyncFileJob* const job = *it;
		if (job->GetState() == SlAsyncFileJob::State_Failed)
		{
			continue;
		}
		job->SetJobCancelled();
		if (static_cast<signed char>(job->GetFlags()) < 0)
		{
			continue;
		}
		SlFileEventHandler* const handler = job->GetOwnerPtr()->GetEventHandler();
		if (handler != 0)
		{
			handler->OnEvent(job);
		}
		if (g_SlFile_eventHandler != 0)
		{
			g_SlFile_eventHandler->OnEvent(job);
		}
	}
	if (!wait)
	{
		return;
	}
	bool busy;
	do
	{
		busy = false;
		for (SlFileJobList::iterator it = jobs->begin(); it != jobs->end(); ++it)
		{
			const int state = (*it)->m_state;
			if (state != SlAsyncFileJob::State_Queued && state != SlAsyncFileJob::State_Failed && state != SlAsyncFileJob::State_Done && state != SlAsyncFileJob::State_Cancelled)
			{
				busy = true;
			}
		}
	} while (busy && !jobs->empty());
}

int SlFile::GetJobsToProcess()
{
	return ms_JobsToProcess.Get();
}

void SlFile::IncrementJobsToProcess()
{
	ms_JobsToProcess.Increment();
}

void SlFile::FileThread_Job_Done(SlAsyncFileJob* job)
{
	SlFileHandle* const handle = job->GetOwnerPtr();
	FileThread_Job_CallEventHandler(job);
	job->CleanUp();
	handle->RetireJob(job);
}

void SlFile::FileThread_Job_Cancelled(SlAsyncFileJob* job)
{
	SlFileHandle* const handle = job->GetOwnerPtr();
	if ((handle->GetFlags() & SlFileHandle::kFlag_NotifyCancelled) != 0)
	{
		FileThread_Job_CallEventHandler(job);
		job->CleanUp();
		handle->RetireJob(job);
	}
	else
	{
		if (g_SlFile_eventHandler != 0)
		{
			g_SlFile_eventHandler->OnEvent(job);
		}
		job->CleanUp();
		handle->RetireJob(job);
	}
}

void SlFile::FileThread_Job_Failed(SlAsyncFileJob* job)
{
	SlFileHandle* const handle = job->GetOwnerPtr();
	FileThread_Job_CallEventHandler(job);
	if (job->GetState() == SlAsyncFileJob::State_Failed)
	{
		handle->CancelJobs(true);
		job->CleanUp();
		handle->RetireJob(job);
	}
}

SlFileHandle* SlFile::OpenBinary(const SlStringT<char>& name, unsigned int flags, const SlFileDevice& device, unsigned int priority, SlFileEventHandler* eventHandler)
{
	SlFileHandle* handle = 0;
	{
		const SlMutexLock lock(ms_ClassMutex);
		for (unsigned int i = 0; i < ms_auiNumFileSystems[device]; ++i)
		{
			FileSystem& slot = ms_aaFileSystems[device][ms_auiNumFileSystems[device] - 1 - i];
			if (!slot.m_enabled)
			{
				continue;
			}
			handle = slot.m_pFileSystem->CreateFileHandle(name, flags);
			if (handle != 0)
			{
				handle->SetFileSystem(slot.m_pFileSystem);
				break;
			}
		}
		if (handle == 0)
		{
			return 0;
		}
		ms_pLiveFileHandles->insert(handle);
		handle->SetJobPriority(priority);
		handle->SetEventHandler(eventHandler);
	}
	handle->Open(flags);
	return handle;
}

// the first job taken out of a list without the lock (the original takes the list in EDI)
SlAsyncFileJob* SlFileJobList_PopFrontUnlocked(SlFileJobList* jobs)
{
	if (jobs->size() == 0)
	{
		return 0;
	}
	SlAsyncFileJob* const job = jobs->front();
	if (job == 0)
	{
		return 0;
	}
	jobs->pop_front();
	return job;
}

// every job of the list given back to the job pool
void SlFile_DestroyJobList(SlFileJobList* list)
{
	if (list == 0)
	{
		return;
	}
	for (SlAsyncFileJob* job = SlFileJobList_PopFrontUnlocked(list); job != 0; job = SlFileJobList_PopFrontUnlocked(list))
	{
		g_SlFile_allocator.m_pFree(job);
	}
}

void SlFile::DeleteHandle(SlFileHandle* handle)
{
	if (handle == 0)
	{
		return;
	}
	handle->WaitForJobs();
	{
		const SlMutexLock lock(ms_ClassMutex);
		ms_pLiveFileHandles->erase(handle);
	}
	delete handle;
}

SlAsyncFileJob* SlFile::GetJobPtr(SlFileHandle* handle, SlAsyncFileJob::SlAsyncFileJob_Op op)
{
	void* memory = SlFileJobList_PopFront(ms_pAsyncJobPool);
	if (memory == 0)
	{
		memory = g_SlFile_allocator.m_pAllocLow(0x28, 0x10);
	}
	SlAsyncFileJob* const job = new (memory) SlAsyncFileJob(handle, op);
	job->SetState(SlAsyncFileJob::State_Initialising);
	return job;
}

// the handle's handler and the library's, unless the job is silent
void SlFile::FileThread_Job_CallEventHandler(SlAsyncFileJob* job)
{
	if ((job->GetFlags() & SlFileHandle::kFlag_Silent) == 0)
	{
		SlFileEventHandler* const handler = job->GetOwnerPtr()->GetEventHandler();
		if (handler != 0)
		{
			handler->OnEvent(job);
		}
		if (g_SlFile_eventHandler != 0)
		{
			g_SlFile_eventHandler->OnEvent(job);
		}
	}
}

void SlFile::DispatchJob(SlAsyncFileJob* job)
{
	SlFileJobList_PushBack(&g_SlFile_jobQueues[job->GetOwnerPtr()->m_priority], job);
	g_SlFile_wakeSemaphore.Signal();
}

void SlFile::RetireJob(SlAsyncFileJob* job)
{
	SlFileJobList_PushBack(ms_pAsyncJobPool, job);
	ms_JobsToProcess.Decrement();
}

void SlFile::FileThread_Job_Processing(SlAsyncFileJob* job)
{
	SlFileHandle* const handle = job->GetOwnerPtr();
	unsigned int step = job->GetSizeOfDataToProcess();
	const unsigned int chunk = job->GetJobChunkSize();
	if (chunk < step)
	{
		step = chunk;
	}
	handle->SetPositionInFile(handle->GetPositionInFile() + step);
	g_SlFile_bytesRead += step;
	job->SetDataPtr(static_cast<char*>(job->GetDataPtr()) + step);
	FileThread_Job_CallEventHandler(job);
	job->SetSizeOfDataToProcess(job->GetSizeOfDataToProcess() - step);
	if (job->GetSizeOfDataToProcess() != 0)
	{
		job->SetState(SlAsyncFileJob::State_Queued);
		DispatchJob(job);
		return;
	}
	job->SetState(SlAsyncFileJob::State_Done);
	FileThread_Job_Done(job);
}

void SlFile::FileThread_Job_Postponed(SlAsyncFileJob* job)
{
	FileThread_Job_CallEventHandler(job);
	job->SetState(SlAsyncFileJob::State_Queued);
	DispatchJob(job);
}

// The file thread: sleeps on its light semaphore, takes the oldest job of the highest non-empty
// priority queue, does one step of the job through its handle's slots (a read or a write by a
// chunk at a time), then acts on the state that left: 3 processing, 4 done, 5 failed, 6 try again
// (back in the queue), 7 cancelled. On quit it releases the "done" semaphore for Shutdown.
unsigned int SlFile::FileThread(void*)
{
	g_tlsThreadLocalStorage.m_threadType = 3;
	g_SlFile_wakeSemaphore.Wait();
	while (g_SlFile_quit == 0)
	{
		// the next job, the highest priority first (written out: one unlock after the loop, PC 0x006088C3)
		SlAsyncFileJob* job = 0;
		{
			const SlMutexLock lock(SlFile::ms_ClassMutex);
			for (int priority = 4; priority >= 0; --priority)
			{
				SlFileJobList& queue = g_SlFile_jobQueues[priority];
				if (queue.size() != 0)
				{
					job = queue.front();
					if (job != 0)
					{
						queue.pop_front();
						break;
					}
				}
			}
		}
		if (job == 0)
		{
			if (g_SlFile_quit != 0)
			{
				break;
			}
			g_SlFile_wakeSemaphore.Wait();
			continue;
		}
		if (job->GetJobCancelled() != 0)
		{
			job->SetOp(SlAsyncFileJob::Op_Cancel);
			job->SetState(SlAsyncFileJob::State_Cancelled);
		}
		else
		{
			job->SetState(SlAsyncFileJob::State_Processing);
		}
		SlFileHandle* const handle = job->GetOwnerPtr();
		switch (job->GetOp())
		{
		case SlAsyncFileJob::Op_Open:
		{
			const unsigned int result = handle->FileThread_Open();
			switch (result)
			{
			case SlFileHandle::kResult_Ok:
				handle->SetLastStatus(0);
				handle->SetLastOperation(SlAsyncFileJob::Op_Open);
				job->SetState(SlAsyncFileJob::State_Done);
				break;
			case SlFileHandle::kResult_Retry:
				job->SetState(SlAsyncFileJob::State_Postponed);
				break;
			default:
				handle->SetLastStatus(1);
				handle->SetLastOperation(SlAsyncFileJob::Op_Open);
				job->SetState(SlAsyncFileJob::State_Failed);
				break;
			}
			break;
		}
		case SlAsyncFileJob::Op_Close:
		{
			const unsigned int result = handle->FileThread_Close();
			switch (result)
			{
			case SlFileHandle::kResult_Ok:
				handle->SetLastStatus(0);
				handle->SetLastOperation(SlAsyncFileJob::Op_Close);
				job->SetState(SlAsyncFileJob::State_Done);
				break;
			case SlFileHandle::kResult_Retry:
				job->SetState(SlAsyncFileJob::State_Postponed);
				break;
			default:
				handle->SetLastStatus(7);
				handle->SetLastOperation(SlAsyncFileJob::Op_Close);
				job->SetState(SlAsyncFileJob::State_Failed);
				break;
			}
			break;
		}
		case SlAsyncFileJob::Op_Read:
		{
			const unsigned int remaining = job->GetSizeOfDataToProcess();
			const unsigned int chunk = job->GetJobChunkSize();
			const unsigned int result = handle->FileThread_Read(job->GetDataPtr(), remaining <= chunk ? remaining : chunk);
			switch (result)
			{
			case SlFileHandle::kResult_Ok:
				handle->SetLastStatus(0);
				handle->SetLastOperation(SlAsyncFileJob::Op_Read);
				job->SetState(SlAsyncFileJob::State_Processing);
				break;
			case SlFileHandle::kResult_Retry:
				job->SetState(SlAsyncFileJob::State_Postponed);
				break;
			default:
				handle->SetLastStatus(4);
				handle->SetLastOperation(SlAsyncFileJob::Op_Read);
				job->SetState(SlAsyncFileJob::State_Failed);
				break;
			}
			break;
		}
		case SlAsyncFileJob::Op_Write:
		{
			const unsigned int remaining = job->GetSizeOfDataToProcess();
			const unsigned int chunk = job->GetJobChunkSize();
			const unsigned int result = handle->FileThread_Write(job->GetDataPtr(), remaining <= chunk ? remaining : chunk);
			switch (result)
			{
			case SlFileHandle::kResult_Ok:
				handle->SetLastStatus(0);
				handle->SetLastOperation(SlAsyncFileJob::Op_Write);
				job->SetState(SlAsyncFileJob::State_Processing);
				break;
			case SlFileHandle::kResult_Retry:
				job->SetState(SlAsyncFileJob::State_Postponed);
				break;
			default:
				handle->SetLastStatus(5);
				handle->SetLastOperation(SlAsyncFileJob::Op_Write);
				job->SetState(SlAsyncFileJob::State_Failed);
				break;
			}
			break;
		}
		case SlAsyncFileJob::Op_Seek:
		{
			const unsigned int size = job->GetSizeOfData();
			const unsigned int result = handle->FileThread_Seek(size);
			switch (result)
			{
			case SlFileHandle::kResult_Ok:
				handle->SetLastStatus(0);
				handle->SetLastOperation(SlAsyncFileJob::Op_Seek);
				job->SetState(SlAsyncFileJob::State_Done);
				break;
			case SlFileHandle::kResult_Retry:
				job->SetState(SlAsyncFileJob::State_Postponed);
				break;
			default:
				handle->SetLastStatus(3);
				handle->SetLastOperation(SlAsyncFileJob::Op_Seek);
				job->SetState(SlAsyncFileJob::State_Failed);
				break;
			}
			break;
		}
		default:
			break;
		}
		if (job->GetJobCancelled() != 0)
		{
			job->SetOp(SlAsyncFileJob::Op_Cancel);
			job->SetState(SlAsyncFileJob::State_Cancelled);
		}
		if (job->GetState() != SlAsyncFileJob::State_Postponed && (job->GetFlags() & SlFileHandle::kFlag_DeleteWhenDone) != 0)
		{
			handle->m_flags |= SlFileHandle::kFlag_DeleteWhenDone;
		}
		switch (job->GetState())
		{
		case SlAsyncFileJob::State_Processing:
			FileThread_Job_Processing(job);
			break;
		case SlAsyncFileJob::State_Done:
			FileThread_Job_Done(job);
			break;
		case SlAsyncFileJob::State_Failed:
			FileThread_Job_Failed(job);
			break;
		case SlAsyncFileJob::State_Postponed:
			FileThread_Job_Postponed(job);
			break;
		case SlAsyncFileJob::State_Cancelled:
			FileThread_Job_Cancelled(job);
			break;
		}
		++g_SlFile_jobsProcessed;
	}
	g_SlFile_doneSemaphore.Signal();
	return 0;
}

void SlFile::Init(SlAllocator::HeapAllocator& allocator)
{
	g_SlFile_allocator = allocator;
	SlFile_Platform::Init();
	void* const pool = g_SlFile_allocator.m_pAllocLow(sizeof(SlFileJobList), 0x10);
	ms_pAsyncJobPool = new (pool) SlFileJobList();
	SlFileJobList* const queues = static_cast<SlFileJobList*>(g_SlFile_allocator.m_pAllocLow(5 * sizeof(SlFileJobList), 0x10));
	if (queues != 0)
	{
		for (unsigned int i = 0; i < 5; ++i)
		{
			new (queues + i) SlFileJobList();
		}
	}
	g_SlFile_jobQueues = queues;
	void* const set = g_SlFile_allocator.m_pAllocLow(sizeof(std::set<SlFileHandle*>), 0x10);
	ms_pLiveFileHandles = new (set) std::set<SlFileHandle*>();
	g_SlFile_wakeSemaphore.Create(0x7FFFFFFF, 0);
	g_SlFile_doneSemaphore.Create(1, 0);
	SlThreadCreationParams creation = { &SlFile::FileThread, 0, 0, "SlFile", -99999, 0x80000000 };
	SlFile_Platform::AdjustThreadDefaults(creation);
	g_SlFile_thread.Start(creation);
	g_SlFile_running = 1;
}

void SlFile::Shutdown()
{
	if (g_bExitGameRequestReceived == 0)
	{
		while (g_SlFile_running != 0 && !SlFile_IsReady())
		{
			Sleep(10);
		}
	}
	for (std::set<SlFileHandle*>::iterator it = ms_pLiveFileHandles->begin(); it != ms_pLiveFileHandles->end(); ++it)
	{
		(*it)->CancelJobs(true);
	}
	g_SlFile_running = 0;
	g_SlFile_quit = 1;
	g_SlFile_wakeSemaphore.Signal();
	g_SlFile_doneSemaphore.Wait();
	g_SlFile_thread.Wait(-1);
	g_SlFile_eventHandler = 0;
	for (unsigned int i = 0; i < 5; ++i)
	{
		while (g_SlFile_jobQueues[i].size() != 0)
		{
			SlAsyncFileJob* const job = SlFileJobList_PopFront(&g_SlFile_jobQueues[i]);
			if (job != 0)
			{
				g_SlFile_allocator.m_pFree(job);
			}
		}
	}
	while (ms_pLiveFileHandles->size() != 0)
	{
		SlFileHandle* handle = *ms_pLiveFileHandles->begin();
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlFile.cpp", 0xA0);
		SlDebugPrintf(SlDebugLevel_Error, "SlFile: Handle still undeleted: (SlFileHandle *)0x%p: \"%s\"\n", handle, handle->GetPathAndFilename().AsChar());
		handle->WaitForJobs();
		{
			const SlMutexLock lock(ms_ClassMutex);
			ms_pLiveFileHandles->erase(handle);
		}
		delete handle;
	}
	std::set<SlFileHandle*>* const handles = ms_pLiveFileHandles;
	handles->~set();
	g_SlFile_allocator.m_pFree(handles);
	ms_pLiveFileHandles = 0;
	SlFile_DestroyJobList(ms_pAsyncJobPool);
	if (ms_pAsyncJobPool != 0)
	{
		ms_pAsyncJobPool->~SlFileJobList();
		g_SlFile_allocator.m_pFree(ms_pAsyncJobPool);
	}
	ms_pAsyncJobPool = 0;
	for (int i = 0; i < 5; ++i)
	{
		SlFile_DestroyJobList(&g_SlFile_jobQueues[i]);
	}
	g_SlFile_allocator.DestructArray(g_SlFile_jobQueues, 5);
	g_SlFile_jobQueues = 0;
	SlFile_Platform::Shutdown();
	const SlMutexLock lock(ms_ClassMutex);
	for (int bank = 0; bank < 5; ++bank)
	{
		while (ms_auiNumFileSystems[bank] > 0)
		{
			SlFileSystem* const removed = SlFile_RemoveOneFileSystem(bank, ms_aaFileSystems[bank][0].m_pFileSystem->GetName());
			delete removed;
		}
	}
}

inline bool operator<(const SlStringT<char>& left, const SlStringT<char>& right)
{
	return left.AsChar() < right.AsChar();
}

void SlFile::GetThingNamesInDirectory(void(SlFileSystem::* get)(SlStringVectorT*, const SlStringT<char>&) const, SlStringVectorT* namesOut, const SlStringT<char>& directory)
{
	SlStringVectorT names;
	{
		const SlMutexLock lock(ms_ClassMutex);
		for (unsigned int i = ms_auiNumFileSystems[1]; i > 0; --i)
		{
			const FileSystem& slot = ms_aaFileSystems[1][i - 1];
			if (slot.m_enabled)
			{
				(slot.m_pFileSystem->*get)(&names, directory);
			}
		}
	}
	std::sort(names.begin(), names.end());
	SlStringVectorT& out = *namesOut;
	out.insert(out.end(), names.begin(), std::unique(names.begin(), names.end()));
}

// The calls PopulateAFileList makes to get its names.
void SlFile::GetFileNamesInDirectory(SlStringVectorT* names, const SlStringT<char>& directory)
{
	GetThingNamesInDirectory(&SlFileSystem::GetFileNamesInDirectory, names, directory);
}

// the directories in a directory added to a list (each file system's slot 7, through its vcall thunk)
void PopulateAFileList(::std::vector<SlStringT<char> >* list, const SlStringT<char>& directory)
{
	SlFile::GetThingNamesInDirectory(&SlFileSystem::GetDirectoryNamesInDirectory, list, directory);
}
