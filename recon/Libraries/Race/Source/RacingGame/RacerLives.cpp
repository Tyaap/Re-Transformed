#include "RaceHandler.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerLives.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "WeaponObject_RCHomingMissile.h"
#include "WeaponObject_Rocket.h"
#include "Libraries/Race/Source/World.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "WeaponType.h"
#include <math.h>
#include "Libraries/Race/Source/StatusEffect.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The "lives" of a racer in the battle modes: the racer, the immunity time after losing a life, "enabled", the heart
// models shown over the vehicle (pointers every 8 bytes, counted), the heart display timer, "panic enabled" and the
// panic level used for the driver's animation. The lives themselves are a byte of the racer's race stats.
// SeNode_OnFlagsChanged is the descriptive name used elsewhere in this reconstruction for the node flags.
// Lives. The racer's stats hold the lives left and the team; the time of the status shown on losing a life, and the
// time of taking damage. A hit by a team mate only counts when team damage is on; otherwise the shooter hears event
// 0x0E362F4A (-1 friendly, 0 a hit, not for replay racers). A counted hit is sent on as racer event 0x100 (only by the
// host online) with the attacker (the weapon's owner, else its racer). Losing the last life eliminates the racer
// (event 0x80 when the modes do not eliminate or for kinds 7 / 9; else racer event 0x40 when a mode's word is set,
// 0x20 otherwise).

namespace
{
	const float kThirtyDegrees = 0.5235988f;

	const int kEvent_Hit = 0x0E362F4A;

	enum
	{
		kModel_Car,
		kModel_Plane,
		kModel_Boat,
	};
}

static unsigned int k_HEART_HASH = SlStringIdHash<80>::Calc("assets/default/gamemodes/scenes/heart_full_entity.mb:se_entity_heart_full.model", kFnvOffsetBasis);                                                // 0x00C4C108  the heart model

void RacerLives::Damage(float, WeaponObject* weapon, int attacker)
{
	Racer* const shooter = weapon != 0 ? weapon->m_pOwnerRacer : 0;
	if (shooter != 0 && shooter->m_pRacerStats != 0)
	{
		if (RaceHandler::m_eTeamType == 0 && shooter->m_pRacerStats->m_team == m_pRacer->m_pRacerStats->m_team)
		{
			if (shooter->IsLocallyControlled() != 0)
			{
				RaceHandler::RaceEventInterface(shooter->m_index, kEvent_Hit, -1, 0);
			}
			return;
		}
		if (shooter->IsLocallyControlled())
		{
			RaceHandler::RaceEventInterface(shooter->m_index, kEvent_Hit, 0, 0);
		}
	}
	if (m_takesDamage == 0)
	{
		return;
	}
	if (weapon != 0)
	{
		const Racer* const owner = weapon->m_pLastOwner;
		if (owner != 0)
		{
			attacker = owner->m_index;
		}
		else
		{
			attacker = weapon->m_pOwnerRacer != 0 ? weapon->m_pOwnerRacer->m_index : -1;
		}
	}
	const RacerStats* const stats = m_pRacer->m_pRacerStats;
	if (stats != 0 && stats->m_lives != 0)
	{
		if (Network_IsNetworkGame() && !Network_AmIHost())
		{
			return;
		}
		m_pRacer->SendNetMessage_RacerEvent(::eRacerEvent_LoseLife, attacker);
	}
}

void RacerLives::UpdatePanicStatus()
{
	static WeaponObject* incomingWeapons[8];                             // 0x00C4C09C
	// on the last life the driver is always nervous
	float panic = m_pRacer->m_pRacerStats->m_lives == 1 ? 0.8f : 0.0f;
	m_panic = panic;
	if (m_panicEnabled == 0 || !(panic < 1.0f))
	{
		return;
	}

	// the closest weapon aimed at this racer; a homing one that is locked on counts as "here"
	unsigned int numThreats = 0;
	RaceHandler::m_pWorld->m_pWeaponManager
		->GetClosestWeaponsTargetedAtPlayer(m_pRacer, incomingWeapons, 8, numThreats);
	float closestSq = 3.4028235e+37f;
	for (unsigned int i = 0; i < numThreats; ++i)
	{
		const SlSimdMath::SlVector4 weaponPosition = SlSimdMath::SlVec(incomingWeapons[i]->m_position);
		const SlSimdMath::SlVec d = SlSimdMath::SlVec(weaponPosition) - m_pRacer->GetPhysPosition();
		float distanceSq = SlSimdMath::Dot3(d, d).X();
		if (distanceSq < closestSq)
		{
			const WeaponObject* const weapon = incomingWeapons[i];
			if ((WeaponObject::IsTypeRocket(weapon->m_type) != 0 &&
				weapon->m_pRocket->CanBeCancelled()) ||
				(weapon->m_type == KWPN_RC_HOMING_MISSILE &&
					weapon->m_pRCVehicle->IsChasing() != 0))
			{
				distanceSq = 0.0f;
			}
			closestSq = distanceSq;
		}
	}

	// 1 at or below the near distance, 0 at or beyond the far one (mixed float/double literals as compiled)
	const float closest = static_cast<float>(sqrt(closestSq));
	float t = 0.0f;
	if (closest > 150.0f)
	{
		t = 1.0f;
	}
	else if (50.0 < closest)
	{
		t = (closest - 50.0f) / 100.0f;
	}
	panic = 1.0f - t;
	panic = m_panic < panic ? panic : m_panic;
	m_panic = panic;
	if (!(panic < 1.0f))
	{
		return;
	}

	// the closest racer coming up from behind, heading the same way
	const SlSimdMath::SlVector4 myPosition = SlSimdMath::SlVec(m_pRacer->GetPhysPosition());
	const SlSimdMath::SlVector4 myHeading = SlSimdMath::SlVec(*static_cast<const SlSimdMath::SlVector4*>(m_pRacer->GetPhysHeading()));

	closestSq = 3.4028235e+37f;
	const unsigned int numRacers = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < numRacers; ++i)
	{
		const Racer* other = 0;
		if (RaceHandler::m_ppCar != 0 && static_cast<int>(i) >= 0 && static_cast<int>(i) < RaceHandler::m_iNumCarsInRace)
		{
			other = RaceHandler::m_ppCar[i];
		}
		if (other == m_pRacer)
		{
			continue;
		}

		const SlSimdMath::SlVector4 d = SlSimdMath::SlVec(myPosition) - other->GetPhysPosition();
		if (static_cast<float>(acos(SlSimdMath::Dot3(SlSimdMath::SlVec(d), SlSimdMath::SlVec(myHeading)).X() < -1.0f ? -1.0f : (SlSimdMath::Dot3(SlSimdMath::SlVec(d), SlSimdMath::SlVec(myHeading)).X() > 1.0f ? 1.0f : SlSimdMath::Dot3(SlSimdMath::SlVec(d), SlSimdMath::SlVec(myHeading)).X()))) < kThirtyDegrees)
		{
			const SlSimdMath::SlVec otherHeading = SlSimdMath::SlVec(*static_cast<const SlSimdMath::SlVector4*>(other->GetPhysHeading()));
			if (static_cast<float>(acos(SlSimdMath::Dot3(otherHeading, SlSimdMath::SlVec(myHeading)).X() < -1.0f ? -1.0f : (SlSimdMath::Dot3(otherHeading, SlSimdMath::SlVec(myHeading)).X() > 1.0f ? 1.0f : SlSimdMath::Dot3(otherHeading, SlSimdMath::SlVec(myHeading)).X()))) < kThirtyDegrees)
			{
				const float distanceSq = SlSimdMath::Dot3(SlSimdMath::SlVec(d), SlSimdMath::SlVec(d)).X();
				if (distanceSq < closestSq)
				{
					closestSq = distanceSq;
				}
			}
		}
	}

	const float closestTarget = static_cast<float>(sqrt(closestSq));
	t = 0.0f;
	if (closestTarget > 100.0)
	{
		t = 1.0f;
	}
	else if (closestTarget > 40.0f)
	{
		t = (closestTarget - 40.0f) / 60.0f;
	}
	panic = 1.0f - t;
	panic = m_panic < panic ? panic : m_panic;
	m_panic = panic;
}

// The wobble of the hearts runs faster with panic and stands still on the last life; when panic
// has just gone the hearts drop back to resting.
void RacerLives::UpdateService(float dt)
{
	if (m_pRacer == 0 || m_enabled == 0 || m_numHearts == 0)
	{
		return;
	}
	const int lives = m_pRacer->m_pRacerStats->m_lives;
	m_heartsRise = 0.8f;
	if (lives != 0)
	{
		if (lives == 1)
		{
			m_heartWobble = kPi;
		}
		else
		{
			const float rate = (1.0f - m_panic) * 1.5f + m_panic * 4.0f;
			m_heartWobble = rate * dt + m_heartWobble;
			if (kTwoPi < m_heartWobble)
			{
				m_heartWobble = static_cast<float>(m_heartWobble - kTwoPi);
			}
		}
	}
	m_flashTime = m_flashTime + dt;
	if (0.1f <= m_flashTime)
	{
		m_flashTime = static_cast<float>(m_flashTime - 0.1f);
	}
	if (m_heartTimer > 0.0f)
	{
		m_heartTimer = m_heartTimer - dt;
	}
	const float previousPanic = m_panic;
	UpdatePanicStatus();
	for (unsigned int i = 0; i < m_numHearts; ++i)
	{
		RacerLives::HeartBeat& beat = m_heartBeats[i];
		if (previousPanic == m_panic || m_panic != 0.0f)
		{
			beat.Update(dt, m_panic);
		}
		else
		{
			beat.m_value = 0.25f;
			beat.m_timer = 0.8f;
			beat.m_phase = HeartBeat::Phase_Waiting;
		}
	}
}

void RacerLives::RemoveAllHearts()
{
	m_heartTimer = 0.0f;
	for (unsigned int i = 0; i < m_numHearts; ++i)
	{
		// hide the heart model
		SeNodeBase* const heart = m_hearts[i].Get();
		heart->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// No racer and no hearts yet; it takes damage, the hearts are drawn at full size over every kind
// of vehicle and the hearts ride 0.8 up the racer's up axis.
RacerLives::RacerLives()
{
	m_pRacer = 0;
	m_enabled = 0;
	m_heartWobble = 0.0f;
	m_takesDamage = 1;
	m_flashTime = 0.0f;
	m_panicEnabled = 0;
	m_numHearts = 0;
	m_carHeight = 1.0f;
	m_boatHeight = 1.0f;
	m_planeHeight = 1.0f;
	m_panic = 0.0f;
	m_heartTimer = 0.0f;
	m_heartsRise = 0.8f;
	for (int i = 0; i < 5; ++i)
	{
		SeNodeRelease::Release(m_hearts[i]);
	}
}

// The hearts leave the scene with the racer.
RacerLives::~RacerLives()
{
	for (int i = 0; i < 5; ++i)
	{
		if (m_hearts[i].Get() != 0)
		{
			m_hearts[i]->RemoveFromGraph(1);
			SeNodeRelease::Release(m_hearts[i]);
		}
	}
}

// A beat: swell for 0.05 s, shrink for 0.15 s, rest. The more panic the shorter the rest, with some
// randomness, and the harder the beat.
void RacerLives::HeartBeat::Update(float dt, float panic)
{
	static SlQuickRand32 s_rand;
	m_timer -= dt;
	if (m_timer < 0.0f)
	{
		switch (m_phase)
		{
		case Phase_Waiting:
			m_timer = 0.05f;
			m_phase = Phase_Swelling;
			break;
		case Phase_Swelling:
			m_timer = 0.15f;
			m_phase = Phase_Shrinking;
			break;
		case Phase_Shrinking:
			m_phase = Phase_Waiting;
			m_timer = panic * 0.15f + (1.0f - panic) * 0.8f;
			if (panic > 0.0f)
			{
				const float random = s_rand.genrand_f32();
				const float factor = random * 0.5f + 0.75f;
				m_timer = ((1.0f - panic) + factor * panic) * m_timer;
			}
			break;
		}
	}
	const float beat = (1.0f - panic) * 0.05f + panic * 0.25f;
	switch (m_phase)
	{
	case Phase_Waiting:
		m_value = 0.25f;
		break;
	case Phase_Swelling:
	{
		const float t = m_timer / 0.05f;
		m_value = (beat + 0.25f) * (1.0f - t) + t * 0.25f;
		break;
	}
	case Phase_Shrinking:
	{
		const float t = 1.0f - m_timer / 0.15f;
		m_value = t * 0.25f + (beat + 0.25f) * (1.0f - t);
		break;
	}
	}
}

// InitialiseService: the height of each vehicle's collision (when it is a group shape: the top of its local box), the
// hearts instanced under the racer's node where they are missing, every heart beat reset and all hearts hidden.
// The hearts circle over the vehicle: each one scaled by its beat, half its size down, below the collision top of the
// current kind of vehicle (+0.4), around a ring of radius 0.2 turned by the wobble, all carried up the racer's up axis
// by m_heartsRise. They blink (at the 0.1 s flash rate) while the life-loss status or the heart timer runs.
void RacerLives::InitialiseService()
{
	if (m_pRacer == 0)
	{
		return;
	}
	if (m_pRacer->m_models[kModel_Car].m_pBody->m_pShape->m_shapeType == SlCollShape::kShape_Group)
	{
		const SlCollShapeGroup* const group = static_cast<SlCollShapeGroup*>(m_pRacer->m_models[kModel_Car].m_pBody->m_pShape);
		m_carHeight = group->m_localAABB.m_extent.Z() - group->m_localAABB.m_centre.Z();
	}
	if (m_pRacer->m_models[kModel_Boat].m_pBody->m_pShape->m_shapeType == SlCollShape::kShape_Group)
	{
		const SlCollShapeGroup* const group = static_cast<SlCollShapeGroup*>(m_pRacer->m_models[kModel_Boat].m_pBody->m_pShape);
		m_boatHeight = group->m_localAABB.m_extent.Z() - group->m_localAABB.m_centre.Z();
	}
	if (m_pRacer->m_models[kModel_Plane].m_pBody->m_pShape->m_shapeType == SlCollShape::kShape_Group)
	{
		const SlCollShapeGroup* const group = static_cast<SlCollShapeGroup*>(m_pRacer->m_models[kModel_Plane].m_pBody->m_pShape);
		m_planeHeight = group->m_localAABB.m_extent.Z() - group->m_localAABB.m_centre.Z();
	}
	if (m_pRacer->GetNode().Get() != 0)
	{
		for (unsigned int i = 0; i < m_numHearts; ++i)
		{
			if (m_hearts[i].Get() != 0)
			{
				continue;
			}
			SeDefinitionNode* definition;
			{
				const SePtr<SeDefinitionNode> found = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(k_HEART_HASH);
				definition = found.Get();
			}
			if (definition == 0)
			{
				continue;
			}
			{
				const SePtr<SeInstanceNode> made = definition->Instance(0, 0, 1);
				const SePtr<SeGraphNode> heart(made.Get());
				m_hearts[i] = heart;
			}
			const SePtr<SeGraphNode> child(m_hearts[i]);
			m_pRacer->GetNode()->AddChildTail(child);
		}
	}
	for (unsigned int i = 0; i < m_numHearts; ++i)
	{
		m_heartBeats[i].m_value = 0.25f;
		m_heartBeats[i].m_timer = 0.8f;
		m_heartBeats[i].m_phase = HeartBeat::Phase_Waiting;
	}
	RemoveAllHearts();
}

void RacerLives::UpdateTransform()
{
	using namespace SlSimdMath;
	if (m_pRacer == 0 || m_enabled == 0 || m_numHearts == 0 || m_pRacer->m_pRacerStats == 0)
	{
		return;
	}
	const unsigned char lives = m_pRacer->m_pRacerStats->m_lives;
	if (lives == 0)
	{
		return;
	}
	float height = m_carHeight;
	if (m_pRacer->m_driveMode == ::eDriveMode_Boat)
	{
		height = m_boatHeight;
	}
	if (m_pRacer->m_driveMode == ::eDriveMode_Plane)
	{
		height = m_planeHeight;
	}
	const unsigned int blinking = m_pRacer->m_statusController.m_activeStatusMask & ::status_Immune;
	unsigned int count = m_numHearts;
	if (count >= lives)
	{
		count = lives;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		if (m_hearts[i].Get() == 0)
		{
			continue;
		}
		const SlVec r0 = SlVec::Splat(m_heartBeats[i].m_value) * SlVec(1.0f, 0.0f, 0.0f, 0.0f);
		const SlVec r1 = SlVec::Splat(m_heartBeats[i].m_value) * SlVec(0.0f, 1.0f, 0.0f, 0.0f);
		const SlVec r2 = SlVec::Splat(m_heartBeats[i].m_value) * SlVec(0.0f, 0.0f, 1.0f, 0.0f);
		SlVec r3(0.0f, -m_heartBeats[i].m_value * 0.5f, static_cast<float>(-height - 0.2f - 0.2f), 1.0f);
		const float angle = static_cast<float>(static_cast<float>(i) * (static_cast<double>(kTwoPi) / static_cast<float>(count)) + m_heartWobble);
		const float x = static_cast<float>(static_cast<float>(sin(angle)) * 0.2f);
		const float z = static_cast<float>(static_cast<float>(cos(angle)) * 0.2f);
		r3 = r3 + SlVec(x, 0.0f, z, -0.0f);

		SlMatrix4A world;
		CopyMatrix(world, g_SlMatrix4_Identity);
		SlVec(SlVec(world.r3) + SlVec::Splat(m_heartsRise) * SlVec(static_cast<SeInstanceTransformNode*>(m_pRacer->GetNode().Get())->m_local.row[1])).Store(&world.r3.X());

		SeInstanceTransformNode* const heart = static_cast<SeInstanceTransformNode*>(m_hearts[i].Get());
		// each row through the carrying matrix, summed (w + y) + (x + z) as compiled
		const SlVec m0(world.r0), m1(world.r1), m2(world.r2), m3(world.r3);
		heart->m_local.row[0] = (SplatW(r0) * m3 + SplatY(r0) * m1) + (SplatX(r0) * m0 + SplatZ(r0) * m2);
		heart->m_local.row[1] = (SplatW(r1) * m3 + SplatY(r1) * m1) + (SplatX(r1) * m0 + SplatZ(r1) * m2);
		heart->m_local.row[2] = (SplatW(r2) * m3 + SplatY(r2) * m1) + (SplatX(r2) * m0 + SplatZ(r2) * m2);
		heart->m_local.row[3] = (SplatW(r3) * m3 + SplatY(r3) * m1) + (SplatX(r3) * m0 + SplatZ(r3) * m2);
		heart->m_bLocalChanged = 1;
		heart->SignalDirty();
		if (SeNodeBase::ms_SystemIsInEditMode != 0)
		{
			heart->m_initialMatrix.row[0] = heart->m_local.row[0];
			heart->m_initialMatrix.row[1] = heart->m_local.row[1];
			heart->m_initialMatrix.row[2] = heart->m_local.row[2];
			heart->m_initialMatrix.row[3] = heart->m_local.row[3];
		}

		if ((blinking != 0 || 0.0f < m_heartTimer) && m_flashTime > 0.05f)
		{
			heart->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
		}
		else
		{
			heart->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
		}
	}
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void RacerLives::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}

void RacerLives::Disable()
{
	m_enabled = 0;
	RemoveAllHearts();
}

// the first "count" hearts show (at most as many as there are)
void RacerLives::ShowHearts(unsigned int count)
{
	RemoveAllHearts();
	if (m_enabled == 0)
	{
		return;
	}
	if (m_numHearts < count)
	{
		count = m_numHearts;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		SeNodeBase* const heart = m_hearts[i].Get();
		heart->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
}

void RacerLives::OnNetMessage_LoseLife()
{
	if (m_enabled == 0)
	{
		return;
	}
	RacerStats* const stats = m_pRacer->m_pRacerStats;
	if (stats->m_lives == 0)
	{
		return;
	}
	if (m_lifeLossTime > 0.0f)
	{
		m_pRacer->m_statusController.SetStatus(::status_Immune, m_lifeLossTime);
	}
	if (--stats->m_lives == 0)
	{
		const bool eliminates = (RaceHandler::m_pGameType != 0 && RaceHandler::m_pGameType->m_ghostCollisions != 0) ||
			(RaceHandler::m_pGameSecondaryType != 0 && RaceHandler::m_pGameSecondaryType->m_ghostCollisions != 0);
		Racer* const racer = m_pRacer;
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || !eliminates)
		{
			RaceHandler::RaceEventInterface(racer->m_index, ::eRacerEvent_Eliminated, 0, 0);
		}
		else if (!((RaceHandler::m_pGameType != 0 && RaceHandler::m_pGameType->m_ghostHittable != 0) ||
				(RaceHandler::m_pGameSecondaryType != 0 && RaceHandler::m_pGameSecondaryType->m_ghostHittable != 0)))
		{
			racer->OnNetMessage_RacerEvent(::eRacerEvent_Ghost, -1);
		}
		else
		{
			racer->OnNetMessage_RacerEvent(::eRacerEvent_GhostHittable, -1);
		}
	}
	ShowHearts(stats->m_lives);
	m_heartTimer = m_lifeLossTime;
}

void RacerLives::GainLife()
{
	RacerStats* const stats = m_pRacer->m_pRacerStats;
	if (stats != 0)
	{
		++stats->m_lives;
		ShowHearts(stats->m_lives);
	}
}

void RacerLives::Enable(float lifeLossTime)
{
	m_lifeLossTime = lifeLossTime;
	m_enabled = 1;
	const Racer* const racer = m_pRacer;
	if (racer != 0 && racer->m_pRacerStats != 0 && racer->m_pRacerStats->m_lives != 0)
	{
		ShowHearts(racer->m_pRacerStats->m_lives);
	}
}
