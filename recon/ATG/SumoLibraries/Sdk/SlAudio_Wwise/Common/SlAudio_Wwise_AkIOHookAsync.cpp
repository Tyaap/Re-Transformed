// The game's deferred low-level I/O for Wwise (SlAudio_Wwise/Common/SlAudio_Wwise_LowLevelIO.h): a file
// location resolver and a deferred I/O hook over the engine's asynchronous files. Each open file
// gets an event handler from a fixed-size Wwise pool (as many as the device's concurrent
// transfers); the handler passes the file's job results back to the stream manager's callbacks.
// A closed file is queued (twice the transfers) and deleted by PurgeDeleteQueue once its jobs are
// over. The one instance is the file package version, SlAudio_Wwise::ms_IOHookAsync.
// A file the hook opens has the engine's file handle as its custom parameter (4 bytes), so the
// file package layer above takes it for a packaged file (IsInPackage: a custom parameter size)
// and never passes its Close on: the files stay open.
#include "SlAudio_Wwise_AkIOHookAysnc.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlAudio_Wwise_LowLevelIO.h"
#include "SlFile/Common/SlFileDevice.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlMutex.h"
#include "SlAudio_Wwise.h"
#include "SlCore/Common/SlDebug.h"
#include "SlCore/Common/SlString.h"
#include <new>
#include <string.h>
#include <windows.h>

AkMemPoolId SlAudio_Wwise_AkIOHookAysnc::m_poolID = AK_INVALID_POOL_ID;  // 0x00B0AFD4  SlAudio_Wwise_AkIOHookAysnc::m_poolID (AK_INVALID_POOL_ID)
unsigned int SlAudio_Wwise_AkIOHookAysnc::m_uCurrentJobs;  // 0x00BC4C24
SlMutex SlAudio_Wwise_AkIOHookAysnc::ms_MemPoolLock;  // 0x00BC4C28  SlAudio_Wwise_AkIOHookAysnc::ms_MemPoolLock

// a stream device of the deferred, lined-up kind on this hook; the hook becomes the location
// resolver unless there is one; a pool of event handlers, one per concurrent transfer
AKRESULT SlAudio_Wwise_AkIOHookAysnc::Init(const AkDeviceSettings& deviceSettings)
{
	if (deviceSettings.uSchedulerTypeFlags != AK_SCHEDULER_DEFERRED_LINED_UP)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookAysnc I/O hook only works with AK_SCHEDULER_DEFERRED_LINED_UP devices");
		return AK_Fail;
	}
	if (AK::StreamMgr::GetFileLocationResolver() == 0)
	{
		AK::StreamMgr::SetFileLocationResolver(this);
	}
	m_deviceID = AK::StreamMgr::CreateDevice(deviceSettings, this);
	if (m_deviceID == AK_INVALID_DEVICE_ID)
	{
		return AK_Fail;
	}
	SlAudio_Wwise_AkIOHookAysnc::m_poolID = AK::MemoryMgr::CreatePool(0, deviceSettings.uMaxConcurrentIO * sizeof(SlAudio_Wwise_AkIOFileEventHandler),
		sizeof(SlAudio_Wwise_AkIOFileEventHandler), AkMalloc | AkFixedSizeBlocksMode);
	if (SlAudio_Wwise_AkIOHookAysnc::m_poolID == AK_INVALID_POOL_ID)
	{
		return AK_Fail;
	}
	AK::MemoryMgr::SetPoolName(SlAudio_Wwise_AkIOHookAysnc::m_poolID, L"Deferred I/O hook");
	m_uMaxJobs = deviceSettings.uMaxConcurrentIO;
	m_uMaxDeleteQueue = deviceSettings.uMaxConcurrentIO * 2;
	m_ppDeleteQueue = new SlFileHandle * [m_uMaxDeleteQueue];
	memset(m_ppDeleteQueue, 0, m_uMaxDeleteQueue * sizeof(SlFileHandle*));
	return AK_Success;
}

void SlAudio_Wwise_AkIOHookAysnc::Term()
{
	if (AK::StreamMgr::GetFileLocationResolver() == this)
	{
		AK::StreamMgr::SetFileLocationResolver(0);
	}
	AK::StreamMgr::DestroyDevice(m_deviceID);
	if (SlAudio_Wwise_AkIOHookAysnc::m_poolID != AK_INVALID_POOL_ID)
	{
		AK::MemoryMgr::DestroyPool(SlAudio_Wwise_AkIOHookAysnc::m_poolID);
		SlAudio_Wwise_AkIOHookAysnc::m_poolID = AK_INVALID_POOL_ID;
	}
}

// The deferred hook: each transfer is a seek and a read or write job of the file, the transfer
// being the jobs' user data.
AKRESULT SlAudio_Wwise_AkIOHookAysnc::Read(AkFileDesc& fileDesc, const AkIoHeuristics&, AkAsyncIOTransferInfo& transferInfo)
{
	SlFileHandle* const file = static_cast<SlFileHandle*>(fileDesc.pCustomParam);
	if (file == 0)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookAysnc::Read Invalid File Handle \n");
		return AK_Fail;
	}
	file->Seek(static_cast<unsigned int>(transferInfo.uFilePosition), 0, &transferInfo);
	file->Read(transferInfo.pBuffer, transferInfo.uRequestedSize, 0, 0, &transferInfo);
	return AK_Success;
}

AKRESULT SlAudio_Wwise_AkIOHookAysnc::Write(AkFileDesc& fileDesc, const AkIoHeuristics&, AkAsyncIOTransferInfo& transferInfo)
{
	SlFileHandle* const file = static_cast<SlFileHandle*>(fileDesc.pCustomParam);
	if (file == 0)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookAysnc::Write Invalid File Handle \n");
		return AK_Fail;
	}
	file->Write(transferInfo.pBuffer, transferInfo.uBufferSize, transferInfo.uRequestedSize, 0, &transferInfo);
	return AK_Success;
}

// only a cancel of all the file's transfers does anything: the file's jobs are cancelled
void SlAudio_Wwise_AkIOHookAysnc::Cancel(AkFileDesc& fileDesc, AkAsyncIOTransferInfo&, bool& cancelAllTransfersForThisFile)
{
	if (cancelAllTransfersForThisFile && static_cast<SlFileHandle*>(fileDesc.pCustomParam) != 0)
	{
		static_cast<SlFileHandle*>(fileDesc.pCustomParam)->CancelJobs(true);
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookAysnc::Cancel Cancelled jobs \n");
	}
}

AkUInt32 SlAudio_Wwise_AkIOHookAysnc::GetBlockSize(AkFileDesc&)
{
	return 1;
}

// the close is a job too: the event handler queues the file for deletion when it is done
AKRESULT SlAudio_Wwise_AkIOHookAysnc::Close(AkFileDesc& fileDesc)
{
	SlFileHandle* const file = static_cast<SlFileHandle*>(fileDesc.pCustomParam);
	if (file == 0)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookAysnc::Close Invalid File Handle \n");
		return AK_Fail;
	}
	file->Close(0, 0);
	return AK_Success;
}

// Event handlers and closed files.
void SlAudio_Wwise_AkIOHookAysnc::AddToDeleteQueue(SlFileHandle* file)
{
	for (unsigned int i = 0; i < m_uMaxDeleteQueue; ++i)
	{
		if (m_ppDeleteQueue[i] == 0)
		{
			m_ppDeleteQueue[i] = file;
			return;
		}
	}
}

// a failed or cancelled job (other than a seek) fails or cancels its transfer; a finished read
// or write completes it; a finished close queues the file for deletion
void SlAudio_Wwise_AkIOFileEventHandler::OnEvent(SlAsyncFileJob* job)
{
	if (job == 0)
	{
		return;
	}
	if (job->GetState() == SlAsyncFileJob::State_Failed || job->GetState() == SlAsyncFileJob::State_Cancelled || job->GetJobCancelled() != 0)
	{
		AkAsyncIOTransferInfo* const transferInfo = static_cast<AkAsyncIOTransferInfo*>(job->GetUserDataPtr());
		if (transferInfo != 0 && job->GetOp() != SlAsyncFileJob::Op_Seek)
		{
			transferInfo->pCallback(transferInfo, job->GetState() == SlAsyncFileJob::State_Failed ? AK_Fail : AK_Cancelled);
		}
		return;
	}
	switch (job->GetOp())
	{
	case SlAsyncFileJob::Op_Close:
		if (job->GetState() == SlAsyncFileJob::State_Done && job->GetOwnerPtr()->GetLastStatus() == 0)
		{
			SlAudio_Wwise::ms_IOHookAsync.AddToDeleteQueue(m_pFile);
		}
		break;
	case SlAsyncFileJob::Op_Read:
	case SlAsyncFileJob::Op_Write:
		if (job->GetState() == SlAsyncFileJob::State_Done)
		{
			AkAsyncIOTransferInfo* const transferInfo = static_cast<AkAsyncIOTransferInfo*>(job->GetUserDataPtr());
			if (transferInfo != 0)
			{
				transferInfo->pCallback(transferInfo, job->GetOwnerPtr()->GetLastStatus() == 0 ? AK_Success : AK_Fail);
			}
		}
		break;
	}
}

// a handler from the pool (the count of handlers in use is checked against the transfers)
SlAudio_Wwise_AkIOFileEventHandler* SlAudio_Wwise_AkIOHookAysnc::GetFreeEventHandler()
{
	const SlMutexLock lock(SlAudio_Wwise_AkIOHookAysnc::ms_MemPoolLock);
	++SlAudio_Wwise_AkIOHookAysnc::m_uCurrentJobs;
	if (SlAudio_Wwise_AkIOHookAysnc::m_uCurrentJobs > m_uMaxJobs)
	{
		SlDebugPrintfNoLevel("\n SlAudio_Wwise_AkIOHookAysnc::GetFreeEventHandler(), Number of concurrent jobs is %d, shouldnt be larger then %d",
			SlAudio_Wwise_AkIOHookAysnc::m_uCurrentJobs, m_uMaxJobs);
	}
	void* const block = AK::MemoryMgr::GetBlock(SlAudio_Wwise_AkIOHookAysnc::m_poolID);
	if (block == 0)
	{
		return 0;
	}
	SlAudio_Wwise_AkIOFileEventHandler* const handler = new (block) SlAudio_Wwise_AkIOFileEventHandler;
	handler->m_pFile = 0;
	return handler;
}

// the queued files with no jobs left are deleted and their handlers go back to the pool
void SlAudio_Wwise_AkIOHookAysnc::PurgeDeleteQueue()
{
	for (unsigned int i = 0; i < m_uMaxDeleteQueue; ++i)
	{
		SlFileHandle* const file = m_ppDeleteQueue[i];
		if (file == 0 || file->GetJobCount() != 0)
		{
			continue;
		}
		SlFileEventHandler* const handler = file->GetEventHandlerPtr();
		SlFile::DeleteHandle(file);
		{
			const SlMutexLock lock(SlAudio_Wwise_AkIOHookAysnc::ms_MemPoolLock);
			--SlAudio_Wwise_AkIOHookAysnc::m_uCurrentJobs;
			AK::MemoryMgr::ReleaseBlock(SlAudio_Wwise_AkIOHookAysnc::m_poolID, handler);
		}
		m_ppDeleteQueue[i] = 0;
	}
}

// Set up and shut down.
SlAudio_Wwise_AkIOHookAysnc::SlAudio_Wwise_AkIOHookAysnc()
	: m_uMaxJobs(0), m_uMaxDeleteQueue(0), m_ppDeleteQueue(0), m_deviceID(AK_INVALID_DEVICE_ID)
{
}

SlAudio_Wwise_AkIOHookAysnc::~SlAudio_Wwise_AkIOHookAysnc()
{
	if (m_ppDeleteQueue != 0)
	{
		operator delete[](m_ppDeleteQueue);
	}
}

// a file opened with its own event handler; the descriptor gets its size, the handle as its
// custom parameter and the device
AKRESULT SlAudio_Wwise_AkIOHookAysnc::OpenBinary(AkFileDesc& fileDesc, AkOpenMode openMode, SlStringT<char> path)
{
	unsigned int flags = 0;
	switch (openMode)
	{
	case AK_OpenModeRead:
		flags = SlFileHandle::kFlag_Read;
		break;
	case AK_OpenModeWrite:
		flags = SlFileHandle::kFlag_Write;
		break;
	case AK_OpenModeWriteOvrwr:
		flags = SlFileHandle::kFlag_Create;
		break;
	case AK_OpenModeReadWrite:
		flags = SlFileHandle::kFlag_Read | SlFileHandle::kFlag_Write;
		break;
	}
	SlAudio_Wwise_AkIOFileEventHandler* const handler = GetFreeEventHandler();
	if (handler == 0)
	{
		return AK_Fail;
	}
	SlFileDevice device = SlFileDevice_Disk;
	SlFileHandle* const file = SlFile::OpenBinary(path, flags, device, kSlFile_JobPriority, handler);
	if (file == 0)  // not in the original: the test (its size was read first), and the handler going back to the pool
	{
		const SlMutexLock lock(SlAudio_Wwise_AkIOHookAysnc::ms_MemPoolLock);
		--SlAudio_Wwise_AkIOHookAysnc::m_uCurrentJobs;
		AK::MemoryMgr::ReleaseBlock(SlAudio_Wwise_AkIOHookAysnc::m_poolID, handler);
		return AK_Fail;
	}
	handler->m_pFile = file;
	fileDesc.hFile = 0;
	fileDesc.deviceID = m_deviceID;
	fileDesc.iFileSize = file->GetSize();
	fileDesc.uSector = 0;
	fileDesc.pCustomParam = file;
	fileDesc.uCustomParamSize = kPackageBlockSize;
	return AK_Success;
}

// by name: the name in the bank or stream directory, if the file is there
AKRESULT SlAudio_Wwise_AkIOHookAysnc::Open(const AkOSChar* fileName, AkOpenMode openMode, AkFileSystemFlags* flags, bool&, AkFileDesc& fileDesc)
{
	SlStringT<char> name;
	SlStringT<char> path;
	SlAudio_Wwise_AkIOHook_Platform_ConvertAkOCharToSlString8(fileName, name);
	m_location.GetFullFilePath(name, path, flags, openMode);
	SlFileDevice device = SlFileDevice_Disk;
	if (!SlFile::DoesFileExist(path, device))
	{
		return AK_Fail;
	}
	return OpenBinary(fileDesc, openMode, path);
}

// by id; a synchronous open is left to the caller (success, nothing opened)
AKRESULT SlAudio_Wwise_AkIOHookAysnc::Open(AkFileID fileID, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc)
{
	if (syncOpen == true)
	{
		return AK_Success;
	}
	SlStringT<char> path;
	m_location.GetFullFilePath(fileID, path, flags, openMode);
	SlFileDevice device = SlFileDevice_Disk;
	if (!SlFile::DoesFileExist(path, device))
	{
		return AK_Fail;
	}
	return OpenBinary(fileDesc, openMode, path);
}

void SlAudio_Wwise_AkIOHook_Platform_ConvertAkOCharToSlString8(const wchar_t* text, SlStringT<char>& string)
{
	SlStringT<wchar_t> wide;
	wide.Sprintf(text);
	SlString16toSlString(wide, string);
}
