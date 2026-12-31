// An attacker follows the track like a dropper and, every cooldown, plays its attack: each route
// sweeps its animator locator from "Begin<i>" to "End<i>" while a ray from the animator's joint to
// the locator pulls the locator back to whatever it hits and sends the hit message to racers.
//
// Guessed: all local names, the route and member names and the state names.
#include "CameoAttackerFollowTrack.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeAnimation/Common/SeAnimatorLocator.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "GameManager.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>

class SlBody;

using SlSimdMath::SlMat;
using SlSimdMath::SlMatrix4;
using SlSimdMath::SlVec;
using SlSimdMath::SlVector4;

unsigned int k_HASH_ATTACK = Hash("Attack");  // 0x00C50CBC
unsigned int k_HASH_INTO_ATTACK = Hash("IntoAttack");  // 0x00C50CC0
unsigned int k_HASH_OUTOF_ATTACK = Hash("OutOfAttack");  // 0x00C50CC4
static unsigned int k_HASH_IDLE = Hash("Idle");  // 0x00C50CC8
static unsigned int k_HASH_MOVE = Hash("Move");  // 0x00C50CCC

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
		const int joint = m_routes.m_pData[index].m_pLocator->GetAnimatorChannelIndex() - 1;
		if (joint >= 0)
		{
			const int parent = animator->GetParentIndex(joint);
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
	m_routes.m_pData[index].m_tracker.m_navObjectInfo.Setup(eNavObjectType_None, 1.0f, 0.0f, 250.0f, NavObjectInfo::kKind_Static | NavObjectInfo::kClass_High |
		NavObjectInfo::kFlag_Level1, 50.0f);
}

void CameoBehaviourAttackerFollowTrack::OnUpdate()
{
	CameoBehaviourDropperFollowTrack::OnUpdate();
	const int state = m_hazardState;
	switch (state)
	{
	default:
		m_resumeState = state;
		if ((m_object->m_cameoFlags & CameoObjectInstanceNode::kCameoFlag_Cooldown) != 0)
		{
			const float elapsed = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime + m_cooldownTimer;
			m_cooldownTimer = elapsed;
			if (elapsed >= m_cooldown)
			{
				m_cooldownTimer = 0.0f;
				m_attackTimer = 0.0f;
				PlayTimeLine(k_HASH_INTO_ATTACK, 0, -1.0f);
				m_hazardState = kState_IntoAttack;
			}
		}
		break;

	case kState_Attacking:
	{
		const float fraction = m_attackTimer / m_attackDuration;
		if (fraction >= 1.0f)
		{
			PlayTimeLine(k_HASH_OUTOF_ATTACK, 0, -1.0f);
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
				if (animator == 0)  // not in the original: its matrix was read before the test below
				{
					continue;
				}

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
					const int joint = locator->GetAnimatorChannelIndex() - 1;
					if (joint >= 0)
					{
						const SlSimdMath::SlMatrix4& matrix = *animator->GetJointMatrix(animator->GetParentIndex(joint));
						SlSimdMath::Multiply(SlMat(matrix), world).Store(world);
					}
				}

				SlVector4 direction;
				(SlVec(locator->m_world.row[3]) - SlVec(world.row[3])).Store(direction);
				route.m_tracker.UpdatePosition(locator->m_world.row[3], 0);
				route.m_tracker.m_navObjectInfo.Setup(eNavObjectType_CameoAttacker, 1.0f, 0.0f, 250.0f, NavObjectInfo::kKind_Static |
					NavObjectInfo::kClass_High | NavObjectInfo::kFlag_Level1, 100.0f);

				bool hit = false;
				if (m_ray.RayCast(world.row[3], direction, CollisionTypes_World | CollisionTypes_Racer | CollisionTypes_Boat |
					CollisionTypes_Plane, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
				{
					for (unsigned int j = 0; j < m_ray.m_numHits; ++j)
					{
						const SlCollisionRayCastResult& result = m_ray.m_pResults[j];
						if ((result.m_material[0] & CollisionMaterial_Ground) != 0)
						{
							const SlVec local = SlSimdMath::Transform(SlVec(result.m_point), inverse);
							hit = true;
							locator->SignalDirty();
							locator->m_bLocalChanged = 1;
							local.Store(locator->m_local.row[3]);
							locator->OnUpdateWorldTransform();
						}
						SlCollisionObject* const object = m_ray.m_pResults[j].m_pObject;
						if ((object->m_pShape->m_collisionType & (CollisionTypes_Racer | CollisionTypes_Boat | CollisionTypes_Plane)) != 0)
						{
							SlBody* const body = object->GetAsPhysicsBody();
							if (body != 0)
							{
								for (int r = 0; r < RaceHandler::kMaxRacers; ++r)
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
				PlayTimeLine(k_HASH_IDLE, 1, 0.0f);
			}
			else if (m_resumeState == kState_Moving)
			{
				PlayTimeLine(k_HASH_MOVE, 1, 0.0f);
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
			PlayTimeLine(k_HASH_ATTACK, 1, -1.0f);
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
		sprintf_s(beginName, sizeof(beginName), "%s%i", "Begin", i);
		sprintf_s(endName, sizeof(endName), "%s%i", "End", i);
		sprintf_s(attackName, sizeof(attackName), "%s%i", "Attack", i);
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
