#include "ResourceLoadEvent.h"
#include "ResourceManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_SoundBank_Node.h"
#include "SeResource/Common/SeFile.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeWorkspace/Common/SeProject.h"
#include "SeResource/Common/SeResource.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileHandle.h"
#include "SlFile/Common/SlFileHandleMemory.h"
#include "SlFile/Common/SlFileSystemPackFile.h"
#include "ResourceHandlerSumoTool.h"
#include "ResourceDataBaseEntry.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include "SlFile/Common/SlFileBanks.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include <new>
#include <string.h>
#include <windows.h>
#include <stdio.h>

//   0x006FEC00 are elsewhere in the queue)
//
// The resource manager (Libraries/Race/Source/ResourceManager.h) keeps its resources by the FNV-1a hash of
// the name relative to the data directory ("Data\"). An entry (ResourceDataBaseEntry.h) counts its
// users and is loaded and unloaded by its type's handlers (s_loadFuncs / s_unloadFuncs): 1 a binary
// file (slw/slp/dae are 3, xml is 1), 2 a text file (txt, terminated), 3 a SumoEngine scene, 4 a
// SumoTool package, 5 a Wwise sound bank (bnk) loaded, 6 one prepared; the type of a name without
// one comes from its extension (default 1).

namespace
{
	struct ExtensionType
	{
		const char* m_extension;
		eResourceType m_type;
	};

	const ExtensionType kExtensionTypes[6] =
	{
		{ "slw", ::eResourceType_SumoEngine },{ "slp", ::eResourceType_SumoEngine },{ "dae", ::eResourceType_SumoEngine },
		{ "xml", ::eResourceType_Binary },{ "txt", ::eResourceType_Text },{ "bnk", ::eResourceType_SoundBank }
	};  // 0x00A0AA20

	// the device the resources are read from
	const SlFileDevice kResourceDevice = SlFileDevice_Disk;
	// the priority of their file jobs
	const unsigned int kResourceJobPriority = 2;
}

SlStringT<char> ResourceManager::m_szDataDirectory;  // 0x00BD0CF8 (set to "Data\\" by Init)
// the handlers by resource type (0 none, 1 binary, 2 text, 3 Sumo engine, 4 Sumo tool, 5 sound
// bank, 6 prepared sound bank); the text unload is the binary one
ResourceManager::UnloadFunc ResourceManager::s_unloadFuncs[7] =
{
	0,
	&ResourceManager::UnloadBinaryResource,
	&ResourceManager::UnloadBinaryResource,
	&ResourceManager::UnloadSumoEngineResource,
	&ResourceManager::UnloadSumoToolResource,
	&ResourceManager::UnloadSoundBank,
	&ResourceManager::UnPrepareSoundBank
};  // 0x00B7246C
ResourceManager::LoadFunc ResourceManager::s_loadFuncs[7] =
{
	0,
	&ResourceManager::LoadBinaryResource,
	&ResourceManager::LoadTextResource,
	&ResourceManager::LoadSumoEngineResource,
	&ResourceManager::LoadSumoToolResource,
	&ResourceManager::LoadSoundBank,
	&ResourceManager::PrepareSoundBank
};  // 0x00B72488

// types 1 and 2: the file's jobs cancelled and the data freed
void ResourceManager::UnloadBinaryResource(ResourceDataBaseEntry* entry)
{
	if (entry == 0)
	{
		return;
	}
	if (entry->m_file != 0)
	{
		entry->m_file->CancelJobs(true);
	}
	if (entry->m_resource.m_data != 0)
	{
		delete[] static_cast<unsigned char*>(entry->m_resource.m_data);
	}
}

// a SumoTool package (type 4): unlinked unless it failed to load
void ResourceManager::UnloadSumoToolResource(ResourceDataBaseEntry* entry)
{
	if (entry->m_loader != 0 && entry->m_failed == 0)
	{
		static_cast<SumoToolResourceLoadEvent*>(entry->m_loader)->UnlinkSumoToolFile();
	}
}

// a Wwise sound bank, loaded (type 5) or prepared (type 6) by the audio manager under the entry's path
int ResourceManager::LoadSoundBank(ResourceDataBaseEntry* entry, bool)
{
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->LoadGameBank(entry->m_path);
	return true;
}

void ResourceManager::UnloadSoundBank(ResourceDataBaseEntry* entry)
{
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->UnLoadGameBank(entry->m_path);
}

int ResourceManager::PrepareSoundBank(ResourceDataBaseEntry* entry, bool)
{
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->PrepareGameBank(entry->m_path);
	return true;
}

void ResourceManager::UnPrepareSoundBank(ResourceDataBaseEntry* entry)
{
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->UnPrepareGameBank(entry->m_path);
}

// a text file (type 2), read whole with a terminating zero after it
int ResourceManager::LoadTextResource(ResourceDataBaseEntry* entry, bool)
{
	entry->m_loader = new ResourceLoadEvent;
	SlFileDevice device = kResourceDevice;
	SlFileHandle* const file = SlFile::OpenBinary(entry->m_path, SlFileHandle::kFlag_Read | SlFileHandle::kFlag_Unknown2, device, kResourceJobPriority, entry->m_loader);
	entry->m_resource.m_data = new char[file->GetSize() + 1];
	static_cast<char*>(entry->m_resource.m_data)[file->GetSize()] = 0;
	entry->m_resource.m_size = file->GetSize();
	file->Read(entry->m_resource.m_data, file->GetSize(), 0, 0, 0);
	file->Close(0, 0);
	entry->m_file = file;
	return true;
}

// Lookups.

int ResourceManager::FileExists(const SlStringT<char>& name)
{
	SlStringT<char> path(m_szDataDirectory);
	path += name;
	SlFileDevice device = kResourceDevice;
	if (SlFile::DoesFileExist(path, device))
	{
		return 1;
	}
	return 0;
}

// a binary file (type 1), read whole into 64-byte aligned memory; an empty one is ready without data
int ResourceManager::LoadBinaryResource(ResourceDataBaseEntry* entry, bool)
{
	entry->m_loader = new ResourceLoadEvent;
	SlFileDevice device = kResourceDevice;
	SlFileHandle* const file = SlFile::OpenBinary(entry->m_path, SlFileHandle::kFlag_Read, device, kResourceJobPriority, entry->m_loader);
	if (file == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\ResourceManager.cpp", 476);
		SlDebugPrintf(SlDebugLevel_Error, "Trying to load file '%s' that no longer exists, will prolly need fixing due to the way HasLoaded() behaves for files that don't exist.",
			entry->m_path.AsChar());
		entry->m_failed = 1;
		return false;
	}
	entry->m_resource.m_size = file->GetSize();
	if (entry->m_resource.m_size == 0)
	{
		entry->m_failed = 1;
		entry->m_ready = 1;
		entry->m_resource.m_data = 0;
	}
	else
	{
		entry->m_resource.m_data = new (64) unsigned char[file->GetSize()];
		file->Read(entry->m_resource.m_data, file->GetSize(), 0, 0, 0);
	}
	file->Close(0, 0);
	entry->m_file = file;
	return true;
}

// Memory resident pack files. LoadMemoryResidentPackFile records a pack whose two files exist and
// loads both (type 1); once both are in, RegisterMemoryResidentPackFile makes a memory file of the
// data and a pack file system over it (the SlFile device bank 1), UnloadMemoryResidentPackFile
// takes it down again and forgets the pack.
MemoryResidentPackFile::MemoryResidentPackFile()
{
}

MemoryResidentPackFile* ResourceManager::GetMemoryResidentPackFile(const char* pack)
{
	SlStringT<char> toc(pack);
	toc += ".toc";
	MemoryResidentPackFile* record = 0;
	for (unsigned int i = 0; i < m_packs.size(); ++i)
	{
		if (m_packs[i]->m_toc == toc)
		{
			record = m_packs[i];
			break;
		}
	}
	return record;
}

// a scene (type 3): the engine's resource manager loads the file into a handle; the entry becomes
// ready in GetResource once the handle has loaded
int ResourceManager::LoadSumoEngineResource(ResourceDataBaseEntry* entry, bool)
{
	entry->m_scene = SeResourceManager::ms_pSE_RTTI_SINGLETON->LoadResourceFile(entry->m_path.AsChar(), kResourceJobPriority, 0, 0,
		SePtr<SeDefinitionNode>());
	return true;
}

// the handle dropped and the root the entry kept released
void ResourceManager::UnloadSumoEngineResource(ResourceDataBaseEntry* entry)
{
	entry->m_scene = static_cast<SeResourceHandle*>(0);
	if (entry->m_resource.m_data != 0)
	{
		static_cast<SeNodeBase*>(entry->m_resource.m_data)->Release();
	}
}

// the scene's root node, as a reference of its own
SePtr<SeNodeBase> SeResourceHandle::GetRoot() const
{
	return m_root;
}

void ResourceManager::UnloadResource(const SlStringT<char>& name)
{
	m_lock.Lock();
	const unsigned int hash = const_cast<SlStringT<char>&>(name).GetHash();
	const ResourceEntryMap::iterator found = m_entries.find(hash);
	if (found != m_entries.end())
	{
		ResourceDataBaseEntry* const entry = found->second;
		if (--entry->m_users == 0)
		{
			SlDebugPrintf(SlDebugLevel_Info, "-> ResourceManager::UnloadResource() Ref Count is 0 - %s (%08x)", entry->m_path.AsChar(), entry->m_hash);
			if (entry->m_type != eResourceType_None)
			{
				(this->*s_unloadFuncs[entry->m_type])(entry);
			}
			{
				const SlMutexLock lock(m_entriesLock);
				m_entries.erase(found);
			}
			entry->~ResourceDataBaseEntry();
			::operator delete(entry);
		}
	}
	m_lock.Unlock();
}

int ResourceManager::IsLoading(const SlStringT<char>& name)
{
	const unsigned int hash = const_cast<SlStringT<char>&>(name).GetHash();
	const std::pair<ResourceEntryMap::iterator, ResourceEntryMap::iterator> range = m_entries.equal_range(hash);
	if (range.first == m_entries.end())
	{
		return 0;
	}
	const ResourceDataBaseEntry* const entry = range.first->second;
	const int type = entry->m_type;
	if (type == 3)
	{
		if (entry->m_scene.Get() != 0 && entry->m_scene->m_loaded == 0)
		{
			return 1;
		}
	}
	else if (type == 5 || type == 6)
	{
		if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
		{
			SeAudio_Wwise_SoundBank_InstanceNode* const bank =
				SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->FindGameBank(entry->m_path);
			if (bank != 0 && bank->IsReady() == 0)
			{
				return 1;
			}
		}
	}
	else if (entry->m_ready == 0 && entry->m_failed == 0)
	{
		return 1;
	}
	return 0;
}

ResourceDataBaseEntry* ResourceManager::GetResourceEntry(const SlStringT<char>& name)
{
	SlStringT<char> relative(name);
	const char* const text = name.AsChar();
	const unsigned int rootLength = m_szDataDirectory.GetLength();
	if (strncmp(text, m_szDataDirectory.AsChar(), rootLength) == 0)
	{
		relative = text + rootLength;
	}
	const unsigned int hash = relative.GetHash();
	const SlMutexLock lock(m_entriesLock);
	const ResourceEntryMap::iterator found = m_entries.find(hash);
	return found != m_entries.end() ? found->second : 0;
}

// the entry's data words (the data, then its size) once it is ready. A scene whose handle has
// loaded becomes ready the first time its root is a project or a file: the root is kept as the
// data, with a reference of its own.
ResourceData* ResourceManager::GetResource(const SlStringT<char>& name)
{
	if (name.IsEmpty())
	{
		return 0;
	}
	ResourceDataBaseEntry* const entry = GetResourceEntry(name);
	if (entry == 0)
	{
		return 0;
	}
	if (entry->m_type == eResourceType_SumoEngine && entry->m_resource.m_data == 0 && entry->m_scene.Get() != 0 && entry->m_scene->m_loaded != 0)
	{
		SeNodeBase* const root = entry->m_scene->GetRoot().Get();
		if (root != 0 && (root->DerivesFrom(SeProject::m_SE_RTTI) != 0 || root->DerivesFrom(SeFile::m_SE_RTTI) != 0))
		{
			entry->m_ready = 1;
			entry->m_resource.m_data = entry->m_scene->GetRoot().Get();
			static_cast<SeNodeBase*>(entry->m_resource.m_data)->m_refCount.Increment();
		}
	}
	return entry->m_ready != 0 ? &entry->m_resource : 0;
}

void ResourceManager::DeleteFileHandle(const SlStringT<char>& name)
{
	if (name.IsEmpty())
	{
		return;
	}
	ResourceDataBaseEntry* const entry = GetResourceEntry(name);
	if (entry != 0 && entry->m_file != 0)
	{
		SlFile::DeleteHandle(entry->m_file);
		entry->m_file = 0;
	}
}

int ResourceManager::IsLoadedMemoryResidentPackFile(const char* pack)
{
	MemoryResidentPackFile* const record = GetMemoryResidentPackFile(pack);
	return record != 0 && FileExists(record->m_toc) && FileExists(record->m_data) && IsLoading(record->m_toc) == 0
		&& IsLoading(record->m_data) == 0;
}

int ResourceManager::RegisterMemoryResidentPackFile(const char* pack)
{
	if (IsLoadedMemoryResidentPackFile(pack) == 0)
	{
		return 0;
	}
	MemoryResidentPackFile* const record = GetMemoryResidentPackFile(pack);
	if (record == 0)
	{
		return 0;
	}
	const ResourceData* const toc = g_pResourceManager->GetResource(record->m_toc);
	const ResourceData* const data = g_pResourceManager->GetResource(record->m_data);
	SlFileHandleMemory* const file = new SlFileHandleMemory(record->m_data, data->m_data, data->m_size);
	record->m_file = file;
	record->m_fileRef = file;
	record->m_device = new SlFileSystemPackFile(record->m_mount, record->m_root, toc->m_data, toc->m_size,
		&record->m_fileRef, false);
	SlFile_AddFileSystem(1, record->m_device);
	SlFile_SetFileSystemEnabledByName(1, record->m_mount.AsChar(), true);
	return 1;
}

void ResourceManager::UnloadMemoryResidentPackFile(const char* pack)
{
	MemoryResidentPackFile* const record = GetMemoryResidentPackFile(pack);
	if (record == 0)
	{
		return;
	}
	if (record->m_mount.AsChar() != 0)
	{
		SlFile_RemoveOneFileSystem(1, record->m_mount.AsChar());
		delete record->m_device;
		record->m_device = 0;
	}
	g_pResourceManager->UnloadResource(record->m_data);
	g_pResourceManager->UnloadResource(record->m_toc);
	for (unsigned int i = 0; i < m_packs.size(); ++i)
	{
		if (m_packs[i] != record)
		{
			continue;
		}
		m_packs.erase(m_packs.begin() + i);
		delete record;
		break;
	}
}

int ResourceManager::LoadSumoToolResource(ResourceDataBaseEntry* entry, bool async)
{
	SumoToolResourceLoadEvent* const loader = new SumoToolResourceLoadEvent;
	entry->m_loader = loader;
	entry->m_resource.m_data = new SiffLoadSet;
	loader->SetEntry(entry);
	if (!loader->StartLoad(async))
	{
		if (entry->m_resource.m_data != 0)
		{
			delete static_cast<SiffLoadSet*>(entry->m_resource.m_data);
			entry->m_resource.m_data = 0;
		}
		entry->m_failed = 1;
		return false;
	}
	return true;
}

ResourceManager::~ResourceManager()
{
}

// Loading and unloading. A resource already known gains a user; a new one gets an entry for its
// full path under its hash and, when it has a type, is handed to the type's loader.
unsigned int ResourceManager::InternalLoadResource(const SlStringT<char>& name, eResourceType type, bool async)
{
	m_lock.Lock();
	const unsigned int hash = const_cast<SlStringT<char>&>(name).GetHash();
	const ResourceEntryMap::iterator found = m_entries.find(hash);
	if (found == m_entries.end())
	{
		ResourceDataBaseEntry* const entry = new ResourceDataBaseEntry;
		SlStringT<char> path(m_szDataDirectory);
		path += name;
		entry->m_type = type;
		entry->m_path = path;
		entry->m_users = 1;
		entry->m_hash = hash;
		if (entry->m_type != eResourceType_None)
		{
			{
				const SlMutexLock lock(m_entriesLock);
				m_entries.insert(ResourceEntryMap::value_type(hash, entry));
			}
			(this->*s_loadFuncs[entry->m_type])(entry, async);
			SlDebugPrintf(SlDebugLevel_Info, "-> ResourceManager::LoadResource() - %s (%08x)", path.AsChar(), entry->m_hash);
		}
		m_lock.Unlock();
		return entry->m_hash;
	}
	++found->second->m_users;
	m_lock.Unlock();
	return found->second->m_hash;
}

// Construction and teardown.
ResourceManager::ResourceManager()
{
}

unsigned int ResourceManager::LoadResource(const SlStringT<char>& name, eResourceType type, bool async)
{
	eResourceType kind = type;
	if (kind == eResourceType_None)
	{
		SlStringT<char> extension(name.GetFileExt());
		kind = eResourceType_Binary;
		if (extension.GetLength() > 0)
		{
			for (unsigned int i = 0; i < 6; ++i)
			{
				if (extension.CompareCaseInsensitive(kExtensionTypes[i].m_extension))
				{
					kind = kExtensionTypes[i].m_type;
					break;
				}
			}
		}
	}
	return InternalLoadResource(name, kind, async);
}

int ResourceManager::LoadMemoryResidentPackFile(const char* pack, const SlStringT<char>& mount, const SlStringT<char>& root)
{
	char toc[256];
	char data[256];
	sprintf(toc, "%s.toc", pack);
	sprintf(data, "%s.m00", pack);
	const bool present = FileExists(SlStringT<char>(toc)) && FileExists(SlStringT<char>(data));
	if (!present)
	{
		return 0;
	}
	MemoryResidentPackFile* record = new MemoryResidentPackFile;
	record->m_toc = toc;
	record->m_data = data;
	record->m_mount = mount;
	record->m_root = root;
	record->m_file = 0;
	record->m_device = 0;
	record->m_fileRef = 0;
	m_packs.push_back(record);
	g_pResourceManager->InternalLoadResource(SlStringT<char>(toc), eResourceType_Binary, false);
	g_pResourceManager->InternalLoadResource(SlStringT<char>(data), eResourceType_Binary, false);
	return 1;
}

// A SumoTool package (type 4): the loader event and the load set are made here, and a load that
// cannot start deletes the set and marks the entry as failed. The set's memory is the SumoTool
// allocator's.
void* SiffLoadSet::operator new(size_t size)
{
	return SumoToolGlobalMalloc(size, 1, 0, 0);
}

void SiffLoadSet::operator delete(void* memory)
{
	SumoToolGlobalFree(memory, 0);
}

SumoToolResourceLoadEvent::SumoToolResourceLoadEvent()
{
}

void ResourceManager::Open()
{
	if (g_pResourceManager == 0)
	{
		g_pResourceManager = new ResourceManager;
	}
	m_szDataDirectory = "Data\\";
}

void ResourceManager::Close()
{
	if (g_pResourceManager == 0)
	{
		return;
	}
	delete g_pResourceManager;
	g_pResourceManager = 0;
}
