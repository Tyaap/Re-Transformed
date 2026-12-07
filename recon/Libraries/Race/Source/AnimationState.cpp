#include "AnimationControllerStream.h"
#include "AnimationState.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "GenHashTableAnimationHashes.h"
#include <string.h>
#include <vector>
#include "AnimStateCallback.h"
#include <new>
#include "SlCore/Common/SlStringT.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlSkeleton/Common/SlSkeleton.h"
#include "ATG/SumoLibraries/Sdk/SlAnimation/Common/SlAnimation.h"
#include "AnimStateInfo.h"
#include "SeAnimation/Common/SeAnimationManager.h"
#include "SeAnimation/Common/SeAnimationNodes.h"

#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "SlCore/Common/SlDebug.h"

// The state on a node: its animator node (the node itself or its first animator descendant), the
// animation parameters and priority; then one stream per info (the list ends at a null name) on
// the animation stream definition exported as
//   <folder of the file><entity or file name + "_anims">.mb:<the same>|se_anim_stream_<animator>|<info name>
// (the animator from the file name after "se_animator_"). A stream found only under the renderable
// path (se_entity_<animator>|se_animator_<animator>|...) or one whose joints do not match the
// animator's skeleton is reported; the streams are reset at the end.

class Animator;
class RacerAnimParams;

bool AnimationState::SelectNewAnimByPriority()
{
	return false;
}

bool AnimationState::HasStopped() const
{
	return true;
}

// The base state has no exit fade: it is done at once.
bool AnimationState::UpdateExitState(float)
{
	return true;
}

int AnimationState::OnEnter()
{
	m_exitRequested = false;
	m_interrupted = false;
	return 1;
}

// the shortest queue time of the streams (-1 without streams)
float AnimationState::GetQueueTime()
{
	float shortest = -1.0f;
	const unsigned int count = m_streamList.size();
	if (count != 0)
	{
		AnimationControllerStream* const* stream = &m_streamList[0];
		for (unsigned int i = count; i != 0; --i, ++stream)
		{
			if (shortest < 0.0f || (*stream)->m_queueTime < shortest)
			{
				shortest = (*stream)->m_queueTime;
			}
		}
	}
	return shortest;
}

void AnimationState::Reset()
{
	for (unsigned int i = 0; i < m_streamList.size(); ++i)
	{
		m_streamList[i]->Reset();
	}
}

AnimationControllerStream* AnimationState::GetMyStream(GenHashTable_AnimationHashes hash)
{
	for (int i = 0; i < m_numStreams; ++i)
	{
		if (m_streamList[i]->m_nameHash == hash)
		{
			return m_streamList[i];
		}
	}
	return 0;
}

void AnimationState::OnTriggerStream(int stream)
{
	// every callback hears that a stream of the state started
	for (std::vector<AnimStateCallback>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		const GenHashTable_AnimationHashes stateHash = static_cast<GenHashTable_AnimationHashes>(m_hash);
		const GenHashTable_AnimationHashes streamHash = static_cast<GenHashTable_AnimationHashes>(m_streamList[stream]->m_nameHash);
		(*it)(m_pParams, stateHash, streamHash, 1);
	}
}

void AnimationState::OnStopStream(int stream)
{
	// every callback hears that a stream of the state stopped
	for (std::vector<AnimStateCallback>::iterator it = m_callbacks.begin(); it != m_callbacks.end(); ++it)
	{
		const GenHashTable_AnimationHashes stateHash = static_cast<GenHashTable_AnimationHashes>(m_hash);
		const GenHashTable_AnimationHashes streamHash = static_cast<GenHashTable_AnimationHashes>(m_streamList[stream]->m_nameHash);
		(*it)(m_pParams, stateHash, streamHash, 0);
	}
}

void AnimationState::RemoveAnimStateCallback(AnimStateCallback callback)
{
	std::vector<AnimStateCallback>::iterator it = m_callbacks.begin();
	while (it != m_callbacks.end())
	{
		if (*it == callback)
		{
			it = m_callbacks.erase(it);
		}
		else
		{
			++it;
		}
	}
}

AnimationState::AnimationState(GenHashTable_AnimationHashes hash, char* name)
	: m_pName(name),
	m_hash(hash),
	m_priority(1),
	m_10(0),
	m_numStreams(0),
	m_pParams(0),
	m_pAnimator(0),
	m_exitRequested(false),
	m_interrupted(false)
{
	m_streamList.clear();
	m_callbacks.clear();
}

void AnimationState::Create(Animator* animator, SeInstanceTransformNode* node, AnimationControllerStreamInfo* streams,
	void* params, int priority, const char* fileName, const char* entityName)
{
	const int kNotFound = -1;
	const unsigned int kAnimatorPrefixLength = 12;
	m_pAnimator = animator;
	m_pNode = node;
	if (m_pNode->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI))
	{
		m_pAnimatorNode = SePtr<SeInstanceAnimatorNode>(m_pNode);
	}
	else
	{
		m_pAnimatorNode = SePtr<SeInstanceAnimatorNode>(m_pNode->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI));
	}
	m_pParams = static_cast<RacerAnimParams*>(params);
	m_priority = priority;
	if (m_pNode.Get() == 0 || m_pAnimatorNode.Get() == 0 || streams == 0)
	{
		return;
	}

	SlStringT<char> path(fileName);
	SlStringT<char> streamName;
	const int nameStart = path.FindFirst(':') + 1;
	const int nameEnd = path.FindLast('.');
	const SlStringT<char> entity(entityName);
	const SlStringT<char> name = path.SubString(nameStart, nameEnd - nameStart);
	const int animatorAt = name.FindFirst("se_animator_");
	SlStringT<char> animatorName(name);
	if (animatorAt != kNotFound)
	{
		animatorName = name.SubString(animatorAt + kAnimatorPrefixLength, name.GetLength() - animatorAt - kAnimatorPrefixLength);
	}
	const int fileStart = path.FindLast('/') + 1;
	SlStringT<char> anims = path.SubString(fileStart, path.FindAfter(fileStart, '.') - fileStart);
	anims += "_anims";
	path = path.SubString(0, fileStart);

	for (int i = 0; streams[i].m_animName != 0; ++i)
	{
		const AnimationControllerStreamInfo& info = streams[i];
		streamName = path;
		streamName += entityName != 0 ? entity : anims;
		streamName += ".mb:";
		streamName += entityName != 0 ? entity : anims;
		streamName += "|se_anim_stream_";
		streamName += animatorName;
		streamName += "|";
		streamName += info.m_animName;
		streamName.SetToLower();
		SeDefinitionNode* definition = SeAnimationManager::ms_pSE_RTTI_SINGLETON->FindDefinition(streamName).Get();
		if (definition == 0)
		{
			SlStringT<char> renderable;
			renderable = path;
			renderable += entityName != 0 ? entity : anims;
			renderable += ".mb:";
			renderable += "se_entity_";
			renderable += animatorName;
			renderable += "|se_animator_";
			renderable += animatorName;
			renderable += "|se_anim_stream_";
			renderable += animatorName;
			renderable += "|";
			renderable += info.m_animName;
			renderable.SetToLower();
			definition = SeAnimationManager::ms_pSE_RTTI_SINGLETON->FindDefinition(renderable).Get();
			if (definition != 0)
			{
				SlDebugPrintf(SlDebugLevel_Error, "--> Anim possibly exported with renderable flag: (%s)?", renderable.AsChar());
			}
		}
		SeInstanceAnimatorNode* const animatorNode = m_pAnimatorNode.Get();
		if (definition != 0)
		{
			// A stream whose joints differ from the animator's skeleton is reported and not used.
			const SeDefinitionAnimatorNode* const animatorDefinition = static_cast<const SeDefinitionAnimatorNode*>(
				animatorNode->GetDefinition().Get());
			const SlSkeleton* const skeleton = animatorDefinition->m_pSkeleton.Get();
			if (skeleton != 0 && skeleton->m_pHeader != 0 && skeleton->m_pHeader->m_jointCount != 0)
			{
				const SlAnimation* const animation = static_cast<const SeDefinitionAnimationStreamNode*>(definition)->m_animation.Get();
				const unsigned short animationJoints = animation->m_pHeader != 0 ? animation->m_pHeader->m_jointCount : 0;
				const unsigned short skeletonJoints = skeleton->m_pHeader != 0 ? skeleton->m_pHeader->m_jointCount : 0;
				if (animationJoints != skeletonJoints)
				{
					SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\AnimationState.cpp", 0xEF);
					SlDebugPrintf(SlDebugLevel_Warning, "The animaiton has a different number of joints to the skeleton suggesting that the skeleton file used to export is wrong, check skeleton attribute in maya/dae file!!");
					SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\AnimationState.cpp", 0xF0);
					const char* const skeletonName = animatorDefinition->GetName();
					const char* const animationName = definition->GetName();
					SlDebugPrintf(SlDebugLevel_Warning, "Animation %s doesnt match skeleton %s", animationName, skeletonName);
					definition = 0;
				}
			}
		}
		if (definition == 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "--> ** Missing Anim ** (%s)?", streamName.AsChar());
			continue;
		}

		AnimationControllerStream* const stream = new (0x10) AnimationControllerStream;
		if (stream == 0)
		{
			SlDebugPrintf(SlDebugLevel_Error, "--> Unable to create AnimationControllerStream for (%s)", info.m_animName);
			continue;
		}
		SePtr<SeInstanceAnimationStreamNode> instance;
		instance = SePtr<SeInstanceAnimationStreamNode>(definition->Instance(0, animatorNode, 1));
		SlStringT<char> tag(entityName);
		tag.AppendChar('|');
		tag += instance->GetTag();
		instance->SetTag(tag.AsChar());
		stream->Create(instance, info);
		m_streamList.push_back(stream);
		++m_numStreams;
	}
	Reset();
}

void AnimationState::OnExit()
{
}

void AnimationState::OnLosePriority()
{
}

void AnimationState::OnRestorePriority()
{
}

void AnimationState::AddAnimStateCallback(AnimStateCallback callback)
{
	m_callbacks.push_back(callback);
}

// The streams belong to the state.
AnimationState::~AnimationState()
{
	for (unsigned int i = 0; i < m_streamList.size(); ++i)
	{
		if (m_streamList[i] != 0)
		{
			delete m_streamList[i];
		}
	}
	::std::vector<AnimationControllerStream*> none;
	none.swap(m_streamList);
	m_pAnimatorNode = static_cast<SeInstanceAnimatorNode*>(0);
	m_pNode = static_cast<SeInstanceTransformNode*>(0);
	m_callbacks.clear();
}

void AnimationState::SetAnimLogicParams(void* params)
{
	m_pParams = static_cast<RacerAnimParams*>(params);
}
