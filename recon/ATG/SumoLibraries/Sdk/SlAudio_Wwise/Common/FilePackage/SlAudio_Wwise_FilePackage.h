#pragma once
// Hand-written. The Wwise file packages the game's low-level I/O reads (reconstructed from the PC
// build; the game compiled this code from Audiokinetic's sample low-level I/O, which the build does
// not use: only the SDK's public headers are included).
// A file package is a file of banks and streamed files with a header ("AKPK", the header size,
// then the version and the sizes of four look-up tables: the languages, the banks, the streamed
// files and the external sources). The package object goes right after the header in the memory
// it is loaded into. CAkFilePackageLowLevelIO<Hook, Package> puts the packages in front of an I/O
// hook: a file found in a package is opened from the package's file (its first block, size and
// the package's block size as the custom parameter size), anything else goes to the hook.
// The package versions of the two hooks are in SlAudio_Wwise_LowLevelIO.h.
// Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlAudio_Wwise/Common/WwiseSdk.h"
#include <AK/SoundEngine/Common/AkMemoryMgr.h>
#include <AK/SoundEngine/Common/AkStreamMgrModule.h>
#include <malloc.h>
#include <new>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

// The look-up tables of a package (inside its header): the current language, the language map
// (a string map: count, then {name offset, id} sorted by name, the names relative to the map),
// the banks and streamed files (count, then 20-byte entries {id, block size, size, first block,
// language}) and the external sources (24-byte entries with a 64-bit id). Files are found by a
// binary search on their id, then their language (0 unless the file is language specific).
class CAkFilePackageLUT
{
public:
	struct FileEntry32
	{
		AkUInt32 fileID;
		AkUInt32 blockSize;
		AkUInt32 fileSize;
		AkUInt32 startBlock;
		AkUInt32 languageID;
	};

	struct FileEntry64
	{
		AkUInt64 fileID;
		AkUInt32 blockSize;
		AkUInt32 fileSize;
		AkUInt32 startBlock;
		AkUInt32 languageID;
	};

	// a table: its count, then the entries sorted by id, then language (the sample's FileLUT)
#pragma pack(push, 4)
	template <class T>
	struct FileTable
	{
		AkUInt32 numFiles;
		T entries[1];
	};
#pragma pack(pop)
	typedef FileTable<FileEntry32> FileTable32;
	typedef FileTable<FileEntry64> FileTable64;

	CAkFilePackageLUT();                                                    // 0x005861A0
	virtual ~CAkFilePackageLUT();                                           // 0x005861C0 (the deleting form 0x00586470)

	AKRESULT Setup(AkUInt8* header, AkUInt32 headerSize);                  // 0x005861D0
	AKRESULT SetCurLanguage(const AkOSChar* language);                      // 0x005864B0
	const FileEntry32* LookupFile(AkFileID fileID, AkFileSystemFlags* flags);   // 0x00586710
	const FileEntry64* LookupFile(AkUInt64 fileID, AkFileSystemFlags* flags);   // 0x00586750

	AkFileID GetSoundBankID(const AkOSChar* bankName);              // 0x00586230
	AkUInt64 GetExternalID(const AkOSChar* name);                    // 0x00586500
	static void _MakeLower(AkOSChar* text);                                 // 0x00586300

	const FileEntry32* LookupFile32(AkFileID fileID, const FileTable32* table, bool languageSpecific);   // 0x005865E0 (LookupFile<AkFileID>)
	const FileEntry64* LookupFile64(AkUInt64 fileID, const FileTable64* table, bool languageSpecific);   // 0x00586670 (LookupFile<AkUInt64>)

	AkUInt16 m_curLangID;                   // +0x4
	// a sorted table of names (offsets from the map) and their ids
	struct StringMap
	{
		AkUInt32 GetID(const AkOSChar* text);                               // 0x00586350
		struct StringEntry
		{
			AkUInt32 uOffset;
			AkUInt32 uID;
		};
		AkUInt32 uNumStrings;
		StringEntry strings[1];
	};

	StringMap* m_pLangMap;                  // +0x8
	const FileTable32* m_pSoundBanks;       // +0xC
	const FileTable32* m_pStmFiles;         // +0x10
	const FileTable64* m_pExternals;        // +0x14
};

// The package file's standard stream (opened by name, read synchronously) and its block size.
class AkFilePackageReader
{
public:
	AkFilePackageReader() : m_pStream(0), m_uBlockSize(0) {}

	// the package file opened as a standard stream (the file package codec); from the language
	// directory first unless only the language agnostic one is wanted, then from that one
	AKRESULT Open(const AkOSChar* packageName, bool readFromSFXOnlyDir)
	{
		AkFileSystemFlags flags;
		flags.uCompanyID = AKCOMPANYID_AUDIOKINETIC;
		flags.uCodecID = AKCODECID_FILE_PACKAGE;
		flags.uCustomParamSize = 0;
		flags.pCustomParam = 0;
		flags.bIsLanguageSpecific = !readFromSFXOnlyDir;
		flags.bIsFromRSX = false;
		AKRESULT result = AK::IAkStreamMgr::Get()->CreateStd(packageName, &flags, AK_OpenModeRead, m_pStream, true);
		if (result != AK_Success && !readFromSFXOnlyDir)
		{
			flags.bIsLanguageSpecific = false;
			result = AK::IAkStreamMgr::Get()->CreateStd(packageName, &flags, AK_OpenModeRead, m_pStream, true);
		}
		return result;
	}

	// the stream's name (only outside AK_OPTIMIZED builds; nothing here)
	void SetName(const AkOSChar*)
	{
	}

	AKRESULT Read(void* buffer, AkUInt32 size, AkUInt32& sizeRead, AkPriority priority, AkReal32 throughput);   // 0x0057DF70
	void Close();                                                           // 0x0057DFD0
	AkUInt32 GetBlockSize();                                                // 0x0057DFF0

	AK::IAkStdStream* m_pStream;            // +0x0
	AkUInt32 m_uBlockSize;                  // +0x4
};

// A package in memory: the next package (+0x4, the I/O's list), its tables, its id (the hash of its
// name), header size (the sample's CAkFilePackage::m_uHeaderSize), and the pool, memory and whether the pool is its own. Destroy runs the destructor
// and gives the memory back.
class CAkFilePackage
{
public:
	virtual void Destroy();                                                 // 0x00586790
	virtual ~CAkFilePackage() {}                                            // the deleting form

	template <class T_PACKAGE>
	static T_PACKAGE* Create(const AkOSChar* name, AkMemPoolId pool, AkUInt32 headerSize, AkUInt32 blockAlign, AkUInt32& reservedHeaderSize,
		AkUInt8*& headerBuffer);                       // 0x0057F170 (<CAkDiskPackage>)

	CAkFilePackage* pNextItem;              // +0x4
	CAkFilePackageLUT lut;                  // +0x8
	AkUInt32 ID;                            // +0x20
	AkUInt32 m_uHeaderSize;                 // +0x24
	AkMemPoolId m_poolID;                   // +0x28
	void* m_pToRelease;                     // +0x2C
	bool m_bIsInternalPool;                 // +0x30

protected:
	CAkFilePackage(AkUInt32 id, AkUInt32 headerSize, AkMemPoolId pool, void* memory, bool internalPool)
		: pNextItem(0), ID(id), m_uHeaderSize(headerSize), m_poolID(pool), m_pToRelease(memory), m_bIsInternalPool(internalPool)
	{
	}
};

// A package read from disk: it keeps the reader of its file and the file's handle and custom data.
class CAkDiskPackage : public CAkFilePackage
{
public:
	CAkDiskPackage(AkUInt32 id, AkUInt32 headerSize, AkMemPoolId pool, void* memory, bool internalPool);   // 0x0057EC30
	virtual void Destroy();                                                 // 0x0057EC80

	static CAkDiskPackage* Create(AkFilePackageReader& reader, const AkOSChar* name, AkMemPoolId pool, AkUInt32 headerSize, AkUInt32& reservedHeaderSize,
		AkUInt8*& headerBuffer);                  // 0x0057F330

	AkFilePackageReader m_reader;           // +0x34
	AkFileHandle m_hFile;                   // +0x3C
	void* m_pCustomParam;                   // +0x40
};

// a synchronous read of the package file (the deadline from the throughput, none without one)
inline AKRESULT AkFilePackageReader::Read(void* buffer, AkUInt32 size, AkUInt32& sizeRead, AkPriority priority, AkReal32 throughput)
{
	const AkReal32 deadline = throughput > 0.0f ? static_cast<AkReal32>(size) / throughput : 0.0f;
	return m_pStream->Read(buffer, size, true, priority, deadline, sizeRead);
}

inline void AkFilePackageReader::Close()
{
	if (m_pStream != 0)
	{
		m_pStream->Destroy();
	}
	m_pStream = 0;
}

// asked of the stream once
inline AkUInt32 AkFilePackageReader::GetBlockSize()
{
	if (m_uBlockSize == 0)
	{
		m_uBlockSize = m_pStream->GetBlockSize();
	}
	return m_uBlockSize;
}

inline CAkDiskPackage::CAkDiskPackage(AkUInt32 id, AkUInt32 headerSize, AkMemPoolId pool, void* memory, bool internalPool)
	: CAkFilePackage(id, headerSize, pool, memory, internalPool), m_pCustomParam(0)
{
}

// the package file's stream goes first
inline void CAkDiskPackage::Destroy()
{
	m_reader.Close();
	CAkFilePackage::Destroy();
}

// a package of the reader's file: it keeps the reader and the file's handle and custom parameter
inline CAkDiskPackage* CAkDiskPackage::Create(AkFilePackageReader& reader, const AkOSChar* name, AkMemPoolId pool, AkUInt32 headerSize, AkUInt32& reservedHeaderSize,
	AkUInt8*& headerBuffer)
{
	CAkDiskPackage* const package = CAkFilePackage::Create<CAkDiskPackage>(name, pool, headerSize, reader.GetBlockSize(), reservedHeaderSize, headerBuffer);
	if (package != 0)
	{
		package->m_reader = reader;
		package->m_hFile = static_cast<AkFileDesc*>(reader.m_pStream->GetFileDescriptor())->hFile;
		package->m_pCustomParam = static_cast<AkFileDesc*>(reader.m_pStream->GetFileDescriptor())->pCustomParam;
	}
	return package;
}

template <class T_PACKAGE>
T_PACKAGE* CAkFilePackage::Create(const AkOSChar* name, AkMemPoolId pool, AkUInt32 headerSize, AkUInt32 blockAlign, AkUInt32& reservedHeaderSize,
	AkUInt8*& headerBuffer)
{
	headerBuffer = 0;
	reservedHeaderSize = (headerSize + blockAlign - 1) / blockAlign * blockAlign;
	const AkUInt32 total = reservedHeaderSize + sizeof(T_PACKAGE);
	bool internalPool;
	void* memory = 0;
	if (pool == AK_INVALID_POOL_ID)
	{
		// a pool of its own, of one block
		pool = AK::MemoryMgr::CreatePool(0, total, total, AkMalloc | AkFixedSizeBlocksMode, blockAlign);
		if (pool == AK_INVALID_POOL_ID)
		{
			return 0;
		}
		internalPool = true;
		memory = AK::MemoryMgr::GetBlock(pool);
	}
	else
	{
		// a shared pool: a block of it when it has blocks big enough, else allocated from it
		internalPool = false;
		if (AK::MemoryMgr::CheckPoolId(pool) == AK_Success)
		{
			if (AK::MemoryMgr::GetPoolAttributes(pool) & AkFixedSizeBlocksMode)
			{
				if (AK::MemoryMgr::GetBlockSize(pool) >= total)
				{
					memory = AK::MemoryMgr::GetBlock(pool);
				}
			}
			else
			{
				memory = AK::MemoryMgr::Malloc(pool, total);
			}
		}
	}
	if (memory == 0)
	{
		return 0;
	}
	const AkUInt32 id = AK::SoundEngine::GetIDFromString(name);
	T_PACKAGE* const package = new (static_cast<AkUInt8*>(memory) + reservedHeaderSize) T_PACKAGE(id, headerSize, pool, memory, internalPool);
	headerBuffer = static_cast<AkUInt8*>(memory);
	return package;
}

// The packages in front of an I/O hook (T_LLIOHOOK_FILELOC: a file location resolver and stream
// device hook). The packages are a list (count, first, last), newest first; the I/O watches the
// language once a package is loaded.
template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
class CAkFilePackageLowLevelIO : public T_LLIOHOOK_FILELOC
{
public:
	CAkFilePackageLowLevelIO() : m_uNumPackages(0), m_pFirstPackage(0), m_pLastPackage(0), m_bRegisteredToLangChg(false) {}
	virtual ~CAkFilePackageLowLevelIO() {}

	// AK::StreamMgr::IAkFileLocationResolver: the packages first
	virtual AKRESULT Open(AkFileID fileID, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc);
	virtual AKRESULT Open(const AkOSChar* fileName, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen, AkFileDesc& fileDesc);

	virtual AKRESULT LoadFilePackage(const AkOSChar* packageName, AkUInt32& packageID, AkMemPoolId pool);
	virtual AKRESULT UnloadFilePackage(AkUInt32 packageID);
	virtual AKRESULT UnloadAllFilePackages();

	// Shuts the packages down before the I/O hook: every package is unloaded (their streams end, so the
	// stream device can stop), the list is emptied and the language observer taken off. Hides the hook's Term.
	void Term()
	{
		UnloadAllFilePackages();
		m_pFirstPackage = 0;
		m_pLastPackage = 0;
		m_uNumPackages = 0;
		if (m_bRegisteredToLangChg)
		{
			AK::StreamMgr::RemoveLanguageChangeObserver(this);
		}
		T_LLIOHOOK_FILELOC::Term();
	}

	// the stream device: a packaged file shares the package's handle (nothing to close); its
	// block size is the package's (the custom parameter size)
	virtual AKRESULT Close(AkFileDesc& fileDesc)
	{
		if (!IsInPackage(fileDesc))
		{
			return T_LLIOHOOK_FILELOC::Close(fileDesc);
		}
		return AK_Success;
	}

	virtual AkUInt32 GetBlockSize(AkFileDesc& fileDesc)
	{
		return IsInPackage(fileDesc) ? fileDesc.uCustomParamSize : T_LLIOHOOK_FILELOC::GetBlockSize(fileDesc);
	}

	static bool IsInPackage(const AkFileDesc& fileDesc)
	{
		return fileDesc.uCustomParamSize > 0;
	}

	static void LanguageChangeHandler(const AkOSChar* language, void* cookie);

protected:
	AKRESULT _LoadFilePackage(const AkOSChar* packageName, AkFilePackageReader& reader, AkPriority priority, AkMemPoolId pool, T_PACKAGE*& package);

	// a file found in a package: its size and first block, the package's handle and custom data
	void DescribeFile(T_PACKAGE* package, AkUInt32 fileSize, AkUInt32 startBlock, AkUInt32 blockSize, AkFileDesc& fileDesc)
	{
		fileDesc.deviceID = this->m_deviceID;
		fileDesc.hFile = package->m_hFile;
		fileDesc.iFileSize = fileSize;
		fileDesc.uSector = startBlock;
		fileDesc.pCustomParam = package->m_pCustomParam;
		fileDesc.uCustomParamSize = blockSize;
	}

	void AddFirst(T_PACKAGE* package)
	{
		// (AkListBare::AddFirst)
		if (m_pFirstPackage == 0)
		{
			m_pFirstPackage = m_pLastPackage = package;
			package->pNextItem = 0;
		}
		else
		{
			package->pNextItem = m_pFirstPackage;
			m_pFirstPackage = package;
		}
		++m_uNumPackages;
	}

	AkUInt32 m_uNumPackages;
	T_PACKAGE* m_pFirstPackage;
	T_PACKAGE* m_pLastPackage;
	bool m_bRegisteredToLangChg;
};

template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
AKRESULT CAkFilePackageLowLevelIO<T_LLIOHOOK_FILELOC, T_PACKAGE>::Open(AkFileID fileID, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen,
	AkFileDesc& fileDesc)
{
	if (openMode == AK_OpenModeRead && flags != 0 && flags->uCompanyID == AKCOMPANYID_AUDIOKINETIC)
	{
		for (T_PACKAGE* package = m_pFirstPackage; package != 0; package = static_cast<T_PACKAGE*>(package->pNextItem))
		{
			const CAkFilePackageLUT::FileEntry32* const entry = package->lut.LookupFile(fileID, flags);
			if (entry != 0)
			{
				DescribeFile(package, entry->fileSize, entry->startBlock, entry->blockSize, fileDesc);
				syncOpen = true;
				return AK_Success;
			}
		}
	}
	else if (flags->uCompanyID == AKCOMPANYID_AUDIOKINETIC_EXTERNAL)
	{
		// an external source by the id of "<id>.wem"
		for (T_PACKAGE* package = m_pFirstPackage; package != 0; package = static_cast<T_PACKAGE*>(package->pNextItem))
		{
			AkOSChar name[20];
			swprintf(name, 20, L"%u.wem", fileID);
			const CAkFilePackageLUT::FileEntry64* const entry = package->lut.LookupFile(package->lut.GetExternalID(name), flags);
			if (entry != 0)
			{
				DescribeFile(package, entry->fileSize, entry->startBlock, entry->blockSize, fileDesc);
				syncOpen = true;
				return AK_Success;
			}
		}
	}
	return T_LLIOHOOK_FILELOC::Open(fileID, openMode, flags, syncOpen, fileDesc);
}

template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
AKRESULT CAkFilePackageLowLevelIO<T_LLIOHOOK_FILELOC, T_PACKAGE>::Open(const AkOSChar* fileName, AkOpenMode openMode, AkFileSystemFlags* flags, bool& syncOpen,
	AkFileDesc& fileDesc)
{
	if (openMode == AK_OpenModeRead && flags != 0)
	{
		if (flags->uCompanyID == AKCOMPANYID_AUDIOKINETIC && flags->uCodecID == AKCODECID_BANK)
		{
			// a bank by its name's id
			for (T_PACKAGE* package = m_pFirstPackage; package != 0; package = static_cast<T_PACKAGE*>(package->pNextItem))
			{
				const CAkFilePackageLUT::FileEntry32* const entry = package->lut.LookupFile(package->lut.GetSoundBankID(fileName), flags);
				if (entry != 0)
				{
					DescribeFile(package, entry->fileSize, entry->startBlock, entry->blockSize, fileDesc);
					syncOpen = true;
					return AK_Success;
				}
			}
		}
		else if (flags->uCompanyID == AKCOMPANYID_AUDIOKINETIC_EXTERNAL)
		{
			for (T_PACKAGE* package = m_pFirstPackage; package != 0; package = static_cast<T_PACKAGE*>(package->pNextItem))
			{
				const CAkFilePackageLUT::FileEntry64* const entry = package->lut.LookupFile(package->lut.GetExternalID(fileName), flags);
				if (entry != 0)
				{
					DescribeFile(package, entry->fileSize, entry->startBlock, entry->blockSize, fileDesc);
					syncOpen = true;
					return AK_Success;
				}
			}
		}
	}
	return T_LLIOHOOK_FILELOC::Open(fileName, openMode, flags, syncOpen, fileDesc);
}

// the package's file opened (a standard stream, synchronous, the file package codec), the package
// loaded and put first in the list (a missing language is not an error here)
template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
AKRESULT CAkFilePackageLowLevelIO<T_LLIOHOOK_FILELOC, T_PACKAGE>::LoadFilePackage(const AkOSChar* packageName, AkUInt32& packageID, AkMemPoolId pool)
{
	AkFilePackageReader reader;
	AKRESULT result = reader.Open(packageName, true);
	if (result != AK_Success)
	{
		return result;
	}
	reader.SetName(packageName);
	T_PACKAGE* package;
	result = _LoadFilePackage(packageName, reader, AK_DEFAULT_PRIORITY, pool, package);
	if (result == AK_Success || result == AK_InvalidLanguage)
	{
		AddFirst(package);
		packageID = package->ID;
	}
	return result;
}

// a package by its id taken off the list and destroyed
template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
AKRESULT CAkFilePackageLowLevelIO<T_LLIOHOOK_FILELOC, T_PACKAGE>::UnloadFilePackage(AkUInt32 packageID)
{
	T_PACKAGE* previous = 0;
	for (T_PACKAGE* package = m_pFirstPackage; package != 0; package = static_cast<T_PACKAGE*>(package->pNextItem))
	{
		if (package->ID == packageID)
		{
			if (package == m_pFirstPackage)
			{
				m_pFirstPackage = static_cast<T_PACKAGE*>(package->pNextItem);
			}
			else
			{
				previous->pNextItem = package->pNextItem;
			}
			if (package == m_pLastPackage)
			{
				m_pLastPackage = previous;
			}
			--m_uNumPackages;
			package->Destroy();
			return AK_Success;
		}
		previous = package;
	}
	return AK_Fail;
}

template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
AKRESULT CAkFilePackageLowLevelIO<T_LLIOHOOK_FILELOC, T_PACKAGE>::UnloadAllFilePackages()
{
	// the SDK list's Erase(IteratorEx): the iterator keeps the item before it (always none here:
	// each erase takes the first item)
	struct PackageIterator
	{
		T_PACKAGE* pItem;
		T_PACKAGE* pPrevItem;
	};
	PackageIterator it;
	it.pItem = m_pFirstPackage;
	it.pPrevItem = 0;
	while (it.pItem != 0)
	{
		T_PACKAGE* const package = it.pItem;
		PackageIterator nextIt;
		nextIt.pItem = static_cast<T_PACKAGE*>(package->pNextItem);
		nextIt.pPrevItem = it.pPrevItem;
		if (package == m_pFirstPackage)
		{
			m_pFirstPackage = static_cast<T_PACKAGE*>(package->pNextItem);
		}
		else
		{
			it.pPrevItem->pNextItem = package->pNextItem;
		}
		if (package == m_pLastPackage)
		{
			m_pLastPackage = it.pPrevItem;
		}
		--m_uNumPackages;
		it = nextIt;
		package->Destroy();
	}
	return AK_Success;
}

// every package's tables take the new language
template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
void CAkFilePackageLowLevelIO<T_LLIOHOOK_FILELOC, T_PACKAGE>::LanguageChangeHandler(const AkOSChar* language, void* cookie)
{
	CAkFilePackageLowLevelIO* const io = static_cast<CAkFilePackageLowLevelIO*>(cookie);
	for (T_PACKAGE* package = io->m_pFirstPackage; package != 0; package = static_cast<T_PACKAGE*>(package->pNextItem))
	{
		package->lut.SetCurLanguage(language);
	}
}

// The package read: its header chunk {"AKPK", header size} (a block, from a block-aligned stack
// buffer, unless the block size divides the chunk), the package made in memory for the whole
// header, the rest of the header read into it, its tables set up and its language chosen; the I/O
// watches the language from the first package on. A failure after the package was made destroys
// it; a bad header closes the reader.
template <class T_LLIOHOOK_FILELOC, class T_PACKAGE>
AKRESULT CAkFilePackageLowLevelIO<T_LLIOHOOK_FILELOC, T_PACKAGE>::_LoadFilePackage(const AkOSChar* packageName, AkFilePackageReader& reader, AkPriority priority,
	AkMemPoolId pool, T_PACKAGE*& package)
{
	const AkUInt32 headerChunkSize = 8;
	const AkUInt32 bufferSize = AkMax(2 * reader.GetBlockSize(), headerChunkSize);
	AkUInt8* buffer = static_cast<AkUInt8*>(_alloca(bufferSize));
	AkUInt32 sizeToRead = headerChunkSize;
	if (headerChunkSize % reader.GetBlockSize() != 0)
	{
		buffer += reader.GetBlockSize() - reinterpret_cast<AkUIntPtr>(buffer) % reader.GetBlockSize();
		sizeToRead = reader.GetBlockSize();
	}
	AkUInt32 sizeRead = 0;
	const AkUInt32* const chunk = reinterpret_cast<const AkUInt32*>(buffer);
	if (reader.m_pStream->Read(buffer, sizeToRead, true, priority, 0.0f, sizeRead) != AK_Success || sizeRead < headerChunkSize
		|| chunk[0] != AkmmioFOURCC('A', 'K', 'P', 'K') || chunk[1] == 0)
	{
		reader.Close();
		return AK_Fail;
	}
	const AkUInt32 headerSize = chunk[1];
	AkUInt32 reservedHeaderSize = 0;
	AkUInt8* header = 0;
	package = T_PACKAGE::Create(reader, packageName, pool, headerSize + headerChunkSize, reservedHeaderSize, header);
	if (package == 0)
	{
		reader.Close();
		return AK_Fail;
	}
	AkUInt32 toRead = headerSize;
	AkUInt32 readOffset = headerChunkSize;
	if (sizeRead > headerChunkSize)
	{
		// what the first read brought of the header beyond the chunk
		AkUInt32 copied = sizeRead - headerChunkSize;
		memcpy(header + headerChunkSize, buffer + headerChunkSize, copied);
		if (copied > headerSize)
		{
			copied = headerSize;
		}
		readOffset = copied + headerChunkSize;
		toRead = (headerSize - copied + reader.GetBlockSize() - 1) / reader.GetBlockSize() * reader.GetBlockSize();
	}
	if (toRead != 0 && (reader.Read(header + readOffset, toRead, sizeRead, priority, 0.0f) != AK_Success || sizeRead < toRead))
	{
		package->Destroy();
		return AK_Fail;
	}
	const AKRESULT result = package->lut.Setup(header, headerSize + headerChunkSize);
	if (result != AK_Success)
	{
		package->Destroy();
		return result;
	}
	if (!m_bRegisteredToLangChg)
	{
		if (AK::StreamMgr::AddLanguageChangeObserver(LanguageChangeHandler, this) != AK_Success)
		{
			package->Destroy();
			return AK_Fail;
		}
		m_bRegisteredToLangChg = true;
	}
	return package->lut.SetCurLanguage(AK::StreamMgr::GetCurrentLanguage());
}
