#include "SeSceneGraph/Common/SeTransform.h"

#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeInstanceNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeDefinitionNode.h"
#include "SeAnimation/Common/SeGraphNodeFlagForUpdate.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlAnimation/Common/SlAnimManager.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SlFile/Common/SlHeapAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

#pragma warning(disable : 4355)   // 'this' in a member initializer list (the constructors below)

SeTransformManager* SeTransformManager::ms_pSE_RTTI_SINGLETON;      // 0x00E9A370

// The manager holds only its platform part, which knows the manager.
SeTransformManager::SeTransformManager() : m_platform(*this)
{
}

// SeInstanceTransformNode::OnScheduledForDeletion: the node's previous world matrix (kept by nodes that need it,
// e.g. SeInstanceCollisionNode, from the global allocator) is freed before the instance's own handling.
int SeInstanceTransformNode::OnScheduledForDeletion()
{
	if (m_pPreviousWorld != 0)
	{
		delete m_pPreviousWorld;
		m_pPreviousWorld = 0;
	}
	return SeInstanceNode::OnScheduledForDeletion();
}

SE_RTTI* SeTransformManager::GetSE_RTTI() const  // 0x0056AA50
{
	return &SeTransformManager::m_SE_RTTI;
}

SE_RTTI* SeTransformManager::GetSE_RTTIPtr() const
{
	return &SeTransformManager::m_SE_RTTI;
}

SeManagerBase* SeTransformManager::GetManager() const  // 0x0056AA60
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeTransformManager::GetManagerListVisible()  // 0x0056AA80
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeTransformManager::GetMetaFileSerialise() const  // 0x0056AA90
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeTransformManager::SetMetaFileSerialise(unsigned int serialise)  // 0x0056AAA0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionTransformNode::GetSE_RTTI() const  // 0x0056AAB0
{
	return &SeDefinitionTransformNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionTransformNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionTransformNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionTransformNode::GetManager() const  // 0x0056AAC0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionTransformNode::GetManagerListVisible()  // 0x0056AAE0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionTransformNode::GetMetaFileSerialise() const  // 0x0056AAF0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionTransformNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0056AB00
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceTransformNode::GetSE_RTTI() const  // 0x0056AB10
{
	return &SeInstanceTransformNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceTransformNode::GetSE_RTTIPtr() const
{
	return &SeInstanceTransformNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceTransformNode::GetManager() const  // 0x0056AB20
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceTransformNode::GetManagerListVisible()  // 0x0056AB40
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceTransformNode::GetMetaFileSerialise() const  // 0x0056AB50
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceTransformNode::SetMetaFileSerialise(unsigned int serialise)  // 0x0056AB60
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeTransformManager::~SeTransformManager()
{
}

SeDefinitionTransformNode::SeDefinitionTransformNode()
{
	SlSimdMath::StoreIdentity(m_matrix);
	m_inheritTransforms = 1;
	m_transformFlags = 2046;
}

// A new transform instance: identity matrices, no previous world matrix or animator, transform
// flags 1 and every dirty bit (0x7FE) set.
SeInstanceTransformNode::SeInstanceTransformNode()
	: m_pPreviousWorld(0), m_unknown144(0), m_unknown148(0), m_unknown14C(0)
{
	SlSimdMath::StoreIdentity(m_initialMatrix);
	SlSimdMath::StoreIdentity(m_local);
	SlSimdMath::StoreIdentity(m_world);
	m_transformFlags = 1;
	m_flags = 0;
	m_pAnimator = 0;
	m_flags |= 0x7FE;
}

// Leaving the graph: a transform instance with an animator lets it go (the pointer is cleared), then the node's
// OnRemovedFromGraph runs either way.
void SeInstanceTransformNode::OnRemovedFromGraphInternal()
{
	m_pAnimator = 0;
	OnRemovedFromGraph();
}

// Joining the graph: the nearest animator above the node is found again, the node is flagged as in the graph
// (0x20000000 in both flag words) and told so; bit 1 of the transform flags says its parent is in the graph too.

void SeInstanceTransformNode::OnAddedToGraphInternal()
{
	m_pAnimator = 0;
	for (SeGraphNode* above = GetParent().Get(); above != 0; above = above->GetParent().Get())
	{
		if (above->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI))
		{
			m_pAnimator = above;
			break;
		}
	}
	m_nodeFlags |= SeNodeBaseFlag_Transform;
	m_editFlags |= 0x20000000;
	OnAddedToGraph();
	const unsigned int parentInGraph = (GetParent().Get() != 0 && (GetParent()->m_nodeFlags & SeNodeBaseFlag_Transform) != 0) ? 1u : 0u;
	m_bParentInGraph = parentInGraph;
}

int SeInstanceTransformNode::OnCommitCurrentTransformToInitialState()
{
	SlSimdMath::CopyMatrix(m_initialMatrix, m_local);
	return 1;
}

// InstanceDataAndHeirarchy: an instance made under a transform instance takes the definition's
// matrix times the parent's world matrix as its world matrix; under anything else (or no parent)
// the identity. The instance is marked dirty either way, then the definition node does the rest.

void SeDefinitionTransformNode::InstanceDataAndHeirarchy(SeInstanceNode* instance, SeInstanceNode* parent, unsigned int flags)
{
	using namespace SlSimdMath;
	if (instance != 0)
	{
		SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(instance);
		const unsigned int classId = SeInstanceTransformNode::m_SE_RTTI.m_classId;
		if (parent != 0 && parent->DerivesFrom(classId) != 0)
		{
			instance->SignalDirty();
			Multiply(SlMat(m_matrix), SlMat(static_cast<SeInstanceTransformNode*>(parent)->m_world)).Store(transform->m_world);
		}
		else
		{
			instance->SignalDirty();
			StoreIdentity(transform->m_world);
		}
	}
	SeDefinitionNode::InstanceDataAndHeirarchy(instance, parent, flags);
}

void SeDefinitionTransformNode::InstanceData(SeInstanceTransformNode* instance)
{
	instance->m_flags = instance->m_flags ^ (instance->m_flags ^ m_transformFlags) & 1;
	instance->m_flags = (m_transformFlags ^ instance->m_flags) & 0x800 ^ instance->m_flags;
	instance->m_flags = (m_transformFlags ^ instance->m_flags) & 0x7FE ^ instance->m_flags;
	instance->m_flags = (m_transformFlags ^ instance->m_flags) & 0x3FF000 ^ instance->m_flags;
	instance->m_bInheritTransforms = m_inheritTransforms;
	if ((instance->m_flags & 1) != 0)
	{
		SlSimdMath::CopyMatrix(instance->m_local, g_SlMatrix4_Identity);
	}
	else
	{
		SlSimdMath::CopyMatrix(instance->m_local, m_matrix);
	}
	instance->m_bLocalChanged = 1;
	instance->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(instance->m_initialMatrix, instance->m_local);
	}
}

// The world matrix: under an animator, the node's visibility (node flag 2) may follow an animator
// channel (above one half: shown), and a node driven by a joint of it is its local matrix times
// the joint's times the animator's world matrix. Otherwise it is the local matrix times the
// parent's world matrix, or the local matrix alone when there is no parent or the node does not
// inherit (transform flags 1 and 2). The previous world matrix is kept first when there is room
// for it. Then the update is told, and under an animator the node's joint follows whether the
// node is driven by it, a changed local matrix (transform flag 4, cleared here) becoming the
// joint's once the animator's evaluation is complete.
void SeInstanceTransformNode::OnUpdateWorldTransform()
{
	using namespace SlSimdMath;
	const unsigned int transformFlags = m_transformFlags;
	SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(m_pAnimator.Get());
	m_transformFlags = transformFlags & ~4u;
	bool done = false;
	if (animator != 0)
	{
		if ((m_flags & 0x800) != 0)
		{
			const float value = animator->GetChannelValue((m_flags >> 12) & 0x3FF);
			const unsigned int shown = value > 0.5f;
			const unsigned int flags = m_nodeFlags;
			if (((flags >> 1) & 1) != 0)
			{
				if (shown == 0)
				{
					ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
				}
			}
			else if (shown != 0)
			{
				ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			}
		}
		if ((m_flags & 1) != 0 && static_cast<int>(m_flags << 21) >> 22 < static_cast<int>(animator->m_jointCount))
		{
			const SlSimdMath::SlMatrix4& joint = *animator->GetJointMatrix(static_cast<int>(m_flags << 21) >> 22);
			if (m_pPreviousWorld != 0)
			{
				SlSimdMath::CopyMatrix(*m_pPreviousWorld, m_world);
			}
			const SlMatN jointMatrix(SlVec(joint.row[0]), SlVec(joint.row[1]), SlVec(joint.row[2]), SlVec(joint.row[3]));
			MultiplyN(MultiplyN(m_local, jointMatrix), animator->m_world).Store(m_world);
			done = true;
		}
	}
	if (!done)
	{
		if (m_pPreviousWorld != 0)
		{
			SlSimdMath::CopyMatrix(*m_pPreviousWorld, m_world);
		}
		const SeGraphNode* const parent = GetParent().Get();
		if (parent == 0 || (m_transformFlags & 1) == 0 || (m_transformFlags & 2) == 0)
		{
			SlSimdMath::CopyMatrix(m_world, m_local);
		}
		else
		{
			const SeInstanceTransformNode* const transform = static_cast<const SeInstanceTransformNode*>(parent);
			MultiplyN(SlMatN(SlVec(m_local.row[0]), SlVec(m_local.row[1]), SlVec(m_local.row[2]), SlVec(m_local.row[3])), transform->m_world)
				.Store(m_world);
		}
	}
	OnUpdatedWorldMatrix();
	if (animator != 0)
	{
		// the joint the node follows: a signed field in bits 1-10 of the flags (-1: none)
		const int joint = static_cast<int>(m_flags << 21) >> 22;
		if (joint != -1)
		{
			animator->SetJointAnimated(joint, m_flags & 1);
		}
		if (((transformFlags >> 2) & 1) != 0 && (m_flags & 0x7FE) != 0x7FE)
		{
			if (!animator->m_animCompletion.IsDone())
			{
				SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
			}
			animator->SetJointMatrix(static_cast<int>(m_flags << 21) >> 22, m_local);
		}
	}
}

// OnPostLoadResolve: once the instance's base has resolved, a node that was waiting for it (flag
// 0x2000000 when the resolve began, and no longer) takes its definition's transform flags and
// flags its parent for an update; it reports itself resolved then whatever the base said.

int SeInstanceTransformNode::OnPostLoadResolve()
{
	const unsigned int wasUnresolved = m_nodeBits.m_definitionUnresolved;
	int result = SeInstanceNode::OnPostLoadResolve();
	if (wasUnresolved != 0 && m_nodeBits.m_definitionUnresolved == 0)
	{
		const SeDefinitionTransformNode* const definition = static_cast<const SeDefinitionTransformNode*>(m_pDefinition.Get());
		if (definition != 0)
		{
			// the definition's transform flags (bit 0, bit 11, bits 1-10, bits 12-21)
			m_flags = m_flags ^ (m_flags ^ definition->m_transformFlags) & 1;
			m_flags = (definition->m_transformFlags ^ m_flags) & 0x800 ^ m_flags;
			m_flags = (definition->m_transformFlags ^ m_flags) & 0x7FE ^ m_flags;
			m_flags = (definition->m_transformFlags ^ m_flags) & 0x3FF000 ^ m_flags;
			m_bInheritTransforms = definition->m_inheritTransforms;
			SeGraphNode_FlagForUpdate(this);
		}
		result = 1;
	}
	return result;
}

int SeInstanceTransformNode::OnReset()
{
	SlSimdMath::CopyMatrix(m_local, m_initialMatrix);
	this->SignalDirty();
	m_time = 0.0f;
	return SeGraphNode::OnReset();
}

SeTransformManager_Platform::SeTransformManager_Platform(SeTransformManager& manager)
{
	m_pManager = &manager;
}

SeDefinitionTransformNode::~SeDefinitionTransformNode()
{
}

// The instance's local transform and its initial state: committing copies the current transform
// into the initial one; resetting copies it back (the node marked dirty and its time cleared)
// before the graph node's own reset. InstanceData copies the definition's transform flags (the
// low 22 bits of m_transformFlags into the instance's m_flags; bit 0 of m_inheritTransforms into m_transformFlags)
// and its matrix (identity when flag 1 says so) to the instance, marks the transform changed
// (m_transformFlags 4, dirty bit) and, in edit mode, makes it the initial state too.

SeInstanceTransformNode::~SeInstanceTransformNode()
{
}

// 0x00659910 folded into ASNDefinitionScreenFadeNode::OnScheduledForDeletion on PC (identical code)
int SeDefinitionTransformNode::OnScheduledForDeletion()
{
	return SeDefinitionNode::OnScheduledForDeletion();
}
