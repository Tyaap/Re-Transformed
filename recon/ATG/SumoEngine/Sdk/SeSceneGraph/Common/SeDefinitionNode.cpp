#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeAttribute.h"
#include "SeDefinitionNode.h"
#include "SeGraphNode.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeInstanceNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"

// The editor attribute tables of the classes above: each AddChild names a member, gives its data type
// (SeDataType: a type id in the low byte plus flags; 0x700 opens a group with no data) and, for flag words, the
// bit to edit (fifth argument, -1 for whole values).
// Guessed: the meaning of the SeDataType ids and of the AddChild arguments other than name, type and data,
// AddEnumValue / AddPickerType (unnamed helpers named in the request files). Members are reached by offset
// (AttrAt).
// The definition's instances: a pointer array (Se_TPointerArray: count, capacity, flags with the grow step in the
// low half, bit 0x10000: the array owns the instances, 0x20000: the storage is not owned; items). Instancing
// copies the definition's flags (bit 0x800 first, marking a node flagged 0x8000 in the dirty bitmap at its
// index; then everything but the bits 0x4A180 and the instance's own low three), its tag, adds the instance
// under the parent and, when asked, instances the child definitions (first child, next sibling) under it; the
// scene root's instance listeners are told, and a node flagged 0x10000000 is finished. The synchronise message
// (kind 4, id 0x12) instances every child definition that has no instances of its own under each instance,
// logging what it does.

class SeMenu;

namespace
{
	const char kBanner[] = "**********************************************************************************************************************************************************************";

	typedef Se_TPointerArray<SeInstanceNode > InstanceArray;
}

const Se_TPointerArray<SeInstanceNode >* SeDefinitionNode::GetInstances() const
{
	return &m_instances;
}

void SeDefinitionNode::OnDelete()
{
	InstanceArray& array = m_instances;
	if (array.m_ppItems != 0 && (array.m_flags & 0x20000) == 0)
	{
		delete[] array.m_ppItems;
		array.m_ppItems = 0;
	}
	array.m_count = 0;
	array.m_capacity = 0;
	SeGraphNode::OnDelete();
}

void SeDefinitionNode::RemoveInstance(SeInstanceNode* instance)
{
	const int index = m_instances.FindIndex(instance);
	if (index >= 0)
	{
		m_instances.RemoveAtSwap(index);
	}
}

// every instance forgets its definition (SetDefinitionPtr(0)) and leaves the array
int SeDefinitionNode::OnScheduledForDeletion()
{
	for (int i = static_cast<int>(m_instances.GetSize()) - 1; i >= 0; --i)
	{
		SeInstanceNode* const instance = m_instances[i];
		instance->SetDefinitionPtr(0);
		const int index = m_instances.FindIndex(instance);
		if (index >= 0)
		{
			m_instances.RemoveAtSwap(index);
		}
	}
	return 1;
}

// the instance array starts empty (its own constructor: grow step 1)
SeDefinitionNode::SeDefinitionNode()
{
}

// the instances array goes with its member destructor (owning: the instances deleted)
SeDefinitionNode::~SeDefinitionNode()
{
}

void SeDefinitionNode::AddInstance(SeInstanceNode* instance)
{
	InstanceArray& array = m_instances;
	array.Add(instance);
}

// the base version only reports that the derived definition must instance itself
SePtr<SeInstanceNode > SeDefinitionNode::Instance(const char*, SeInstanceNode*, unsigned int)
{
	SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeDefinitionNode.cpp", 0xF0);
	const char* const name = GetName();
	const SE_RTTI* const rtti = GetSE_RTTIPtr();
	SlDebugPrintf(SlDebugLevel_Error, "Error: SeDefinitionNode::Instance not declared for Type(%s) def node, You must Instance through the derived Def Node Instance Function DefName:%s",
		rtti->m_pName, name);
	return SePtr<SeInstanceNode >();
}

void SeDefinitionNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	attributes->AddChild("m_uiInstanceCount", SeDataType(0x50005, 0, 0x7FFFFFFF), &m_instances.m_count, 1, -1, -1, 0);
	attributes->AddChild("Des<->Instance Synchronise", SeDataType(1792, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	{
		SeMessageBase message3;
		message3.m_value = 0;
		message3.m_kind = SeMessageKind_Node;
		message3.m_id = SeMessageId_SynchroniseInstances;
		message3.m_group = 1;
		attributes->AddChild("Synchronise Instances", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message3);
	}
}

void SeDefinitionNode::InstanceDataAndHeirarchy(SeInstanceNode* instance, SeInstanceNode* parent, unsigned int flags)
{
	if (instance == 0)
	{
		return;
	}
	SeNodeBase* const node = static_cast<SeNodeBase*>(instance);
	const unsigned int own = instance->m_nodeFlags;
	const unsigned int changed = (own ^ m_nodeFlags) & SeNodeBaseFlag_Suspended;
	if (changed != 0)
	{
		node->ModifyNodeBaseFlags(m_nodeFlags & changed, changed);
		instance->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			instance->m_editFlags = instance->m_nodeFlags & ~SeNodeBaseFlag_EnableRenderDebug;
		}
	}
	AddInstance(instance);
	const unsigned int inherited = m_nodeFlags & ~(SeNodeBaseFlag_FromFile | SeNodeBaseFlag_NoRenderCallback | SeNodeBaseFlag_NoUpdateCallback | SeNodeBaseFlag_InGraph | SeNodeBaseFlag_System);
	node->ModifyNodeBaseFlags(inherited, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
	instance->m_graphFlags &= ~1u;
	instance->m_editFlags = inherited;
	if (m_pTag != 0)
	{
		node->SetTag(m_pTag);
	}
	if (parent != 0)
	{
		parent->AddChildTail(SePtr<SeGraphNode >(instance));
	}
	SeGraphNode* child = m_pFirstChild;
	if (child != 0 && flags != 0)
	{
		do
		{
			SePtr<SeInstanceNode > made(static_cast<SeDefinitionNode*>(child)->Instance(0, instance, 1).Get());
			child = child->m_pNextSibling;
			if (made.Get() != 0 && made->m_refCount.Get() == 1)
			{
				made->m_refCount.Set(0);
				made.Forget();
			}
		} while (child != 0);
	}
	for (unsigned int i = 0; i < SeSceneManager::ms_pSE_RTTI_SINGLETON->m_listeners.GetSize(); ++i)
	{
		SeSceneManager::ms_pSE_RTTI_SINGLETON->m_listeners[i]->OnInstance(SePtr<SeInstanceNode >(instance));
	}
	node->FinishInstance();
}

void SeDefinitionNode::OnMessage(SeMessageBase* message)
{
	if (message->m_group == 0 || message->m_kind != SeMessageKind_Node)
	{
		SeNodeBase::OnMessage(message);
		return;
	}
	if (message->m_id != SeMessageId_SynchroniseInstances)
	{
		return;
	}
	// a definition's children are definitions
	SePtr<SeDefinitionNode > child(static_cast<SeDefinitionNode*>(m_pFirstChild.Get()));
	SlDebugPrintf(SlDebugLevel_Info, kBanner);
	SlDebugPrintf(SlDebugLevel_Info, "<start>SeDefinitionNode::OnMessage Synchronise called on Node :%s", GetName());
	SlDebugPrintf(SlDebugLevel_Info, kBanner);
	while (child.Get() != 0)
	{
		SlDebugPrintf(SlDebugLevel_Info, "SeDefinitionNode::OnMessage Syncronising Child Node :%s", child.Get()->GetName());
		if (child->m_instances.GetSize() == 0)
		{
			for (unsigned int i = 0; i < m_instances.GetSize(); ++i)
			{
				SePtr<SeInstanceNode > made(static_cast<SeDefinitionNode*>(child.Get())->Instance(0, m_instances[i], 1).Get());
				if (made.Get() == 0)
				{
					SlDebugPrintf(SlDebugLevel_Info, "SeDefinitionNode::OnMessage failed to instance Node :%s ", child.Get()->GetName());
				}
				else
				{
					const SeGraphNode* const parent = made->GetParent().Get();
					SlDebugPrintf(SlDebugLevel_Info, "SeDefinitionNode::OnMessage Instanced Node :%s New Node:%s Parent:%s", child.Get()->GetName(), made.Get()->GetName(), parent->GetName());
				}
			}
		}
		child = SePtr<SeDefinitionNode >(static_cast<SeDefinitionNode*>(child->m_pNextSibling.Get()));
	}
	SlDebugPrintf(SlDebugLevel_Info, kBanner);
	SlDebugPrintf(SlDebugLevel_Info, "<done>SeDefinitionNode::OnMessage Synchronise Done");
	SlDebugPrintf(SlDebugLevel_Info, kBanner);
}

int SeDefinitionNode::OnCreatedObjectFromFile()
{
	return 1;
}

SePtr<SeInstanceNode > SeDefinitionNode::GetInstance(unsigned int index) const
{
	return SePtr<SeInstanceNode >(m_instances[index]);
}
