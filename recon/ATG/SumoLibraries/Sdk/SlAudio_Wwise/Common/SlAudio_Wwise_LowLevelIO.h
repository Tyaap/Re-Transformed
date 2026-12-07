#pragma once
// Hand-written. The game's low-level I/O for Wwise (ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common in the
// original build's file list): two I/O hooks (SlAudio_Wwise_AkIOHookAysnc, SlAudio_Wwise_AkIOHookBlocking)
// over the engine's files, each a file location resolver and a stream device hook like the SDK sample's
// CAkDefaultIOHookDeferred / CAkDefaultIOHookBlocking, and their file package versions, the
// CAkFilePackageLowLevelIO template over each hook (SlAudio_Wwise_FilePackage.h: the game compiled it from
// the SDK sample).
// The generated headers of these classes include this one (docs/Overrides.csv: hand).
// The hooks' GetBlockSize, GetDeviceDesc and GetDeviceData are one-liners.
#include "SlAudio_Wwise.h"
#include "ATG/SumoLibraries/Sdk/SlFile/Common/SlFileEventHandler.h"
#include "SlAudio_Wwise/Common/FilePackage/SlAudio_Wwise_FilePackage.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"

class SlMutex;

class SlFileHandle;
class SlAsyncFileJob;

// Where the sound banks and streamed files are: the base path, or the language directory for
// language-specific files, then the file's name or "<id>.bnk" / "<id>.wem".
class SlAudio_Wwise_FileLocation
{
public:
	void SetBasePath(const char* path);                                    // 0x005A06E0
	void SetLanguageDir(const char* directory);                            // 0x005A0700
	void GetFullFilePath(SlStringT<char> fileName, SlStringT<char>& path, AkFileSystemFlags* flags, AkOpenMode openMode);   // 0x005A0720
	void GetFullFilePath(AkFileID fileID, SlStringT<char>& path, AkFileSystemFlags* flags, AkOpenMode openMode);           // 0x005A0800

	SlStringT<char> m_basePath;         // +0x0
	SlStringT<char> m_languageDir;      // +0x20
};

// The event handler of a file the asynchronous hook opened: passes the file's job results back
// to the stream manager (from a fixed-size Wwise pool).
class SlAudio_Wwise_AkIOFileEventHandler : public SlFileEventHandler
{
public:
	void OnEvent(SlAsyncFileJob* job);                                     // 0x0059FF10

	SlFileHandle* m_pFile;              // +0x4
};

// The deferred hook (AK_SCHEDULER_DEFERRED_LINED_UP devices) over the engine's asynchronous files.
class SlAudio_Wwise_AkIOHookAysnc : public AK::StreamMgr::IAkFileLocationResolver, public AK::StreamMgr::IAkIOHookDeferred
{
public:
	static unsigned int m_uCurrentJobs;  // 0x00BC4C24
	static SlMutex ms_MemPoolLock;  // 0x00BC4C28
	static AkMemPoolId m_poolID;  // 0x00B0AFD4
	SlAudio_Wwise_AkIOHookAysnc();                                         // 0x005A0270
	virtual ~SlAudio_Wwise_AkIOHookAysnc();                                // 0x005A0020

	AKRESULT Init(const AkDeviceSettings& deviceSettings);                 // 0x0059FC90
	void Term();                                                           // 0x0059FD80

	// AK::StreamMgr::IAkFileLocationResolver
	virtual AKRESULT Open(const AkOSChar* fileName, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc);   // 0x005A0430
	virtual AKRESULT Open(AkFileID fileID, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc);            // 0x005A05C0

	// AK::StreamMgr::IAkIOHookDeferred
	virtual AKRESULT Read(AkFileDesc& fileDesc, const AkIoHeuristics& heuristics, AkAsyncIOTransferInfo& transferInfo);    // 0x0059FDD0
	virtual AKRESULT Write(AkFileDesc& fileDesc, const AkIoHeuristics& heuristics, AkAsyncIOTransferInfo& transferInfo);   // 0x0059FE30
	virtual void Cancel(AkFileDesc& fileDesc, AkAsyncIOTransferInfo& transferInfo, bool& cancelAllTransfersForThisFile);  // 0x0059FE70
	virtual AKRESULT Close(AkFileDesc& fileDesc);                          // 0x0059FEA0
	virtual AkUInt32 GetBlockSize(AkFileDesc&) { return 1; }
	virtual void GetDeviceDesc(AkDeviceDesc&) {}
	virtual AkUInt32 GetDeviceData() { return 1; }

	void AddToDeleteQueue(SlFileHandle* file);                             // 0x0059FEE0
	SlAudio_Wwise_AkIOFileEventHandler* GetFreeEventHandler();             // 0x005A00E0
	void PurgeDeleteQueue();                                               // 0x005A01A0
	AKRESULT OpenBinary(AkFileDesc& fileDesc, AkOpenMode openMode, SlStringT<char> path);   // 0x005A0300

	SlAudio_Wwise_FileLocation m_location;  // +0x8
	unsigned int m_uMaxJobs;                // +0x48 the device's concurrent transfers
	unsigned int m_uMaxDeleteQueue;         // +0x4C
	SlFileHandle** m_ppDeleteQueue;         // +0x50 closed files waiting for their jobs to end
	AkDeviceID m_deviceID;                  // +0x54
};

// The blocking hook over the engine's files, waiting for each transfer.
class SlAudio_Wwise_AkIOHookBlocking : public AK::StreamMgr::IAkFileLocationResolver, public AK::StreamMgr::IAkIOHookBlocking
{
public:
	SlAudio_Wwise_AkIOHookBlocking();                                      // 0x005A1310
	virtual ~SlAudio_Wwise_AkIOHookBlocking();                             // 0x005A1190

	// AK::StreamMgr::IAkFileLocationResolver
	virtual AKRESULT Open(const AkOSChar* fileName, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc);   // 0x005A1420
	virtual AKRESULT Open(AkFileID fileID, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc);            // 0x005A15B0

	// AK::StreamMgr::IAkIOHookBlocking
	virtual AKRESULT Read(AkFileDesc& fileDesc, const AkIoHeuristics& heuristics, void* buffer, AkIOTransferInfo& transferInfo);         // 0x005A10A0
	virtual AKRESULT Write(AkFileDesc& fileDesc, const AkIoHeuristics& heuristics, void* data, AkIOTransferInfo& transferInfo);          // 0x005A1100
	virtual AKRESULT Close(AkFileDesc& fileDesc);                          // 0x005A1150
	virtual AkUInt32 GetBlockSize(AkFileDesc&) { return 1; }
	virtual void GetDeviceDesc(AkDeviceDesc&) {}
	virtual AkUInt32 GetDeviceData() { return 1; }

	bool OpenBinary(AkFileDesc& fileDesc, AkOpenMode openMode, SlStringT<char> path);       // 0x005A1230

	SlAudio_Wwise_FileLocation m_location;  // +0x8
	AkDeviceID m_deviceID;                  // +0x48
	bool m_bDeferredOpen;                   // +0x4C an asynchronous open only names the device
};

// The file package versions (SlAudio_Wwise::ms_IOHookAsync and the blocking one).
// Like the SDK sample's CAkFilePackageLowLevelIODeferred, the asynchronous one
// cancels only the transfers of files outside the packages, since packaged files
// share the package's handle.
class SlAudio_Wwise_AkIOHookAysnc_PackageFile : public CAkFilePackageLowLevelIO<SlAudio_Wwise_AkIOHookAysnc, CAkDiskPackage>
{
public:
	virtual ~SlAudio_Wwise_AkIOHookAysnc_PackageFile() {}

	virtual void Cancel(AkFileDesc& fileDesc, AkAsyncIOTransferInfo& transferInfo, bool& cancelAllTransfersForThisFile)
	{
		if (!IsInPackage(fileDesc))
		{
			SlAudio_Wwise_AkIOHookAysnc::Cancel(fileDesc, transferInfo, cancelAllTransfersForThisFile);
		}
	}
};

class SlAudio_Wwise_AkIOHookBlocking_PackageFile : public CAkFilePackageLowLevelIO<SlAudio_Wwise_AkIOHookBlocking, CAkDiskPackage>
{
public:
	virtual ~SlAudio_Wwise_AkIOHookBlocking_PackageFile() {}
};

extern SlAudio_Wwise_AkIOHookBlocking_PackageFile g_SlAudio_Wwise_ms_IOHookBlocking;    // 0x00BC4A78

// the IO hooks' file job priority
const unsigned int kSlFile_JobPriority = 4;
