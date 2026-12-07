
#include <string.h>
#include <windows.h>
#include "SeAnimation/Common/SeAnimationNodes.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SlAnimation/Common/SlAnimAllocator.h"
#include "SeCore/Common/SePtr.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlInterlocked.h"
#include <new>
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "SlAnimation/Common/SlAnimManager.h"

#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimation.h"
#include "SeGraphNodeFlagForUpdate.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeletonAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimManagerState.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimBlend.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeWindow.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeAnimationManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

unsigned int SlSkeleton::GetNumBones() const
{
	const SlSkeletonData* const header = m_pHeader;
	return header != 0 ? header->m_jointCount : 0;
}

// An animator instance: its joint matrices (0x40 each from the game allocator), the animation state
// (0x34 bytes), its synchronisation word, the joint and channel counts, the streams it updates (an
// array of 12-byte entries {stream, weight, speed}) and its update flags (2 when a stream wants
// blending). The definition holds the skeleton.
SeInstanceAnimatorNode::~SeInstanceAnimatorNode()
{
	delete m_pAnim;
	m_pAnim = 0;
}

SE_RTTI* SeInstanceAnimatorNode::GetSE_RTTI() const  // 0x004F2A20
{
	return &SeInstanceAnimatorNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceAnimatorNode::GetSE_RTTIPtr() const
{
	return &SeInstanceAnimatorNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceAnimatorNode::GetManager() const  // 0x004F2A30
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceAnimatorNode::GetManagerListVisible()  // 0x004F2A50
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceAnimatorNode::GetMetaFileSerialise() const  // 0x004F2A60
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceAnimatorNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F2A70
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the animation state made for the definition's skeleton: every joint starts at identity
void SeInstanceAnimatorNode::CreateAnimator()
{
	delete[] m_pMatrices;
	m_pMatrices = 0;
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0)
	{
		return;
	}
	const SeDefinitionAnimatorNode* const definition = static_cast<const SeDefinitionAnimatorNode*>(m_pDefinition.Get());
	if (definition == 0 || definition->m_pSkeleton.Get() == 0)
	{
		return;
	}
	SlSkeletonPose* const state = new SlSkeletonPose();
	state->Init(definition->m_pSkeleton.Get());
	const SlSkeletonData* header = definition->m_pSkeleton->m_pHeader;
	const unsigned short joints = header != 0 ? header->m_jointCount : 0;
	m_jointCount = joints;
	header = definition->m_pSkeleton->m_pHeader;
	m_channelCount = header != 0 ? header->m_channelCount : 0;
	SlSimdMath::SlMatrix4* const matrices = new (0x10) SlSimdMath::SlMatrix4[joints];
	m_pMatrices = matrices;
	for (unsigned int i = 0; i < m_jointCount; ++i)
	{
		SlSimdMath::StoreIdentity(m_pMatrices[i]);
	}
	m_pAnim = state;
}

// scratch room for the given number of vectors (16 bytes each) from the animation allocator,
// once the animation system is running
void* SeAnimation_TempAllocVectors(unsigned int count, unsigned int alignment)
{
	const long state = SlAnimManager::ms_State.m_syncState.CompareExchange(2, 1);
	if (state == 1)
	{
		SlAnimManager::Sync();
	}
	else if (state == 2)
	{
		do
		{
			SwitchToThread();
		} while (SlAnimManager::ms_State.m_syncState.Get() == 2);
	}
	return SlAnimAllocator::TempAlloc(count << 4, alignment);
}

int SeSkeleton::FindBone(const char* name)
{
	for (unsigned int i = 0; i < GetNumBones(); ++i)
	{
		if (_stricmp(m_pJointNames[i], name) == 0)
		{
			return static_cast<int>(i);
		}
	}
	return -1;
}

int SeInstanceAnimatorNode::SetAnimatorPtr(SeGraphNode* animator)
{
	m_pAnimator = animator;
	return 1;
}

SeInstanceAnimatorNode::SeInstanceAnimatorNode()
{
	m_pAnim = 0;
	InterlockedExchange(&m_animCompletion.m_state, 0);
	m_cell = 0;
	m_updateFlags = 0;
	m_jointCount = 0;
	m_channelCount = 0;
}

// the joint's parent in the model (the definition's skeleton: its header's joint count and
// parent table); -1 for none
int SeInstanceAnimatorNode::GetJointParent(unsigned int joint)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		return -1;
	}
	const SlSkeleton* const skeleton = static_cast<SeDefinitionAnimatorNode*>(m_pDefinition.Get())->m_pSkeleton.Get();
	if (skeleton == 0)
	{
		return -1;
	}
	const short parent = skeleton->GetJointParent(joint);
	return parent != 0xFFFF ? parent : -1;
}

int SeInstanceAnimatorNode::GetBoneIndex(const char* name)
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		const SeDefinitionAnimatorNode* const definition = static_cast<const SeDefinitionAnimatorNode*>(m_pDefinition.Get());
		if (definition != 0)
		{
			SlSkeleton* const skeleton = definition->m_pSkeleton.Get();
			if (skeleton != 0)
			{
				return static_cast<SeSkeleton*>(skeleton)->FindBone(name);
			}
		}
	}
	return -1;
}

void SeInstanceAnimatorNode::OnChildRemoveFromGraph(const SePtr<SeNodeBase>& child)
{
	if (!child->IsA(SeInstanceAnimationStreamNode::m_SE_RTTI))
	{
		return;
	}
	SeAnimatorStreamArray* const streams = m_pStreams;
	if (streams == 0)
	{
		return;
	}
	const unsigned int count = streams->m_count;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (streams->m_pData[i].m_pNode == child.Get())
		{
			streams->RemoveAtSwap(i);
			return;
		}
	}
}

// an animator made from the definition, filled in, given the definition's data and its state
SePtr<SeInstanceNode> SeDefinitionAnimatorNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceAnimatorNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceAnimatorNode>(this, GetName(), m_uid);
	}
	SeDefinitionTransformNode::InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(static_cast<SeInstanceTransformNode*>(instance.Get()));
	static_cast<SeInstanceAnimatorNode*>(instance.Get())->CreateAnimator();
	return SePtr<SeInstanceNode>(instance.Get());
}

int SeInstanceAnimatorNode::OnPostLoadResolve()
{
	const unsigned int wasUnresolved = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0;
	const int result = SeInstanceTransformNode::OnPostLoadResolve();
	if (wasUnresolved != 0 && (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		const SeDefinitionAnimatorNode* const definition = static_cast<const SeDefinitionAnimatorNode*>(m_pDefinition.Get());
		if (definition != 0 && definition->m_pSkeleton.Get() != 0)
		{
			CreateAnimator();
			SeGraphNode_FlagForUpdate(this);
		}
	}
	return result;
}

int SeInstanceAnimatorNode::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	InterlockedExchange(&m_animCompletion.m_state, 1);
	return SeInstanceNode::OnCreate();
}

// deleted: the state, the stream list and the joint matrices go, then the instance node's part
void SeInstanceAnimatorNode::OnDelete()
{
	delete m_pAnim;
	m_pAnim = 0;
	if (m_pStreams != 0)
	{
		delete m_pStreams;
		m_pStreams = 0;
	}
	if (m_pMatrices != 0)
	{
		delete[] m_pMatrices;
		m_pMatrices = 0;
	}
	SeInstanceNode::OnDelete();
}

// a stream with an animation joins the streams updated this frame (the list grows by half again
// up to 0xFFFF a step), with its time and weight; one that has just stopped sets update flag 2
void SeInstanceAnimatorNode::AddNodeToUpdate(const SePtr<SeInstanceNode>& stream, float time, float weight, bool blend)
{
	SeInstanceNode* const node = stream.Get();
	if (node->GetDefinitionPtr() == 0)
	{
		return;
	}
	if (m_pStreams == 0)
	{
		m_pStreams = new SeAnimatorStreamArray;
	}
	const SlAnimation* const animation = static_cast<const SeDefinitionAnimationStreamNode*>(node->m_pDefinition.Get())->m_animation.Get();
	if (animation == 0 || animation->m_pHeader == 0)
	{
		return;
	}
	const SeAnimatorStream added = { stream.Get(), time, weight };
	m_pStreams->Add(added);
	m_updateFlags |= blend ? 2 : 0;
}

void SeInstanceAnimatorNode::OnUpdate()
{
	static int s_skeletonMismatchReported = 0;
	bool hidden = false;
	if (m_updateFlags == 1)
	{
		const unsigned short cell = m_cell;
		hidden = SeWindowManager::ms_pCombinedItemVisData != 0 && cell != 0
			&& (SeWindowManager::ms_pCombinedItemVisData[(cell - 1) >> 5] & (1u << ((cell - 1) & 0x1F))) == 0;
	}
	if (!hidden)
	{
		m_updateFlags &= 1;
		const SeDefinitionAnimatorNode* const definition =
			GetDefinitionPtr<const SeDefinitionAnimatorNode*>();
		InterlockedExchange(&m_animCompletion.m_state, 1);
		if (definition != 0 && definition->m_pSkeleton.Get() != 0)
		{
			const int count = m_pStreams != 0 ? m_pStreams->m_count : 0;
			const SlSkeletonData* const skeleton = definition->m_pSkeleton->m_pHeader;
			const unsigned short joints = skeleton != 0 ? skeleton->m_jointCount : 0;
			if (count != 0)
			{
				int first = 0;
				int mismatched = 0;
				for (int i = 0; i < count; ++i)
				{
					if (m_pStreams->m_pData[i].m_weight == 1.0f)
					{
						first = i;
					}
					const SlResPtr<SlAnimation> animation(static_cast<const SeDefinitionAnimationStreamNode*>(m_pStreams->m_pData[i].m_pNode->GetDefinitionPtr())->m_animation);
					if ((animation->m_pHeader != 0 ? animation->m_pHeader->m_jointCount : 0) != joints)
					{
						if (s_skeletonMismatchReported == 0)
						{
							s_skeletonMismatchReported = 1;
							SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SeAnimationNodes.cpp", 0xFD);
							SlDebugPrintfNoLevel("SeInstanceAnimatorNode::OnUpdate(), Animation %s played with skeleton mismatch on %s",
								animation->m_pName, GetName());
						}
						++mismatched;
					}
				}
				const int used = count - first;
				const int leafCount = used - mismatched;
				if (leafCount > 0)
				{
					// a leaf for every stream that fits, from the first on
					SlAnimBlendLeaf* const leaves = static_cast<SlAnimBlendLeaf*>(SeAnimation_TempAllocVectors(leafCount, 0x10));
					if (leaves != 0 && used > 0)
					{
						SlAnimBlendLeaf* leaf = leaves;
						for (int i = first; i < first + used; ++i)
						{
							const SeAnimatorStream& stream = m_pStreams->m_pData[i];
							const SlResPtr<SlAnimation> animation(static_cast<const SeDefinitionAnimationStreamNode*>(stream.m_pNode->GetDefinitionPtr())->m_animation);
							const SlAnimDataSumo* const header = animation->m_pHeader;
							const float time = stream.m_time;
							if ((header != 0 ? header->m_jointCount : 0) == joints)
							{
								new (leaf) SlAnimBlendLeaf(header, header != 0 ? static_cast<unsigned short>(header->m_dataSize) : 0, time);
								++leaf;
							}
						}
					}
					// a chain of branches, each blending the next leaf in with its stream's weight
					unsigned int branchCount = 0;
					SlAnimBlendBranch* branches = 0;
					if (leafCount > 1)
					{
						branchCount = leafCount - 1;
						branches = static_cast<SlAnimBlendBranch*>(SeAnimation_TempAllocVectors(branchCount, 0x10));
						if (branches != 0 && branchCount != 0)
						{
							SlAnimBlendBranch* branch = branches;
							for (unsigned int i = branchCount; i != 0; --i)
							{
								unsigned short below = static_cast<unsigned short>(i - 1);
								if (i > 1)
								{
									below |= kSlAnimBlendChild_Branch;
								}
								else
								{
									below |= kSlAnimBlendChild_Leaf;
								}
								const float weight = m_pStreams->m_pData[first + i].m_weight;
								new (branch) SlAnimBlendBranch(below, static_cast<unsigned short>(i) | kSlAnimBlendChild_Leaf, weight);
								++branch;
							}
						}
					}
					InterlockedExchange(&m_animCompletion.m_state, 0);
					if (m_pAnim != 0)
					{
						m_pAnim->m_current ^= 1;
					}
					SlAnimManager::Evaluate2(m_pAnim, leafCount, leaves, branchCount, branches, &m_animCompletion);
					SignalDirty();
				}
			}
		}
	}
	if (m_pStreams != 0)
	{
		m_pStreams->m_count = 0;
	}
}
// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.

SeDefinitionAnimatorNode::SeDefinitionAnimatorNode()
{
}

SE_RTTI* SeDefinitionAnimatorNode::GetSE_RTTI() const  // 0x004F3950
{
	return &SeDefinitionAnimatorNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionAnimatorNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionAnimatorNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionAnimatorNode::GetManager() const  // 0x004F3960
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionAnimatorNode::GetManagerListVisible()  // 0x004F3980
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionAnimatorNode::GetMetaFileSerialise() const  // 0x004F3990
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionAnimatorNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F39A0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// the skeleton let go, then the definition node's part
int SeDefinitionAnimatorNode::OnScheduledForDeletion()
{
	m_pSkeleton.Reset();
	return SeDefinitionTransformNode::OnScheduledForDeletion();
}

// the skeleton let go (the transform definition's part follows)
SeDefinitionAnimatorNode::~SeDefinitionAnimatorNode()
{
}

// One channel's value from the animator's pose (a channel past the count reads channel 0): the
// evaluation is waited for, then the current world float buffer is read; 0 without a pose or for
// a channel the pose does not have.
float SeInstanceAnimatorNode::GetChannelValue(unsigned int channel)
{
	const unsigned int index = channel < m_channelCount ? channel : 0;
	if (!m_animCompletion.IsDone())
	{
		SlAnimManager::InternalWaitForComplete(&m_animCompletion);
	}
	const SlSkeletonPose* const pose = m_pAnim;
	if (pose == 0 || index >= pose->m_floatCount)
	{
		return 0.0f;
	}
	return pose->m_pWorldFloats[pose->m_current][index];
}
