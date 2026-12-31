// The game's blocking low-level I/O for Wwise (SlAudio_Wwise/Common/SlAudio_Wwise_LowLevelIO.h), the twin
// of SlAudio_Wwise_AkIOHookAysnc: a file location resolver and a blocking I/O hook whose transfers
// wait for the engine's file jobs. With deferred opening an asynchronous open only fills in the
// device and leaves the file to be opened later, synchronously. The one instance is the file
// package version.
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlAudio_Wwise_LowLevelIO.h"
#include "SlFile/Common/SlFileDevice.h"
#include "SlCore/Common/SlStringT.h"
#include "SlCore/Common/SlDebug.h"
#include "SlAudio_Wwise_AkIOHookAysnc.h"
#include <new>

// The blocking hook.
AKRESULT SlAudio_Wwise_AkIOHookBlocking::Read(AkFileDesc& fileDesc, const AkIoHeuristics&, void* buffer, AkIOTransferInfo& transferInfo)
{
	SlFileHandle* const file = static_cast<SlFileHandle*>(fileDesc.pCustomParam);
	if (file == 0)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookBlocking::Read Invalid File Handle \n");
		return AK_Fail;
	}
	file->Seek(static_cast<unsigned int>(transferInfo.uFilePosition), SlFileHandle::kFlag_Wait, 0);
	file->Read(buffer, transferInfo.uBufferSize, transferInfo.uRequestedSize, SlFileHandle::kFlag_Wait, 0);
	return AK_Success;
}

AKRESULT SlAudio_Wwise_AkIOHookBlocking::Write(AkFileDesc& fileDesc, const AkIoHeuristics&, void* data, AkIOTransferInfo& transferInfo)
{
	SlFileHandle* const file = static_cast<SlFileHandle*>(fileDesc.pCustomParam);
	if (file == 0)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookBlocking::Write Invalid File Handle \n");
		return AK_Fail;
	}
	file->Write(data, transferInfo.uBufferSize, transferInfo.uRequestedSize, 0, 0);
	return AK_Success;
}

AkUInt32 SlAudio_Wwise_AkIOHookBlocking::GetBlockSize(AkFileDesc&)
{
	return 1;
}

AKRESULT SlAudio_Wwise_AkIOHookBlocking::Close(AkFileDesc& fileDesc)
{
	SlFileHandle* const file = static_cast<SlFileHandle*>(fileDesc.pCustomParam);
	if (file == 0)
	{
		SlDebugPrintfNoLevel("SlAudio_Wwise_AkIOHookBlocking::Close Invalid File Handle \n");
		return AK_Fail;
	}
	file->Close(SlFileHandle::kFlag_Wait, 0);
	SlFile::DeleteHandle(file);
	return AK_Success;
}

// Opening files.
bool SlAudio_Wwise_AkIOHookBlocking::OpenBinary(AkFileDesc& fileDesc, AkOpenMode openMode, SlStringT<char> path)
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
	SlFileDevice device = SlFileDevice_Disk;
	SlFileHandle* const file = SlFile::OpenBinary(path, flags, device, kSlFile_JobPriority, 0);
	fileDesc.hFile = 0;
	fileDesc.deviceID = m_deviceID;
	fileDesc.iFileSize = file->GetSize();
	fileDesc.uSector = 0;
	fileDesc.pCustomParam = file;
	fileDesc.uCustomParamSize = kPackageBlockSize;
	return true;
}

AKRESULT SlAudio_Wwise_AkIOHookBlocking::Open(const AkOSChar* fileName, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc)
{
	if (!syncOpen && m_bDeferredOpen)
	{
		// a deferred open: the descriptor only names the device
		fileDesc.iFileSize = 0;
		fileDesc.uSector = 0;
		fileDesc.deviceID = m_deviceID;
		fileDesc.pCustomParam = 0;
		fileDesc.uCustomParamSize = 0;
		return AK_Success;
	}
	syncOpen = true;
	SlStringT<char> name;
	SlStringT<char> path;
	SlAudio_Wwise_AkIOHook_Platform_ConvertAkOCharToSlString8(fileName, name);
	m_location.GetFullFilePath(name, path, flags, openMode);
	return OpenBinary(fileDesc, openMode, path) ? AK_Success : AK_Fail;
}

AKRESULT SlAudio_Wwise_AkIOHookBlocking::Open(AkFileID fileID, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc)
{
	if (!syncOpen && m_bDeferredOpen)
	{
		// a deferred open: the descriptor only names the device
		fileDesc.iFileSize = 0;
		fileDesc.uSector = 0;
		fileDesc.deviceID = m_deviceID;
		fileDesc.pCustomParam = 0;
		fileDesc.uCustomParamSize = 0;
		return AK_Success;
	}
	syncOpen = true;
	SlStringT<char> path;
	m_location.GetFullFilePath(fileID, path, flags, openMode);
	return OpenBinary(fileDesc, openMode, path) ? AK_Success : AK_Fail;
}

SlAudio_Wwise_AkIOHookBlocking::SlAudio_Wwise_AkIOHookBlocking()
	: m_deviceID(AK_INVALID_DEVICE_ID)
{
}

SlAudio_Wwise_AkIOHookBlocking::~SlAudio_Wwise_AkIOHookBlocking()
{
}
