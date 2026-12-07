#pragma once
// Hand-written (docs/Overrides.csv: hand). The race code's resource manager (Libraries/Race/ResourceManager.cpp,
// g_pResourceManager, 0x40 bytes): the resources by the hash of their name relative to the data directory, the memory
// resident pack files and the lock over both.
// Known: the layout (the constructor and destructor: the map's head node and size, the vector's three words cleared, the
// critical section and its initialised word; destroyed in the reverse order), the original's names (ResourceManager:
// InternalLoadResource, the Load* / Unload* handlers by type in s_loadFuncs/s_unloadFuncs, the MemoryResidentPackFile
// functions, m_szDataDirectory) and that the handlers are called as members of the manager.
// Assumed: the member names and the unused words (never touched). Not verified against the running game.
#include "ResourceData.h"
#include "ResourceEntryMap.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlCore/Common/SlStringT.h"
#include "eResourceType.h"
#include <vector>

class ResourceDataBaseEntry;
class SlFileHandle;
class SlFileSystemPackFile;

// a pack file loaded whole and mounted from memory (the original's std::vector<MemoryResidentPackFile*>):
// its table of contents ("<pack>.toc") and data ("<pack>.m00"), the mount name and root of the
// device made over it and, once mounted, the device and the memory file of the data (0x8C bytes)
struct MemoryResidentPackFile
{
	MemoryResidentPackFile();                                       // 0x006FDE30

	SlStringT<char> m_toc;                                        // +0x00
	SlStringT<char> m_data;                                       // +0x20
	SlStringT<char> m_mount;                                      // +0x40
	SlStringT<char> m_root;                                       // +0x60
	SlFileSystemPackFile* m_device;                               // +0x80
	SlFileHandle* m_file;                                         // +0x84
	SlFileHandle* m_fileRef;                                      // +0x88 the device's file (it reads through this word)
};

class ResourceManager
{
public:
	// a type's handlers (0 has none): load gets whether to load in the background, returns success
	typedef int (ResourceManager::* LoadFunc)(ResourceDataBaseEntry* entry, bool async);
	typedef void (ResourceManager::* UnloadFunc)(ResourceDataBaseEntry* entry);

	ResourceManager();                                              // 0x006FEF40
	~ResourceManager();                                             // 0x006FEC80

	static void Open();                                             // 0x006FF460
	static void Close();                                            // 0x006FF510

	static int FileExists(const SlStringT<char>& name);          // 0x006FDBF0
	unsigned int LoadResource(const SlStringT<char>& name, ::eResourceType type, bool async);   // 0x006FEFF0
	void UnloadResource(const SlStringT<char>& name);             // 0x006FE2D0
	int IsLoading(const SlStringT<char>& name);                   // 0x006FE3A0
	ResourceDataBaseEntry* GetResourceEntry(const SlStringT<char>& name);   // 0x006FE450
	ResourceData* GetResource(const SlStringT<char>& name);       // 0x006FE590
	void DeleteFileHandle(const SlStringT<char>& name);           // 0x006FE6A0

	int LoadMemoryResidentPackFile(const char* pack, const SlStringT<char>& mount, const SlStringT<char>& root);   // 0x006FF0F0 (1: both files there)
	MemoryResidentPackFile* GetMemoryResidentPackFile(const char* pack);   // 0x006FDE80
	int IsLoadedMemoryResidentPackFile(const char* pack);           // 0x006FE720
	int RegisterMemoryResidentPackFile(const char* pack);           // 0x006FE780
	void UnloadMemoryResidentPackFile(const char* pack);            // 0x006FE920

	unsigned int InternalLoadResource(const SlStringT<char>& name, ::eResourceType type, bool async);   // 0x006FED60

	int LoadBinaryResource(ResourceDataBaseEntry* entry, bool async);       // 0x006FDCD0 (type 1)
	int LoadTextResource(ResourceDataBaseEntry* entry, bool async);         // 0x006FDB10 (type 2)
	int LoadSumoEngineResource(ResourceDataBaseEntry* entry, bool async);   // 0x006FE0C0 (type 3)
	int LoadSumoToolResource(ResourceDataBaseEntry* entry, bool async);     // 0x006FEA70 (type 4)
	int LoadSoundBank(ResourceDataBaseEntry* entry, bool async);            // 0x006FDA70 (type 5)
	int PrepareSoundBank(ResourceDataBaseEntry* entry, bool async);         // 0x006FDAB0 (type 6)
	void UnloadBinaryResource(ResourceDataBaseEntry* entry);      // 0x006FD970 (types 1 and 2, folded with UnloadTextResource)
	void UnloadSumoEngineResource(ResourceDataBaseEntry* entry);  // 0x006FE180
	void UnloadSumoToolResource(ResourceDataBaseEntry* entry);    // 0x006FDA50
	void UnloadSoundBank(ResourceDataBaseEntry* entry);           // 0x006FDA90
	void UnPrepareSoundBank(ResourceDataBaseEntry* entry);        // 0x006FDAD0

	static SlStringT<char> m_szDataDirectory;                     // 0x00BD0CF8 "Data\"
	static LoadFunc s_loadFuncs[7];                                 // 0x00B72488
	static UnloadFunc s_unloadFuncs[7];                             // 0x00B7246C

	unsigned int m_unknown0;                                       // +0x00
	ResourceEntryMap m_entries;                                   // +0x04 (0x10 bytes)
	std::vector<MemoryResidentPackFile*> m_packs;               // +0x14
	SlMutex m_lock;                                               // +0x24
};

extern ResourceManager* g_pResourceManager;                       // 0x00BD0CF4
