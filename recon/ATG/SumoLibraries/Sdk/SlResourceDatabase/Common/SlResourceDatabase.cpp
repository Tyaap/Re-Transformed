#include "SlMemory/Common/SlMemory.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlResourceDatabaseTables.h"
#include <windows.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include <map>
#include "SlCore/Common/SlStringT.h"
#include <string.h>
#include "SlRender/Common/SlResourceCounter.h"
#include "SlRender/Common/SlTexture.h"
#include <new>
#include "SlAnimation/Common/SlEngineInitParams.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlCore/Common/SlDebug.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "SlFile/Common/SlFile.h"

// The resource database guards its tables with one critical section. Resources are
// kept by {name hash, type} (m_pDatabase, a std::multimap whose entries count how many of the
// resource's parts are ready against how many are needed); per type, register and unregister
// handlers (m_pRegisterHandlers / m_pUnregisterHandlers) are told about its data. Sync handlers
// (told when resources change) are kept in a list (linked through m_pNext) and added
// once (m_registered).
// PrintResources and GetResourceInto are descriptive names;
// the rest are the original's names.
// Start-up: the allocators the libraries are given replace the defaults, the entry and handler
// tables are made, and the engine's resource types are named. A type is its name's FNV hash, down
// 4 bits; SlModel and SlAnim are written as the numbers.

SlMutex SlResourceDatabase::m_tMutex;                      // 0x00BC68F8 SlResourceDatabase::m_tMutex
SlResourceSyncHandler* SlResourceDatabase::ms_pSyncHandlers;      // 0x00BC68F0 SlResourceDatabase::ms_pSyncHandlers

SlResourceEntryTable* SlResourceDatabase::m_pDatabase;                    // 0x00BC68E0
SlResourceHandlerTable* SlResourceDatabase::m_pUnregisterHandlers;        // 0x00BC68E4
SlResourceHandlerTable* SlResourceDatabase::m_pRegisterHandlers;          // 0x00BC68E8

// the resource names by key (a debug table; its find is instantiated at 0x00626960)
struct SlResourceNameEntry
{
	SlResourceNameEntry(const char* text) : name(text)
	{
	}

	SlResourceNameEntry(const SlResourceNameEntry& other) : name(other.name)
	{
	}

	SlStringT<char> name;  // the whole entry: the map node's _Isnil (_Linsert).
};
typedef std::map<unsigned int, SlResourceNameEntry> SlResourceNameMap;
SlResourceNameMap* g_SlResource_Names;                                      // 0x00BC68F4

SlResourceCounter* g_SlResourceCounterList;                                // 0x00BC6914  the counters, last made first

// A resource file's first buffer is a run of chunks: a chunk's header and data, then its relocations
// as a chunk of their own, then the next. The file version must be the one this build reads.
class SlRenderContext;

unsigned int g_SlResourceDatabase_TextureType;                       // 0x00BC68EC

namespace
{
	// one pointer in a chunk's data: in the low two bits how it is fixed up (0 an offset into the
	// data, or with a type set into the second buffer; 1 cleared; 2 a resource's name hash; 3 the
	// same, and a further offset into the resource), the type above the next two
	struct SlResourceReloc
	{
		unsigned int m_offset;
		unsigned int m_flags;
	};

	// the fix-up kinds (m_flags & 3). Guessed: the names.
	enum
	{
		kReloc_Offset = 0,
		kReloc_Null = 1,
		kReloc_Resource = 2,
		kReloc_ResourceOffset = 3
	};

	struct SlResourceChunk
	{
		unsigned int m_type;            // +0x00
		unsigned int m_version;         // +0x04
		unsigned int m_size;            // +0x08 to the next chunk
		unsigned int m_dataSize;        // +0x0C
		unsigned int m_secondOffset;    // +0x10 how far into the second buffer the chunk goes
		unsigned int m_secondSize;      // +0x14
		unsigned int m_unknown18;       // +0x18
		unsigned int m_isResource;      // +0x1C its data starts with a resource header
		unsigned int m_data[1];         // +0x20 (a relocations chunk: the count, then the entries)
	};
}

void SlResource_AddName(unsigned int key, const char* name);         // 0x00627CF0

#define SL_NAME_RESOURCE_TYPE(type, name)                                       \
    SlResource_AddName((type), (name));                                         \
    SlDebugPrintfNoLevel("(Debug) SlResourceDatabase Type %08x : %s\n", (type), (name))
#define SL_NAME_RESOURCE(name) SL_NAME_RESOURCE_TYPE(SlStringIdHash<sizeof(name)>::Calc(name, kFnvOffsetBasis) >> 4, name)

// the resource (not counted) stored through the pointer, which is returned
void** SlResourceDatabase_GetResourceInto(void** out, unsigned int nameHash, unsigned int typeHash, unsigned int flags)
{
	*out = SlResourceDatabase::GetResource(nameHash, typeHash, flags);
	return out;
}

// The resource database's defaults: the default allocators, 0x800 entries and 0x100 handlers.
SlResourceDatabaseInitParams::SlResourceDatabaseInitParams()
{
	m_pCpuAllocator = 0;
	m_pGpuAllocator = 0;
	m_entryTableSize = 0x800;
	m_handlerTableSize = 0x100;
}

// a reference dropped; the last one hands the object to OnLastRelease
void SlResourceSyncObject::Release()
{
	if (InterlockedDecrement(&m_refCount) == 0)
	{
		OnLastRelease();
	}
}

void SlResourceDatabase::AddSyncHandler(SlResourceSyncHandler& handler)
{
	SlResourceDatabase::m_tMutex.Lock();
	if (handler.m_registered == 0)
	{
		handler.m_pNext = SlResourceDatabase::ms_pSyncHandlers;
		SlResourceDatabase::ms_pSyncHandlers = &handler;
		handler.m_registered = 1;
	}
	SlResourceDatabase::m_tMutex.Unlock();
}

// every registered resource (its name hash, references and name; the ones still waiting for
// parts with their ready / needed counts) to the debug output
void SlResourceDatabase::PrintResources()
{
	SlDebugPrintfNoLevel("\nSlResourceDatabase:\n\n");
	SlResourceDatabase::m_tMutex.Lock();
	if (m_pDatabase == 0)
	{
		SlDebugPrintfNoLevel(" - not initialised!\n");
	}
	else
	{
		for (SlResourceEntryMap::iterator it = m_pDatabase->m_map.begin(); it != m_pDatabase->m_map.end(); ++it)
		{
			const SlResourceDatabase::DatabaseEntry& entry = it->second;
			SlResourceHeader* const header = entry.m_pResource;
			const char* name = header->m_pName;
			if (name == 0)
			{
				name = "<null>";
			}
			if (entry.m_readyCount != entry.m_neededCount)
			{
				SlDebugPrintfNoLevel(" %08x : %d refs * NOT READY [%d/%d] : %s\n", header->m_nameHash,
					InterlockedExchangeAdd(&header->m_refCount, 0), entry.m_readyCount, entry.m_neededCount, name);
			}
			else
			{
				SlDebugPrintfNoLevel(" %08x : %d refs : %s\n", header->m_nameHash, InterlockedExchangeAdd(&header->m_refCount, 0), name);
			}
		}
	}
	SlResourceDatabase::m_tMutex.Unlock();
	SlDebugPrintfNoLevel("\n");
}

// Removing a handler takes the first entry of that type with that function out, under the lock.
void SlResourceDatabase::RemoveRegisterHandler(unsigned int type, HandlerFn handler)
{
	SlResourceDatabase::m_tMutex.Lock();
	SlResourceHandlerMap& handlers = m_pRegisterHandlers->m_map;
	const std::pair<SlResourceHandlerMap::iterator, SlResourceHandlerMap::iterator> range = handlers.equal_range(type);
	for (SlResourceHandlerMap::iterator it = range.first; it != range.second; ++it)
	{
		if (it->second.m_pFunction == handler)
		{
			handlers.erase(it);
			break;
		}
	}
	SlResourceDatabase::m_tMutex.Unlock();
}

void SlResourceDatabase::RemoveUnRegisterHandler(unsigned int type, HandlerFn handler)
{
	SlResourceDatabase::m_tMutex.Lock();
	SlResourceHandlerMap& handlers = m_pUnregisterHandlers->m_map;
	const std::pair<SlResourceHandlerMap::iterator, SlResourceHandlerMap::iterator> range = handlers.equal_range(type);
	for (SlResourceHandlerMap::iterator it = range.first; it != range.second; ++it)
	{
		if (it->second.m_pFunction == handler)
		{
			handlers.erase(it);
			break;
		}
	}
	SlResourceDatabase::m_tMutex.Unlock();
}

// the last resource registered under the name and type (0 when there is none, or, with flags,
// when it is not ready yet)
void* SlResourceDatabase::GetResource(unsigned int nameHash, unsigned int typeHash, unsigned int flags)
{
	SlResourceDatabase::m_tMutex.Lock();
	const std::pair<SlResourceEntryMap::iterator, SlResourceEntryMap::iterator> range =
		m_pDatabase->m_map.equal_range(SlResourceKey(nameHash, typeHash));
	if (range.first == range.second)
	{
		SlResourceDatabase::m_tMutex.Unlock();
		return 0;
	}
	SlResourceEntryMap::iterator it = range.second;
	--it;
	if (flags != 0 && it->second.m_neededCount != it->second.m_readyCount)
	{
		SlResourceDatabase::m_tMutex.Unlock();
		return 0;
	}
	SlResourceDatabase::m_tMutex.Unlock();
	return it->second.m_pResource;
}

// the resource's entry taken out of the database
void SlResourceDatabase::UnRegisterResource(SlResourceHeader* header, unsigned int type)
{
	SlResourceDatabase::m_tMutex.Lock();
	SlResourceEntryMap& entries = m_pDatabase->m_map;
	const std::pair<SlResourceEntryMap::iterator, SlResourceEntryMap::iterator> range =
		entries.equal_range(SlResourceKey(header->m_nameHash, type));
	for (SlResourceEntryMap::iterator it = range.first; it != range.second; ++it)
	{
		if (it->second.m_pResource == header)
		{
			entries.erase(it);
			break;
		}
	}
	SlResourceDatabase::m_tMutex.Unlock();
}

// one more part of the resource (which starts with its header) is ready
void SlResourceDatabase::SetReady(SlResourceHeader* header, unsigned int type)
{
	SlResourceDatabase::m_tMutex.Lock();
	const std::pair<SlResourceEntryMap::iterator, SlResourceEntryMap::iterator> range =
		m_pDatabase->m_map.equal_range(SlResourceKey(header->m_nameHash, type));
	for (SlResourceEntryMap::iterator it = range.first; it != range.second; ++it)
	{
		if (it->second.m_pResource == header)
		{
			++it->second.m_readyCount;
			break;
		}
	}
	SlResourceDatabase::m_tMutex.Unlock();
}

// any local player (their indices and the count) whose slot (0xEC04 bytes
// a resource's name from the names table, or "Name not found"
const char* SlResource_GetName(unsigned int key)
{
	if (g_SlResource_Names != 0)
	{
		const SlResourceNameMap::iterator found = g_SlResource_Names->find(key);
		if (found != g_SlResource_Names->end())
		{
			if (found->second.name.m_uLength == 0)
			{
				return g_pEmptyString;
			}
			return found->second.name.m_pData;
		}
	}
	return "Name not found";
}

void SlResourceDatabase::AddRegisterHandler(unsigned int type, HandlerFn handler)
{
	SlResourceDatabase::m_tMutex.Lock();
	SlResourceDatabase::HandlerEntry entry;
	entry.m_pFunction = handler;
	m_pRegisterHandlers->m_map.insert(SlResourceHandlerValue(type, entry));
	SlResourceDatabase::m_tMutex.Unlock();
}

void SlResourceDatabase::AddUnRegisterHandler(unsigned int type, HandlerFn handler)
{
	SlResourceDatabase::m_tMutex.Lock();
	SlResourceDatabase::HandlerEntry entry;
	entry.m_pFunction = handler;
	m_pUnregisterHandlers->m_map.insert(SlResourceHandlerValue(type, entry));
	SlResourceDatabase::m_tMutex.Unlock();
}

// Each chunk's unregister handlers are told; a resource chunk that had any leaves the database, and
// the resources the chunk's relocations hold are let go. The sync handlers hear of it last.
void SlResourceDatabase_UnregisterData(void* data, unsigned int size, void* second, unsigned int, void* owner, SlResourceSyncObject* sync)
{
	if (sync != 0)
	{
		InterlockedIncrement(&sync->m_refCount);
	}
	if (data != 0)
	{
		char* secondData = static_cast<char*>(second);
		::SlResourceChunk* chunk = static_cast<::SlResourceChunk*>(data);
		::SlResourceChunk* const end = reinterpret_cast<::SlResourceChunk*>(static_cast<char*>(data) + size);
		while (chunk != end)
		{
			::SlResourceChunk* const relocs = reinterpret_cast<::SlResourceChunk*>(reinterpret_cast<char*>(chunk) + chunk->m_size);
			SlResourceDatabase::m_tMutex.Lock();
			SlResourceHandlerMap& handlers = SlResourceDatabase::m_pUnregisterHandlers->m_map;
			const std::pair<SlResourceHandlerMap::iterator, SlResourceHandlerMap::iterator> range = handlers.equal_range(chunk->m_type);
			bool handled = false;
			if (range.first != range.second)
			{
				for (SlResourceHandlerMap::iterator it = range.first; it != range.second; ++it)
				{
					it->second.m_pFunction(reinterpret_cast<char*>(chunk->m_data), chunk->m_dataSize, secondData, chunk->m_secondSize, owner);
				}
				handled = true;
			}
			SlResourceDatabase::m_tMutex.Unlock();
			if (chunk->m_isResource != 0 && handled)
			{
				SlResourceDatabase::UnRegisterResource(reinterpret_cast<SlResourceHeader*>(chunk->m_data), chunk->m_type);
			}
			if (chunk->m_version == Sl_File_Version)
			{
				::SlResourceReloc* reloc = reinterpret_cast<::SlResourceReloc*>(&relocs->m_data[1]);
				for (unsigned int i = 0; i < relocs->m_data[0]; ++i, ++reloc)
				{
					if ((reloc->m_flags & 3) - 1 <= 2)
					{
						SlResourceHeader* const resource = *reinterpret_cast<SlResourceHeader**>(reinterpret_cast<char*>(chunk->m_data) + reloc->m_offset);
						if (resource != 0)
						{
							InterlockedDecrement(&resource->m_refCount);
						}
					}
				}
			}
			chunk = reinterpret_cast<::SlResourceChunk*>(reinterpret_cast<char*>(relocs) + relocs->m_size);
			secondData += chunk->m_secondOffset;
		}
		if (sync == 0)
		{
			return;
		}
		SlResourceDatabase::m_tMutex.Lock();
		for (SlResourceSyncHandler* handler = SlResourceDatabase::ms_pSyncHandlers; handler != 0; handler = handler->m_pNext)
		{
			handler->Sync(owner, sync);
		}
		SlResourceDatabase::m_tMutex.Unlock();
	}
	if (sync != 0 && InterlockedDecrement(&sync->m_refCount) == 0)
	{
		sync->OnLastRelease();
	}
}

SlResourceHandlerTable::SlResourceHandlerTable(unsigned int count)
	: m_nodes(kNodeSize, count + 2),
	m_allocator(&m_nodes.m_pool),
	m_map(std::less<unsigned int>(), m_allocator)
{
}

SlResourceEntryTable::SlResourceEntryTable(unsigned int count)
	: m_nodes(kNodeSize, count + 2),
	m_allocator(&m_nodes.m_pool),
	m_map(std::less<SlResourceKey>(), m_allocator)
{
}

// a new entry for the resource: not ready (0 of 1 parts); the caller (under the lock) adjusts the
// counts
SlResourceDatabase::DatabaseEntry* SlResourceDatabase::RegisterResourceInternal(SlResourceHeader* header, unsigned int type)
{
	SlResourceDatabase::DatabaseEntry entry;
	entry.m_readyCount = 0;
	entry.m_neededCount = 1;
	entry.m_pResource = header;
	const SlResourceEntryMap::iterator it =
		m_pDatabase->m_map.insert(SlResourceEntryValue(SlResourceKey(header->m_nameHash, type), entry));
	return &it->second;
}

// Each chunk's relocations are applied (a named resource gains a reference), then its register
// handlers are told. A resource chunk enters the database: its entry counts the handlers that
// took it as parts needed, and one part as ready. A texture named like an existing one takes over
// that one's device texture first. A chunk of the wrong version rejects the whole file: 1.
int SlResourceDatabase_RegisterData(void* data, unsigned int size, void* second, unsigned int, SlRenderContext* context, SlResourceSyncObject* sync)
{
	if (sync != 0)
	{
		InterlockedIncrement(&sync->m_refCount);
	}
	if (data != 0)
	{
		::SlResourceChunk* chunk = static_cast<::SlResourceChunk*>(data);
		::SlResourceChunk* const end = reinterpret_cast<::SlResourceChunk*>(static_cast<char*>(data) + size);
		char* secondData = static_cast<char*>(second);
		if (chunk != end)
		{
			if (chunk->m_version != Sl_File_Version)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlResourceDatabase.cpp", 0x133);
				SlDebugPrintf(SlDebugLevel_Info, "File Version Expected:%d Found: %d", Sl_File_Version, chunk->m_version);
				if (chunk->m_version != Sl_File_Version)
				{
					SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlResourceDatabase.cpp", 0x138);
					SlDebugPrintf(SlDebugLevel_Error, "Problem: ChunkId:0x%x FileVersion is invalid, Expected:%d found :%d.  Solution: Please reconvert this asset. <RegisterData File Rejected>",
						chunk->m_type, Sl_File_Version, chunk->m_version);
					if (sync != 0)
					{
						sync->Release();
					}
					return 1;
				}
			}
			do
			{
				::SlResourceChunk* const relocs = reinterpret_cast<::SlResourceChunk*>(reinterpret_cast<char*>(chunk) + chunk->m_size);
				SlResourceDatabase::m_tMutex.Lock();
				SlResourceHandlerMap& handlers = SlResourceDatabase::m_pRegisterHandlers->m_map;
				const std::pair<SlResourceHandlerMap::iterator, SlResourceHandlerMap::iterator> range = handlers.equal_range(chunk->m_type);
				if (chunk->m_version == Sl_File_Version)
				{
					::SlResourceReloc* reloc = reinterpret_cast<::SlResourceReloc*>(&relocs->m_data[1]);
					for (unsigned int i = relocs->m_data[0]; i != 0; --i, ++reloc)
					{
						const unsigned int flags = reloc->m_flags;
						unsigned int* const cell = reinterpret_cast<unsigned int*>(reinterpret_cast<char*>(chunk->m_data) + reloc->m_offset);
						const unsigned int nameHash = *cell;
						switch (flags & 3)
						{
						case kReloc_Offset:
							*cell += reinterpret_cast<unsigned int>((flags & 0xFFFFFFF0) != 0 ? secondData : reinterpret_cast<char*>(chunk->m_data));
							break;
						case kReloc_Null:
							*cell = 0;
							break;
						case kReloc_Resource:
							if (nameHash == 0)
							{
								*cell = 0;
							}
							else
							{
								SlResourceHeader* const resource = static_cast<SlResourceHeader*>(SlResourceDatabase::GetResource(nameHash, flags >> 4, 0));
								*cell = reinterpret_cast<unsigned int>(resource);
								if (resource == 0)
								{
									SlDebugPrintf(SlDebugLevel_Warning, "Failed to find resource id:%08x type: %08x ( %s )\n", nameHash, flags >> 4, SlResource_GetName(flags >> 4));
								}
								else
								{
									InterlockedIncrement(&resource->m_refCount);
								}
							}
							break;
						case kReloc_ResourceOffset:
							if (nameHash == 0)
							{
								cell[1] = 0;
								*cell = 0;
							}
							else
							{
								SlResourceHeader* const resource = static_cast<SlResourceHeader*>(SlResourceDatabase::GetResource(nameHash, flags >> 4, 0));
								if (resource == 0)
								{
									*cell = 0;
									cell[1] = 0;
									SlDebugPrintf(SlDebugLevel_Warning, "Failed to find resource id:%08x type: %08x ( %s )\n", nameHash, flags >> 4, SlResource_GetName(flags >> 4));
								}
								else
								{
									InterlockedIncrement(&resource->m_refCount);
									cell[1] += reinterpret_cast<unsigned int>(resource);
									*cell = reinterpret_cast<unsigned int>(resource);
								}
							}
							break;
						}
					}
				}
				if (range.first == range.second)
				{
					SlResourceDatabase::m_tMutex.Unlock();
				}
				else
				{
					if (chunk->m_version != Sl_File_Version)
					{
						SlResourceDatabase::m_tMutex.Unlock();
						SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlResourceDatabase.cpp", 0x200);
						SlDebugPrintf(SlDebugLevel_Error, "Problem: Embedded ChunkId:0x%x FileVersion is invalid, Expected:%d found :%d.  Solution: Please reconvert this asset. <RegisterData File Rejected>",
							chunk->m_type, Sl_File_Version, chunk->m_version);
						if (sync != 0 && InterlockedDecrement(&sync->m_refCount) == 0)
						{
							sync->OnLastRelease();
						}
						return 1;
					}
					if (chunk->m_isResource == 0)
					{
						for (SlResourceHandlerMap::iterator it = range.first; it != range.second; ++it)
						{
							it->second.m_pFunction(reinterpret_cast<char*>(chunk->m_data), chunk->m_dataSize, secondData, chunk->m_secondSize, context);
						}
						SlResourceDatabase::m_tMutex.Unlock();
					}
					else
					{
						if (chunk->m_type == g_SlResourceDatabase_TextureType)
						{
							SlResourceDatabase::m_tMutex.Lock();
							SlResourceEntryMap& entries = SlResourceDatabase::m_pDatabase->m_map;
							const std::pair<SlResourceEntryMap::iterator, SlResourceEntryMap::iterator> existing =
								entries.equal_range(SlResourceKey(chunk->m_data[0], chunk->m_type));
							if (existing.first == existing.second)
							{
								SlResourceDatabase::m_tMutex.Unlock();
							}
							else
							{
								SlResourceEntryMap::iterator last = existing.second;
								--last;
								SlResourceDatabase::m_tMutex.Unlock();
								if (last->second.m_pResource != 0)
								{
									SlTexture_AdoptDeviceTexture(static_cast<SlTexture*>(reinterpret_cast<SlResourceHeader*>(chunk->m_data)), static_cast<const SlTexture*>(last->second.m_pResource));
								}
							}
						}
						SlResourceDatabase::DatabaseEntry* const entry =
							SlResourceDatabase::RegisterResourceInternal(reinterpret_cast<SlResourceHeader*>(chunk->m_data), chunk->m_type);
						for (SlResourceHandlerMap::iterator it = range.first; it != range.second; ++it)
						{
							if (it->second.m_pFunction(reinterpret_cast<char*>(chunk->m_data), chunk->m_dataSize, secondData, chunk->m_secondSize, context) != 0)
							{
								++entry->m_neededCount;
							}
						}
						++entry->m_readyCount;
						SlResourceDatabase::m_tMutex.Unlock();
					}
				}
				secondData += chunk->m_secondOffset;
				chunk = reinterpret_cast<::SlResourceChunk*>(reinterpret_cast<char*>(relocs) + relocs->m_size);
			} while (chunk != end);
		}
		if (sync == 0)
		{
			return 0;
		}
		SlResourceDatabase::m_tMutex.Lock();
		for (SlResourceSyncHandler* handler = SlResourceDatabase::ms_pSyncHandlers; handler != 0; handler = handler->m_pNext)
		{
			handler->Sync(context, sync);
		}
		SlResourceDatabase::m_tMutex.Unlock();
	}
	if (sync != 0 && InterlockedDecrement(&sync->m_refCount) == 0)
	{
		sync->OnLastRelease();
	}
	return 0;
}

// a named resource registered with `needed` more parts to wait for and `ready` more already done
// (with none of either it is ready at once)
void SlResourceDatabase::RegisterResource(SlResourceHeader* header, unsigned int type, unsigned int needed, unsigned int ready)
{
	if (header->m_nameHash == 0)
	{
		return;
	}
	SlResourceDatabase::m_tMutex.Lock();
	SlResourceDatabase::DatabaseEntry* const entry = RegisterResourceInternal(header, type);
	entry->m_neededCount += needed;
	entry->m_readyCount += ready + 1;
	SlResourceDatabase::m_tMutex.Unlock();
}

// the table comes into being with its first name
void SlResource_AddName(unsigned int key, const char* name)
{
	if (g_SlResource_Names == 0)
	{
		g_SlResource_Names = new SlResourceNameMap;
	}
	g_SlResource_Names->insert(SlResourceNameMap::value_type(key, name));
}

void SlResourceDatabase::Init(const SlResourceDatabaseInitParams& params)
{
	if (params.m_pCpuAllocator != 0)
	{
		SlResourceAllocator::ms_tCpuAllocator = *params.m_pCpuAllocator;
	}
	if (params.m_pGpuAllocator != 0)
	{
		SlResourceAllocator::ms_tGpuAllocator = *params.m_pGpuAllocator;
	}
	m_pDatabase = new (SlResourceAllocator::ms_tCpuAllocator.m_pAllocLow(0x38, 0x10)) SlResourceEntryTable(params.m_entryTableSize);
	m_pRegisterHandlers = new (SlResourceAllocator::ms_tCpuAllocator.m_pAllocLow(0x38, 0x10)) SlResourceHandlerTable(params.m_handlerTableSize);
	m_pUnregisterHandlers = new (SlResourceAllocator::ms_tCpuAllocator.m_pAllocLow(0x38, 0x10)) SlResourceHandlerTable(params.m_handlerTableSize);
	SlDebugPrintfNoLevel("\n");
	SL_NAME_RESOURCE_TYPE(0x31912CA, "SlModel");
	SL_NAME_RESOURCE("SlModelResource");
	SL_NAME_RESOURCE("SlLightBase");
	SL_NAME_RESOURCE("SlCamera");
	SL_NAME_RESOURCE("SlVertexStream");
	SL_NAME_RESOURCE("SlVertexDeclaration");
	SL_NAME_RESOURCE("SlTexture");
	SL_NAME_RESOURCE("SlShader");
	SL_NAME_RESOURCE("SlSampler");
	SL_NAME_RESOURCE("SlPrimitive");
	SL_NAME_RESOURCE("SlMaterialBinding");
	SL_NAME_RESOURCE("SlMaterial2");
	SL_NAME_RESOURCE("SlIndexStream");
	SL_NAME_RESOURCE("SlConstantBuffer");
	SL_NAME_RESOURCE("SlConstantBufferDesc");
	SL_NAME_RESOURCE_TYPE(0xA8F3129, "SlAnim");
	SL_NAME_RESOURCE("SlSkeleton");
}

// At shutdown: when any count is not zero, the resources and every count, its name padded to 20.
void SlResource_ReportAllocated()
{
	SlResourceCounter* counter = g_SlResourceCounterList;
	if (counter == 0)
	{
		return;
	}
	while (InterlockedExchangeAdd(&counter->m_count, 0) == 0)
	{
		counter = counter->m_next;
		if (counter == 0)
		{
			return;
		}
	}
	SlResourceDatabase::PrintResources();
	SlDebugPrintfNoLevel("Resources still allocated:\n");
	for (counter = g_SlResourceCounterList; counter != 0; counter = counter->m_next)
	{
		char name[0x100];
		strcpy_s(name, sizeof(name), counter->m_name);
		unsigned int length = strlen(name);
		if (static_cast<int>(length) < 0x14)
		{
			memset(name + length, ' ', 0x14 - length);
			length += 0x14 - length;
		}
		name[length] = 0;
		SlDebugPrintfNoLevel("%s: %d\n", name, InterlockedExchangeAdd(&counter->m_count, 0));
	}
}
