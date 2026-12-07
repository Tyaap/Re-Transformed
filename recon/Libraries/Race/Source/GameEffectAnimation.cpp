#include "GameEffectAnimation.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeAnimation/Common/SeAnimationManager.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include <math.h>
#include <emmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "Libraries/Race/Source/GameManager.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kMaxStreams = 0x20;
}

void GameEffectAnimation::StopAllAnimation()
{
	if (m_pAnimator == 0)
	{
		return;
	}
	for (SeGraphNode* node = m_pAnimator->m_pFirstChild; node != 0; node = node->m_pNextSibling)
	{
		// only the animation stream children
		if (node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0)
		{
			SeInstanceAnimationStreamNode* const stream = static_cast<SeInstanceAnimationStreamNode*>(node);
			stream->Stop();
			stream->m_weight = 0.0f;
		}
	}
}

SeInstanceAnimationStreamNode* GameEffectAnimation::FindAnimationStream(unsigned int uid)
{
	if (m_pAnimator != 0)
	{
		for (SeGraphNode* node = m_pAnimator->m_pFirstChild; node != 0; node = node->m_pNextSibling)
		{
			if (node->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0)
			{
				// an animation stream node is an instance node
				const SeInstanceNode* const stream = static_cast<const SeInstanceNode*>(node);
				const SeDefinitionNode* const definition = stream->GetDefinitionPtr();
				if (definition->m_uid == uid)
				{
					return static_cast<SeInstanceAnimationStreamNode*>(node);
				}
			}
		}
	}
	return 0;
}

void GameEffectAnimation::StopAnimation()
{
	StopAllAnimation();
	if (m_current > -1)
	{
		m_current = -1;
	}
}

// stops what is playing and starts the given stream (no PC copy: in line in PlayAnimation and PlayNextAnimation)
void GameEffectAnimation::PlayAnimationInternal(unsigned int index)
{
	if (static_cast<int>(index) == m_current)
	{
		return;
	}
	StopAnimation();
	SeInstanceAnimationStreamNode* const stream = m_streams[index];
	if (stream != 0)
	{
		stream->OnTrigger();
		m_streams[index]->m_weight = 1.0f;
		m_current = static_cast<int>(index);
	}
}

void GameEffectAnimation::PlayAnimation(unsigned int index, bool queue)
{
	if (queue)
	{
		// something is playing: wait for it
		if (m_current >= 0 && m_queueCount < kMaxStreams)
		{
			m_queue[m_queueCount] = static_cast<int>(index);
			++m_queueCount;
			return;
		}
	}
	else
	{
		m_queueCount = 0;
	}
	PlayAnimationInternal(index);
}

int GameEffectAnimation::PlayNextAnimation()
{
	if (m_queueCount <= 0)
	{
		return -1;
	}
	const int next = m_queue[0];
	PlayAnimationInternal(static_cast<unsigned int>(next));

	for (int i = 0; i < m_queueCount - 1; ++i)
	{
		m_queue[i] = m_queue[i + 1];
	}
	--m_queueCount;
	m_queue[m_queueCount] = -1;
	return next;
}

// Destroy: with a root, every stream stops and is let go, then the root leaves the graph; the
// animator and the root are let go.
void GameEffectAnimation::Destroy()
{
	if (m_pRoot != 0)
	{
		for (int i = 0; i < kMaxStreams; ++i)
		{
			if (m_streams[i] != 0)
			{
				m_streams[i]->Stop();
			}
			m_streams[i] = 0;
		}
		m_pRoot->RemoveFromGraph(1);
	}
	m_pAnimator = 0;
	m_pRoot = 0;
}

void GameEffectAnimation::Start(float time)
{
	GameEffect::Start(time);
	SeNodeBase* const root = m_pRoot;
	if (root != 0)
	{
		root->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	}
}

void GameEffectAnimation::Stop()
{
	GameEffect::Stop();
	SeNodeBase* const root = m_pRoot;
	if (root != 0)
	{
		root->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender);
	}
}

// The effect starts with no model, finishing when its animations run out, and an empty queue.
GameEffectAnimation::GameEffectAnimation()
{
	m_kind = kKind_Animation;
	m_pRoot = 0;
	m_pAnimator = 0;
	m_timeLeft = 0.0f;
	m_options = kOption_EndWithAnimations;
	m_current = -1;
	m_streamCount = 0;
	m_queueCount = 0;
	for (int i = 0; i < kMaxStreams; ++i)
	{
		m_streams[i] = 0;
		m_queue[i] = -1;
	}
}

// returns 1 when the effect has finished and can go back to its pool
int GameEffectAnimation::Update(float deltaTime)
{
	// only while the game clock and the physics are running
	if (m_isActive != 0 &&
		(SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepMode == 0 || SeClockManager::ms_pSE_RTTI_SINGLETON->m_stepRequested == 1) &&
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running != 0)
	{
		// (with nothing playing, index -1 reads the word before the streams: the animator)
		const SePtr<SeInstanceAnimationStreamNode>& stream = m_streams[m_current];
		bool running = true;
		if (stream != 0)
		{
			if (stream->m_reachedEnd != 0)
			{
				running = false;
			}
			if ((stream->m_playing == 0 || !running) && PlayNextAnimation() == -1 && (m_options & kOption_EndWithAnimations) != 0)
			{
				return 1;
			}
		}
		if ((m_options & kOption_Timed) != 0)
		{
			if (m_timeLeft > 0.0f)
			{
				m_timeLeft -= deltaTime;
			}
			else
			{
				return 1;
			}
		}
	}
	return 0;
}

void GameEffectAnimation::SetLocalTransform(const SlSimdMath::SlVector4& position)
{
	SeInstanceTransformNode* const root = m_pRoot;
	if (root == 0)
	{
		return;
	}
	root->SignalDirty();
	root->m_bLocalChanged = 1;
	SlSimdMath::SetW(SlSimdMath::SlVec(position), SlSimdMath::SlVec(SlSimdMath::cOne)).Store(root->m_local.row[3]);

	root->OnUpdateWorldTransform();
}

void GameEffectAnimation::AddAnimation(unsigned int uid, int loop)
{
	if (m_pRoot == 0 || uid == 0)
	{
		return;
	}
	SeDefinitionNode* definition;
	{
		const SePtr<SeDefinitionNode> found = SeAnimationManager::ms_pSE_RTTI_SINGLETON->FindDefinition(uid);
		definition = found.Get();
	}
	if (definition == 0 || m_pAnimator == 0 || m_streamCount >= kMaxStreams)
	{
		return;
	}
	m_streams[m_streamCount] = FindAnimationStream(uid);
	if (m_streams[m_streamCount] == 0)
	{
		const SePtr<SeInstanceNode> made = definition->Instance(0, static_cast<SeInstanceNode*>(m_pAnimator.Get()), 1);
		const SePtr<SeInstanceAnimationStreamNode> stream(static_cast<SeInstanceAnimationStreamNode*>(made.Get()));
		m_streams[m_streamCount] = stream;
	}
	SeInstanceAnimationStreamNode* const stream = m_streams[m_streamCount];
	if (stream != 0)
	{
		stream->OnUpdate();
		m_streams[m_streamCount]->m_playLooped = static_cast<unsigned int>(loop);
		m_streams[m_streamCount]->Stop();
		m_streams[m_streamCount]->m_weight = 0.0f;
		++m_streamCount;
	}
}

SePtr<SeNodeBase > GameEffectAnimation::GetAnimInstanceForStreamID(int index)
{
	if (static_cast<unsigned int>(index) < m_streamCount)
	{
		return SePtr<SeNodeBase >(m_streams[index].Get());
	}
	return SePtr<SeNodeBase >();
}

void GameEffectAnimation::SetParent(SeGraphNode* parent)
{
	SeInstanceTransformNode* const root = m_pRoot;
	if (root == 0 || parent == 0)
	{
		return;
	}
	root->RemoveFromGraph(0);
	const SePtr<SeGraphNode> child(m_pRoot.Get());
	parent->AddChildTail(child);
}

// The animation effect's destructor: the effect is destroyed, then its streams, animator and root go as
// members.
GameEffectAnimation::~GameEffectAnimation()
{
	Destroy();
}

void GameEffectAnimation::Instance(unsigned int uid, SeGraphNode* parent)
{
	SeDefinitionNode* const definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(uid).Get();
	if (definition == 0)
	{
		return;
	}
	m_pRoot = SePtr<SeInstanceTransformNode>(static_cast<SeInstanceTransformNode*>(definition->Instance(0, 0, 1).Get()));
	if (parent != 0)
	{
		parent->AddChildTail(SePtr<SeGraphNode>(m_pRoot.Get()));
	}
	m_pAnimator = SePtr<SeGraphNode>(m_pRoot->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI).Get());
	if (m_pAnimator == 0)
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\GameEffectAnimation.cpp", 0x9F);
		SlDebugPrintf(SlDebugLevel_Error, "GameEffectAnimation::Instance: Couldn't find AnimatorInstance");
	}
}

// The root placed at the position, its first three rows turned by the angles.
void GameEffectAnimation::SetLocalTransform(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& angles)
{
	if (m_pRoot == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	SlMatrix4 turn;
	TemporaryMathHelpers::SetRotationXYZ(angles, turn);
	const SlMat turned = Multiply(SlMat(turn), m_pRoot->m_local);
	const SlVec placed = SetW(SlVec(position), SlVec(cOne));
	SeInstanceTransformNode* const node = m_pRoot;
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlMat(turned.r[0], turned.r[1], turned.r[2], placed).Store(node->m_local);
	m_pRoot->OnUpdateWorldTransform();
}

// 0x00758460 folded on PC with GameEffect::Stop
void GameEffectAnimation::Kill()
{
	m_isActive = false;
}
