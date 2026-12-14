#include "SeRTTI.h"
#include "SeApp.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlCore/Common/SlStringT.h"
#include "SeAttribute.h"
#include "SeNodeBase.h"
#include "SeManagerBase.h"
#include "SeNodeRelease.h"
#include "SeTArray.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include <windows.h>
#include "SlCore/Common/SlDebug.h"

// The run-time type records form a list (the first one, each pointing at the next) and each has an index. The
// application keeps a derivation bit table (one row of 0x140 bits per class): a class derives from another when the bit
// at (base index * row length + class index) is set.
// A class with a resource handler registers it with the resource database under its resource type (whose low four
// bits are flags).

namespace
{
	// the object kinds (the constructor's tag type: SeNodeBase*, SeManagerBase*, SeBaseClass*)
	enum
	{
		kKind_Node = 0,
		kKind_Singleton = 1,
		kKind_Class = 2
	};
}

SE_RTTI* SE_RTTI::ms_pFirstRTTI = 0;  // 0x00BC3D28 (descriptive name)
int g_RttiSlRegisterHandler_count = 0;  // 0x00BC3D30 (descriptive name)
// Not in the original: the file objects refused because their class's size is not the file's (a reconstruction
// that changed a loaded class's layout; tests\run_game_tests.ps1 fails on the report)
int g_RttiSlRegisterHandler_sizeMismatches = 0;

int SE_RTTI::IsA(const SE_RTTI& other) const
{
	return this == &other;
}

void SE_RTTI::SetRTTIIndex(int index)
{
	m_index = index;
}

SE_RTTI* SE_RTTI::GetFirstRTTI()
{
	return ms_pFirstRTTI;
}

SE_RTTI* SE_RTTI::GetNextRTTI() const
{
	return m_pNext;
}

int SE_RTTI::GetObjectType() const
{
	return m_objectType;
}

int SE_RTTI::IsInitialised() const
{
	return m_initialised;
}

void SE_RTTI::RegisterSlResourceNodeHandler()
{
	SlResourceDatabase::AddRegisterHandler(m_classId >> 4, m_pRegisterHandler);
}

void SE_RTTI::UnregisterSlResourceNodeHandler()
{
	SlResourceDatabase::RemoveRegisterHandler(m_classId >> 4, m_pRegisterHandler);
}

// Every type record but the singletons' is closed (Close), down the list.
void SE_RTTI::Shutdown()
{
	for (SE_RTTI* rtti = ms_pFirstRTTI; rtti != 0; rtti = rtti->m_pNext)
	{
		if (rtti->m_objectType != kKind_Singleton)
		{
			rtti->Close();
		}
	}
}

void SE_RTTI::Construct(const char* name, const SE_RTTI* parent, SeClassId id, SeManagerBase** ppManager, unsigned int size,
	unsigned int, const char*, int objectType, SeRttiCreateFn create,
	SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler,
	SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile)
{
	m_keepSingletonOnClose = 0;
	m_pTemporary = 0;
	m_metaFileSerialise = 0;
	m_pNext = ms_pFirstRTTI;
	ms_pFirstRTTI = this;
	m_classId = id.m_hash;
	m_pName = name;
	m_size = id.m_size;
	m_initialised = 0;
	m_isSerialised = 1;
	m_isUserCreatable = 1;
	m_nodeNameIsAFilename = 0;
	m_managerListVisible = 1;
	m_pObjectVtable = id.m_pObjectVtable;
	m_classShowInEditor = 1;
	m_pszNamePrefix = 0;
	m_instanceCount = 0;
	m_pszIcon = 0;
	m_pszOpenIcon = 0;
	m_pszCategory = 0;
	m_pParent = parent;
	m_classId = id.m_hash;
	m_pObjectVtable = id.m_pObjectVtable;
	m_size = size;
	m_ppManager = ppManager;
	m_objectType = objectType;
	m_pCreate = create;
	m_pPlacementCreate = placementCreate;
	m_pRegisterHandler = registerHandler;
	m_pOnCreateObjectFromFile = onCreateObjectFromFile;
	m_pSingleton = 0;
	m_unknown22C = 0;
	m_unknown244 = 1;
	m_index = -1;
	m_isDuplicateName = 0;
	m_unknown238 = 1;
}

// Destruction: nothing of its own; the attribute root goes, then the owned records (m_owned, an
// owning array deletes them).
SE_RTTI::~SE_RTTI()
{
}

int SE_RTTI::DerivesFrom(const char* name) const
{
	for (const SE_RTTI* rtti = this; rtti != 0; rtti = rtti->m_pParent)
	{
		if (strcmp(rtti->m_pName, name) == 0)
		{
			return 1;
		}
	}
	return 0;
}

// the resource handler every class registers (through its RttiSlRegisterHandler<T>
// instance, Libraries/Race/Source/SeRttiTemplates.h, which adds the class size and record). The resource
// gets the class's object vtable; when the object's type size is the class size, the object registers
// with its owner first if it asks to, each record from the class up to the root (skipping SeInstanceNode's,
// which runs first) runs its after-load hook on it, and the owner hears of it. Returns whether every hook
// succeeded. The handled resources are counted.
unsigned int RttiSlRegisterHandler(void* resource, unsigned int, void*, unsigned int, void*, unsigned int size, SE_RTTI* rtti)
{
	++g_RttiSlRegisterHandler_count;
	*static_cast<void***>(resource) = rtti->m_pObjectVtable;
	SeNodeBase* const object = static_cast<SeNodeBase*>(resource);
	if (object->GetFileClassSize() == 0 || object->GetFileClassSize() != size)
	{
		if (object->GetFileClassSize() != 0 && g_RttiSlRegisterHandler_sizeMismatches++ < 20)
		{
			SlDebugPrintf(SlDebugLevel_Error, "RttiSlRegisterHandler: class size mismatch: %s is %u bytes, the file's object %u",
				rtti->m_pName, size, object->GetFileClassSize());
		}
		return 0;
	}
	SeNodeBase* registered = 0;
	if (object->IsANode() != 0)
	{
		object->RegisterWithOwner();
		registered = object;
	}
	const SE_RTTI* chain[20];
	int count = 0;
	const SE_RTTI* instanceNode = 0;
	const unsigned int instanceNodeId = FnvHashString("SeInstanceNode");
	for (const SE_RTTI* record = rtti; record != 0; record = record->m_pParent)
	{
		if (record->m_classId != instanceNodeId)
		{
			chain[count++] = record;
		}
		else
		{
			instanceNode = record;
		}
	}
	// Not in the original: the hooks run under the scene graph's lock. SeGraphNode's hook links the node under its
	// parent (a live graph while a level loads) before the class's own hooks have set it up (a trigger phantom's
	// collision phantom is still the file's pointer); the cache rebuild (Cache::DoCleanGraph) takes the same lock,
	// so the main thread's walks only meet the node once it is whole.
	SeGraphNode::m_ClassMutex.Lock();
	if (instanceNode != 0)
	{
		instanceNode->m_pOnCreateObjectFromFile(object);
	}
	unsigned int all = 1;
	while (--count >= 0)
	{
		all &= chain[count]->m_pOnCreateObjectFromFile(object);
	}
	SeGraphNode::m_ClassMutex.Unlock();
	if (registered != 0)
	{
		registered->RegisterNode();
	}
	return all;
}

// empties the attribute root (its two strings and its owned children), then drops
// the class's object. A singleton is released unless the record keeps it (its keep flag, which
// returns at once) or its name is a duplicate (then it is only forgotten). A temporary object is
// unnamed, told and deleted; the manager slot is then cleared.
void SE_RTTI::Close()
{
	SlStringT<char>::IntDeleteAll(m_attributes.m_pickerType);
	SlStringT<char>::IntDeleteAll(m_attributes.m_name);
	m_attributes.m_children.DeleteAll();

	if (m_keepSingletonOnClose == 1)
	{
		if (m_pSingleton != 0)
		{
			m_pSingleton->SetUidName(0, 1);
		}
		return;
	}
	SlDebugPrintf(SlDebugLevel_Info, "Closing Rtti:%s", m_pName);
	if (m_isDuplicateName != 0)
	{
		m_pSingleton = 0;
	}
	else if (m_pSingleton != 0)
	{
		m_pSingleton->SetUidName(0, 1);
		m_pSingleton->Release();
		m_pSingleton = 0;
	}
	else if (m_pTemporary != 0)
	{
		SeNodeBase* const temporary = m_pTemporary;
		temporary->SetUidName(0, 1);
		temporary->OnDelete();
		delete temporary;
	}
	m_pTemporary = 0;
	if (m_ppManager != 0 && *m_ppManager != 0)
	{
		*m_ppManager = 0;
	}
	m_ppManager = 0;
	SlDebugPrintf(SlDebugLevel_Info, "Closing Rtti:%s Done.", m_pName);
	m_pName = 0;
}

// a class's run-time information learns its attributes from an object of the class: one made by the create
// function (the base's when a base is given) for kinds 0 and 2 (thrown away afterwards), or for kind 1 (singletons) the
// singleton itself: the base's, or a new one named after the class, counted and created, kept and stored in the class's
// singleton slot. The class remembers the object's vtable, sets up its attribute root for the object and has the object
// register its attributes there (OnRegisterAttributes); a flag marks the class initialised either way.
void SE_RTTI::Init(const SE_RTTI* base)
{
	const SeRttiCreateFn create = base != 0 ? base->m_pCreate : m_pCreate;
	bool temporary = true;
	SeNodeBase* object = 0;
	switch (m_objectType)
	{
	case kKind_Node:
	case kKind_Class:
		if (create != 0)
		{
			object = static_cast<SeNodeBase*>(create());
		}
		break;
	case kKind_Singleton:
		if (base != 0)
		{
			object = *base->m_ppManager;
		}
		else
		{
			SeNodeBase* const created = static_cast<SeNodeBase*>(create());
			m_pSingleton = created;
			created->SetUidName(m_pName, 1);
			m_pSingleton->m_refCount.Increment();
			m_pSingleton->OnCreate();
			object = m_pSingleton;
		}
		if (m_ppManager != 0)
		{
			*m_ppManager = static_cast<SeManagerBase*>(object);
		}
		temporary = false;
		break;
	}
	if (object == 0)
	{
		m_initialised = 1;
		return;
	}
	m_pObjectVtable = *reinterpret_cast<void***>(object);
	SeAttribute* const attributes = &m_attributes;
	attributes->Setup(SlStringT<char>(m_pName), SeDataType(0, 0, 0x7FFFFFFF), object, -1);
	m_pTemporary = object;
	object->OnRegisterAttributes(attributes, 0);
	if (temporary)
	{
		delete object;
		m_pTemporary = 0;
	}
	m_initialised = 1;
}

// Construction. The three constructors differ only in the type of their eighth argument, which picks the
// object type: a node class (SeNodeBase*, 0), a singleton class such as a manager (SeManagerBase*, 1) or a
// plain class (SeBaseClass*, 2); the argument itself is not used.
// Construct puts the record at the head of the type list, takes the name, parent, class id, size, manager
// slot and the four callbacks, and resets the flags (manager list visible, the other words set; index -1).
SE_RTTI::SE_RTTI(const char* name, const SE_RTTI* parent, SeClassId id, SeManagerBase** ppManager, unsigned int size,
	unsigned int unknown, const char* description, SeNodeBase*, SeRttiCreateFn create,
	SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler,
	SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile)
	: m_unknown64(0), m_unknown68(0),
	m_classId(0xFFFFFFFF), m_size(0), m_pObjectVtable(0)
{
	Construct(name, parent, id, ppManager, size, unknown, description, kKind_Node, create, placementCreate, registerHandler, onCreateObjectFromFile);
}

SE_RTTI::SE_RTTI(const char* name, const SE_RTTI* parent, SeClassId id, SeManagerBase** ppManager, unsigned int size,
	unsigned int unknown, const char* description, SeBaseClass*, SeRttiCreateFn create,
	SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler,
	SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile)
	: m_unknown64(0), m_unknown68(0),
	m_classId(0xFFFFFFFF), m_size(0), m_pObjectVtable(0)
{
	Construct(name, parent, id, ppManager, size, unknown, description, kKind_Class, create, placementCreate, registerHandler, onCreateObjectFromFile);
}

SE_RTTI::SE_RTTI(const char* name, const SE_RTTI* parent, SeClassId id, SeManagerBase** ppManager, unsigned int size,
	unsigned int unknown, const char* description, SeManagerBase*, SeRttiCreateFn create,
	SeRttiPlacementCreateFn placementCreate, SeRttiRegisterHandlerFn registerHandler,
	SeRttiOnCreateObjectFromFileFn onCreateObjectFromFile)
	: m_unknown64(0), m_unknown68(0),
	m_classId(0xFFFFFFFF), m_size(0), m_pObjectVtable(0)
{
	Construct(name, parent, id, ppManager, size, unknown, description, kKind_Singleton, create, placementCreate, registerHandler, onCreateObjectFromFile);
}

// a class with an id adds its record to its manager's list.
void SE_RTTI::RegisterNodes()
{
	if (m_classId == 0xFFFFFFFF || m_ppManager == 0 || *m_ppManager == 0)
	{
		return;
	}
	SeManagerBase* const manager = *m_ppManager;
	manager->m_rttiBlocks.Add(this);
}
