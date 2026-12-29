#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionListener.h"
#include "Libraries/Race/Source/RacerCollisionResponseBase.h"
#include "RacerCollisionResponseBoat.h"
#include "Libraries/Race/Source/RacerCollisionResponsePlane.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/GenHashTable_FruitMachineAwardHashes.h"
#include "SlMemory/Common/SlMemory.h"
#include "RacerCollisionResponseCar.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Shared/SlBarrelRoll.h"
#include "GameCamera.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "CameraApprovalViewerSubject.h"
#include "RacerAnimation.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "SlPhysics/Common/SlPhysicsSolverConstraint.h"
#include "CollisionSeverity.h"
#include "SlowdownSeverity.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "SlMaths/Common/SlVector4.h"
#include "eVehicleTypes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>
#include <new>
#include <math.h>
#include <unordered_map>
#include "SeCore/Common/SeTickRate.h"

// Not in the original: at every tick (SeTickRate) each physics step clears the listener's hit (Reset(0)), but readers at
// the 60 Hz tick (drift loss, shunt animations, effects, audio, scoring, respots when held there) read it once in it.
// The strongest hit of the 60 Hz tick's earlier steps is kept here and shown to those readers after the 60 Hz
// tick's last step (RacerCollisionListener_RestoreTickHits), as a 60 Hz step would have left it; at the next step
// the last step's own hit goes back on the listener just before that step's reset, so the reset sees the listener as
// the step left it.
// That is for parts held to the 60 Hz tick by a test (SART_HOLDMASK). With the racers, their services
// and the world's effects at every tick (RacerTickHits_HeldOnly), they read the listener as each step left it
// (shown a hit again they would play its effects twice), and the one reader that needs a slower tick (60 Hz), the vehicles'
// audio (RacerAudio), is shown the strongest hit since its last update only while it updates
// (RacerCollisionListener_ShowHeldHits, RacerCollisionListener_HideHeldHits).
namespace
{
	struct RacerTickHit
	{
		unsigned int m_vehicleHit;
		unsigned int m_hitMaterials;
		unsigned int m_hitSurface;
		float m_impactAngle;
		unsigned int m_shuntDirection;
		unsigned int m_shuntSeverity;
		float m_impactSpeed;
		float m_impactBodySpeed;
		unsigned int m_sustainedContact;
		char m_respotOnHardHit;

		void From(const RacerCollisionListener& l)
		{
			m_vehicleHit = l.m_vehicleHit;
			m_hitMaterials = l.m_hitMaterials;
			m_hitSurface = l.m_hitSurface;
			m_impactAngle = l.m_impactAngle;
			m_shuntDirection = l.m_shuntDirection;
			m_shuntSeverity = l.m_shuntSeverity;
			m_impactSpeed = l.m_impactSpeed;
			m_impactBodySpeed = l.m_impactBodySpeed;
			m_sustainedContact = l.m_sustainedContact;
			m_respotOnHardHit = l.m_respotOnHardHit;
		}

		void To(RacerCollisionListener& l) const
		{
			l.m_vehicleHit = m_vehicleHit;
			l.m_hitMaterials = m_hitMaterials;
			l.m_hitSurface = m_hitSurface;
			l.m_impactAngle = m_impactAngle;
			l.m_shuntDirection = m_shuntDirection;
			l.m_shuntSeverity = m_shuntSeverity;
			l.m_impactSpeed = m_impactSpeed;
			l.m_impactBodySpeed = m_impactBodySpeed;
			l.m_sustainedContact = m_sustainedContact;
			l.m_respotOnHardHit = m_respotOnHardHit;
		}

		// a stronger hit: any over none, then more severe, then faster
		bool StrongerThan(const RacerTickHit& o) const
		{
			if (m_vehicleHit == RacerCollisionListener::kHit_None || o.m_vehicleHit == RacerCollisionListener::kHit_None)
			{
				return o.m_vehicleHit == RacerCollisionListener::kHit_None && m_vehicleHit != RacerCollisionListener::kHit_None;
			}
			return m_shuntSeverity > o.m_shuntSeverity || (m_shuntSeverity == o.m_shuntSeverity && m_impactSpeed > o.m_impactSpeed);
		}
	};

	struct RacerTickHits
	{
		RacerTickHit m_best;    // the strongest of the 60 Hz tick's steps so far
		RacerTickHit m_own;     // the last step's own hit, while the best is shown
		unsigned int m_hasBest;
		unsigned int m_hasOwn;
		unsigned char m_respot; // any step asked for a respot
	};

	std::unordered_map<RacerCollisionListener*, RacerTickHits> g_RacerTickHits;

	// the readers of the hits all at every tick but the audio
	bool RacerTickHits_HeldOnly()
	{
		return SeTickRate::PartFast(SeTickRate::kPart_Racer) && SeTickRate::PartFast(SeTickRate::kPart_RacerServices) &&
			SeTickRate::PartFast(SeTickRate::kPart_World);
	}

	// the audio's: the strongest hit of the steps since its last update, the hit it was shown on the listener then
	// (m_own: put back after it), and whether the listener's hit at its update was seen (not kept again at the reset)
	struct RacerHeldHits
	{
		RacerTickHit m_best;
		RacerTickHit m_own;
		unsigned int m_hasBest;
		unsigned int m_shown;
		unsigned int m_seen;
		unsigned char m_respot;
	};

	std::unordered_map<RacerCollisionListener*, RacerHeldHits> g_RacerHeldHits;

	// before a step clears the hit: keep it for the audio if it is the strongest since its update
	void RacerHeldHits_Keep(RacerCollisionListener* listener)
	{
		RacerHeldHits& hits = g_RacerHeldHits[listener];
		if (hits.m_seen != 0)
		{
			hits.m_seen = 0;
			return;
		}
		if (listener->m_vehicleHit == RacerCollisionListener::kHit_None && listener->m_respotOnHardHit == 0)
		{
			return;
		}
		RacerTickHit step;
		step.From(*listener);
		if (hits.m_hasBest == 0 || step.StrongerThan(hits.m_best))
		{
			hits.m_best = step;
			hits.m_hasBest = 1;
		}
		hits.m_respot |= static_cast<unsigned char>(step.m_respotOnHardHit != 0);
	}

	// before a step clears the hit: keep it if it is the 60 Hz tick's strongest so far
	void RacerTickHits_Keep(RacerCollisionListener* listener)
	{
		if (RacerTickHits_HeldOnly())
		{
			RacerHeldHits_Keep(listener);
			return;
		}
		std::unordered_map<RacerCollisionListener*, RacerTickHits>::iterator it = g_RacerTickHits.find(listener);
		if (it != g_RacerTickHits.end() && it->second.m_hasOwn != 0)
		{
			// the 60 Hz tick was shown: the last step's own hit back, and a new one begins
			it->second.m_own.To(*listener);
			g_RacerTickHits.erase(it);
			return;
		}
		if (SeTickRate::IsFirstStepOfTick())
		{
			return; // the last 60 Hz tick's last step, already shown
		}
		if (listener->m_vehicleHit == RacerCollisionListener::kHit_None && listener->m_respotOnHardHit == 0)
		{
			return;
		}
		RacerTickHits& hits = g_RacerTickHits[listener];
		RacerTickHit step;
		step.From(*listener);
		if (hits.m_hasBest == 0 || step.StrongerThan(hits.m_best))
		{
			hits.m_best = step;
			hits.m_hasBest = 1;
		}
		hits.m_respot |= static_cast<unsigned char>(step.m_respotOnHardHit != 0);
	}
}

// after the 60 Hz tick's last step: its readers see its strongest hit (the step's own is kept for the next step)
void RacerCollisionListener_RestoreTickHits()
{
	if (RacerTickHits_HeldOnly())
	{
		return;  // (only the audio is shown them: RacerCollisionListener_ShowHeldHits)
	}
	for (std::unordered_map<RacerCollisionListener*, RacerTickHits>::iterator it = g_RacerTickHits.begin(); it != g_RacerTickHits.end(); ++it)
	{
		RacerCollisionListener* const listener = it->first;
		RacerTickHits& hits = it->second;
		if (hits.m_hasOwn != 0 || hits.m_hasBest == 0)
		{
			continue;
		}
		hits.m_own.From(*listener);
		hits.m_hasOwn = 1;
		RacerTickHit shown = hits.m_best.StrongerThan(hits.m_own) ? hits.m_best : hits.m_own;
		shown.m_hitMaterials = hits.m_best.m_hitMaterials | hits.m_own.m_hitMaterials;
		if (hits.m_respot != 0)
		{
			shown.m_respotOnHardHit = 1;
		}
		shown.To(*listener);
	}
}

// while the audio updates (at the 60 Hz tick): the listener shows the strongest hit since its last update
void RacerCollisionListener_ShowHeldHits(RacerCollisionListener* listener)
{
	if (listener == 0 || !RacerTickHits_HeldOnly())
	{
		return;
	}
	RacerHeldHits& hits = g_RacerHeldHits[listener];
	hits.m_shown = 0;
	if (hits.m_hasBest == 0)
	{
		return;
	}
	hits.m_own.From(*listener);
	RacerTickHit shown = hits.m_best.StrongerThan(hits.m_own) ? hits.m_best : hits.m_own;
	shown.m_hitMaterials = hits.m_best.m_hitMaterials | hits.m_own.m_hitMaterials;
	if (hits.m_respot != 0)
	{
		shown.m_respotOnHardHit = 1;
	}
	shown.To(*listener);
	hits.m_shown = 1;
}

// after: the listener as the step left it, its hit seen, and nothing kept
void RacerCollisionListener_HideHeldHits(RacerCollisionListener* listener)
{
	if (listener == 0 || !RacerTickHits_HeldOnly())
	{
		return;
	}
	RacerHeldHits& hits = g_RacerHeldHits[listener];
	if (hits.m_shown != 0)
	{
		hits.m_own.To(*listener);
	}
	hits.m_shown = 0;
	hits.m_hasBest = 0;
	hits.m_respot = 0;
	hits.m_seen = 1;
}

namespace
{
	float kContactGrace = 0.25f;  // 0x00B8F2AC

	const unsigned int kStats_Stuntless = FM_COLLISIONDEFENCE;       // the racer stats' item that softens the slow-down
}

// how far a plane contact's normal must lean along the plane's up to count as from below (cos 60 degrees); a
// writable tunable read only here (name guessed)
float g_RacerCollisionListener_k_PLANE_UNDERSIDE_DOT = 0.5f;  // 0x00B8F154

unsigned int RacerCollisionListener::RemoveIgnoredFlags(unsigned int materials)
{
	materials &= ~CollisionMaterial_PlaneAvoid;
	if ((materials & CollisionMaterial_Slow) != 0 && (materials & CollisionMaterial_Walls) != 0)
	{
		materials &= ~CollisionMaterial_Walls;
	}
	return materials;
}

unsigned int RacerCollisionListener::GetVehicleInterestedCollisionMaterials(Racer* racer)
{
	if (racer == 0)
	{
		return 0;
	}
	const unsigned int allStar = racer->m_statusController.m_activeStatusMask & status_AllStar;
	const int driveMode = allStar != 0 ? racer->GetAllStarDriveMode() : racer->m_driveMode;
	unsigned int materials = 0;
	switch (driveMode)
	{
	case eDriveMode_Car:
		materials = 5;
		break;
	case eDriveMode_Plane:
		materials = 0x10009;
		break;
	case eDriveMode_Boat:
		materials = 0x80005;
		break;
	}
	if (allStar != 0)
	{
		materials |= CollisionMaterial_AllStarOnly;
	}
	return materials;
}

void RacerCollisionListener::Reset(unsigned int full)
{
	m_impactAngle = 0.0f;
	m_impactSpeed = 0;
	m_numContacts = 0;
	m_vehicleHit = kHit_None;
	m_inContact = 0;
	m_shuntDirection = kShunt_None;
	m_shuntSeverity = 0;
	m_previousHitMaterials = m_hitMaterials;
	m_hitMaterials = 0;
	m_hitSurface = 0;
	m_respotOnHardHit = 0;
	m_ignoreRacerCollisions = 0;
	m_sustainedContact = 0;
	m_numNormals = 0;
	if (full == 0)
	{
		return;
	}

	m_previousHitMaterials = 0;
	RacerCollisionResponseBase* const response = m_pResponse;
	if (response != 0)
	{
		response->Reset();
	}
	m_sinceContact = 0.0f;
	m_contactTime = 0.0f;

	memset(&m_normals[0], 0, 8 * sizeof(SlSimdMath::SlVector4));
	m_numNormals = 0;
}

void RacerCollisionListener::OnPreIntegrate(float dt)
{
	if (m_inContact != 0)
	{
		m_sinceContact = 0.0f;
	}
	m_contactTime = m_sinceContact > kContactGrace ? 0.0f : m_contactTime + dt;
	RacerCollisionResponseBase* const response = m_pResponse;
	if (response != 0)
	{
		response->Update(dt, m_pBody);
		m_pResponse->m_threshold = m_contactTime;
	}
	RacerTickHits_Keep(this);
	Reset(0);
	if (m_inContact == 0)
	{
		m_sinceContact += dt;
	}
}

void RacerCollisionListener::OnPostSolve(SlCollisionResult* result, const SlBodyTimeStep& step)
{
	if (m_pResponse != 0)
	{
		m_pResponse->OnPostSolve(result, m_pBody, step);
	}
}

RacerCollisionResponsePlane* RacerCollisionListener::GetPlaneResponse()
{
	if (m_pResponse != 0)
	{
		// the vehicle type the response is for
		if (m_pResponse->GetType() == eVehicleType_Plane)
		{
			return static_cast<RacerCollisionResponsePlane*>(m_pResponse);
		}
	}
	return 0;
}

RacerCollisionResponseBoat* RacerCollisionListener::GetBoatResponse()
{
	if (m_pResponse != 0)
	{
		// the vehicle type the response is for
		if (m_pResponse->GetType() == eVehicleType_Boat)
		{
			return static_cast<RacerCollisionResponseBoat*>(m_pResponse);
		}
	}
	return 0;
}

void RacerCollisionListener::OnAddPoint(SlCollisionPoint* point)
{
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(m_pBody);
	if (racer == 0)
	{
		return;
	}
	unsigned int materials = point->m_material[0];
	if ((materials & CollisionMaterial_Slow) != 0 && (materials & CollisionMaterial_Walls) != 0)
	{
		materials &= ~CollisionMaterial_Walls;
	}
	if ((GetVehicleInterestedCollisionMaterials(racer) & materials & 0xFFFFFFFE) != 0 && m_numNormals < 8)
	{
		// the normal, pointing away from what was hit
		SlSimdMath::SlVec normal(point->m_normal);
		if (m_pBody == point->m_pObjectB)
		{
			normal = normal * SlSimdMath::SlVec(g_SlVector4_NegativeOne);
		}
		normal.Store(m_normals[m_numNormals]);
		++m_numNormals;
	}
}

void RacerCollisionListener::UpdateVehicleToVehicleCollisionGameplay(SlCollisionPoint* point, eCollisionSeverity&,
	eCollisionDirn&)
{
	Race_GameTypeBase* const gameType = RaceHandler::m_pGameType;
	// reported once per pair (by the body that is "A"), and only by the host
	if (m_pBody == point->m_pObjectB || gameType == 0 ||
		(Network_IsNetworkGame() && !Network_AmIHost()))
	{
		return;
	}

	Racer* const racerA = RaceHandler::GetCarWithPhysicsBody(point->m_pObjectA->GetAsPhysicsBody());
	Racer* const racerB = RaceHandler::GetCarWithPhysicsBody(point->m_pObjectB->GetAsPhysicsBody());
	if (racerA == 0 || racerB == 0)
	{
		return;
	}
	if (gameType->GetInterestedInVehicularCollision() != 0)
	{
		RaceHandler::m_pGameType->ProcessVehicleTovehicleCollision(racerA, racerB);
	}
	if (RaceHandler::m_pGameSecondaryType != 0 && RaceHandler::m_pGameSecondaryType->GetInterestedInVehicularCollision() != 0)
	{
		RaceHandler::m_pGameType->ProcessVehicleTovehicleCollision(racerA, racerB);
	}
}

RacerCollisionListener::RacerCollisionListener(SlBody& body, int kind, Racer* racer)
{
	m_pBody = &body;
	m_vehicleKind = kind;
	m_hitMaterials = 0;
	m_pResponse = 0;
	if (kind == eVehicleType_Car)
	{
		m_pResponse = new (16) RacerCollisionResponseCar(racer);
	}
	else if (kind == eVehicleType_Boat)
	{
		m_pResponse = new (16) RacerCollisionResponseBoat(racer);
	}
	else if (kind == eVehicleType_Plane)
	{
		m_pResponse = new (16) RacerCollisionResponsePlane(racer);
	}
	Reset(1);
}

RacerCollisionListener::~RacerCollisionListener()
{
	g_RacerTickHits.erase(this);
	g_RacerHeldHits.erase(this);
	if (m_pResponse != 0)
	{
		delete m_pResponse;
	}
	m_pBody = 0;
}

// each contact point of the result is vetted before the solver sees it.
// - Under the 0x40 status a point of only the 0x600000 materials pushes nothing.
// - A "ghost" body (user flag 0x40000) pushes nothing on the other side (with no other body, on
//   its own side).
// - A soft barrier hit on the track or wall: under the shield status (8) the shield is hit at the
//   point; otherwise (not under 0x40) the racer slows down by the barrier's kind and the animation
//   service plays the hit reaction.
// - Between two vehicles the hit is ignored while either is in an immune state (both keep their
//   minimal immunity); otherwise materials the racer is not interested in are ignored.
// - The vehicle kind adjusts the point: a plane always counts as forced; a boat's point facing up
//   loses its bounce and friction (not reported); a car's tagged point is not reported, a
//   material-1 point is forced.
// - Material 0x20 respots the racer (unless teleporting) and, without track or wall, is ignored.
// An ignored point pushes nothing (dark debug colour). Otherwise every vehicle body on the point
// drops its barrel-roll offset against the normal (from its side), the materials are gathered and
// the point is classified: a vehicle-to-vehicle hit (1), a hit while driving into the track or
// wall (2) or any other (3). When the racer is not under 0x40 and the point is reported: the
// direction (front / back / left / right from the body's axes), the impact angle and speeds and the
// severity (against the soft and medium speeds; a hard hit respots the racer when that is on). The
// hardest reported point is kept. After the response's set-up, the kept point is copied; a fresh
// contact on the track or wall (or vehicle-to-vehicle) shakes the camera along the body's velocity,
// scaled by the impulse (vehicle-to-vehicle) or the impact speed. A soft or medium shunt ends the
// stunt in progress (except in the air mode).
void RacerCollisionListener::OnPreSolveSetup(SlCollisionResult* result, const SlBodyTimeStep& step)
{
	using namespace SlSimdMath;
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(m_pBody);
	if (racer == 0)
	{
		return;
	}
	SlCollisionPoint* hardest = 0;
	const RacerParams* const params = GameDatabase::m_pRacerParams;
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		SlCollisionPoint* const point = &result->m_points.m_pData[i];
		if ((racer->m_statusController.m_activeStatusMask & status_AllStar) == 0 && (point->m_material[0] & CollisionMaterial_AllStarOnly) != 0 &&
			(point->m_material[0] & ~CollisionMaterial_AllStarOnly) == 0)
		{
			point->m_impulseScale[0] = 0.0f;
			point->m_impulseScale[1] = 0.0f;
			point->m_impulseScale[2] = 0.0f;
			point->m_impulseScale[3] = 0.0f;
			continue;
		}
		SlBody* const bodyA = point->m_pObjectA->GetAsPhysicsBody();
		SlBody* const bodyB = point->m_pObjectB->GetAsPhysicsBody();
		const int vehicleA = (bodyA != 0 && (bodyA->m_userFlags & kBodyUser_Vehicle) != 0);
		const int vehicleB = (bodyB != 0 && (bodyB->m_userFlags & kBodyUser_Vehicle) != 0);
		const int vehicleToVehicle = (vehicleA != 0 && vehicleB != 0);
		unsigned int materials = point->m_material[0] & ~CollisionMaterial_PlaneAvoid;
		unsigned int softened = 0;
		int ignored = 0;
		int reported = 1;
		int forced = 0;
		if (racer->IsHumanControlled() && racer->m_pRacerStats->m_fruitItem == static_cast<int>(kStats_Stuntless))
		{
			softened = 1;
		}
		const bool ghostA = bodyA != 0 && (bodyA->m_userFlags & kBodyUser_Chain) != 0;
		const bool ghostB = bodyB != 0 && (bodyB->m_userFlags & kBodyUser_Chain) != 0;
		if (ghostA && bodyB != 0)
		{
			point->m_impulseScale[3] = 0.0f;
			point->m_impulseScale[1] = 0.0f;
			continue;
		}
		if (ghostA || ghostB)
		{
			point->m_impulseScale[2] = 0.0f;
			point->m_impulseScale[0] = 0.0f;
			continue;
		}

		if ((materials & CollisionMaterial_Slow) != 0 && (materials & CollisionMaterial_Walls) != 0)
		{
			materials &= ~CollisionMaterial_Walls;
			const unsigned int status = racer->m_statusController.m_activeStatusMask;
			if ((status & status_Shield) != 0)
			{
				if (RaceHandler::m_pWorld != 0)
				{
					SlVector4 at;
					if (vehicleA == 0)
					{
						at = point->m_worldA;
					}
					else
					{
						at = point->m_worldB;
					}
					RaceHandler::m_pWorld->m_pWeaponManager->ShieldHit(racer, 0, at, 0);
				}
			}
			else if ((status & status_AllStar) == 0)
			{
				SlowdownSeverity kind;
				kind.m_value = (materials & CollisionMaterial_SlowHeavy) != 0 ? SlowdownSeverity::kSeverity_Heavy
					: ((materials & CollisionMaterial_SlowMedium) != 0 ? SlowdownSeverity::kSeverity_Medium : SlowdownSeverity::kSeverity_Light);
				racer->StartRacerSlowDown(kind, softened, SlowdownOriginator_None);
				RacerAnimation* const animation = static_cast<RacerAnimation*>(racer->m_services.GetService(ServiceHash_RACERANIMATION));
				if (animation != 0)
				{
					animation->m_reaction = RacerAnimation::kReaction_Electrocuted;
					animation->m_reactionTimer = 1.0f;
				}
			}
		}
		if (vehicleToVehicle == 0)
		{
			if (materials == 0)
			{
				ignored = 1;
			}
			else if ((materials & GetVehicleInterestedCollisionMaterials(racer)) == 0)
			{
				ignored = 1;
			}
		}
		else
		{
			Racer* const racerA = RaceHandler::GetCarWithPhysicsBody(bodyA);
			Racer* const racerB = RaceHandler::GetCarWithPhysicsBody(bodyB);
			if (racerB != 0 && racerA != 0 &&
				((racerB->m_statusController.m_activeStatusMask & status_Ghost) != 0 || (racerA->m_statusController.m_activeStatusMask & (status_Immune | status_Ghost)) != 0 ||
					(racerB->m_statusController.m_activeStatusMask & status_Immune) != 0))
			{
				ignored = 1;
				racerA->SetKeepMinimalImmunity();
				racerB->SetKeepMinimalImmunity();
			}
		}

		switch (m_vehicleKind)
		{
		case eVehicleType_Boat:
			if (g_RacerCollisionListener_k_PLANE_UNDERSIDE_DOT < Dot3(SlVec(point->m_normal), SlVec(m_pBody->m_shapeTransform.row[1])).X())
			{
				reported = 0;
				point->m_friction = 0.0f;
				forced = 1;
				point->m_restitution = 0.0f;
			}
			// fall through
		case eVehicleType_Car:
			if (point->m_userTag != 0)
			{
				reported = 0;
				forced = 1;
			}
			if ((point->m_material[0] & CollisionMaterial_Ground) != 0)
			{
				forced = 1;
			}
			break;
		case eVehicleType_Plane:
			forced = 1;
			break;
		}
		if (m_contactTime > 0.1f)
		{
			m_sustainedContact = 1;
		}
		if ((materials & CollisionMaterial_Respot) != 0)
		{
			if (!racer->IsInTeleportState(0))
			{
				racer->RequestRespot(RespotReason_Hazard, eDriveMode_Any, 0xFFFFFFFF);
			}
			if ((materials & CollisionMaterial_Walls) == 0)
			{
				point->m_impulseScale[0] = 0.0f;
				point->m_impulseScale[1] = 0.0f;
				point->m_impulseScale[2] = 0.0f;
				point->m_impulseScale[3] = 0.0f;
				point->m_debugColour = SlColourStatic<SlColourRGBA>::BLACK_AOVR8.m_packed;
				continue;
			}
		}
		if (ignored != 0)
		{
			point->m_impulseScale[0] = 0.0f;
			point->m_impulseScale[1] = 0.0f;
			point->m_impulseScale[2] = 0.0f;
			point->m_impulseScale[3] = 0.0f;
			point->m_debugColour = SlColourStatic<SlColourRGBA>::BLACK_AOVR8.m_packed;
			continue;
		}

		SlBody* const bodies[2] = { bodyA, bodyB };
		for (unsigned int side = 0; side < 2; ++side)
		{
			SlBody* const body = bodies[side];
			if (body == 0)
			{
				continue;
			}
			// the barrel roll of a vehicle body (a car, boat or plane), none for any other body
			SlBarrelRoll* roll = 0;
			const unsigned int flags = body->m_userFlags;
			if ((flags & kBodyUser_Car) != 0)
			{
				roll = &static_cast<CarPhysics*>(body)->m_barrelRoll;
			}
			else if ((flags & kBodyUser_Boat) != 0)
			{
				roll = &static_cast<BoatPhysics*>(body)->m_barrelRoll;
			}
			else if ((flags & kBodyUser_Plane) != 0)
			{
				roll = &static_cast<SlAeroplane*>(body)->m_barrelRoll;
			}
			if (roll != 0)
			{
				SlVector4 normal;
				normal = point->m_normal;
				if (side == 1)
				{
					(SlVec(normal) * SlVec(g_SlVector4_NegativeOne)).Store(normal);
				}
				roll->DropOffsetAgainst(&normal);
			}
		}

		float angle = 0.0f;
		float impactSpeed = 0.0f;
		float bodySpeed = 0.0f;
		m_hitMaterials |= materials;
		unsigned int direction = kShunt_None;
		int severity = 0;
		unsigned int kind = kHit_Other;
		if (vehicleA == vehicleB)
		{
			kind = kHit_Vehicle;
			if (m_ignoreRacerCollisions != 0)
			{
				point->m_impulseScale[0] = 0.0f;
				point->m_impulseScale[1] = 0.0f;
				point->m_impulseScale[2] = 0.0f;
				point->m_impulseScale[3] = 0.0f;
				continue;
			}
		}
		Racer* const self = RaceHandler::GetCarWithPhysicsBody(m_pBody);
		if (self != 0 && (self->m_statusController.m_activeStatusMask & status_AllStar) != 0)
		{
			reported = 0;
		}
		else if (reported != 0)
		{
			if (kind != kHit_Vehicle && (materials & CollisionMaterial_Walls) != 0)
			{
				kind = kHit_Surface;
				// driving away from the surface: a contact, not a hit
				SlVec normal(point->m_normal);
				const SlBody* moving = bodyA;
				if (vehicleB != 0)
				{
					normal = normal * SlVec(g_SlVector4_NegativeOne);
					moving = bodyB;
				}
				if (Dot3(SlVec(moving->m_velocity.m_linear), normal).X() > 0.0f)
				{
					++m_numContacts;
					continue;
				}
			}
			m_inContact = 1;
			if (kind != kHit_None)
			{
				m_sustainedContact = (m_sustainedContact != 0 || forced != 0);
				const SlBody* const body = m_pBody;
				const SlVec normal(point->m_normal);
				SlVector4 side;
				SlVector4 front;
				Dot3Splat(SlVec(body->m_worldTransform.row[0]), normal).Store(side);
				Dot3Splat(SlVec(body->m_worldTransform.row[2]), normal).Store(front);
				if (front.X() > 0.7f)
				{
					direction = kShunt_Back;
				}
				else if (front.X() < -0.7f)
				{
					direction = kShunt_Front;
				}
				else if (side.X() < 0.0f)
				{
					if (side.X() >= -0.98f)
					{
						direction = kShunt_Left;
					}
				}
				else if (side.X() < 0.98f)
				{
					direction = kShunt_Right;
				}
				const float cosine = front.X() < -1.0f ? -1.0f : (front.X() > 1.0f ? 1.0f : front.X());
				angle = kPi - acosf(cosine);
				bodySpeed = fabsf(body->m_velocity.m_linear.X());
				impactSpeed = fabsf(SlPhysicsSolver::GetRelativeVelocity(point));
				if (impactSpeed > params->m_collision.m_maxSpeedForSoftCollisionMph * kMphToMetresPerSecond)
				{
					severity = 1;
					if (!(params->m_collision.m_maxSpeedForMedCollisionMph * kMphToMetresPerSecond > impactSpeed))
					{
						severity = 2;
					}
				}
				else
				{
					severity = 0;
				}
				if (m_respotOnHardHit != 0 && severity >= 1)
				{
					racer->RequestRespot(RespotReason_Crashed, eDriveMode_Any, 0xFFFFFFFF);
				}
			}
		}
		if (kind == kHit_Vehicle && point->m_userTag != m_pBody)
		{
			eCollisionSeverity hitSeverity;
			eCollisionDirn hitDirection;
			UpdateVehicleToVehicleCollisionGameplay(point, hitSeverity, hitDirection);
		}
		if (reported != 0 &&
			(m_numContacts == 0 || severity > static_cast<int>(m_shuntSeverity) ||
				(severity == static_cast<int>(m_shuntSeverity) && m_impactSpeed < impactSpeed)))
		{
			m_vehicleHit = kind;
			m_shuntDirection = direction;
			m_shuntSeverity = severity;
			m_impactAngle = angle * kRadiansToDegrees;
			hardest = point;
			m_impactSpeed = impactSpeed;
			m_impactBodySpeed = bodySpeed;
			m_hitSurface = point->m_material[1];
		}
		++m_numContacts;
	}

	if (m_pResponse != 0)
	{
		m_pResponse->Process(result, m_pBody, step);
	}
	if (hardest == 0)
	{
		return;
	}
	m_lastPoint = *hardest;
	if (m_contactTime < 0.1f)
	{
		unsigned int shakeMaterials = 0xC;
		if (m_vehicleKind == 1)
		{
			shakeMaterials = 0x20C;
		}
		SlBody* const lastA = m_lastPoint.m_pObjectA->GetAsPhysicsBody();
		SlBody* const lastB = m_lastPoint.m_pObjectB->GetAsPhysicsBody();
		const bool vehicleA = lastA != 0 && (lastA->m_userFlags & kBodyUser_Vehicle) != 0;
		const bool vehicleB = lastB != 0 && (lastB->m_userFlags & kBodyUser_Vehicle) != 0;
		const int vehicleToVehicle = (vehicleA && vehicleB);
		if ((m_lastPoint.m_material[0] & shakeMaterials) != 0 || vehicleToVehicle != 0)
		{
			const GameCamera* const cameras = racer->m_pGameCamera;
			SlCameraSubject* const subject = cameras->m_pCameras[cameras->m_type]->m_pSubject;
			subject->m_shake = racer->GetPhysicsBody()->m_velocity.m_linear;
			Normalise3(SlVec(subject->m_shake)).Store(subject->m_shake);
			if (vehicleToVehicle != 0)
			{
				SlPhysicsSolverContactConstraint contact;
				contact.Setup(&m_lastPoint, step);
				const float impulse = fabsf(contact.m_normal.m_targetImpulse);
				float scale;
				if (m_pBody == lastA)
				{
					const float push = lastA->m_inverseMass * impulse;
					scale = push * m_lastPoint.m_impulseScale[0];
				}
				else
				{
					const float push = lastB->m_inverseMass * impulse;
					scale = push * m_lastPoint.m_impulseScale[1];
				}
				(SlVec::Splat(scale) * SlVec(subject->m_shake)).Store(subject->m_shake);
			}
			else
			{
				(SlVec::Splat(m_impactSpeed) * SlVec(subject->m_shake)).Store(subject->m_shake);
			}
		}
	}
	else
	{
		return;
	}
	if ((m_shuntSeverity == 1 || m_shuntSeverity == 2) && racer->GetIsPerformingStunt() != 0 &&
		racer->m_driveMode != eDriveMode_Plane)
	{
		racer->InvalidateCurrentStunt(0);
	}
}
