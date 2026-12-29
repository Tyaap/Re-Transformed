#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeDefinitionNode.h"
#include "SeGraphNode.h"
#include "SeInstanceNode.h"
#include "SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeManagerBaseTypes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeMessageManager.h"
#include "SeCore/Common/SeAttribute.h"
#include "SlCore/Common/SlStringT.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SlCore/Common/SlDebug.h"
#include "SlMaths/Common/SlSimd.h"
#include <intrin.h>

class SeMenu;

namespace
{
	typedef Se_TPointerArray<SeInstanceNode> InstanceList;
}

extern const char* g_SeInstanceNode_TimeFrameNames[6] = {
	"LOCAL", "GLOBAL", "PARENT", "PARENT_PLUS_LOCAL",
	"GLOBAL_PLUS_LOCAL", "GLOBAL_PLUS_PARENT_PLUS_LOCAL"
};  // 0x00B0AED0

// The instance's destructor has nothing of its own; the graph node's follows.
SeInstanceNode::~SeInstanceNode()
{
}

SeInstanceNode::SeInstanceNode()
{
	m_pDefinition = 0;
	m_sgFlags = 0;
	m_speed = 1.0f;
	m_graphFlags = 0;
	m_time = 0.0f;
}

// Not in the original (SeInstanceNode.h).
void SeInstanceNode::SetGraphFlags(unsigned int bits)
{
	_InterlockedOr(reinterpret_cast<volatile long*>(&m_graphFlags), static_cast<long>(bits));
}

void SeInstanceNode::ClearGraphFlags(unsigned int bits)
{
	_InterlockedAnd(reinterpret_cast<volatile long*>(&m_graphFlags), static_cast<long>(~bits));
}

float SeInstanceNode::GetLocalTimeStep() const
{
	const float running = (m_nodeFlags & SeNodeBaseFlag_Paused) == 0 ? 1.0f : 0.0f;
	return SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * m_speed * running;
}

void SeInstanceNode::OnMessage(SeMessageBase* message)
{
	if (message->m_kind == SeMessageKind_Node && message->m_pCallback == 0)
	{
		switch (message->m_id)
		{
		case SeMessageId_CommitBaseFlags:
			m_editFlags = m_nodeFlags & ~SeNodeBaseFlag_EnableRenderDebug;
			break;
		case SeMessageId_CommitTransform:
			OnCommitCurrentTransformToInitialState();
			break;
		case SeMessageId_CommitFullState:
			OnCommitCurrentStateToInitialState();
			break;
		case SeMessageId_Connect:
			if ((SeApp::ms_pSingleton->m_appFlags & SeApp::kAppFlag_EditMode) != 0)
			{
				SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeInstanceNode.cpp", 358);
				SlDebugPrintf(SlDebugLevel_Error, "Attempt to reset an Sg Node while in Edit mode Ignored!!");
				return;
			}
			break;
		}
	}
	SeNodeBase::OnMessage(message);
}

float SeInstanceNode::GetTime()
{
	SeInstanceNode* node = this;
	for (;;)
	{
		switch (node->m_sgFlags & kSgFlag_TimeFrameMask)
		{
		case kTimeFrame_Local:
			return node->m_time;
		case kTimeFrame_Global:
			return (SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction);
		case kTimeFrame_Parent:
			if (static_cast<SeInstanceNode*>(node->GetParent().Get()) == 0)
			{
				return 0.0f;
			}
			node = static_cast<SeInstanceNode*>(node->GetParent().Get());
			continue;
		case kTimeFrame_ParentPlusLocal:
			if (static_cast<SeInstanceNode*>(node->GetParent().Get()) != 0)
			{
				const float own = node->m_time;
				return static_cast<SeInstanceNode*>(node->GetParent().Get())->GetTime() + own;
			}
			return node->m_time;
		case kTimeFrame_GlobalPlusLocal:
		{
			const float clock = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction;
			return clock + node->m_time;
		}
		case kTimeFrame_GlobalPlusParentPlusLocal:
		{
			const float clock = SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction;
			if (static_cast<SeInstanceNode*>(node->GetParent().Get()) != 0)
			{
				const float own = node->m_time;
				return static_cast<SeInstanceNode*>(node->GetParent().Get())->GetTime() + clock + own;
			}
			return clock + node->m_time;
		}
		default:
			return 0.0f;
		}
	}
}

float SeInstanceNode::GetTimeStep()
{
	SeInstanceNode* node = this;
	for (;;)
	{
		switch (node->m_sgFlags & kSgFlag_TimeFrameMask)
		{
		case kTimeFrame_Local:
			return node->GetLocalTimeStep();
		case kTimeFrame_Global:
		case kTimeFrame_GlobalPlusLocal:
			return SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		case kTimeFrame_Parent:
			if (static_cast<SeInstanceNode*>(node->GetParent().Get()) == 0)
			{
				return 0.0f;
			}
			node = static_cast<SeInstanceNode*>(node->GetParent().Get());
			continue;
		case kTimeFrame_ParentPlusLocal:
			if (static_cast<SeInstanceNode*>(node->GetParent().Get()) == 0)
			{
				return node->m_time;
			}
			node = static_cast<SeInstanceNode*>(node->GetParent().Get());
			continue;
		case kTimeFrame_GlobalPlusParentPlusLocal:
			if (static_cast<SeInstanceNode*>(node->GetParent().Get()) != 0)
			{
				return SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			}
			return node->m_time;
		default:
			return 0.0f;
		}
	}
}

int SeInstanceNode::OnScheduledForDeletion()
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 && m_pDefinition != 0 &&
		m_pDefinition->GetInstances()->Find(this) != 0)
	{
		InstanceList* const instances = const_cast<InstanceList*>(GetDefinitionPtr()->GetInstances());
		const int index = instances->FindIndex(this);
		if (index >= 0)
		{
			instances->RemoveAtSwap(index);
		}
		if (const_cast<InstanceList*>(GetDefinitionPtr()->GetInstances())->GetSize() == 0)
		{
			const_cast<InstanceList*>(GetDefinitionPtr()->GetInstances())->FreeStorage();
		}
	}
	SetDefinitionPtr(0);
	return 1;
}

SlSimdMath::SlMatrix4* SeInstanceNode::GetWorldMatrix() const
{
	const SeInstanceNode* node = this;
	while (node != 0)
	{
		if (node->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0)
		{
			return &const_cast<SeInstanceTransformNode*>(static_cast<const SeInstanceTransformNode*>(node))->m_world;
		}
		const SePtr<SeGraphNode>& parent = node->GetParent();
		node = (parent.Get() != 0 && parent->DerivesFrom(m_SE_RTTI) != 0) ? static_cast<const SeInstanceNode*>(parent.Get()) : 0;
	}
	return &g_SlMatrix4_Identity;
}

void SeInstanceNode::ResetUnResolvedDefinition()
{
	// the flags read once
	const unsigned int flags = m_nodeFlags;
	if ((flags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		return;
	}
	if (static_cast<signed char>(flags) >= 0 && m_pDefinition != 0)
	{
		delete reinterpret_cast<SlStringT<char>*>(m_pDefinition.Get());
	}
	m_pDefinition = 0;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_DefinitionUnresolved);
}

// The class tests the node kinds share: the node's RTTI against another RTTI through the application, or its
// class id up the RTTI chain (the base's RTTI).
int SeInstanceNode::DerivesFrom(const SE_RTTI& rtti) const
{
	return SeApp::ms_pSingleton->RTTIDerivesFrom(*GetSE_RTTIPtr(), rtti);
}

int SeInstanceNode::DerivesFrom(const unsigned int& classId) const
{
	for (const SE_RTTI* rtti = GetSE_RTTIPtr(); rtti != 0; rtti = rtti->m_pParent)
	{
		if (rtti->m_classId == classId)
		{
			return 1;
		}
	}
	return 0;
}

void SeInstanceNode::OnDelete()
{
	ResetUnResolvedDefinition();
	SeGraphNode::OnDelete();
}

// Takes the definition: bit 0x10 says it has one, bit 0x20 follows the definition's flag 0x80. The
// old definition's reference is dropped first, then the new one counted.
void SeInstanceNode::SetDefinitionPtr(SeDefinitionNode* definition)
{
	ResetUnResolvedDefinition();
	if (definition != 0)
	{
		m_sgFlags = ((definition->m_nodeFlags >> 2 ^ m_sgFlags) & 0x20) ^ m_sgFlags | 0x10;
	}
	else
	{
		m_sgFlags &= ~(kSgFlag_HasDefinition | kSgFlag_DefinitionFromFile);
	}
	if (m_pDefinition != 0)
	{
		m_pDefinition->Release();
	}
	m_pDefinition = definition;
	if (definition != 0)
	{
		m_pDefinition->m_refCount.Increment();
	}
}

int SeInstanceNode::OnCreate()
{
	return 1;
}

void SeInstanceNode::OnSceneManager_Task(SlRenderContext&, const SlSimdMath::SlMatrix4&, unsigned int)
{
}

void SeInstanceNode::OnSyncDataFromDefinition()
{
	const unsigned int flags = m_nodeFlags;
	const SeDefinitionNode* const definition = m_pDefinition;
	if ((flags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || definition == 0)
	{
		return;
	}
	const unsigned int inherited = definition->m_nodeFlags & ~(SeNodeBaseFlag_NoRenderCallback | SeNodeBaseFlag_NoUpdateCallback);
	ModifyNodeBaseFlags(inherited, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
	m_editFlags = inherited;
}

// Created from a file: the instance's definition flags (bits 0x30) are cleared; with a definition name it is
// marked as having one (0x10) and the definition is looked up by the name's hash (FindNodeByUid, definitions
// only). When found the name is dropped, the definition taken (SetDefinitionPtr) and the instance joins it; when
// not, a warning is printed and the node waits to be resolved (flag 0x02000000).
int SeInstanceNode::OnCreatedObjectFromFile()
{
	m_sgFlags &= ~(kSgFlag_HasDefinition | kSgFlag_DefinitionFromFile);
	if (m_pDefinition == 0)
	{
		return 1;
	}
	m_sgFlags |= kSgFlag_HasDefinition;
	const unsigned int hash = (m_nodeFlags & SeNodeBaseFlag_FromFile) != 0 ? reinterpret_cast<SeFileNodeName*>(m_pDefinition.Get())->m_hash
		: reinterpret_cast<SlStringT<char>*>(m_pDefinition.Get())->GetHash();
	SePtr<SeDefinitionNode> definition(static_cast<SeDefinitionNode*>(SeApp::ms_pSingleton->FindNodeByUid(hash, 1, 0).Get()));
	if (definition.Get() == 0)
	{
		SlDebugPrintf(SlDebugLevel_Warning, " Could not find Definition Node for Instance 0x%08x %s: 0x%08x %s ( this node needs to be resolved )",
			m_uid, GetName(), hash, reinterpret_cast<SeFileNodeName*>(m_pDefinition.Get())->m_text);
		ModifyNodeBaseFlags(SeNodeBaseFlag_DefinitionUnresolved, 0);
	}
	else
	{
		m_pDefinition = 0;
		SetDefinitionPtr(definition.Get());
		definition->AddInstance(this);
	}
	return 1;
}

int SeInstanceNode::OnPostLoadResolve()
{
	int resolved = 1;
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		if (m_pDefinition != 0)
		{
			const unsigned int hash = (m_nodeFlags & SeNodeBaseFlag_FromFile) != 0
				? reinterpret_cast<SeFileNodeName*>(m_pDefinition.Get())->m_hash
				: reinterpret_cast<SlStringT<char>*>(m_pDefinition.Get())->GetHash();
			SePtr<SeDefinitionNode> definition(static_cast<SeDefinitionNode*>(SeApp::ms_pSingleton->FindNodeByUid(hash, 1, 0).Get()));
			if (definition.Get() != 0)
			{
				SetDefinitionPtr(definition.Get());
				definition->AddInstance(this);
			}
			else
			{
				resolved = 0;
			}
		}
		else
		{
			resolved = 0;
		}
	}
	return SeGraphNode::OnPostLoadResolve() & resolved;
}

// The editor attributes of every instance node: the buttons that send it node messages, its local time
// (also as a slider), time scale, time frame (the low bits 0..2, the six names of the table) and its scene graph flags.
void SeInstanceNode::OnRegisterAttributes(SeAttribute* attributes, SeMenu*)
{
	SeMessageBase message;
	message.m_group = 1;
	message.m_id = SeMessageId_SyncDataFromDef;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Sync Data From Def", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	attributes->AddChild("Association", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	message.m_group = 1;
	message.m_id = SeMessageId_Connect;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Connect", SeDataType(0x50400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	attributes->AddChild("Display Definition Node Properties", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	message.m_group = 1;
	message.m_id = SeMessageId_GotoDefinition;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Goto Definition", SeDataType(0x50400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	attributes->AddChild("Commit Preview Modifications State", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	message.m_group = 1;
	message.m_id = SeMessageId_CommitBaseFlags;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Commit Base Flags", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	message.m_group = 1;
	message.m_id = SeMessageId_CommitTransform;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Commit Transform", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	message.m_group = 1;
	message.m_id = SeMessageId_CommitFullState;
	message.m_kind = SeMessageKind_Node;
	message.m_value = 0;
	attributes->AddChild("Commit Full State", SeDataType(0x10400, 0, 0x7FFFFFFF), 0, -1, -1, -1, &message);
	attributes->AddChild("Time", SeDataType(kAttributeType_Group, 0, 0x7FFFFFFF), 0, -1, -1, -1, 0);
	SeAttribute* const localTime = attributes->AddChild("LocalTime", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_time, 1, -1, -1, 0);
	localTime->m_type.m_fMin = 0.0f;
	localTime->m_type.m_fMax = 10.0f;
	SeAttribute* const localTimeSlider = attributes->AddChild("LocalTime_Slider", SeDataType(0x10807, 0, 0x7FFFFFFF), &m_time, 1, -1, -1, 0);
	localTimeSlider->m_type.m_fMin = 0.0f;
	localTimeSlider->m_type.m_fMax = 30.0f;
	attributes->AddChild("LocalTimeScale", SeDataType(kDataType_Float, 0, 0x7FFFFFFF), &m_speed, 1, -1, -1, 0);
	SeAttribute* const timeFrame = attributes->AddChild("TimeFrame", SeDataType(0x10505, 0, 0x7FFFFFFF), &m_sgFlags, 3, 0, 7, 0);
	for (unsigned int i = 0; i < 6; ++i)
	{
		timeFrame->AddEnumValue(g_SeInstanceNode_TimeFrameNames[i], static_cast<int>(i));
	}
	attributes->AddChild("m_uiSgFlags", SeDataType(0x20005, 0, 0x7FFFFFFF), &m_sgFlags, 1, -1, -1, 0);
}
