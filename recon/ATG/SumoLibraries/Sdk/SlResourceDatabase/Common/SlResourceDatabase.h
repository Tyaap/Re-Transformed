#pragma once
// Hand-written (docs/Overrides.csv: hand;SlResourceDatabase): the resource database
// (ATG/SumoLibraries/Sdk/SlResourceDatabase/Common/SlResourceDatabase.cpp), named from the original's symbols
// (SlResourceDatabase::m_pDatabase, RegisterResourceInternal,
// SetReady, ...). The tables live in
// SlResourceDatabaseTables.h (only the database's own file needs them).
#include "SlRender/Common/SlInterlocked.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlSceneManager/Common/SlResPtr.h"

// an object handed to the sync handlers with a resource change; reference counted, one slot runs
// when the last reference goes (the original's vtable; the name is descriptive)
class SlResourceSyncObject
{
public:
	virtual ~SlResourceSyncObject() {}
	virtual void OnLastRelease() = 0;

	void Release();             // 0x00447190

	volatile long m_refCount;   // +0x4
};
class SlResourceEntryTable;
class SlResourceHandlerTable;
struct SlResourceDatabaseInitParams;

// the start of every registered resource: its name hash, its name (0 in a release build) and its
// reference count. Its constructor runs before the resource's members are built (SlModel, SlMaterial2,
// SlVertexStream: +0 / +4 cleared, then the count with InterlockedExchange).
struct SlResourceHeader
{
	SlResourceHeader() : m_nameHash(0), m_pName(0) { InterlockedExchange(&m_refCount, 0); }

	unsigned int m_nameHash;        // +0x0
	const char* m_pName;            // +0x4
	volatile long m_refCount;       // +0x8
};

// told when resources change (UnregisterData); kept in a list through m_pNext, added once
// (m_registered). Vtable: the (empty) destructor, then Sync.
class SlResourceSyncHandler
{
public:
	virtual ~SlResourceSyncHandler() {}
	virtual void Sync(void* context, SlResourceSyncObject* object) = 0;   // pure (_purecall in the base vtable 0x00AA85FC)

	SlResourceSyncHandler* m_pNext;   // +0x4
	int m_registered;                   // +0x8
};

class SlResourceDatabase
{
public:
	static SlMutex m_tMutex;  // 0x00BC68F8
	static SlResourceSyncHandler* ms_pSyncHandlers;  // 0x00BC68F0
	// a register / unregister handler: told the data, its size, the resource, its type and the
	// caller's context
	typedef unsigned int (*HandlerFn)(void*, unsigned int, void*, unsigned int, void*);

	// the value of a handler table entry (std::multimap<unsigned int, HandlerEntry>, by type)
	struct HandlerEntry
	{
		HandlerFn m_pFunction;          // +0x0
	};

	// the value of a database entry (std::multimap<std::pair<name hash, type>, DatabaseEntry>): a
	// resource is ready once m_readyCount reaches m_neededCount
	struct DatabaseEntry
	{
		unsigned int m_readyCount;      // +0x0
		unsigned int m_neededCount;     // +0x4
		SlResourceHeader* m_pResource; // +0x8
	};

	template <class T> static SlResPtr<T> FindResourceByHash(unsigned int nameHash, unsigned int typeHash, int flags)
	{
		return SlResPtr<T>(static_cast<T*>(GetResource(nameHash, typeHash, static_cast<unsigned int>(flags))));
	}

	static void Init(const SlResourceDatabaseInitParams& params);                     // 0x00627E10
	static void AddSyncHandler(SlResourceSyncHandler& handler);                       // 0x00625EF0
	static void PrintResources();                                                       // 0x00626840
	static void RemoveRegisterHandler(unsigned int type, HandlerFn handler);            // 0x00626D80
	static void RemoveUnRegisterHandler(unsigned int type, HandlerFn handler);          // 0x00626E40
	static void* GetResource(unsigned int nameHash, unsigned int typeHash, unsigned int flags);   // 0x00626F00
	static void UnRegisterResource(SlResourceHeader* header, unsigned int type);      // 0x00626FA0
	static void SetReady(SlResourceHeader* header, unsigned int type);                            // 0x00627070
	static void AddRegisterHandler(unsigned int type, HandlerFn handler);               // 0x006272F0
	static void AddUnRegisterHandler(unsigned int type, HandlerFn handler);             // 0x00627340
	static SlResourceDatabase::DatabaseEntry* RegisterResourceInternal(SlResourceHeader* header, unsigned int type);   // 0x006276C0
	static void RegisterResource(SlResourceHeader* header, unsigned int type, unsigned int needed, unsigned int ready);   // 0x00627C20

	static SlResourceEntryTable* m_pDatabase;                 // 0x00BC68E0
	static SlResourceHandlerTable* m_pUnregisterHandlers;     // 0x00BC68E4
	static SlResourceHandlerTable* m_pRegisterHandlers;       // 0x00BC68E8
};

class SlRenderContext;
class SlResourceSyncObject;

void SlResourceDatabase_UnregisterData(void* data, unsigned int size, void* second, unsigned int, void* owner, SlResourceSyncObject* sync);  // 0x00627390
int SlResourceDatabase_RegisterData(void* data, unsigned int size, void* second, unsigned int, SlRenderContext* context, SlResourceSyncObject* sync);  // 0x00627730
void** SlResourceDatabase_GetResourceInto(void** out, unsigned int nameHash, unsigned int typeHash, unsigned int flags);  // 0x0052A3C0
const char* SlResource_GetName(unsigned int key);  // 0x00627130
void SlResource_ReportAllocated();                 // 0x00628400
