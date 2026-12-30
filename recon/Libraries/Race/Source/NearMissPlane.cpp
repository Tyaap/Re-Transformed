#include "NearMissPlane.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/SlXML.h"
#include "VehicleModel.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "GameManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "User.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "GenHashTable_GameHashes.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <new>
#include <string.h>

class SlXMLAttribute;

// Saves/loads the "Stunts" near miss tuning: the number of near misses that can chain, the time
// thresholds (single and chained) and the alignment threshold.

unsigned int NearMissPlane::ms_fMultiStuntLimit = 3u;  // 0x00B8D154
float NearMissPlane::ms_fTimeThreshold = 0.35f;  // 0x00B8D214
float NearMissPlane::ms_fMultiTimeThreshold = 0.45f;  // 0x00B8D280
float NearMissPlane::ms_fAlignThreshold = -0.5f;  // 0x00B8D284

void NearMissPlane::Reset()
{
	m_chainCount = 0;
	m_nextChainCount = 0;
	m_nearMissSeen = 0;
	m_awardPending = 0;
	m_chainPending = 0;
}

void NearMissPlane::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Stunts", flags, 1);

	SlXML::AccessGap(group, "Near_Miss_Boost", flags);
	SlXML::AccessU32(group, "Multi_Stunt_Limit", &NearMissPlane::ms_fMultiStuntLimit, flags, 1, 6);
	SlXML::AccessF32(group, "Time_Threshold", &NearMissPlane::ms_fTimeThreshold, flags, 0.1f, 2.0f, 0.05f);
	SlXML::AccessF32(group, "Multi_Time_Threshold", &NearMissPlane::ms_fMultiTimeThreshold, flags, 0.1f, 2.0f, 0.05f);
	SlXML::AccessF32(group, "Align_Threshold", &NearMissPlane::ms_fAlignThreshold, flags, -1.0f, 1.0f, 0.05f);
}

// Names the collision ray, sets its collision type and flags, adds it to the physics world, and clears
// the near miss state.
NearMissPlane::NearMissPlane(Racer* racer)
{
	m_ray.SetName("PlaneMissRay");
	m_ray.SetCollisionType(CollisionTypes_AvoidRay);
	m_ray.SetCollisionFlags(CollisionTypes_World);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
	m_pRacer = racer;
	m_coolDown = 0;
	m_chainCount = 0;
	m_nextChainCount = 0;
	m_nearMissSeen = 0;
	m_awardPending = 0;
	m_chainPending = 0;
}

NearMissPlane::~NearMissPlane()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Remove(&m_ray);
}

// Casts the collision ray from the plane body's position along its forward axis, for the body's forward
// offset plus its speed times the time threshold (the chained one when asked), against the racer's collision
// materials, ignoring the body. A surface facing the plane (dot below the alignment threshold) is a near miss.
void NearMissPlane::Check(unsigned int chained)
{
	if (m_chainCount == ms_fMultiStuntLimit)
	{
		return;
	}
	Racer* const racer = m_pRacer;
	SlAeroplane* const body = static_cast<SlAeroplane*>(racer->m_models[eVehicleType_Plane].m_pBody);
	const float front = SlSimdMath::SlVec(body->m_setup.m_general.m_collisionBodyMax).Y();
	const float threshold = chained != 0 ? ms_fMultiTimeThreshold : ms_fTimeThreshold;
	const float length = body->m_speed * threshold + front;
	const SlSimdMath::SlVector4& forward = body->m_shapeTransform.row[2];
	const SlSimdMath::SlVector4 ray = SlSimdMath::SlVec::Splat(length) * SlSimdMath::SlVec(forward);
	const unsigned int materials = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(racer);
	if (m_ray.RayCast(body->m_shapeTransform.row[3], ray, CollisionTypes_World, body, 0, 0.0f, materials) == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < m_ray.m_numHits; ++i)
	{
		const float facing = SlSimdMath::Dot3(SlSimdMath::SlVec(forward), SlSimdMath::SlVec(m_ray.m_pResults[i].m_normal)).X();
		if (facing < ms_fAlignThreshold)
		{
			m_nearMissSeen = 1;
			m_coolDown = SeTickRate::TicksIn(2.0f / 60.0f);  // (the original's 2 updates)
			m_nextChainCount = m_chainCount + 1;
		}
	}
}

// A hit on the vehicle cancels it all. Otherwise, once the near miss has passed (the body is not touching),
// it is counted, checked again for a chain, and awarded when nothing follows: the "Mega Jet" sticker, a stunt
// boost with the count, and the near miss scoring message for one, two or more. The near miss tutorial is
// then marked done. A human racer that has not passed that tutorial is shown it (6 s) the first time (not in arena races).
void NearMissPlane::Update(float)
{
	if (m_nearMissSeen != 0)
	{
		const VehicleModel* const model = m_pRacer->GetVehicleModel(static_cast<eVehicleTypes>(m_pRacer->GetVehicleModelType()));
		if (model != 0 && model->m_pListener != 0 && model->m_pListener->m_vehicleHit != RacerCollisionListener::kHit_None)
		{
			Reset();
		}
		if (m_nearMissSeen != 0 && static_cast<int>(m_coolDown) == 0)
		{
			const int control = m_pRacer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI &&
				control != EControlType_Remote && RaceHandler::m_eRaceType != eRaceType_Arena && m_pRacer->m_pUser != 0 &&
				m_pRacer->m_pUser->HasPassedTutorial(TUTORIAL_NEAR_MISS_BOOST) == 0)
			{
				::User* const shown = m_pRacer->m_pUser;
				if (static_cast<signed char>(shown->m_tutorialShown) == -1)
				{
					shown->ActivateTutorial(TUTORIAL_NEAR_MISS_BOOST, 6.0f, 0);
				}
			}
			const int touching = static_cast<SlAeroplane*>(m_pRacer->m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_performingStunt;
			if (static_cast<int>(m_chainPending) != 0)
			{
				m_chainPending = 0;
				if (touching == 0)
				{
					m_nearMissSeen = 0;
					m_awardPending = m_chainCount > 0;
				}
			}
			if (m_nearMissSeen != 0 && touching == 0)
			{
				++m_chainCount;
				m_nearMissSeen = 0;
				Check(1);
				const int award = static_cast<int>(m_coolDown) == 0;
				m_awardPending = award;
				m_chainPending = award == 0;
			}
		}
	}
	if (static_cast<int>(m_awardPending) != 0 && m_pRacer->m_pUser != 0)
	{
		if (RaceHandler::GetIsFinished(m_pRacer->m_index) == 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pRacer->m_pUser, "Mega Jet", 1, 0);
		}
		m_pRacer->RequestBoost(BoostType_Stunt, m_chainCount, -1.0f, 1, 1.0f);
		// the score message for the chain: one, two, or more near misses
		unsigned int score;
		switch (m_chainCount)
		{
		case 1:
			score = HASH_Score_NearMissBoost1;
			break;
		case 2:
			score = HASH_Score_NearMissBoost2;
			break;
		default:
			score = HASH_Score_NearMissBoost3;
			break;
		}
		m_pRacer->HandleScoringMessage(static_cast<int>(score), 0, 1);
		Reset();
		m_pRacer->m_pUser->SetTutorialState(TUTORIAL_NEAR_MISS_BOOST, 1);
	}
	const int cooldown = static_cast<int>(m_coolDown) - 1;
	m_coolDown = cooldown <= 0 ? 0 : cooldown;
}
