// The manager keeps its objects in an AVL tree keyed by id (SumoAVLTree<unsigned int,
// CToolTreeNode, CToolTreeNode::ToolTreeTreeHook>): each object entry is a CToolTreeNode.
// The typed lookups find the
// object and check its table entry's type tag: 'TEXT' for text objects, 'TXTR' for textures.
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "ObjectManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffLoader.h"
#include "SiffKeyFrame.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include <new>
#include "Libraries/SeSumoTool/SumoTool/Siff/CallbackObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GouraudObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/GroupObject.h"
#include "CMarkerObject.h"
#include "CMessageBox.h"
#include "CPointerAreaObject.h"
#include "CScissorObject.h"
#include "QuickLookupManager.h"

ObjectManager g_object_manager;                                           // 0x00EC1F2C

namespace
{
	// Guessed: the names.
	enum
	{
		kType_Text = 0x54584554,     // 'TEXT'
		kType_Texture = 0x52545854  // 'TXTR'
	};
}

CTextObject* ObjectManager::GetTextObject(unsigned int id)
{
	CObjectEntry* const object = GetSmObject(id);
	if (object == 0 || object->m_pTableEntry->m_type != kType_Text)
	{
		return 0;
	}
	return static_cast<CTextObject*>(object);
}

CTextureObject* ObjectManager::GetTextureObject(unsigned int id)
{
	CObjectEntry* const object = GetSmObject(id);
	if (object == 0 || object->m_pTableEntry->m_type != kType_Texture)
	{
		return 0;
	}
	return static_cast<CTextureObject*>(object);
}

// the object with the id in the manager's tree; none when absent (the manager in EAX, the id in
// EDX)
CObjectEntry* ObjectManager::GetSmObject(unsigned int id)
{
	return static_cast<CObjectEntry*>(m_tree.Find(id));
}

// An object's animation state (set while it animates / is active): an object that is not there
// counts as finished and not active (the tree of g_object_manager, as below).
bool ObjectManager::IsObjectAnimFinished(unsigned int id)
{
	const CObjectEntry* const object = g_object_manager.GetSmObject(id);
	if (object == 0)
	{
		return true;
	}
	return object->m_animating == 0;
}

bool ObjectManager::IsObjectActive(unsigned int id)
{
	const CObjectEntry* const object = g_object_manager.GetSmObject(id);
	if (object == 0)
	{
		return false;
	}
	return object->m_animating != 0;
}

// Forwarded to the object with the id (nothing when it is not there): its frame between two key
// frames, its override type and the override type it has. These read the tree of the one manager
// (g_object_manager) rather than this: the build specialised them for their only caller object.
bool ObjectManager::SetObjectKeyframeByHash(unsigned int id, unsigned int first, unsigned int second, float position, bool update)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(id);
	if (object == 0)
	{
		return false;
	}
	return object->SetObjectKeyframeByHash(first, second, position, update);
}

bool ObjectManager::SetOverrideType(unsigned int id, OverrideType type)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(id);
	if (object == 0)
	{
		return 0;
	}
	object->SetOverrideType(type);
	return 1;
}

int ObjectManager::GetOverrideType(unsigned int id)
{
	CObjectEntry* const object = g_object_manager.GetSmObject(id);
	if (object == 0)
	{
		return 0;
	}
	return object->GetOverrideType();
}

// The memory an object of a scene takes: by its kind, and for a group the size of each child rounded
// up to 0x10 as well. Unknown kinds take nothing.
unsigned int ObjectManager::GetObjectSize(unsigned int id, const SiffLoadSet* loadSet)
{
	unsigned int size = 0;
	const Siff::Object::TableEntry* const entry = loadSet->m_objectDefs.GetObjectDef(id);
	if (entry != 0)
	{
		if (entry->m_type == 0x504F5247) // 'GROP'
		{
			const Siff::Object::GroupObject* const group = static_cast<const Siff::Object::GroupObject*>(entry->m_pData);
			size = 0x170;
			for (unsigned int i = 0; i < group->m_childCount; ++i)
			{
				unsigned int child = GetObjectSize(group->m_childIds[i], loadSet);
				if ((child & 0xF) != 0)
				{
					child = child - (child & 0xF) + 0x10;
				}
				size += child;
			}
		}
		const unsigned int type = entry->m_type;
		if (type == 0x52545854) // 'TXTR'
		{
			size += 0x140;
		}
		if (type == 0x54584554) // 'TEXT'
		{
			size += 0x150;
		}
		if (type == 0x53494353) // 'SCIS'
		{
			size += 0x150;
		}
		if (type == 0x4247534D) // 'MSGB'
		{
			size += 0x140;
		}
		if (type == 0x44524F47) // 'GORD'
		{
			size += 0x180;
		}
		if (type == 0x504C4548) // 'HELP'
		{
			size += 0x140;
		}
		if (type == 0x43524E47) // 'GNRC'
		{
			size += 0x210;
		}
		if (type == 0x52544E50) // 'PNTR'
		{
			size += 0x140;
		}
	}
	return size;
}

// What the scene's live objects will take (CreateScene allocates it).
void CSceneEntry::CalculateObjectsSize()
{
	unsigned int total = 0;
	for (unsigned int i = 0; i < *m_pNumObjects; ++i)
	{
		const Siff::Object::SceneObjectRef* const entry = m_pObjects[i].m_pEntry;
		if (entry != 0)
		{
			total += g_object_manager.GetObjectSize(entry->m_id, m_pData);
		}
	}
	m_objectsSize = total;
}

char* g_SumoToolObjectMemory;                                               // 0x00EC1F30

// The objects of a scene are built one after the other in the memory the scene allocated (see
// CSceneEntry::CreateScene): the next object starts at the cursor rounded up to 0x10. A group builds
// its children during its constructor, so the cursor is read again after each constructor.
// The object of the id joins the tree of objects and the quick lookup list and is then queued for
// rendering, sorted or not. Kinds without an object ('PART' and unknown ones) leave no trace.
void ObjectManager::CreateObject(unsigned int id, const SiffLoadSet* loadSet, bool sorted)
{
	if (g_SumoToolObjectMemory == 0)
	{
		return;
	}
	g_SumoToolObjectMemory = reinterpret_cast<char*>((reinterpret_cast<unsigned int>(g_SumoToolObjectMemory) + 0xF) & ~0xFu);
	void* const memory = g_SumoToolObjectMemory;
	const Siff::Object::TableEntry* const entry = loadSet->m_objectDefs.GetObjectDef(id);
	if (entry == 0)
	{
		return;
	}
	CObjectEntry* object;
	const unsigned int type = entry->m_type;
	if (type == 0x504F5247) // 'GROP'
	{
		object = ::new (memory) CGroupObject(entry);
		g_SumoToolObjectMemory += sizeof(CGroupObject);
	}
	else if (type == 0x54584554) // 'TEXT'
	{
		object = ::new (memory) CTextObject(entry);
		g_SumoToolObjectMemory += sizeof(CTextObject);
	}
	else if (type == 0x52545854) // 'TXTR'
	{
		object = ::new (memory) CTextureObject(entry);
		g_SumoToolObjectMemory += sizeof(CTextureObject);
	}
	else if (type == 0x53494353) // 'SCIS'
	{
		object = ::new (memory) CScissorObject(entry);
		g_SumoToolObjectMemory += sizeof(CScissorObject);
	}
	else if (type == 0x4247534D) // 'MSGB'
	{
		object = ::new (memory) CMessageBox(entry);
		g_SumoToolObjectMemory += sizeof(CMessageBox);
	}
	else if (type == 0x54524150) // 'PART'
	{
		return;
	}
	else if (type == 0x44524F47) // 'GORD'
	{
		object = ::new (memory) CGouraudObject(entry);
		g_SumoToolObjectMemory += sizeof(CGouraudObject);
	}
	else if (type == 0x504C4548) // 'HELP'
	{
		object = ::new (memory) CMarkerObject(entry);
		g_SumoToolObjectMemory += sizeof(CMarkerObject);
	}
	else if (type == 0x43524E47) // 'GNRC'
	{
		object = ::new (memory) CCallbackObject(entry);
		g_SumoToolObjectMemory += sizeof(CCallbackObject);
	}
	else if (type == 0x52544E50) // 'PNTR'
	{
		object = ::new (memory) CPointerAreaObject(entry);
		g_SumoToolObjectMemory += sizeof(CPointerAreaObject);
	}
	else
	{
		return;
	}
	if (object == 0)
	{
		return;
	}
	object->m_key = id;
	m_tree.Insert(object);
	QuickLookupManager quickLookup;
	quickLookup.LinkObjectToQuickList(object);
	CObjectEntry* const created = g_object_manager.GetSmObject(id);
	if (created != 0)
	{
		if (sorted)
		{
			created->CreateObject();
		}
		else
		{
			created->CreateObjectUnsorted();
		}
	}
}
