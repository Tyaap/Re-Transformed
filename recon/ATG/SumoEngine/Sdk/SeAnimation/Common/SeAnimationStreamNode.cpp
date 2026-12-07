
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeRTTI.h"
#include "SeCore/Common/SeManagerBase.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeGraphNodeFlagForUpdate.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeAnimationManager.h"

// Stopping an animation stream clears its playing state and its time.

SeInstanceAnimationStreamNode::SeInstanceAnimationStreamNode()
{
	m_weight = 1.0f;
	m_playing = PlayType_NotPlaying;
	m_playLooped = 0;
	m_duration = 0.0f;
	m_autoPlay = 0;
	m_reachedEnd = 0;
	m_loopCount = 0;
	m_blendTranslateMode = BlendMode_Normal;
	m_blendRotateMode = BlendMode_Normal;
	m_blendScaleMode = BlendMode_Normal;
}

void SeInstanceAnimationStreamNode::Pause()
{
	m_playing = PlayType_NotPlaying;
}

SE_RTTI* SeInstanceAnimationStreamNode::GetSE_RTTI() const  // 0x004F1E80
{
	return &SeInstanceAnimationStreamNode::m_SE_RTTI;
}

SE_RTTI* SeInstanceAnimationStreamNode::GetSE_RTTIPtr() const
{
	return &SeInstanceAnimationStreamNode::m_SE_RTTI;
}

SeManagerBase* SeInstanceAnimationStreamNode::GetManager() const  // 0x004F1E90
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeInstanceAnimationStreamNode::GetManagerListVisible()  // 0x004F1EB0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeInstanceAnimationStreamNode::GetMetaFileSerialise() const  // 0x004F1EC0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeInstanceAnimationStreamNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F1ED0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

int SeInstanceAnimationStreamNode::OnReset()
{
	m_time = 0.0f;
	m_loopCount = 0;
	m_playing = m_autoPlay != 0 ? PlayType_Forward : PlayType_NotPlaying;
	return SeGraphNode::OnReset();
}

// 0x0044C020 folded on PC with SeInstanceEntityNode::OnDelete
void SeInstanceAnimationStreamNode::OnDelete()
{
	this->::SeInstanceNode::OnDelete();
}

void SeInstanceAnimationStreamNode::Stop()
{
	m_playing = PlayType_NotPlaying;
	m_time = 0.0f;
}

// Takes over what the definition says, and waits (node flag 0x2000) unless it is under an animator.
// A hidden node or one without a definition only waits.

int SeInstanceAnimationStreamNode::Initialise()
{
	const unsigned int flags = m_nodeFlags;
	if ((flags & SeNodeBaseFlag_DefinitionUnresolved) != 0 || m_pDefinition == 0)
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_NoUpdateCallback, 0);
		return 0;
	}
	const SeDefinitionAnimationStreamNode* const definition = static_cast<const SeDefinitionAnimationStreamNode*>(m_pDefinition.Get());
	m_reachedEnd = 0;
	m_playLooped = definition->m_playLooped;
	m_autoPlay = definition->m_autoPlay;
	m_playing = m_autoPlay != 0 ? PlayType_Forward : PlayType_NotPlaying;
	const SlAnimation* const animation = definition->m_animation.Get();
	m_duration = animation != 0 && animation->m_pHeader != 0 ? animation->m_pHeader->m_length : 0.0f;
	if (m_autoPlay != 0)
	{
		m_loopCount = 0;
		m_weight = 1.0f;
		m_blendTranslateMode = BlendMode_Normal;
		m_blendRotateMode = BlendMode_Normal;
		m_blendScaleMode = BlendMode_Normal;
	}
	if (GetParent() != 0 && GetParent()->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI) != 0)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	}
	else
	{
		ModifyNodeBaseFlags(SeNodeBaseFlag_NoUpdateCallback, 0);
	}
	return 1;
}

// SeInstanceAnimationStreamNode::OnRemovedFromGraph: the stream waits again.
void SeInstanceAnimationStreamNode::OnRemovedFromGraph()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_NoUpdateCallback, 0);
}

void SeInstanceAnimationStreamNode::OnAddedToGraph()
{
	SeGraphNode* const parent = GetParent();
	if (parent == 0)
	{
		return;
	}
	if (parent->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI) != 0)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	}
}

SeDefinitionAnimationStreamNode::SeDefinitionAnimationStreamNode()
{
}

SE_RTTI* SeDefinitionAnimationStreamNode::GetSE_RTTI() const  // 0x004F2380
{
	return &SeDefinitionAnimationStreamNode::m_SE_RTTI;
}

SE_RTTI* SeDefinitionAnimationStreamNode::GetSE_RTTIPtr() const
{
	return &SeDefinitionAnimationStreamNode::m_SE_RTTI;
}

SeManagerBase* SeDefinitionAnimationStreamNode::GetManager() const  // 0x004F2390
{
	SeManagerBase** const manager = m_SE_RTTI.m_ppManager;
	return manager != 0 && *manager != 0 ? *manager : 0;
}

int SeDefinitionAnimationStreamNode::GetManagerListVisible()  // 0x004F23B0
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SeDefinitionAnimationStreamNode::GetMetaFileSerialise() const  // 0x004F23C0
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SeDefinitionAnimationStreamNode::SetMetaFileSerialise(unsigned int serialise)  // 0x004F23D0
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The definition lets its animation (counted) go, then the definition node's part.
// the stream's animation goes when the node is deleted
int SeDefinitionAnimationStreamNode::OnScheduledForDeletion()
{
	m_animation = SlResPtr<SlAnimation>();
	return SeDefinitionNode::OnScheduledForDeletion();
}

SePtr<SeInstanceNode> SeDefinitionAnimationStreamNode::Instance(const char* name, SeInstanceNode* parent, unsigned int flags)
{
	SePtr<SeInstanceAnimationStreamNode> instance;
	instance = name != 0 ? SeCreateNode<SeInstanceAnimationStreamNode>(this, name)
		: SeCreateNode<SeInstanceAnimationStreamNode>(this, GetName(), m_uid);
	if (instance.Get() != 0)
	{
		SeDefinitionNode::InstanceDataAndHeirarchy(instance.Get(), parent, flags);
		instance->Initialise();
	}
	return SePtr<SeInstanceNode>(instance.Get());
}

// Resolving after a load: the instance resolves; a stream that was hidden (0x2000000) before and no
// longer is starts again (Initialise), and its graph is told to update.
int SeInstanceAnimationStreamNode::OnPostLoadResolve()
{
	const unsigned int wasUnresolved = (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) != 0;
	const int result = SeInstanceNode::OnPostLoadResolve();
	if (wasUnresolved != 0 && (m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		if (Initialise() != 0)
		{
			SeGraphNode_FlagForUpdate(this);
		}
	}
	return result;
}

void SeInstanceAnimationStreamNode::OnUpdate()
{
	const float startTime = m_time;
	float time = startTime;
	const bool wasPlaying = m_playing != 0;
	const float step = GetLocalTimeStep();
	m_reachedEnd = 0;
	if (m_playing == PlayType_Forward)
	{
		time += step;
	}
	else if (m_playing == PlayType_Reverse)
	{
		if (time == 0.0f)
		{
			time = m_duration;
		}
		time -= step;
	}
	if (time >= m_duration || time < 0.0f)
	{
		if (m_playLooped != 0)
		{
			++m_loopCount;
			m_reachedEnd = 1;
			float wrap = m_duration;
			if (!(time >= m_duration))
			{
				wrap = -wrap;
			}
			time -= wrap;
		}
		else if (m_playing == PlayType_Forward)
		{
			time = time >= m_duration ? m_duration : 0.0f;
			m_playing = PlayType_NotPlaying;
		}
		else if (m_playing == PlayType_Reverse)
		{
			time = 0.0f;
			m_playing = PlayType_NotPlaying;
		}
	}
	if (m_weight > 0.0f)
	{
		const bool stopped = wasPlaying && m_playing == PlayType_NotPlaying;
		SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(GetParent().Get());
		if (animator != 0)
		{
			const SePtr<SeInstanceNode> self(this);
			animator->AddNodeToUpdate(self, startTime, m_weight, stopped);   // the time at the start of the update
		}
	}
	if (m_playing == PlayType_NotPlaying)
	{
		ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
	}
	m_time = time;
}

// Play: the stream plays the animation: the node is active, visible and updating (flags
// 1, 2, 4) and no longer stopped (0x200).
void SeInstanceAnimationStreamNode::Play(SeInstanceAnimationStreamNode::PlayType type)
{
	m_playing = type;
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, SeNodeBaseFlag_Paused);
}

void SeInstanceAnimationStreamNode::OnTrigger()
{
	m_time = 0.0f;
	Play(PlayType_Forward);
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, SeNodeBaseFlag_Paused);
}

// stopped: not playing, the node's three low flags cleared
void SeInstanceAnimationStreamNode::OnStopTrigger()
{
	m_playing = PlayType_NotPlaying;
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
}

SeDefinitionAnimationStreamNode::~SeDefinitionAnimationStreamNode()
{
}
