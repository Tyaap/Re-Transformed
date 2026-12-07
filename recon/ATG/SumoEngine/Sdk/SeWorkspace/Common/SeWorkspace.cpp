#include "SeWorkspaceManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include <new>
#include <string.h>
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeWorkspace.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "SeCore/Common/SePtrBase.h"

#include "SlRender/Common/SlInterlocked.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeWorkspace/Common/SeWorkspace_Attributes.h"

// The workspace registers no attributes of its own: it only resets a four-word block of state
// to 0, 1, 0, 0; nothing else reads it.

SeManagerBase* SeWorkspaceManager::ms_pSE_RTTI_SINGLETON;         // 0x00E9A424

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeWorkspaceManager::SeWorkspaceManager()
{
}

SE_RTTI* SeWorkspaceManager::GetSE_RTTI() const  // 0x00578AA0
{
	return &SeWorkspaceManager::m_SE_RTTI;
}

SE_RTTI* SeWorkspaceManager::GetSE_RTTIPtr() const
{
	return &SeWorkspaceManager::m_SE_RTTI;
}

SeManagerBase* SeWorkspaceManager::GetManager() const  // 0x00578AB0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeWorkspaceManager::GetManagerListVisible()  // 0x00578AD0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeWorkspaceManager::GetMetaFileSerialise() const  // 0x00578AE0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeWorkspaceManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00578AF0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// A project joins the workspace's registered nodes: a full array grows by half (four to start with)
// and the node's reference count goes up.
int SeWorkspace::Register(SeNodeBase* node, unsigned int)
{
	if (node->DerivesFrom("SeProject"))
	{
		Se_TRefCountPtrArray<SeNodeBase >& nodes = m_nodes;
		if (InterlockedExchangeAdd(&nodes.m_count, 0) == InterlockedExchangeAdd(&nodes.m_capacity, 0))
		{
			long capacity;
			if (InterlockedExchangeAdd(&nodes.m_capacity, 0) == 0)
			{
				capacity = 4;
			}
			else
			{
				const long current = InterlockedExchangeAdd(&nodes.m_capacity, 0);
				capacity = InterlockedExchangeAdd(&nodes.m_capacity, 0) / 2 + current;
			}
			SeNodeBase** const items = new (0x10u) SeNodeBase * [capacity];
			memcpy(items, nodes.m_items, InterlockedExchangeAdd(&nodes.m_count, 0) * 4);
			if (nodes.m_items != 0)
			{
				if (g_pGlobalAllocator == 0)
				{
					g_pGlobalAllocator = GetGlobalAllocator();
				}
				g_pGlobalAllocator->Free(nodes.m_items, 1);
			}
			nodes.m_items = items;
			InterlockedExchange(&nodes.m_capacity, capacity);
		}
		const long count = InterlockedIncrement(&nodes.m_count);
		nodes.m_items[count - 1] = node;
		node->m_refCount.Increment();
		InterlockedExchangeAdd(&nodes.m_count, 0);
	}
	return node->m_refCount.Get();
}

// Each registered node is marked as being deleted (flag 0x04000000; in the editor the saved flags
// too) and scheduled for deletion; the nodes only the workspace holds are released. When none is
// held elsewhere the array goes entirely; otherwise the workspace cannot go yet (false).
int SeWorkspace::OnScheduledForDeletion()
{
	// The empty function called here is left out; its name is unknown.
	long outstanding = 0;
	const int result = SeDefinitionNode::OnScheduledForDeletion();
	Se_TRefCountPtrArray<SeNodeBase >& nodes = m_nodes;
	for (long i = InterlockedExchangeAdd(&nodes.m_count, 0) - 1; i >= 0; --i)
	{
		SeNodeBase* const node = nodes.m_items[i];
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_OwnerDeleting, 0);
			node->OnScheduledForDeletion();
		}
	}
	for (long i = InterlockedExchangeAdd(&nodes.m_count, 0) - 1; i >= 0; --i)
	{
		if (nodes.m_items[i] == 0)
		{
			continue;
		}
		if (nodes.m_items[i]->m_refCount.Get() == 1)
		{
			// the slot tested again, released, then cleared (0x00578D39..0x00578DB7; as Destroy)
			if (nodes.m_items[i] != 0)
			{
				nodes.m_items[i]->Release();
				nodes.m_items[i] = 0;
			}
		}
		else
		{
			outstanding += nodes.m_items[i]->m_refCount.Get();
		}
	}
	if (outstanding == 0)
	{
		nodes.Destroy();
	}
	return (outstanding == 0) & result;
}

// a definition node with no registered nodes
SeWorkspace::SeWorkspace()
{
}

SE_RTTI* SeWorkspace::GetSE_RTTI() const  // 0x00578F40
{
	return &SeWorkspace::m_SE_RTTI;
}

SE_RTTI* SeWorkspace::GetSE_RTTIPtr() const
{
	return &SeWorkspace::m_SE_RTTI;
}

SeManagerBase* SeWorkspace::GetManager() const  // 0x00578F50
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeWorkspace::GetManagerListVisible()  // 0x00578F70
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeWorkspace::GetMetaFileSerialise() const  // 0x00578F80
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeWorkspace::SetMetaFileSerialise(unsigned int serialise)  // 0x00578F90
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the node array goes with its member destructor (released, then the slot cleared; the storage freed)
SeWorkspace::~SeWorkspace()
{
}

int SeWorkspace::UnRegister(SeNodeBase* node, unsigned int)
{
	{
		const SePtr<SeNodeBase > removed(m_nodes.Remove(node, 0));
	}
	return node->m_refCount.Get();
}
