#pragma once
// Hand-written. The engine's create-node template: allocate the node 16-aligned from the global allocator, construct it and,
// when it is a node, name it (optionally with a timestamp) and hand it its definition, then run OnCreate / OnCreateObjects /
// RegisterNode, register it with its owner and set its bit in the dirty world-transform flags when its flags have bit 0x8000.
// Evidence: 153 copies of three bodies that differ only in the class (template instances): the names are guessed.
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMemory/Common/SlMemory.h"
#include <new>

class SeDefinitionNode;

template <class T>
T* SeCreateNode()
{
	T* const object = new (0x10) T();
	SeNodeBase* const node = object;
	if (node->IsANode() != 0)
	{
		node->SetNameInternal(0);
		node->OnCreate();
		node->OnCreateObjects();
		node->RegisterNode();
		node->RegisterWithOwner();
		if ((node->m_nodeFlags & SeNodeBaseFlag_InGraph) != 0)
		{
			SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.m_pData[node->m_cacheIndex >> 5] |= 1u << (node->m_cacheIndex & 0x1F);
		}
	}
	return object;
}

template <class T>
T* SeCreateNode(void* owner, const char* name)
{
	T* const object = new (0x10) T();
	SeNodeBase* const node = object;
	if (node->IsANode() != 0)
	{
		node->SetNameInternal(name);
		node->SetDefinitionPtr(static_cast<SeDefinitionNode*>(owner));
		node->OnCreate();
		node->OnCreateObjects();
		node->RegisterNode();
		node->RegisterWithOwner();
		if ((node->m_nodeFlags & SeNodeBaseFlag_InGraph) != 0)
		{
			SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.m_pData[node->m_cacheIndex >> 5] |= 1u << (node->m_cacheIndex & 0x1F);
		}
	}
	return object;
}

template <class T>
T* SeCreateNode(void* owner, const char* name, unsigned int stamp)
{
	T* const object = new (0x10) T();
	SeNodeBase* const node = object;
	if (node->IsANode() != 0)
	{
		node->SetNameWithTimestampInternal(name, stamp);
		node->SetDefinitionPtr(static_cast<SeDefinitionNode*>(owner));
		node->OnCreate();
		node->OnCreateObjects();
		node->RegisterNode();
		node->RegisterWithOwner();
		if ((node->m_nodeFlags & SeNodeBaseFlag_InGraph) != 0)
		{
			SeSceneGraphCache_v2::ms_tDirtyFlags.m_tWorldTransform.m_pData[node->m_cacheIndex >> 5] |= 1u << (node->m_cacheIndex & 0x1F);
		}
	}
	return object;
}
