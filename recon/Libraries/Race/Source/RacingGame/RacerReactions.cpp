#include "Libraries/Race/Source/Animator.h"
#include "Libraries/Race/Source/Driver.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/RacerReactions.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "RacePosition.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SmsMsgParam.h"
#include <string.h>
#include <math.h>
#include "SeRender/Common/SeCamera.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/GameManager.h"
#include <float.h>

#include "SlCore/Common/SlCore.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;

// Queues and plays the driver's reaction animations (looking back, celebrating, taunting ...).
// Up to eight pending reactions (0x10 bytes each): the reaction's definition, a word, flags (1 ready, 2 "has a delay phase") and a timer.
// The service flags (1 the driver's animator is free), the racer, and the parameter and state hash of the reaction to play next
// are kept on the service.
// PlayNextReaction always drops the first entry of the queue, as the code does.

namespace
{
	const unsigned int kMaxReactions = 8;

	// Guessed: kType_Overtake / kType_None (the types past the plain reaction animations)
	enum
	{
		kType_Overtake = 0x18,
		kType_Taunt = 0x19,
		kType_None = 0x1A
	};
}

void RacerReactionService::SetServiceObject(void* racer)
{
	m_pRacer = static_cast<Racer*>(racer);
}

bool RacerReactionService::PlayNextReaction()
{
	if (m_pRacer->m_isAlternateVersion != 0)
	{
		return 0;
	}

	const unsigned int count = m_count;
	unsigned int index = 0;
	for (; index < count; ++index)
	{
		if ((m_stack[index].m_flags & 1) != 0)
		{
			break;
		}
	}
	if (index >= count)
	{
		return 0;
	}

	const RacerPendingReaction reaction = m_stack[index];
	m_nextParam = 0;
	switch (reaction.m_pDefinition->m_type)
	{
	case kType_Overtake:
		m_nextState = HASH_AnimStateOvertakeReaction;
		m_nextParam = reaction.m_pDefinition->m_parameter;
		break;
	case kType_Taunt:
		m_nextState = HASH_AnimStateFidget;
		break;
	case kType_None:
		break;
	default:
		m_nextState = HASH_AnimStateReaction;
		m_nextParam = reaction.m_pDefinition->m_type;
		break;
	}
	memmove(m_stack, m_stack + 1, (kMaxReactions - 1) * sizeof(RacerPendingReaction));
	--m_count;
	return 1;
}

void RacerReactionService::CalcCanDoReaction()
{
	const Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		const int index = racer->m_index;
		if (RaceHandler::m_ppDrivers != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace)
		{
			Driver* const driver = RaceHandler::m_ppDrivers[index];
			if (driver != 0 && driver->GetMyAnimator() != 0 && driver->GetMyAnimator()->m_stateIndex > 0)
			{
				// the animator still has something queued
				m_flags &= 0xFFFFFFFE;
				return;
			}
		}
	}
	m_flags |= 1;
}

void RacerReactionService::UpdateReactionStack(float deltaTime)
{
	unsigned int index = 0;
	while (index < m_count)
	{
		RacerPendingReaction& reaction = m_stack[index];
		reaction.m_timer -= deltaTime;
		if (reaction.m_timer <= 0.0f)
		{
			if ((reaction.m_flags >> 1) & 1)
			{
				// the delay is over: ready to play, for the time its definition gives
				reaction.m_flags |= 1;
				reaction.m_timer = reaction.m_pDefinition->m_playTime;
			}
			else
			{
				// timed out: remove it
				if (index != kMaxReactions - 1)
				{
					memmove(&m_stack[index], &m_stack[index + 1], (kMaxReactions - 1 - index) * sizeof(RacerPendingReaction));
				}
				--m_count;
			}
		}
		else
		{
			++index;
		}
	}
}

// The reaction definitions (their table and count, 0x18 bytes each): the animation hash, the type (0x19 the taunt, whose chance
// is the service's), a parameter, the priority, the play time and the chance. A request is dropped by chance (unless forced)
// and when the queue is full of more important reactions; a reaction of the same type and priority already queued counts as
// queued; otherwise it is inserted before the first of no higher priority, ready (flag 1) or, with a delay, waiting (flag 2)
// for that long.
// Reset clears the queue and the head tracking targets, picks a 1 to 3 s random time, forgets the last place and starts the
// taunt timer and chance (3 s, 0.65).
// MonitorReactionTriggers (after the first second of the race): when the racer gained a place on a racer within 8 m, it reacts
// to having passed it on the left or right (by the side of the plane through the racer along its body's axis) and both get the
// overtake scoring messages; every 3 s it may taunt, the chance halving when it does and growing by half when it does not (at
// least 0.01).

int g_NumReactionDefinitions = 30;                                        // 0x00B8E544
ReactionDefinition g_ReactionDefinitions[30] = {
	{ HASH_React_FailedStunt, 0, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_SuccessfulStunt_Lvl_2, 1, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_SuccessfulStunt_Lvl_3, 2, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_HitByWeapon, 3, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_Respot, 4, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_CleanLap, 5, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_NewLapAndLast, 6, 0, 1.0f, 4.0f, 1.0f },
	{ HASH_React_Finish1st, 7, 0, 1.0f, 4.0f, 1.0f },
	{ HASH_React_FinishLast, 8, 0, 1.0f, 4.0f, 1.0f },
	{ HASH_React_Finish2ndOr3rd, 9, 0, 1.0f, 4.0f, 1.0f },
	{ HASH_React_FinishLower, 10, 0, 1.0f, 4.0f, 1.0f },
	{ HASH_React_Jump_Lvl_3, 11, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_Collision, 12, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_TechnicalBlock, 13, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_WeaponCaught, 14, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_TechnicalEvade, 15, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_Gain1stPlace, 16, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_AggressiveRevenge, 17, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_Aggressive5InaRow, 18, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_WeaponHitAnotherPlayer, 19, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_WeaponHitMe, 20, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_OwnWeaponHitMe, 21, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_React_GenericScoringMove, 22, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_Reaction_OvertakeLeft, kType_Overtake, 924004796, 0.35f, 0.5f, 0.45f },
	{ HASH_Reaction_OvertakeRight, kType_Overtake, 1159757443, 0.35f, 0.5f, 0.45f },
	{ HASH_Reaction_Fidget, kType_Taunt, 0, 0.25f, 0.25f, 0.25f },
	{ HASH_Reaction_Sad, 12, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_Reaction_HappyBig, 22, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_Reaction_Happy, 22, 0, 0.8f, 2.5f, 1.0f },
	{ HASH_Reaction_GetReadyCheer, 23, 0, 1.0f, 2.5f, 1.0f }
};                          // 0x00B8E668

void RacerReactionService::Reset()
{
	m_unknownD0 = 0.0f;
	m_unknownC8 = 0;
	m_count = 0;
	const float random = RandDraw.genrand_f32();
	m_flags &= 0xFFFFFFF2;
	m_lastPlace = -1;
	m_unknown1C = 0;
	m_unknownB4 = 0x40;
	m_randomTime = random + random + 1.0f;
	m_headTrackTimer = 0.0f;
	m_headTrackHold = 4.0f;
	m_headTarget = static_cast<SeInstanceTransformNode*>(0);
	m_lastHeadTarget = static_cast<SeInstanceTransformNode*>(0);
	m_tauntTimer = 3.0f;
	m_unknownD4 = 0;
	m_unknownBC = 0;
	m_tauntChance = 0.65f;
	m_nextState = HASH_AnimStateUnknown;
}

bool RacerReactionService::RequestReaction(GenHashTable_AnimationHashes animation, Racer* other, float delay, unsigned int force)
{
	const ReactionDefinition* definition = 0;
	for (int i = 0; i < g_NumReactionDefinitions; ++i)
	{
		if (g_ReactionDefinitions[i].m_hash == animation)
		{
			definition = &g_ReactionDefinitions[i];
			break;
		}
	}
	if (definition == 0)
	{
		return 0;
	}
	float chance = definition->m_chance;
	if (definition->m_type == kType_Taunt)
	{
		chance = m_tauntChance;
	}
	const float roll = RandDraw.genrand_f32(0.0f, 1.0f);
	if (!(roll < chance) && force == 0)
	{
		return 0;
	}
	const unsigned int count = m_count;
	unsigned int slot = 0;
	if (count != 0)
	{
		for (; slot < count; ++slot)
		{
			if (!(definition->m_priority < m_stack[slot].m_pDefinition->m_priority))
			{
				break;
			}
		}
		if (slot >= kMaxReactions)
		{
			return 0;
		}
	}
	unsigned int found = 0xFFFF;
	if (slot < count && definition->m_priority == m_stack[slot].m_pDefinition->m_priority)
	{
		for (unsigned int i = slot; i < m_count; ++i)
		{
			if (found != 0xFFFF)
			{
				break;
			}
			if (definition->m_priority == m_stack[i].m_pDefinition->m_priority &&
				definition->m_type == m_stack[i].m_pDefinition->m_type)
			{
				found = i;
			}
		}
		if (found != 0xFFFF)
		{
			// The empty function called here (a failed check) is left out; its name is unknown.
			return 1;
		}
	}
	if (slot != kMaxReactions - 1)
	{
		memmove(&m_stack[slot + 1], &m_stack[slot], (kMaxReactions - 1 - slot) * sizeof(RacerPendingReaction));
	}
	RacerPendingReaction& entry = m_stack[slot];
	entry.m_pOther = other;
	entry.m_pDefinition = definition;
	entry.m_timer = definition->m_playTime;
	entry.m_flags = 1;
	if (delay > 0.0f)
	{
		entry.m_timer = delay;
		entry.m_flags = (entry.m_flags & 0xFFFFFFFE) | 2;
	}
	++m_count;
	return 1;
}

void RacerReactionService::MonitorReactionTriggers(float dt)
{
	if (!(RaceHandler::m_RaceTime.m_fTime > 1.0f))
	{
		return;
	}
	Racer* const self = m_pRacer;
	const int place = self->m_pRacerStats->m_position;
	const int last = m_lastPlace;
	if (last >= 0 && last < RaceHandler::m_iNumActiveRacers && &RaceHandler::m_pRacePositions[last] != 0 && place < last)
	{
		Racer* const passed = RaceHandler::GetCar(RaceHandler::m_pRacePositions[last].m_racer);
		if (passed != 0)
		{
			const SlSimdMath::SlVector4 here = SlSimdMath::SlVec(self->GetPhysPosition());
			const SlSimdMath::SlVector4 there = SlSimdMath::SlVec(passed->GetPhysPosition());
			const SlSimdMath::SlVec offset = SlSimdMath::SlVec(there) - SlSimdMath::SlVec(here);
			const float distance =
				(SlSimdMath::LengthSq3(offset) * SlSimdMath::SplatX(SlSimdMath::InvLength(SlSimdMath::LengthSq3(offset)))).X();
			if (distance < 8.0f)
			{
				SeCameraPlane plane;
				plane.Set(m_pRacer->GetPhysicsBody()->m_worldTransform.row[0], here);
				const GenHashTable_AnimationHashes reaction = plane.DistanceTo(there) < 0.0f ? HASH_Reaction_OvertakeLeft : HASH_Reaction_OvertakeRight;
				RequestReaction(reaction, passed, 0.0f, 0);
			}
			if (passed != m_pRacer)
			{
				SMS::MsgParam param;
				param.m_pRacer = passed;
				m_pRacer->HandleScoringMessage(HASH_Score_Overtake, &param, 1);
				param.m_pRacer = m_pRacer;
				passed->HandleScoringMessage(HASH_Score_Overtaken, &param, 1);
			}
		}
	}
	const float timer = m_tauntTimer - dt;
	m_lastPlace = place;
	m_tauntTimer = timer;
	if (timer < 0.0f)
	{
		const GenHashTable_AnimationHashes taunt = HASH_Reaction_Fidget;
		if (RequestReaction(taunt, 0, 0.0f, 0))
		{
			m_tauntChance = m_tauntChance * 0.5f;
		}
		else
		{
			m_tauntChance = m_tauntChance * 1.5f;
		}
		if (m_tauntChance < 0.01f)
		{
			m_tauntChance = 0.01f;
		}
		m_tauntTimer = 3.0f;
	}
}

// The reaction service's destructor: its two nodes are let go by themselves (the eight reactions need nothing).

RacerPendingReaction::RacerPendingReaction()
{
}

RacerPendingReaction::~RacerPendingReaction()
{
}

RacerReactionService::~RacerReactionService()
{
}

RacerReactionService::RacerReactionService()
{
	m_flags = 0;
	RacerReactionService::Reset();
	m_flags |= 2;
}

void RacerReactionService::InitialiseService()
{
	Reset();
}

// The nearest other racer's car the driver's head can see, not the given one: the search range is the
// first caller's for good. (The last parameter is not used.)

SeInstanceTransformNode* RacerReactionService::FindHeadTrackTarget(SePtr<SeInstanceTransformNode > current, float rangeSq, float)
{
	Racer* const self = m_pRacer;
	const int index = self->m_index;
	if (RaceHandler::m_ppDrivers == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace)
	{
		return 0;
	}
	Driver* const driver = RaceHandler::m_ppDrivers[index];
	if (driver == 0 || self == 0)
	{
		return 0;
	}
	SeInstanceTransformNode* const own = self->GetEntity(::eVehicleType_Current);
	if (own == 0)
	{
		return 0;
	}
	const SlSimdMath::SlVector4 here = SlSimdMath::SlVec(own->m_world.row[3]);
	static const float maxRacerDistanceSq = rangeSq;
	HeadTrackingProcNode* const head = driver->GetHeadTrackingProcNode();
	float bestSq = FLT_MAX;
	SeInstanceTransformNode* best = 0;
	const unsigned int numRacers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		Racer* const racer = RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 && static_cast<int>(i) < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[i] : 0;
		if (racer == 0)
		{
			continue;
		}
		SeInstanceTransformNode* const entity = racer->GetEntity(::eVehicleType_Current);
		if (entity == 0 || entity == own || entity == current.Get())
		{
			continue;
		}
		const SlSimdMath::SlVector4 there = SlSimdMath::SlVec(entity->m_world.row[3]);
		const float distSq = SlSimdMath::LengthSq3(SlSimdMath::SlVec(there) - SlSimdMath::SlVec(here)).X();
		if (distSq < maxRacerDistanceSq && head->IsTargetInView(there) && distSq < bestSq)
		{
			bestSq = distSq;
			best = entity;
		}
	}
	return best;
}

// Every so often the head looks for a racer to follow; it follows it while in view, or else while drifting looks
// where the car is going. A busy animator stops the head tracking.
void RacerReactionService::UpdateHeadTracking(float dt)
{
	const int index = m_pRacer->m_index;
	if (RaceHandler::m_ppDrivers == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	Driver* const driver = RaceHandler::m_ppDrivers[index];
	if (driver == 0)
	{
		return;
	}
	HeadTrackingProcNode* const head = driver->GetHeadTrackingProcNode();
	if (head->IsCapable() == 0 || driver->GetMyAnimator() == 0)
	{
		return;
	}
	const float timer = m_headTrackTimer - dt;
	m_headTrackTimer = timer;
	if (timer < 0.0f)
	{
		m_headTrackTimer = 0.0f;
	}
	if (driver->GetMyAnimator()->m_stateIndex >= 1)
	{
		head->SetActive(false);
		return;
	}
	if (m_headTrackTimer == 0.0f)
	{
		SePtr<SeInstanceTransformNode > found;
		found = FindHeadTrackTarget(m_headTarget, 10000.0f, 100.0f);
		if (found.Get() != 0)
		{
			head->SetActive(true);
			m_headTrackTimer = m_headTrackHold;
		}
		else
		{
			m_headTrackTimer = 1.0f;
		}
		head->SetHasTarget();
		m_lastHeadTarget = m_headTarget;
		m_headTarget = found;
	}
	if (m_headTarget.Get() != 0)
	{
		SlSimdMath::SlVector4 target = m_headTarget->m_world.row[3];
		if (head->IsTargetInView(target))
		{
			head->SetTarget(target);
		}
		else
		{
			head->SetActive(false);
			m_lastHeadTarget = m_headTarget;
			m_headTarget = static_cast<SeInstanceTransformNode*>(0);
		}
		return;
	}
	if (m_pRacer->IsDrifting())
	{
		const SlSimdMath::SlVector4& velocity = m_pRacer->GetPhysicsBody()->m_velocity.m_linear;
		const SlSimdMath::SlVector4& position = m_pRacer->GetPhysPosition();
		SlSimdMath::SlVector4 target;
		(SlSimdMath::SlVec(velocity) * 10.0f + SlSimdMath::SlVec(position)).Store(target);
		head->SetActive(true);
		head->SetTarget(target);
		return;
	}
	head->SetActive(false);
}

void RacerReactionService::OnMsg(Message*)
{
}

void RacerReactionService::UpdateService(float dt)
{
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_noReactions != 0)
	{
		return;
	}
	const Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	const int index = racer->m_index;
	if (RaceHandler::m_ppDrivers == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	Driver* const driver = static_cast<Driver*>(RaceHandler::m_ppDrivers[index]);
	if (driver == 0)
	{
		return;
	}
	MonitorReactionTriggers(dt);
	UpdateReactionStack(dt);
	CalcCanDoReaction();
	UpdateHeadTracking(dt);
	const unsigned int flags = m_flags;
	if (driver->GetMyAnimator() == 0 || driver->GetMyAnimator()->m_stateIndex > 0 || (flags & 2) == 0)
	{
		return;
	}
	const float delay = m_randomTime - dt;
	m_randomTime = delay;
	if (delay < 0.0f)
	{
		m_randomTime = 0.0f;
	}
	if (m_randomTime == 0.0f && (flags & 1) != 0)
	{
		if (PlayNextReaction() != 0)
		{
			m_randomTime = RandDraw.genrand_f32(0.125f, 0.5f);
			return;
		}
		m_randomTime = 0.1f;
	}
}
