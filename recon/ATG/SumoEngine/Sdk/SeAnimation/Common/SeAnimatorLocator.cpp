// The constructors of the classes registered with SE_RTTI from this file: the base class part,
// the vtable and the members set to their defaults.
#include "SeAnimatorLocatorManager.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeCore/Common/SeMessageManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "SeCore/Common/SeManagerBase.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include <new>

#include "SeCore/Common/SeAttribute.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SePtrBase.h"

#include "SeCore/Common/SePtr.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include <math.h>
#include "SlAnimation/Common/SlAnimManager.h"
#include "SlSkeleton/Common/SlSkeletonPose.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeleton.h"
#include "SeCore/Common/SeRTTI.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

SeAnimatorLocatorManager::SeAnimatorLocatorManager()
{
}

SeDefinitionAnimatorLocatorNode::SeDefinitionAnimatorLocatorNode()
{
}

SeInstanceAnimatorLocatorNode::SeInstanceAnimatorLocatorNode()
{
	m_channel = 0;
	m_lastJoint = 0;
	m_unknown168 = 0xBADF00D;
	m_unknown16C = 0xBADF00D;
}

SeAnimatorLocatorManager* SeAnimatorLocatorManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A3D4

int SeInstanceAnimatorLocatorNode::GetChannel() const
{
	return m_channel;
}

// the joint's world matrix (brought up to date first when stale); identity without an animation
// (an index past the joints reads joint 0)
const SlSimdMath::SlMatrix4* SeInstanceAnimatorNode::GetJointMatrix(unsigned int joint)
{
	if (joint >= m_jointCount)
	{
		joint = 0;
	}
	if (!m_animCompletion.IsDone())
	{
		SlAnimManager::InternalWaitForComplete(&m_animCompletion);
	}
	const SlSkeletonPose* const pose = m_pAnim;
	if (pose != 0 && joint < pose->m_jointCount)
	{
		if ((pose->m_pJointFlags[joint] & 4) != 0)
		{
			pose->EvaluateMatrices();
		}
		return &pose->m_pWorlds[pose->m_current][joint];
	}
	return &g_SlMatrix4_Identity;
}

// a joint set from outside: its override matrix replaced and the joint marked (override,
// world stale) and the pose told (dirty count)
void SeInstanceAnimatorNode::SetJointMatrix(unsigned int joint, const SlSimdMath::SlMatrix4& matrix)
{
	if (m_pAnim == 0)
	{
		return;
	}
	if (!m_animCompletion.IsDone())
	{
		SlAnimManager::InternalWaitForComplete(&m_animCompletion);
	}
	SlSkeletonPose* const pose = m_pAnim;
	if (joint < pose->m_jointCount)
	{
		pose->m_pJointFlags[joint] |= 5;
		SlSimdMath::SlMat(matrix).Store(pose->m_pOverrides[joint]);
		pose->m_dirtyCount = 1;
	}
}

// a joint handed back to its animation (or taken from it)
void SeInstanceAnimatorNode::SetJointAnimated(unsigned int joint, int animated)
{
	if (m_pAnim == 0)
	{
		return;
	}
	if (!m_animCompletion.IsDone())
	{
		SlAnimManager::InternalWaitForComplete(&m_animCompletion);
	}
	if (joint < m_pAnim->m_jointCount)
	{
		unsigned char& flags = m_pAnim->m_pJointFlags[joint];
		if (animated != 0)
		{
			flags &= 0xFD;
			return;
		}
		flags |= 2;
	}
}

SE_RTTI* SeAnimatorLocatorManager::GetSE_RTTI() const  // 0x004F0380
{
	return &SeAnimatorLocatorManager::m_SE_RTTI;
}

SE_RTTI* SeAnimatorLocatorManager::GetSE_RTTIPtr() const
{
	return &SeAnimatorLocatorManager::m_SE_RTTI;
}

SeManagerBase* SeAnimatorLocatorManager::GetManager() const  // 0x004F0390
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeAnimatorLocatorManager::GetManagerListVisible()  // 0x004F03B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeAnimatorLocatorManager::GetMetaFileSerialise() const  // 0x004F03C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeAnimatorLocatorManager::SetMetaFileSerialise(unsigned int serialise)  // 0x004F03D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeDefinitionAnimatorLocatorNode::GetSE_RTTI() const  // 0x004F03E0
{
	return &SeDefinitionAnimatorLocatorNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionAnimatorLocatorNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionAnimatorLocatorNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionAnimatorLocatorNode::GetManager() const  // 0x004F03F0
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionAnimatorLocatorNode::GetManagerListVisible()  // 0x004F0410
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionAnimatorLocatorNode::GetMetaFileSerialise() const  // 0x004F0440
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionAnimatorLocatorNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F0450
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SE_RTTI* SeInstanceAnimatorLocatorNode::GetSE_RTTI() const  // 0x004F0460
{
	return &SeInstanceAnimatorLocatorNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceAnimatorLocatorNode::GetSE_RTTIPtr() const
{
	return &SeInstanceAnimatorLocatorNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceAnimatorLocatorNode::GetManager() const  // 0x004F0470
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceAnimatorLocatorNode::GetManagerListVisible()  // 0x004F0490
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceAnimatorLocatorNode::GetMetaFileSerialise() const  // 0x004F04A0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceAnimatorLocatorNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F04B0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// 0x005768C0 folded into FrontEndManager::OnOpen on PC (identical code)
int SeAnimatorLocatorManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(static_cast<SeManagerBase*>(this), 1);
	return 1;
}

void SeAttribute::ClearEnumValues()
{
	m_enumNames.DestroyAll();
	m_enumValues.m_count = 0;
}

// a locator made from the definition, under the given name or the definition's own (with its
// timestamp), then filled in and given the definition's data
SePtr<SeInstanceNode> SeDefinitionAnimatorLocatorNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceAnimatorLocatorNode> instance;
	if (name != 0)
	{
		instance = SeCreateNode<SeInstanceAnimatorLocatorNode>(this, name);
	}
	else
	{
		instance = SeCreateNode<SeInstanceAnimatorLocatorNode>(this, GetName(), m_uid);
	}
	InstanceDataAndHeirarchy(instance.Get(), parent, flags);
	InstanceData(instance.Get());
	return SePtr<SeInstanceNode>(instance.Get());
}

void SeInstanceAnimatorLocatorNode::OnUpdateWorldTransform()
{
	SeInstanceTransformNode::OnUpdateWorldTransform();
	const int joint = m_channel - 1;
	if (joint >= 0)
	{
		const SePtr<SeNodeBase> held(m_pAnimator);
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());
		if (animator != 0)
		{
			if (animator->m_pAnim != 0)
			{
				if (!animator->m_animCompletion.IsDone())
				{
					SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
				}
				if (static_cast<unsigned int>(joint) < animator->m_pAnim->m_jointCount)
				{
					animator->m_pAnim->m_pJointFlags[joint] |= 2;
				}
			}
			if (!animator->m_animCompletion.IsDone())
			{
				SlAnimManager::InternalWaitForComplete(&animator->m_animCompletion);
			}
			SlSimdMath::SlMat local = SlSimdMath::Multiply(m_world, SlSimdMath::Inverse(SlSimdMath::SlMat(animator->m_world)));
			const int parent = animator->GetJointParent(joint);
			if (parent != -1)
			{
				local = SlSimdMath::Multiply(local, SlSimdMath::Inverse(SlSimdMath::SlMat(*animator->GetJointMatrix(parent))));
			}
			SlSimdMath::SlMatrix4 matrix;
			local.Store(matrix);
			animator->SetJointMatrix(joint, matrix);
		}
	}
	if (m_lastJoint != joint)
	{
		const SePtr<SeNodeBase> held(m_pAnimator);
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());
		const int last = m_lastJoint;
		if (last >= 0 && animator != 0)
		{
			const SePtr<SeNodeBase> definition(animator->GetDefinitionPtr<SeDefinitionAnimatorNode*>());
			if (definition.Get() != 0)
			{
				const SlResPtr<SlSkeleton> skeleton(static_cast<SeDefinitionAnimatorNode*>(definition.Get())->m_pSkeleton);
				if (skeleton.Get() != 0)
				{
					const SlSkeletonData* const header = skeleton->m_pHeader;
					const int joints = header != 0 ? header->m_jointCount : 0;
					if (last < joints)
					{
						animator->SetJointAnimated(last, 1);
						animator->SetJointMatrix(last, g_SlMatrix4_Identity);
					}
				}
			}
		}
		m_lastJoint = joint;
	}
}

// the editor's AnimatorChannel choices: "Invalid" (0), then every joint of the animator's model
// by name (index + 1)
void SeInstanceAnimatorLocatorNode::OnMessage(SeMessageBase* message)
{
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0 || message->m_kind != SeMessageKind_Class || message->m_id != 0x1E)
	{
		return;
	}
	// The empty function called here is left out; its name is unknown.
	SeAttribute* const channel = m_SE_RTTI.m_attributes.m_children.GetSize() != 0 ? m_SE_RTTI.m_attributes.m_children[0] : 0;
	channel->ClearEnumValues();
	channel->AddEnumValue("Invalid", 0);
	const SePtr<SeNodeBase> animator(m_pAnimator);
	if (animator.Get() == 0)
	{
		return;
	}
	const SePtr<SeNodeBase> definition(static_cast<SeInstanceAnimatorNode*>(animator.Get())->GetDefinitionPtr<SeDefinitionAnimatorNode*>());
	if (definition.Get() == 0)
	{
		return;
	}
	const SlResPtr<SlSkeleton> skeleton(static_cast<SeDefinitionAnimatorNode*>(definition.Get())->m_pSkeleton);
	if (skeleton.Get() != 0)
	{
		for (unsigned int i = 0; skeleton->m_pHeader != 0 && i < skeleton->m_pHeader->m_jointCount; ++i)
		{
			channel->AddEnumValue(skeleton->m_pJointNames[i], static_cast<int>(i + 1));
		}
	}
}
