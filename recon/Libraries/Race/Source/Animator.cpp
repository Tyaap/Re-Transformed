// Drives a model's animation states: the states it owns (m_states), a stack of up to three
// active states (m_stack, top index m_stateIndex), a queue of up to eight requested states
// (m_queue, sorted by the time they may still wait), the state waiting to be entered with a copy
// of its parameters and a directly played animation stream (m_pStream).
//
// m_allowEmptyStack, m_pendingArg and the queue item's
// field names are descriptive.
#include "AnimStateInfo.h"
#include "AnimationControllerStream.h"
#include "AnimationState.h"
#include "AnimationStateAllStar.h"

#include "AnimationStateCollision.h"
#include "AnimationStateDrive.h"
#include "AnimationStateExplosion.h"

#include "AnimationStateOvertake.h"
#include "AnimationStatePreRace.h"
#include "AnimationStateRaceEnd.h"
#include "AnimationStateRaceEndApplause.h"
#include "AnimationStateRaceEndLose.h"
#include "AnimationStateReverse.h"
#include "AnimationStateSelectReactionFromPool.h"
#include "AnimationStateSelector.h"
#include "AnimationStateSpinOut.h"
#include "AnimationStateSquash.h"
#include "AnimationStateStartLine.h"
#include "AnimationStateStatusEffect.h"
#include "AnimationStateSuperSonic.h"
#include "AnimationStateTransform.h"
#include "AnimationStateTwoWheels.h"
#include "Animator.h"
#include "RacerAnimParams.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "GenHashTableAnimationHashes.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <string.h>
#include <vector>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kMaxQueued = 8;
}

// The hash of the state on top of the stack, or ::HASH_AnimStateIdle with an empty stack.
// (decomp/ lists this function in RacerTransformService.cpp as IsTransformComplete.)
unsigned int Animator::GetTopQueuedStateHash()
{
	const int top = m_stateIndex;
	if (top < 0)
	{
		return HASH_AnimStateIdle;
	}
	return m_stack[top]->m_hash;
}

void RacerAnimParams::Reset()
{
	m_previousRequest = 0;
	m_previousFlags = 0;
	m_previous.m_steer = 0.0f;
	m_previous.m_throttle = 0.0f;
	m_previous.m_driveMode = ::eDriveMode_Car;
	m_previous.m_brake = 0.0f;
	m_previous.m_vehicleType = ::eVehicleType_Car;
	m_previous.m_driftTime = 0.0f;
	m_previous.m_previousVehicle = 0;
	m_previous.m_driftDirection = 0.0f;
	m_previous.m_nextVehicle = 0;
	m_previous.m_speed = 0.0f;
	m_previous.m_racerIndex = 0;
	m_previous.m_spinType = 0;
	m_previous.m_spinDirection = 0;
	m_request.m_all = 0;
	m_flags = 0;
	m_current.m_steer = 0.0f;
	m_current.m_throttle = 0.0f;
	m_current.m_driveMode = ::eDriveMode_Car;
	m_current.m_brake = 0.0f;
	m_current.m_vehicleType = ::eVehicleType_Car;
	m_current.m_driftTime = 0.0f;
	m_current.m_previousVehicle = 0;
	m_current.m_driftDirection = 0.0f;
	m_current.m_nextVehicle = 0;
	m_current.m_speed = 0.0f;
	m_current.m_racerIndex = 0;
	m_current.m_spinType = 0;
	m_current.m_spinDirection = 0;
	m_pRacer = 0;
}

void Animator::ReSortAnimQueue()
{
	// one bubble pass: earlier queue times first
	for (int i = 0; i < m_queueCount - 1; ++i)
	{
		if (m_queue[i].m_time > m_queue[i + 1].m_time)
		{
			const AnimStateQueueItem swapped = m_queue[i + 1];
			m_queue[i + 1] = m_queue[i];
			m_queue[i] = swapped;
		}
	}
}

// A state already queued gets the new time and the current parameters (when set); otherwise the
// queue moves down one (the eighth item falls off) and the state goes first. Either way the queue
// is re-sorted.
void Animator::AddToStateQueue(::AnimationState* state, float time)
{
	int found = -1;
	for (int i = 0; i < m_queueCount; ++i)
	{
		if (m_queue[i].m_state == state)
		{
			found = i;
			break;
		}
	}
	if (found >= 0)
	{
		AnimStateQueueItem& item = m_queue[found];
		item.m_time = time;
		item.m_state = state;
		if (m_pParams != 0)
		{
			item.m_params = *m_pParams;
		}
	}
	else
	{
		for (int i = kMaxQueued - 1; i > 0; --i)
		{
			memmove(&m_queue[i], &m_queue[i - 1], sizeof(AnimStateQueueItem));
		}
		m_queue[0].m_time = time;
		m_queue[0].m_state = state;
		if (m_pParams != 0)
		{
			m_queue[0].m_params = *m_pParams;
		}
		if (m_queueCount < kMaxQueued)
		{
			++m_queueCount;
		}
	}
	ReSortAnimQueue();
}

// Leaving the top stacked state calls its exit and resumes the state under it.
void Animator::StackTopExitState()
{
	if (m_stateIndex < 0)
	{
		return;
	}
	m_stack[m_stateIndex]->OnExit();
	// the state is popped always when m_allowEmptyStack is set, otherwise only while a state stays
	// below (the original build has the same two branches)
	if (m_allowEmptyStack != 0)
	{
		--m_stateIndex;
		if (m_stateIndex >= 0)
		{
			m_stack[m_stateIndex]->OnRestorePriority();
		}
	}
	else if (m_stateIndex > 0)
	{
		--m_stateIndex;
		if (m_stateIndex >= 0)
		{
			m_stack[m_stateIndex]->OnRestorePriority();
		}
	}
}

void Animator::StopAnimation(AnimationControllerStream* stream)
{
	if (stream != 0 && stream == m_pStream)
	{
		stream->StopTrigger();
		m_pStream = 0;
		if (m_stateIndex >= 0)
		{
			m_stack[m_stateIndex]->OnRestorePriority();
		}
	}
}

// The animation request parameters a racer's animation service fills and its animators copy
// (0x98 bytes; the request words of the last and the current frame and the values that go with
// them). The constructor clears its words in this order, then Reset clears them all again.
RacerAnimParams::RacerAnimParams()
{
	m_previous.m_steer = 0.0f;
	m_previous.m_driveMode = ::eDriveMode_Car;
	m_previous.m_throttle = 0.0f;
	m_previous.m_vehicleType = ::eVehicleType_Car;
	m_previous.m_brake = 0.0f;
	m_previous.m_previousVehicle = 0;
	m_previous.m_driftTime = 0.0f;
	m_previous.m_nextVehicle = 0;
	m_previous.m_driftDirection = 0.0f;
	m_previous.m_racerIndex = 0;
	m_previous.m_speed = 0.0f;
	m_previous.m_spinType = 0;
	m_previous.m_spinDirection = 0;
	m_current.m_steer = 0.0f;
	m_current.m_throttle = 0.0f;
	m_current.m_driveMode = ::eDriveMode_Car;
	m_current.m_brake = 0.0f;
	m_current.m_vehicleType = ::eVehicleType_Car;
	m_current.m_driftTime = 0.0f;
	m_current.m_previousVehicle = 0;
	m_current.m_driftDirection = 0.0f;
	m_current.m_nextVehicle = 0;
	m_current.m_speed = 0.0f;
	m_current.m_racerIndex = 0;
	m_current.m_spinType = 0;
	m_current.m_spinDirection = 0;
	Reset();
}

AnimStateQueueItem::AnimStateQueueItem()
	: m_state(0),
	m_time(0.0f)
{
}

// Callbacks are added to (removed from) every state.
void Animator::AddAnimationCallback(void (*callback)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int))
{
	for (int i = 0; i < static_cast<int>(m_states.size()); ++i)
	{
		m_states[i]->AddAnimStateCallback(callback);
	}
}

void Animator::RemoveAnimationCallback(void (*callback)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int))
{
	for (unsigned int i = 0; static_cast<int>(i) < static_cast<int>(m_states.size()); ++i)
	{
		m_states[i]->RemoveAnimStateCallback(callback);
	}
}

void Animator::Reset()
{
	for (unsigned int i = 0; i < m_states.size(); ++i)
	{
		m_states[i]->Reset();
	}
	m_requestPending = 0;
}

// The animation parameters go to every state.
void Animator::SetAnimParams(void* params)
{
	m_pParams = static_cast<RacerAnimParams*>(params);
	const unsigned int count = m_states.size();
	for (unsigned int i = 0; i < count; ++i)
	{
		m_states[i]->SetAnimLogicParams(params);
	}
}

void Animator::SetEnabled(unsigned int enabled)
{
	if (m_animatorNode.Get() == 0)
	{
		return;
	}
	m_enabled = enabled;
	if (enabled != 0)
	{
		return;
	}

	// stop every stream of every state
	for (unsigned int i = 0; i < m_states.size(); ++i)
	{
		for (int stream = 0; stream < m_states[i]->m_numStreams; ++stream)
		{
			AnimationControllerStream* const controller = m_states[i]->m_streamList[stream];
			if (controller != 0)
			{
				controller->StopTrigger();
			}
		}
	}
}

void Animator::EnterState(::AnimationState* state, void* params)
{
	if (state == 0 || (m_stateIndex >= 0 && state == m_stack[m_stateIndex]))
	{
		return;
	}

	StopAnimation(m_pStream);
	if (m_stateIndex >= 0)
	{
		m_stack[m_stateIndex]->OnLosePriority();
	}

	// entered on the next update
	m_pPendingState = state;
	m_pendingArg = 0.0f;
	if (params != 0)
	{
		m_pendingParams = *static_cast<const RacerAnimParams*>(params);
	}
	m_requestPending = 1;
}

::AnimationState* Animator::GetAnimationState(GenHashTable_AnimationHashes hash)
{
	for (unsigned int i = 0; i < m_states.size(); ++i)
	{
		const ::AnimationState* const state = m_states[i];
		if (state->m_hash == hash && state->m_numStreams > 0)
		{
			return m_states[i];
		}
	}
	return 0;
}

// a stream looked up by its animation name over every state
AnimationControllerStream* Animator::FindAnimation(const char* name)
{
	for (unsigned int i = 0; i < m_states.size(); ++i)
	{
		const ::AnimationState* const state = m_states[i];
		const int count = state->m_numStreams;
		const std::vector<AnimationControllerStream*>& streams = state->m_streamList;
		for (int j = 0; j < count; ++j)
		{
			if (strcmp(streams[j]->m_animName, name) == 0)
			{
				return streams[j];
			}
		}
	}
	return 0;
}

// the stream played directly, over the top state (no PC copy: in line in PlayAnimation)
void Animator::TriggerAnimation(AnimationControllerStream* stream, float blendTime, bool loop)
{
	if (m_stateIndex >= 0)
	{
		m_stack[m_stateIndex]->OnLosePriority();
	}
	StopAnimation(m_pStream);
	m_pStream = stream;
	stream->Trigger(blendTime, loop);
}

AnimationControllerStream* Animator::PlayAnimation(unsigned int streamHash, float blendTime, bool loop)
{
	const unsigned int numStates = m_states.size();
	for (unsigned int i = 0; i < numStates; ++i)
	{
		const ::AnimationState* const state = m_states[i];
		const std::vector<AnimationControllerStream*>& streams = state->m_streamList;
		for (int index = 0; index < state->m_numStreams; ++index)
		{
			AnimationControllerStream* const stream = streams[index];
			if (stream->m_nameHash == streamHash)
			{
				TriggerAnimation(stream, blendTime, loop);
				return stream;
			}
		}
	}
	return 0;
}

// Enters the first queued state when the stack is free (an active top state that may be
// interrupted is asked to exit first, unless it is already interrupted or counted out), then runs
// down the queue times, dropping items whose time has run out.
void Animator::UpdateAnimQueue(float dt)
{
	if (m_queueCount < 1)
	{
		return;
	}
	const int top = m_stateIndex;
	const bool busy = top >= 0 && (m_stack[top]->m_10 != 0 || m_stack[top]->m_interrupted);
	bool enter;
	if (top < 1)
	{
		enter = true;
	}
	else
	{
		enter = busy;
	}
	if (enter && busy)
	{
		::AnimationState* const current = m_stack[top];
		if (!current->m_interrupted && current->m_10 != 1)
		{
			current->m_exitRequested = true;
			enter = false;
		}
		else
		{
			StackTopExitState();
		}
	}
	if (enter)
	{
		EnterState(m_queue[0].m_state, &m_queue[0].m_params);
		memmove(&m_queue[0], &m_queue[1], (kMaxQueued - 1) * sizeof(AnimStateQueueItem));
		--m_queueCount;
	}
	int i = 0;
	while (i < m_queueCount)
	{
		if (m_queue[i].m_time >= 0.0f)
		{
			m_queue[i].m_time = m_queue[i].m_time - dt;
		}
		if (!(m_queue[i].m_time >= 0.0f))
		{
			for (int j = i; j < m_queueCount - 1; ++j)
			{
				m_queue[j] = m_queue[j + 1];
			}
			--m_queueCount;
		}
		else
		{
			++i;
		}
	}
}

void Animator::RequestAnimState(GenHashTable_AnimationHashes hash, bool immediate, bool interrupt)
{
	::AnimationState* const state = GetAnimationState(hash);
	if (state == 0)
	{
		return;
	}
	const float queueTime = state->GetQueueTime();
	if (!(queueTime >= 0.0f))
	{
		return;
	}

	if (immediate == true)
	{
		m_queueCount = 0;
		m_stateIndex = -1;
		AddToStateQueue(state, queueTime);
		UpdateAnimQueue(0.0f);
		return;
	}

	const int top = m_stateIndex;
	if (top < 0 || state != m_stack[top])
	{
		if (top < 2)
		{
			// a higher priority request may cut the running state short
			if (top > 0 && interrupt == true && m_stack[top]->m_priority < state->m_priority)
			{
				m_stack[top]->m_interrupted = true;
			}
			AddToStateQueue(state, queueTime);
		}
	}
	else if (m_stack[top]->SelectNewAnimByPriority())
	{
		// already the top state: restart it with a new animation
		m_stack[m_stateIndex]->OnEnter();
	}
}

void Animator::Update(float deltaTime)
{
	if (m_enabled == 0)
	{
		return;
	}

	m_entering = 0;
	AnimationControllerStream* const played = m_pStream;
	if (played != 0 && (played->m_pStreamNode.Get() == 0 || played->m_pStreamNode->m_playing == 0))
	{
		StopAnimation(m_pStream);
	}

	if (m_stateIndex >= 0)
	{
		for (int i = 0; i < m_stateIndex; ++i)
		{
			m_stack[i]->UpdateAnimWeights(deltaTime);
		}
		if (!m_stack[m_stateIndex]->UpdateAnimWeights(deltaTime))
		{
			StackTopExitState();
		}
	}

	if (m_requestPending != 1)
	{
		UpdateAnimQueue(deltaTime);
		if (m_requestPending != 1)
		{
			return;
		}
	}
	if (m_stateIndex >= 0 && !m_stack[m_stateIndex]->UpdateExitState(deltaTime))
	{
		return;
	}

	// enter the pending state
	::AnimationState* const pending = m_pPendingState;
	if (pending != 0)
	{
		pending->SetAnimLogicParams(&m_pendingParams);
		if (m_pPendingState->OnEnter() == 0)
		{
			const int top = m_stateIndex;
			if (top >= 0 && m_stack[top] != 0)
			{
				m_stack[top]->OnRestorePriority();
			}
		}
		else
		{
			++m_stateIndex;
			m_stack[m_stateIndex] = m_pPendingState;
		}
		m_pPendingState->SetAnimLogicParams(m_pParams);
		m_pendingArg = 0.0f;
		m_pPendingState = 0;
		m_entering = 1;
	}
	m_requestPending = 0;
}

// Construction: no waiting state, default parameters, no animator node, no states, enabled,
// nothing played directly, an empty state stack and queue (each item: no state, time 0, default
// parameters) and the blend distances (800, 750). Destroying deletes the states, frees their
// storage and drops the animator node.
Animator::Animator()
	: m_requestPending(0),
	m_pPendingState(0),
	m_pendingArg(0.0f),
	m_pVehicleAnimator(0),
	m_pStream(0),
	m_entering(0),
	m_enabled(1),
	m_allowEmptyStack(0),
	m_stateIndex(-1),
	m_queueCount(0),
	m_unknown5F8(800.0f),
	m_unknown5FC(750.0f)
{
	m_stack[0] = 0;
	m_stack[1] = 0;
	m_stack[2] = 0;
	m_states.clear();
}

// The animator node is the node itself or its first animator descendant; with one, the states are
// rebuilt from the info: each definition with streams (the list ends at HASH_AnimStateUnknown)
// makes a state of the class its hash names, created on the node with the definition's priority
// (the second one for a high priority animator), the animator definition's name as the file name
// and the info's file prefix as the entity.

void Animator::Create(SeInstanceTransformNode* node, ::sAnimStateInfo* info, void* params, ::eAnimatorPriorityLevel priority,
	unsigned int allowEmptyStack)
{
	if (node == 0 || info == 0)
	{
		return;
	}
	if (node->DerivesFrom(SeInstanceAnimatorNode::m_SE_RTTI))
	{
		m_animatorNode = static_cast<SeInstanceAnimatorNode*>(node);
	}
	else
	{
		m_animatorNode = SePtr<SeInstanceAnimatorNode>(node->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI));
	}
	SeInstanceAnimatorNode* const animatorNode = m_animatorNode.Get();
	if (animatorNode == 0)
	{
		return;
	}
	AnimStateDef* const defs = info->m_pStates;
	m_allowEmptyStack = allowEmptyStack;
	m_pParams = static_cast<RacerAnimParams*>(params);
	const SeDefinitionNode* const definition = (animatorNode->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0 ? animatorNode->m_pDefinition.Get() : 0;
	const SlStringT<char> name(definition->GetName());
	m_states.clear();
	for (int i = 0; defs[i].m_hash != HASH_AnimStateUnknown; ++i)
	{
		const AnimStateDef& def = defs[i];
		if (def.m_pStreams == 0)
		{
			continue;
		}
		::AnimationState* state;
		switch (static_cast<int>(def.m_hash))  // the hash is an enum: signed compares
		{
		case HASH_AnimStateDizzy: state = new AnimationStateStatusEffect(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateDizzy"); break;
		case HASH_AnimStateSleepy: state = new AnimationStateStatusEffect(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateSleepy"); break;
		case HASH_AnimStateBoost: state = new ::AnimationStateSelector(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateBoost", 0); break;
		case HASH_AnimStateGo: state = new ::AnimationStateSelector(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateGo", 0); break;
		case HASH_AnimStatePreRace: state = new AnimationStatePreRace(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStatePreRace"); break;
		case HASH_AnimStateRaceEnd: state = new ::AnimationStateRaceEnd(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateRaceEnd"); break;
		case HASH_AnimStateAllStarAttack: state = new AnimationStateAllStarAttack(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateAllStarAttack"); break;
		case HASH_AnimStateIdle: state = new ::AnimationState(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateIdle"); break;
		case HASH_AnimStateTransform: state = new AnimationStateTransform(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateTransform"); break;
		case HASH_AnimStateDancing: state = new AnimationStateStatusEffect(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateDancing"); break;
		case HASH_AnimStateOvertakeReaction: state = new AnimationStateOvertake(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateOvertakeReaction"); break;
		case HASH_AnimStateDriving: state = new AnimationStateDrive(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateDriving"); break;
		case HASH_AnimStateTwoWheels: state = new AnimationStateTwoWheels(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateTwoWheels"); break;
		case HASH_AnimStateAllStar: state = new AnimationStateAllStar(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateAllStar"); break;
		case HASH_AnimStateReaction: state = new AnimationStateSelectReactionFromPool(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateReaction"); break;
		case HASH_AnimStateStartLine: state = new AnimationStateStartLine(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateStartLine"); break;
		case HASH_AnimStateRaceEndLose: state = new AnimationStateRaceEndLose(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateRaceEndLose"); break;
		case HASH_AnimStateSquash: state = new AnimationStateSquash(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateSquash"); break;
		case HASH_AnimStateRaceEndApplause: state = new AnimationStateRaceEndApplause(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateRaceEndApplause"); break;
		case HASH_AnimStateCollision: state = new AnimationStateCollision(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateCollision"); break;
		case HASH_AnimStateElectrocuted: state = new AnimationStateStatusEffect(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateElectrocuted"); break;
		case HASH_AnimStateUnknown: state = new ::AnimationState(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateUnknown"); break;
		case HASH_AnimStateReverse: state = new AnimationStateReverse(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateReverse"); break;
		case HASH_AnimStateSuperSonic: state = new AnimationStateSuperSonic(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateSuperSonic"); break;
		case HASH_AnimStateExplosion: state = new AnimationStateExplosion(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateExplosion"); break;
		case HASH_AnimStateLanding: state = new ::AnimationStateSelector(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateLanding", 0); break;
		case HASH_AnimStateFidget: state = new AnimationStateFidget(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateFidget"); break;
		case HASH_AnimStateSpinOut: state = new AnimationStateSpinOut(static_cast<GenHashTable_AnimationHashes>(def.m_hash), "HASH_AnimStateSpinOut"); break;
		default: continue;
		}
		if (state == 0)
		{
			continue;
		}
		state->Create(this, node, def.m_pStreams, params, priority != 0 ? def.m_unknownB : def.m_unknownA, name.AsChar(), info->m_pFilePrefix);
		m_states.push_back(state);
	}
}

void Animator::Destroy()
{
	for (unsigned int i = 0; i < m_states.size(); ++i)
	{
		if (m_states[i] != 0)
		{
			delete m_states[i];
		}
	}
	// the storage goes with an empty vector swapped in
	std::vector< ::AnimationState*> empty;
	empty.swap(m_states);
	SeNodeRelease::Release(m_animatorNode);
}

Animator::~Animator()
{
	Destroy();
}

// The states without a constructor of their own: the base constructed, then their vtable.
inline AnimationStateAllStarAttack::AnimationStateAllStarAttack(GenHashTable_AnimationHashes hash, char* name)
	: ::AnimationStateSelector(hash, name, kSelectMode_SelectAnimToPlay)
{
}

inline AnimationStateReverse::AnimationStateReverse(GenHashTable_AnimationHashes hash, char* name)
	: AnimationStateStatusEffect(hash, name)
{
}

inline AnimationStateFidget::AnimationStateFidget(GenHashTable_AnimationHashes hash, char* name)
	: ::AnimationStateSelector(hash, name, kSelectMode_Random)
{
}
