// An attacker follows the track like a dropper and, every cooldown, plays its attack: each route
// sweeps its animator locator from "Begin<i>" to "End<i>" while a ray from the animator's joint to
// the locator pulls the locator back to whatever it hits and sends the hit message to racers.
//
// Assumed: all local names, the route and member names and
// the state names.
#include "Libraries/Race/Source/CameoAttackerFollowTrack.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <stdio.h>
#include <string.h>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/GameManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlBody;

// the route's copy when an attacker route is added
NavRacingLineTracker::NavRacingLineTracker(const NavRacingLineTracker& other)
	: m_location(other.m_location),
	m_lastLocation(other.m_lastLocation),
	m_canRespot(other.m_canRespot),
	m_respotSet(other.m_respotSet),
	m_pFixedLine(other.m_pFixedLine),
	m_fixedSegment(other.m_fixedSegment),
	m_fixedLimitSearch(other.m_fixedLimitSearch),
	m_pLastLine(other.m_pLastLine),
	m_lineMask(other.m_lineMask),
	m_maxSpeedMps(other.m_maxSpeedMps),
	m_unknownD8(other.m_unknownD8),
	m_navObjectInfo(other.m_navObjectInfo),
	m_respotPending(other.m_respotPending),
	m_heightLimit(other.m_heightLimit),
	m_useWaypointHeights(other.m_useWaypointHeights),
	m_lookAhead(other.m_lookAhead),
	m_targetWaypoint(other.m_targetWaypoint),
	m_randomPickPhase(other.m_randomPickPhase),
	m_randomPickInterval(other.m_randomPickInterval),
	m_lastUpdateTick(other.m_lastUpdateTick),
	m_pPrevInLink(other.m_pPrevInLink),
	m_pNextInLink(other.m_pNextInLink),
	m_pSpatialGroup(other.m_pSpatialGroup),
	m_pPrevInGroup(other.m_pPrevInGroup),
	m_pNextInGroup(other.m_pNextInGroup),
	m_pNext(other.m_pNext)
{
	SlSimdMath::SlVec(other.m_respotPosition).Store(m_respotPosition);
	SlSimdMath::SlVec(other.m_lastPosition).Store(m_lastPosition);
	SlSimdMath::SlVec(other.m_frameMovement).Store(m_frameMovement);
	memcpy(m_ignoreTimers, other.m_ignoreTimers, sizeof(m_ignoreTimers));
	memcpy(m_ignoreFlags, other.m_ignoreFlags, sizeof(m_ignoreFlags));
}

using SlSimdMath::SlMat;
using SlSimdMath::SlMatrix4;
using SlSimdMath::SlVec;
using SlSimdMath::SlVector4;

unsigned int g_AttackHash = Hash("Attack");                                           // 0x00C50CBC
unsigned int g_IntoAttackHash = Hash("IntoAttack");                                       // 0x00C50CC0
unsigned int g_OutOfAttackHash = Hash("OutOfAttack");                                      // 0x00C50CC4
unsigned int g_IdleHash = Hash("Idle");                                             // 0x00C50CC8
unsigned int g_MoveHash = Hash("Move");                                             // 0x00C50CCC

void CameoBehaviourAttackerFollowTrack::ResetAnimatorLocators(int index)
{
	if (index >= static_cast<int>(m_routes.m_count))
	{
		return;
	}
	const SePtr<SeNodeBase> held(m_routes.m_pData[index].m_pLocator->m_pAnimator);
	SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());
	if (animator != 0)
	{
		const int joint = m_routes.m_pData[index].m_pLocator->GetChannel() - 1;
		if (joint >= 0)
		{
			const int parent = animator->GetJointParent(joint);
			SeInstanceAnimatorLocatorNode* const locator = m_routes.m_pData[index].m_pLocator;
			if (parent != -1)
			{
				locator->SignalDirty();
				locator->m_bLocalChanged = 1;
				const SlSimdMath::SlMatrix4& matrix = *animator->GetJointMatrix(parent);
				SlMat(matrix).Store(locator->m_local);
			}
			else
			{
				locator->SignalDirty();
				locator->m_bLocalChanged = 1;
				SlMat::IdentityRows().Store(locator->m_local);
			}
			m_routes.m_pData[index].m_pLocator->OnUpdateWorldTransform();
		}
	}
	SeGraphNode* const firstChild = m_routes.m_pData[index].m_pLocator->m_pFirstChild.Get();
	if (firstChild != 0)
	{
		firstChild->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
	m_routes.m_pData[index].m_tracker.m_navObjectInfo.Setup(::eNavObjectType_None, 1.0f, 0.0f, 250.0f, 0x141, 50.0f);
}

void CameoBehaviourAttackerFollowTrack::OnUpdate()
{
	CameoBehaviourDropperFollowTrack::OnUpdate();
	const int state = m_hazardState;
	switch (state)
	{
	default:
		m_resumeState = state;
		if ((m_object->m_cameoFlags & 0x80) != 0)
		{
			const float elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_cooldownTimer;
			m_cooldownTimer = elapsed;
			if (elapsed >= m_cooldown)
			{
				m_cooldownTimer = 0.0f;
				m_attackTimer = 0.0f;
				PlayTimeLine(g_IntoAttackHash, 0, -1.0f);
				m_hazardState = kState_IntoAttack;
			}
		}
		break;

	case kState_Attacking:
	{
		const float fraction = m_attackTimer / m_attackDuration;
		if (fraction >= 1.0f)
		{
			PlayTimeLine(g_OutOfAttackHash, 0, -1.0f);
			m_hazardState = kState_OutOfAttack;
		}
		else
		{
			for (unsigned int i = 0; i < m_routes.m_count; ++i)
			{
				AttackerRoute& route = m_routes.m_pData[i];
				SeInstanceAnimatorLocatorNode* const locator = route.m_pLocator;
				const SePtr<SeNodeBase> held(locator->m_pAnimator);
				SeInstanceAnimatorNode* const animator = static_cast<SeInstanceAnimatorNode*>(held.Get());

				SlMatrix4 world;
				SlSimdMath::CopyMatrix(world, animator->m_world);
				const SlMat inverse = SlSimdMath::Inverse(SlMat(world));

				const SlVec begin(route.m_pBegin->m_local.row[3]);
				const SlVec position = begin + (SlVec(route.m_pEnd->m_local.row[3]) - begin) * SlVec::Splat(fraction);
				locator->SignalDirty();
				locator->m_bLocalChanged = 1;
				position.Store(locator->m_local.row[3]);
				locator->OnUpdateWorldTransform();

				if (animator != 0)
				{
					const int joint = locator->GetChannel() - 1;
					if (joint >= 0)
					{
						const SlSimdMath::SlMatrix4& matrix = *animator->GetJointMatrix(animator->GetJointParent(joint));
						SlSimdMath::Multiply(SlMat(matrix), world).Store(world);
					}
				}

				SlVector4 direction;
				(SlVec(locator->m_world.row[3]) - SlVec(world.row[3])).Store(direction);
				route.m_tracker.UpdatePosition(locator->m_world.row[3], 0);
				route.m_tracker.m_navObjectInfo.Setup(::eNavObjectType_CameoAttacker, 1.0f, 0.0f, 250.0f, 0x141, 100.0f);

				bool hit = false;
				if (m_ray.RayCast(world.row[3], direction, CollisionTypes_World | CollisionTypes_Racer | CollisionTypes_Unknown20 | CollisionTypes_Unknown40, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
				{
					for (unsigned int j = 0; j < m_ray.m_numHits; ++j)
					{
						const SlCollisionRayCastResult& result = m_ray.m_pResults[j];
						if ((result.m_material[0] & 1) != 0)
						{
							const SlVec local = SlSimdMath::Transform(SlVec(result.m_point), inverse);
							hit = true;
							locator->SignalDirty();
							locator->m_bLocalChanged = 1;
							local.Store(locator->m_local.row[3]);
							locator->OnUpdateWorldTransform();
						}
						SlCollisionObject* const object = m_ray.m_pResults[j].m_pObject;
						if ((object->m_pShape->m_collisionType & (CollisionTypes_Racer | CollisionTypes_Unknown20 | CollisionTypes_Unknown40)) != 0)
						{
							SlBody* const body = object->GetAsPhysicsBody();
							if (body != 0)
							{
								for (int r = 0; r < 10; ++r)
								{
									if (RaceHandler::m_ppCar != 0 && 0 <= r && r < RaceHandler::m_iNumCarsInRace)
									{
										Racer* const racer = RaceHandler::m_ppCar[r];
										if (racer != 0 && racer->GetPhysicsBody() == body)
										{
											if (racer->IsLocallyControlled())
											{
												racer->SendNetMessage_CameoHitRacer();
											}
										}
									}
								}
							}
						}
					}
				}
				if (hit)
				{
					SeGraphNode* const firstChild = locator->m_pFirstChild.Get();
					if (firstChild != 0)
					{
						firstChild->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
					}
				}
				else
				{
					ResetAnimatorLocators(i);
				}
			}
		}
		m_attackTimer = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_attackTimer;
		break;
	}

	case kState_OutOfAttack:
		if (m_animation.Get() == 0 || m_animation->m_playing == 0)
		{
			if (m_resumeState == kState_Idle)
			{
				PlayTimeLine(g_IdleHash, 1, 0.0f);
			}
			else if (m_resumeState == kState_Moving)
			{
				PlayTimeLine(g_MoveHash, 1, 0.0f);
			}
			m_cooldownTimer = 0.0f;
			m_attackTimer = 0.0f;
			m_hazardState = m_resumeState;
			for (int i = 0; i < static_cast<int>(m_routes.m_count); ++i)
			{
				ResetAnimatorLocators(i);
			}
		}
		break;

	case kState_IntoAttack:
		if (m_animation.Get() != 0)
		{
			if (m_animation->m_playing != 0)
			{
				break;
			}
			PlayTimeLine(g_AttackHash, 1, -1.0f);
		}
		m_hazardState = kState_Attacking;
		break;
	}
}

CameoBehaviourAttackerFollowTrack::CameoBehaviourAttackerFollowTrack()
{
	m_attackDuration = 2.5f;
	m_attackTimer = 0.0f;
	m_cooldownTimer = m_cooldown = 3.0f;
}

CameoBehaviourAttackerFollowTrack::~CameoBehaviourAttackerFollowTrack()
{
}

void CameoBehaviourAttackerFollowTrack::OnEnter()
{
	CameoBehaviourDropperFollowTrack::OnEnter();
	m_routes.Clear();
	for (int i = 0; i < 4; ++i)
	{
		AttackerRoute route;
		char beginName[32];
		char endName[32];
		char attackName[32];
		sprintf_s(beginName, 0x20, "%s%i", "Begin", i);
		sprintf_s(endName, 0x20, "%s%i", "End", i);
		sprintf_s(attackName, 0x20, "%s%i", "Attack", i);
		const unsigned int locatorCount = m_locators.GetSize();
		if (locatorCount != 0)
		{
			const unsigned int beginHash = HashName(beginName, kFnvOffsetBasis);
			const unsigned int endHash = HashName(endName, kFnvOffsetBasis);
			for (unsigned int j = 0; j < locatorCount; ++j)
			{
				SeGraphNode* const node = m_locators[j];
				if (FnvHashString(node->GetTag()) == beginHash)
				{
					route.m_pBegin = static_cast<SeInstanceTransformNode*>(node);
				}
				if (FnvHashString(node->GetTag()) == endHash)
				{
					route.m_pEnd = static_cast<SeInstanceTransformNode*>(node);
				}
			}
		}
		const unsigned int animatorCount = m_animatorLocators.GetSize();
		if (animatorCount != 0)
		{
			const unsigned int attackHash = HashName(attackName, kFnvOffsetBasis);
			for (unsigned int j = 0; j < animatorCount; ++j)
			{
				SeGraphNode* const node = m_animatorLocators[j];
				if (FnvHashString(node->GetTag()) == attackHash)
				{
					route.m_pLocator = static_cast<SeInstanceAnimatorLocatorNode*>(node);
				}
			}
		}
		if (route.m_pLocator != 0 && route.m_pBegin != 0 && route.m_pEnd != 0)
		{
			m_routes.Add(route);
			SeGraphNode* const firstChild = route.m_pLocator->m_pFirstChild.Get();
			if (firstChild != 0)
			{
				firstChild->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
			}
		}
	}
	for (int i = 0; i < static_cast<int>(m_routes.m_count); ++i)
	{
		ResetAnimatorLocators(i);
	}
}
