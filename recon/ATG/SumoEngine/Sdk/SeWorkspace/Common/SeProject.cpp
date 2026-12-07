#include "SeProjectManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include <new>
#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include <string.h>
#include "SeProject.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeTRefCountedPointerArray.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SeCore/Common/SePtr.h"
#include "SeResource/Common/SeFile.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeWorkspace/Common/SeProject_Attributes.h"
#include "SlCore/Common/SlDebug.h"

// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeProjectManager::SeProjectManager()
{
}

// A project keeps the nodes it owns in three reference-counted arrays: its files, its
// definitions and its instances. A node's owner project is m_pOwner.

SeProjectManager* SeProjectManager::ms_pSE_RTTI_SINGLETON;                   // 0x00E9A420

SE_RTTI* SeProjectManager::GetSE_RTTI() const  // 0x00579200
{
	return &SeProjectManager::m_SE_RTTI;
}

SE_RTTI* SeProjectManager::GetSE_RTTIPtr() const
{
	return &SeProjectManager::m_SE_RTTI;
}

SeManagerBase* SeProjectManager::GetManager() const  // 0x00579210
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeProjectManager::GetManagerListVisible()  // 0x00579230
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeProjectManager::GetMetaFileSerialise() const  // 0x00579240
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeProjectManager::SetMetaFileSerialise(unsigned int serialise)  // 0x00579250
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// one node: a file joins the files once; a definition or an instance without an owner takes the project as its
// owner and joins its list; a node that ends up with no owner is reported
void SeProject::RegisterNodeWithProject(SeNodeBase* node)
{
	if (node->DerivesFrom(SeFile::m_SE_RTTI))
	{
		unsigned long i = 0;
		while (i < static_cast<unsigned long>(InterlockedExchangeAdd(&m_files.m_count, 0)) && m_files.m_items[i] != node)
		{
			++i;
		}
		if (i == static_cast<unsigned long>(InterlockedExchangeAdd(&m_files.m_count, 0)) || m_files.m_items[i] == 0)
		{
			m_files.Add(node);
		}
		return;
	}
	if (node->DerivesFrom(SeDefinitionNode::m_SE_RTTI))
	{
		if (node->m_pOwner != 0)
		{
			return;
		}
		node->m_pOwner = this;
		m_definitions.Add(node);
	}
	else if (node->DerivesFrom(SeInstanceNode::m_SE_RTTI))
	{
		if (node->m_pOwner != 0)
		{
			return;
		}
		node->m_pOwner = this;
		m_instances.Add(node);
	}
	if (node->m_pOwner == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeProject.cpp", 0x17D);
		SlDebugPrintf(SlDebugLevel_Error, "Owner pointer is NULL on %s", node->GetName());
		// The empty function called here is left out; its name is unknown.
	}
}

// a node and its siblings, then every one's children
void SeProject::RegisterChildrenWithProject(SeGraphNode* first)
{
	for (SeGraphNode* node = first; node != 0; node = node->m_pNextSibling)
	{
		RegisterNodeWithProject(node);
	}
	for (SeGraphNode* node = first; node != 0; node = node->m_pNextSibling)
	{
		if (node->m_pFirstChild != 0)
		{
			RegisterChildrenWithProject(node->m_pFirstChild);
		}
	}
}

// a node, and with `recursive` a graph node's whole subtree; the result is the
// node's reference count, read atomically
int SeProject::Register(SeNodeBase* node, unsigned int recursive)
{
	RegisterNodeWithProject(node);
	SeGraphNode* const graph = static_cast<SeGraphNode*>(node);
	if (recursive != 0 && node->DerivesFrom(SeGraphNode::m_SE_RTTI) && graph->m_pFirstChild != 0)
	{
		RegisterChildrenWithProject(graph->m_pFirstChild);
	}
	return node->m_refCount.Get();
}

// A project going away takes its nodes with it: each is marked as being deleted, taken out of
// its graph and its project and scheduled for deletion (a definition's instances first lose
// their definition); then the nodes only the project holds are released, and when no node is
// held elsewhere the lists go entirely.
int SeProject::OnScheduledForDeletion()
{
	const int result = SeDefinitionNode::OnScheduledForDeletion();
	Se_TRefCountPtrArray<SeNodeBase >& instances = m_instances;
	for (long i = InterlockedExchangeAdd(&instances.m_count, 0) - 1; i >= 0; --i)
	{
		SeNodeBase* const node = instances.m_items[i];
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_OwnerDeleting, 0);
			if (node->DerivesFrom(SeGraphNode::m_SE_RTTI))
			{
				static_cast<SeGraphNode*>(node)->RemoveFromGraph(1);
			}
			node->OnRemoveFromProject();
			node->OnScheduledForDeletion();
		}
	}
	Se_TRefCountPtrArray<SeNodeBase >& definitions = m_definitions;
	for (long i = InterlockedExchangeAdd(&definitions.m_count, 0) - 1; i >= 0; --i)
	{
		SeNodeBase* const node = definitions.m_items[i];
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_OwnerDeleting, 0);
			if (node->DerivesFrom(SeGraphNode::m_SE_RTTI))
			{
				static_cast<SeGraphNode*>(node)->RemoveFromGraph(1);
			}
			node->OnRemoveFromProject();
			node->OnScheduledForDeletion();
			SeDefinitionNode* const definition = static_cast<SeDefinitionNode*>(node);
			const Se_TPointerArray<SeInstanceNode >* const used = definition->GetInstances();
			for (int j = static_cast<int>(used->GetSize()) - 1; j >= 0; --j)
			{
				SeInstanceNode* const instance = used->m_ppItems[j];
				instance->SetDefinitionPtr(0);
				definition->RemoveInstance(instance);
			}
		}
	}
	Se_TRefCountPtrArray<SeNodeBase >& files = m_files;
	for (long i = InterlockedExchangeAdd(&files.m_count, 0) - 1; i >= 0; --i)
	{
		SeNodeBase* const node = files.m_items[i];
		if (node != 0)
		{
			node->ModifyNodeBaseFlags(SeNodeBaseFlag_OwnerDeleting, 0);
			node->OnRemoveFromProject();
			node->OnScheduledForDeletion();
		}
	}
	long outstanding = 0;
	for (long i = InterlockedExchangeAdd(&instances.m_count, 0) - 1; i >= 0; --i)
	{
		if (instances.m_items[i] == 0)
		{
			continue;
		}
		if (instances.m_items[i]->m_refCount.Get() == 1)
		{
			if (instances.m_items[i] != 0)
			{
				instances.m_items[i]->Release();
				instances.m_items[i] = 0;
			}
		}
		else
		{
			outstanding += instances.m_items[i]->m_refCount.Get();
		}
	}
	if (outstanding == 0)
	{
		instances.Destroy();
	}
	for (long i = InterlockedExchangeAdd(&definitions.m_count, 0) - 1; i >= 0; --i)
	{
		if (definitions.m_items[i] == 0)
		{
			continue;
		}
		if (definitions.m_items[i]->m_refCount.Get() == 1)
		{
			if (definitions.m_items[i] != 0)
			{
				definitions.m_items[i]->Release();
				definitions.m_items[i] = 0;
			}
		}
		else
		{
			outstanding += definitions.m_items[i]->m_refCount.Get();
		}
	}
	if (outstanding == 0)
	{
		definitions.Destroy();
	}
	for (long i = InterlockedExchangeAdd(&files.m_count, 0) - 1; i >= 0; --i)
	{
		if (files.m_items[i] == 0)
		{
			continue;
		}
		if (files.m_items[i]->m_refCount.Get() == 1)
		{
			if (files.m_items[i] != 0)
			{
				files.m_items[i]->Release();
				files.m_items[i] = 0;
			}
		}
		else
		{
			outstanding += files.m_items[i]->m_refCount.Get();
		}
	}
	if (outstanding == 0)
	{
		files.Destroy();
	}
	return result;
}

// a definition node with no files, definitions or instances; m_projectFlags gets bits 1 and
// 3 set (bits 0, 2, 4 and 5 cleared) and m_masterProject is cleared
SeProject::SeProject()
{
	m_projectFlags = (m_projectFlags & 0xFFFFFFCA) | 10;
	m_masterProject = 0;
}

SE_RTTI* SeProject::GetSE_RTTI() const  // 0x0057A2B0
{
	return &SeProject::m_SE_RTTI;
}

SE_RTTI* SeProject::GetSE_RTTIPtr() const
{
	return &SeProject::m_SE_RTTI;
}

SeManagerBase* SeProject::GetManager() const  // 0x0057A2C0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeProject::GetManagerListVisible()  // 0x0057A2E0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeProject::GetMetaFileSerialise() const  // 0x0057A2F0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeProject::SetMetaFileSerialise(unsigned int serialise)  // 0x0057A300
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the lists go with their member destructors (instances, definitions, files)
SeProject::~SeProject()
{
}

void SeProject::UnRegisterNodeWithProject(SeNodeBase* node)
{
	if (node->m_pOwner == this && node->m_pOwner != 0)
	{
		node->m_pOwner = 0;
	}
	if (node->DerivesFrom(SeFile::m_SE_RTTI))
	{
		m_files.Remove(node, 0);
		return;
	}
	if (node->DerivesFrom(SeDefinitionNode::m_SE_RTTI))
	{
		m_definitions.Remove(node, 0);
	}
	if (node->DerivesFrom(SeInstanceNode::m_SE_RTTI))
	{
		m_instances.Remove(node, 0);
	}
}

void SeProject::UnRegisterChildrenWithProject(SeGraphNode* first)
{
	for (SeGraphNode* node = first; node != 0; node = node->m_pNextSibling)
	{
		UnRegisterNodeWithProject(node);
	}
	for (SeGraphNode* node = first; node != 0; node = node->m_pNextSibling)
	{
		if (node->m_pFirstChild != 0)
		{
			UnRegisterChildrenWithProject(node->m_pFirstChild);
		}
	}
}

int SeProject::UnRegister(SeNodeBase* node, unsigned int recursive)
{
	UnRegisterNodeWithProject(node);
	SeGraphNode* const graph = static_cast<SeGraphNode*>(node);
	if (recursive != 0 && node->DerivesFrom(SeGraphNode::m_SE_RTTI) && graph->m_pFirstChild != 0)
	{
		UnRegisterChildrenWithProject(graph->m_pFirstChild);
	}
	return node->m_refCount.Get();
}
