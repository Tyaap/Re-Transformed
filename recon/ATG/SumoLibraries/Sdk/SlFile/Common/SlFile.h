#pragma once

extern unsigned int Sl_File_Version;  // 0x00B12764 the resource file version the loaders accept
#include "SlCore/Common/SlStringT.h"
#include "SlFileDevice.h"
#include "SlFileAsyncJob.h"
#include "SlFileSystem.h"
#include "set"
#include "SlParticle/Common/SlInterlockedS32.h"

class SlSemaphoreSlow;
class SlThread_Platform;

class SlFileEventHandler;
class SlFileHandle;
class SlFileJobList;
class SlMutex;
namespace SlAllocator { class HeapAllocator; }

class SlFile
{
public:
	static SlFileHandle* OpenBinary(const SlStringT<char>& name, unsigned int flags, const SlFileDevice& device, unsigned int priority,
		SlFileEventHandler* eventHandler);  // 0x00607A50
	static SlAsyncFileJob* GetJobPtr(SlFileHandle* handle, SlAsyncFileJob::SlAsyncFileJob_Op op);  // 0x006081E0
	static void GetThingNamesInDirectory(void (SlFileSystem::*)(std::vector<SlStringT<char>>*, const SlStringT<char>&) const, std::vector<SlStringT<char>>*,
		const SlStringT<char>&);  // 0x00609310
	static void GetFileNamesInDirectory(std::vector<SlStringT<char>>*, const SlStringT<char>&);  // 0x00609410
	static SlFileJobList* ms_pAsyncJobPool;  // 0x00BC59B0
	static SlMutex ms_ClassMutex;  // 0x00BC59C8
	static std::set<SlFileHandle*>* ms_pLiveFileHandles;  // 0x00BC59B4
	static SlInterlockedS32 ms_JobsToProcess;  // 0x00BC5DE8
	static unsigned int ms_auiNumFileSystems[5];  // 0x00BC5984
	struct FileSystem
	{
		FileSystem() : m_pFileSystem(0), m_enabled(false) {}
		SlFileSystem* m_pFileSystem;
		bool m_enabled;
		unsigned char m_pad[3];
	};
	static FileSystem ms_aaFileSystems[5][25];  // 0x00BC5A00
	static bool DoesThingExist(FileSystem* slots, unsigned int count, bool (SlFileSystem::*test)(const SlStringT<char>&) const, const SlStringT<char>& name);  // 0x006062C0
	static void FileThread_Job_CallEventHandler(SlAsyncFileJob* job);
	static void FileThread_Job_Postponed(SlAsyncFileJob* job);
	static int GetDefaultChunkSize();  // 0x006062B0
	static bool DoesDirectoryExist(const SlStringT<char>& name);  // 0x006065E0
	static unsigned char DoesFileExist(const SlStringT<char>& name, SlFileDevice device);  // 0x00606660
	static int GetJobsToProcess();  // 0x006066F0
	static void IncrementJobsToProcess();  // 0x00606700
	static void FileThread_Job_Done(SlAsyncFileJob* job);  // 0x00606710
	static void FileThread_Job_Cancelled(SlAsyncFileJob* job);  // 0x00606770
	static void FileThread_Job_Failed(SlAsyncFileJob* job);  // 0x006067E0
	static void DeleteHandle(SlFileHandle* handle);  // 0x00608130
	static void DispatchJob(SlAsyncFileJob* job);  // 0x00608660
	static void RetireJob(SlAsyncFileJob* job);  // 0x006086E0
	static void FileThread_Job_Processing(SlAsyncFileJob* job);  // 0x00608710
	static unsigned int FileThread(void*);  // 0x006087F0
	static void Init(SlAllocator::HeapAllocator& allocator);  // 0x00608C90
	static void Shutdown();  // 0x00608F30
	static int ms_Open;  // 0x00BC59A8
	static SlFileJobList* ms_pJobsInFlight;  // 0x00BC5980
	static SlSemaphoreSlow ms_WorkToDoSemaphore;  // 0x00BC5DEC
	static unsigned long long ms_uiBytesRead;  // 0x00BC59A0
	static unsigned int ms_uiJobsProcessed;  // 0x00BC599C
	static SlThread_Platform ms_Thread;  // 0x00B12780
	static unsigned int ms_uiDefaultChunkSize;  // 0x00BC5998
};

bool SlFile_IsReady();  // 0x00606510
void SlFile_CancelJobs(SlFileJobList* jobs, bool wait);  // 0x00607BA0
void SlFile_DestroyJobList(SlFileJobList* list);  // 0x006080C0
void PopulateAFileList(std::vector<SlStringT<char> >* list, const SlStringT<char>& directory);  // 0x00609430

extern SlAllocator::HeapAllocator g_SlFile_allocator;  // 0x00BC59BC  the library's copy of the heap allocator (SlFile::Init)
