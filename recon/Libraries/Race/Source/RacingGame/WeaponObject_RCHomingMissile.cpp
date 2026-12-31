#include "WeaponObject.h"
#include "GameEffectsManager.inl"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SmsMsgParam.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "GameEffectVapourTrail.h"
#include "SeCore/Common/SePtrBase.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/Race/Source/User.h"
#include "WeaponHelpers.h"
#include "WeaponHomingChaseMode.h"
#include "WeaponLaunchProperties.h"
#include "WeaponObject_RCHomingMissile.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/WeaponSetup_RCHomingMissile.h"
#include "WeaponTargetAquisition.h"
#include "RCHomingVarients.h"
#include "WeaponSurfaceTypes.h"
#include "Libraries/Race/Source/World.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/WeaponFx.h"
#include "WeaponFxClasses.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SlCore/Common/SlColourStatic.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <new>
#include "Libraries/Race/Source/GenHashTable_TextHashes.h"
#include "SeCore/Common/SeTickRate.h"

// Set-up and tracking. The setup of the missile's variant (the launch kind) gives the
// weapon's timings and, by drive mode, the vehicle setup (land, air, water). The travel timer
// eases the forward travel along an arc sine.
// On the racing line (launch kinds 0 and 1) the weapon follows its target's racing line, its
// tracker follows its position and the missile's location copies the tracker's and is put on the surface.

namespace
{
	const double kTravelTime = -3.0;

	const float kSplineLookAhead = 20.0f;

	const float kTargetPointDistance = 20.0f;

	const float kAirSurfaceDelay = 3.0f;

	const float kTrailFadeTime = 2.0f;

	// The name's hash of the model in the racer's main effects, in the column with this hash; 0 if none.
	int GetVehicleModelDefinitionUid(Racer* racer, unsigned int column)
	{
		const WeaponFx::FxDefinitionGroup* const group = WeaponFx::GetDefinitionGroupForRacer(*racer, WeaponFx::FxDefinitionType_RCVehicle);
		if (group != 0 && group->GetDefinition(WeaponFx::Context_Main) != 0)
		{
			const WeaponFx::FxDefinition* const definition = group->GetDefinition(WeaponFx::Context_Main);
			for (unsigned int i = 0; i < definition->m_assets.size(); ++i)
			{
				WeaponFx::FxAsset& asset = const_cast<WeaponFx::FxAsset&>(definition->m_assets[i]);
				if (asset.m_column.GetHash() == column && asset.m_type == WeaponFx::AssetType_Model)
				{
					return asset.m_name.GetHash();
				}
			}
		}
		return 0;
	}
}

unsigned int CarHash = FNVHASH_Car;  // 0x00B929B4 the vehicle model of m_pEffectA
unsigned int BoatHash = FNVHASH_Boat;  // 0x00B929B8 the vehicle model of m_pEffectB
unsigned int PlaneHash = FNVHASH_Plane;  // 0x00B929BC the vehicle model of m_pEffectC

void WeaponObject_RCHomingMissile::UpdateChaseMode(float dt)
{
	if (m_setup.m_travelForwardsDuration > 0.0f)
	{
		return;
	}
	if (m_launchKind != RCHomingVarients_Normal)
	{
		return;
	}
	unsigned int evaded = 0;
	const unsigned int result = m_chaseMode.Update(dt, m_velocity,
		m_speed, m_matrix, evaded);
	if (evaded == 0 && result == 0)
	{
		return;
	}
	m_pWeaponObject->m_targetting.EvadeCurrentTarget(0, evaded);
}

float WeaponObject_RCHomingMissile::GetDistanceToTarget(Racer* racer)
{
	const int kind = m_launchKind;
	if (kind == RCHomingVarients_Normal || kind == RCHomingVarients_Rear)
	{
		return m_pWeaponObject->m_tracker.GetTrackDistTo(&racer->m_lineTracker);
	}
	const SlSimdMath::SlVec position(racer->GetPhysPosition());
	return SlSimdMath::Sqrt(SlSimdMath::LengthSq3(position - SlSimdMath::SlVec(m_pWeaponObject->m_pOwnerRacer->GetPhysPosition()))).X();
}

// On land and water: a ray from the missile's position down the line's up finds the
// surface (the point is returned); its normal, unless it is almost perpendicular to the up row
// (|cos| < 0.001: then the line's up), is the up of the frame stored in rows.
int WeaponObject_RCHomingMissile::HitGround(SlSimdMath::SlVector4& point, SlSimdMath::SlMatrix4& m)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0;
	}
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 0.0f).Store(&point.X());
	SlSimdMath::SlVector4 lineUp;
	GetTrackUp(&lineUp);
	const SlSimdMath::SlVec up(lineUp);
	const SlSimdMath::SlVector4 down = SlSimdMath::SlVec(_mm_xor_ps(SlSimdMath::SignMask().m, up.m));
	const SlSimdMath::SlVector4 reach = SlSimdMath::SimdFloat(1.05f);
	const SlSimdMath::SlVector4 back = SlSimdMath::SimdFloat(-1.0f);
	SlSimdMath::SlVector4 normal;
	if (m_pWeaponObject->GetSurfacePoint(m_matrix.row[3], down, reach, back, point, normal) == 0)
	{
		return 0;
	}
	SlSimdMath::SlVec surfaceUp = SlSimdMath::Normalise3(SlSimdMath::SlVec(normal));
	const float cosine = SlSimdMath::Abs(SlSimdMath::Dot3(surfaceUp, SlSimdMath::SlVec(m_matrix.row[1]))).X();
	if (cosine <SlSimdMath::SlVec(SlSimdMath::SimdFloat(0.001f)).X())
	{
		surfaceUp = up;
	}
	const SlSimdMath::SlVec side = SlSimdMath::Normalise3(SlSimdMath::Cross3(surfaceUp, SlSimdMath::SlVec(m_matrix.row[2])));
	const SlSimdMath::SlVec ahead = SlSimdMath::Normalise3(SlSimdMath::Cross3(side, surfaceUp));
	side.Store(&m.row[0].X());
	surfaceUp.Store(&m.row[1].X());
	ahead.Store(&m.row[2].X());
	return 1;
}

void WeaponObject_RCHomingMissile::UpdateRacingLineOffset(float deltaTime)
{
	m_setup.m_turnToRacingLineDelay -= deltaTime;
	if (m_setup.m_turnToRacingLineDelay < 0.0f)
	{
		// ease the offset back to the middle of the line
		const float kReturnSpeed = 5.0f;  // a second (the original's twelfth a step)
		if (m_lineOffset > 0.0f)
		{
			m_lineOffset -= kReturnSpeed * deltaTime;
			if (m_lineOffset < 0.0f)
			{
				m_lineOffset = 0.0f;
			}
		}
		else
		{
			m_lineOffset += kReturnSpeed * deltaTime;
			if (m_lineOffset > 0.0f)
			{
				m_lineOffset = 0.0f;
			}
		}
	}
}

int WeaponObject_RCHomingMissile::GetTargetSplinePoint(SlSimdMath::SlVector4& point)
{
	if (m_pWeaponObject == 0 || m_pWeaponObject->m_tracker.m_location.m_pLine == 0)
	{
		return 0;
	}
	NavRacingLineLocation location;
	m_pWeaponObject->m_tracker.GetPointDownRacingLine(kSplineLookAhead, &location, &m_lineOffset, 0, 0);
	const SlSimdMath::SlVector4& surface = location.LocalToWorldSurface()->m_position;
	point = surface;
	return 1;
}

void WeaponObject_RCHomingMissile::UpdateTargets(float dt)
{
	if (m_pWeaponObject != 0)
	{
		m_pWeaponObject->m_targetting.m_forward = m_matrix.row[2];
		m_pWeaponObject->m_targetting.Update(dt);
		m_chaseMode.SetTarget(m_pWeaponObject->m_targetting.m_pTarget);
	}
}

void WeaponObject_RCHomingMissile::UpdateSurfaceOrientation()
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
	case eDriveMode_Boat:
		UpdateLandWaterOrientation();
		break;
	case eDriveMode_Plane:
		UpdateAirOrientation();
		break;
	default:
		break;
	}
}

void WeaponObject_RCHomingMissile::StartBoostParticle()
{
	if (m_pBoostParticles != 0)
	{
		m_pBoostParticles->Restart();
		m_pBoostParticles->Start(0.0f);
	}
}

void WeaponObject_RCHomingMissile::UpdateParticles()
{
	if (m_boostStarted == 0 && m_boostDelay < 0.0f)
	{
		m_boostStarted = 1;
		StartBoostParticle();
	}
}

void WeaponObject_RCHomingMissile::UpdatePosition()
{
	if (m_pWeaponObject != 0)
	{
		(SlSimdMath::SlVec(m_velocity) + SlSimdMath::SlVec(m_pWeaponObject->m_position)).Store(m_pWeaponObject->m_position);
	}
}

void WeaponObject_RCHomingMissile::UpdateCollision()
{
	if (m_pWeaponObject != 0)
	{
		SlSimdMath::SlVector4 zero;
		SlSimdMath::SlVec(SlSimdMath::cZero).Store(zero);
		m_pWeaponObject->CheckCollision(0, zero, 0);
	}
}

int WeaponObject_RCHomingMissile::GetTargetPointInZDirection(SlSimdMath::SlVector4& point)
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0;
	}
	const SlSimdMath::SlVector4& forward = m_matrix.row[2];
	const SlSimdMath::SlVector4& position = weapon->m_position;
	(SlSimdMath::SlVec(forward) * kTargetPointDistance + SlSimdMath::SlVec(position)).Store(point);
	return 1;
}

void WeaponObject_RCHomingMissile::UpdateMatchSpeed()
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	Racer* const owner = weapon->m_pOwnerRacer;
	if (owner == 0)
	{
		return;
	}
	const float speed = m_setup.m_matchSpeedMod * SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(owner->GetLinVelocity()))).X();
	m_matchSpeed = speed;
	if (m_setup.m_matchSpeedMin > speed)
	{
		m_matchSpeed = m_setup.m_matchSpeedMin;
	}
}

void WeaponObject_RCHomingMissile::Detonate_RCHomingMissile(Racer* victim)
{
	m_pWeaponObject->Explode(victim);
	m_pWeaponObject->PlaySound(kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	m_pWeaponObject->PlaySound(kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
	m_pWeaponObject->PlaySound(kPlay_PerformAction, AudioNodesType_Weapon, 0, 1);
}

void WeaponObject_RCHomingMissile::SetWeaponObject(WeaponObject* weapon)
{
	m_pWeaponObject = weapon;
	m_chaseMode.m_pWeapon = weapon;
}

int WeaponObject_RCHomingMissile::AllowCollisionWithSurface()
{
	if (m_surfaceTimer > 0.0f)
	{
		return 0;
	}
	return 1;
}

int WeaponObject_RCHomingMissile::AllowLockOn(Racer* racer)
{
	// only racers in the drive mode the vehicle travels in, and never the launcher
	if (racer != 0 && racer != m_chaseMode.m_pLostTarget)
	{
		const int racerMode = racer->m_driveMode;
		if ((racerMode == eDriveMode_Car && m_driveMode == eDriveMode_Car) ||
			(racerMode == eDriveMode_Plane && m_driveMode == eDriveMode_Plane) ||
			(racerMode == eDriveMode_Boat && m_driveMode == eDriveMode_Boat))
		{
			return 1;
		}
	}
	return 0;
}

int WeaponObject_RCHomingMissile::AllowCollisionWithRacer(Racer* racer)
{
	if (m_pWeaponObject->m_targetting.HasBeenEvaded(racer) != 0)
	{
		return 0;
	}
	if (m_chaseMode.m_pLostTarget == racer)
	{
		return 0;
	}
	return 1;
}

int WeaponObject_RCHomingMissile::IsChasing() const
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon != 0 && m_launchKind == RCHomingVarients_Normal && weapon->m_targetting.m_pTarget != 0)
	{
		return m_chaseMode.m_active;
	}
	return 0;
}

// the setup of a variant for a surface: the air block for 1, the water block for 2, else the
// land block
WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* WeaponObject_RCHomingMissile::GetVehicleSetup(RCHomingVarients variant, WeaponSurfaceTypes surface)
{
	WeaponSetup_RCHomingMissile* const setup = WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(variant);
	switch (surface)
	{
	case WeaponSurfaceTypes_Air:
		return &setup->m_plane;
	case WeaponSurfaceTypes_Water:
		return &setup->m_boat;
	default:
		return &setup->m_car;
	}
}

// 0x007E5AD0
int WeaponObject_RCHomingMissile::DetermineVarient(unsigned int backwards)
{
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		return backwards != 0 ? RCHomingVarients_ArenaRear : RCHomingVarients_Arena;
	}
	return backwards != 0 ? RCHomingVarients_Rear : RCHomingVarients_Normal;
}

void WeaponObject_RCHomingMissile::InitialiseNavTracker()
{
	if (m_pWeaponObject != 0)
	{
		m_pWeaponObject->m_tracker.Reset();
		m_pWeaponObject->m_tracker.UpdatePosition(m_pWeaponObject->m_position, 0);
		m_pWeaponObject->InitRacingLine(0);
		m_lineOffset = m_pWeaponObject->m_tracker.GetRacingLineOffset();
	}
}

int WeaponObject_RCHomingMissile::CheckHitVehicle(Racer* racer)
{
	using namespace SlSimdMath;
	if (racer == 0)
	{
		return 0;
	}
	racer->GetLinVelocity();
	const float width = m_setup.m_avoidVolumWidthHieght;
	const SlVector4 local = InverseTransformPoint(racer->GetPhysPosition(), m_matrix);
	if (!(!(width < fabsf(local.X()))))
	{
		return 0;
	}
	return fabsf(local.Y()) < width;
}

float WeaponObject_RCHomingMissile::CalcDistanceToTarget(Racer* racer)
{
	if (racer == 0)
	{
		return 0.0f;
	}
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0.0f;
	}
	if (m_measuresOnTrack == 0)
	{
		const SlSimdMath::SlVec position(racer->GetPhysPosition());
		return SlSimdMath::Sqrt(SlSimdMath::LengthSq3(position - SlSimdMath::SlVec(m_pWeaponObject->m_position))).X();
	}
	const NavRacingLineTracker* const tracker = &weapon->m_tracker;
	if (tracker == 0)
	{
		return 0.0f;
	}
	return tracker->GetTrackDistToMetres(&racer->m_lineTracker);
}

WeaponSetup_RCHomingMissile* WeaponObject_RCHomingMissile::GetDefaultSetup()
{
	return WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(RCHomingVarients_Normal);
}

void WeaponObject_RCHomingMissile::InitialiseMovementVariables(Racer* racer)
{
	using namespace SlSimdMath;
	if (racer == 0 || m_pWeaponObject == 0)
	{
		return;
	}
	const SlVector4 velocity = racer->GetPhysicsBody()->m_velocity.m_linear;
	CopyMatrix(m_matrix, racer->GetPhysicsBody()->m_shapeTransform);
	if (racer->IsDrifting() != 0)
	{
		const float angle = WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(
			static_cast<RCHomingVarients>(m_launchKind))->m_driftLaunchAngle;
		m_matrix.row[2] = WeaponHelpers::GetIdealFireDirection(*racer->GetPhysicsBody(), angle);
	}
	const SlMatrix4& owner = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform;
	TransformPoint(SlVec(m_launchPosition), owner).Store(m_pWeaponObject->m_position);
	if (m_launchKind != RCHomingVarients_Rear && m_launchKind != RCHomingVarients_ArenaRear)
	{
		UpdateMatchSpeed();
		m_boostDelay = m_setup.m_matchSpeedDuration;
	}
	else
	{
		SlVector4& forward = m_matrix.row[2];
		(SlVec::Zero() - forward).Store(forward);
		const float rear = static_cast<float>(m_setup.m_altInitialSpeedMPH * static_cast<double>(kMphToMetresPerSecond));
		m_matchSpeed = rear + Sqrt(Dot3(SlVec(velocity), SlVec(velocity))).X();
		m_boostDelay = -1.0f;
	}
}

void WeaponObject_RCHomingMissile::InitialiseWeaponObject()
{
	if (m_pWeaponObject == 0)
	{
		return;
	}
	m_pWeaponObject->m_collision.m_collides = 1;  // (before the test in the original)
	m_pWeaponObject->m_hitRadius = WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(
			static_cast<RCHomingVarients>(m_launchKind))->m_collisionRadius;
	m_pWeaponObject->m_lifetime = WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(
			static_cast<RCHomingVarients>(m_launchKind))->m_time;
	m_pWeaponObject->m_age = WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(
			static_cast<RCHomingVarients>(m_launchKind))->m_time;
	SlSimdMath::SlVector4& position = m_pWeaponObject->m_position;
	position = g_SlVector4_Zero;
}

void WeaponObject_RCHomingMissile::InitialiseTargetting(WeaponLaunchProperties* properties)
{
	if (properties == 0 || m_pWeaponObject == 0)
	{
		return;
	}
	const int kind = m_launchKind;
	const unsigned int onTrack = (kind == RCHomingVarients_Normal || kind == RCHomingVarients_Rear);
	m_measuresOnTrack = onTrack;
	WeaponObject* const weapon = m_pWeaponObject;
	weapon->m_targetting.Initialise(weapon, onTrack);
	if (m_launchKind == RCHomingVarients_Rear || m_launchKind == RCHomingVarients_ArenaRear)
	{
		m_pWeaponObject->m_targetting.m_forwardTargeting = 0;
	}
	m_pWeaponObject->m_targetting.SetIgnoreRacers(properties);
	const int index = properties->m_targetIndex;
	if (index >= 0 && properties->m_shots == 1)
	{
		Racer* const target = RaceHandler::GetCar(index);
		if (AllowLockOn(target) != 0)
		{
			WeaponObject* const current = m_pWeaponObject;
			current->m_targetting.m_targetPending = 1;
			current->m_targetting.m_pPendingTarget = target;
			const WeaponObject* const from = m_pWeaponObject;
			const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(target->GetPhysPosition()) - from->m_position)).X();
			if (distance < m_setup.m_forceChaseModeActiveDistance)
			{
				m_chaseMode.ForceActiveTarget(target);
			}
		}
	}
	m_pWeaponObject->m_targetting.m_blockingDistance = m_setup.m_boostBreakLockOnDist;
	m_pWeaponObject->m_targetting.m_maxLockDistance = m_setup.m_maxTargetSearchDist;
}

void WeaponObject_RCHomingMissile::UpdateTravelForward(float dt)
{
	const float timer = m_setup.m_travelForwardsDuration - dt;
	m_setup.m_travelForwardsDuration = timer;
	float fraction = static_cast<float>(timer / kTravelTime);
	if (fraction < 0.0f)
	{
		fraction = 0.0f;
	}
	else if (fraction > 1.0f)
	{
		fraction = 1.0f;
	}
	const float angle = static_cast<float>(asin(fraction));
	m_travel = static_cast<float>(angle / static_cast<double>(kHalfPi));
}

void WeaponObject_RCHomingMissile::UpdateMovementType(float)
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0 || m_setup.m_travelForwardsDuration > 0.0f)
	{
		return;
	}
	if (m_launchKind == RCHomingVarients_Normal)
	{
		m_movementType = m_chaseMode.m_active == 1 ? RCHomingMissileMovement_Chase : RCHomingMissileMovement_Free;
		return;
	}
	Racer* const target = weapon->m_targetting.m_pTarget;
	if (target == 0)
	{
		return;
	}
	float distance = GetDistanceToTarget(target);
	if (m_launchKind == RCHomingVarients_Rear || m_launchKind == RCHomingVarients_ArenaRear)
	{
		distance = -distance;
	}
	if (distance >= 0.0f && m_setup.m_turnToTargetThreshold > distance)
	{
		m_movementType = RCHomingMissileMovement_Catch;
	}
}

int WeaponObject_RCHomingMissile::HitWater(SlSimdMath::SlSimdFloat& height, SlSimdMath::SlMatrix4& m)
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0;
	}
	WaterSurfaceProperties water(1);
	const SlSimdMath::SlVector4 reach = SlSimdMath::SimdFloat(0.01f);
	if (Racer::GetWaterProperties(weapon->m_position, SlSimdMath::SimdFloatArg(reach), water) == 0)
	{
		return 0;
	}
	height.m_value = SlSimdMath::SplatY(SlSimdMath::SlVec(water.m_surface)).m;
	const SlSimdMath::SlVec normal(water.m_normal);
	const SlSimdMath::SlVec side = SlSimdMath::Normalise3(SlSimdMath::Cross3(normal, SlSimdMath::SlVec(m_matrix.row[2])));
	const SlSimdMath::SlVec ahead = SlSimdMath::Normalise3(SlSimdMath::Cross3(side, normal));
	side.Store(&m.row[0].X());
	normal.Store(&m.row[1].X());
	ahead.Store(&m.row[2].X());
	return 1;
}

void WeaponObject_RCHomingMissile::UpdateNavTracker()
{
	WeaponObject* weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	const int kind = m_launchKind;
	if (kind == RCHomingVarients_Arena || kind == RCHomingVarients_ArenaRear)
	{
		return;
	}
	if (weapon->m_targetting.m_pTarget != 0)
	{
		weapon->CheckRacingLineChange(weapon->m_targetting.m_pTarget->m_lineTracker.m_location.m_pLine, weapon->m_targetting.m_pTarget->m_lineTracker.m_location.m_segment);
	}
	weapon = m_pWeaponObject;
	weapon->m_tracker.UpdatePosition(weapon->m_position, 0);
	m_location = m_pWeaponObject->m_tracker.m_location;
	m_location.LocalToWorldSurface();
}

const WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* WeaponObject_RCHomingMissile::GetVehicleSetupPtr()
{
	const int driveMode = m_driveMode;
	if (driveMode == eDriveMode_Boat)
	{
		return &WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(
			static_cast<RCHomingVarients>(m_launchKind))->m_boat;
	}
	if (driveMode == eDriveMode_Plane)
	{
		return &WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(
			static_cast<RCHomingVarients>(m_launchKind))->m_plane;
	}
	return &WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(
			static_cast<RCHomingVarients>(m_launchKind))->m_car;
}

void WeaponObject_RCHomingMissile::TurnToTarget_Rear(float distance, WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle& setup)
{
	const int kind = m_launchKind;
	if (kind == RCHomingVarients_Rear || kind == RCHomingVarients_ArenaRear)
	{
		distance = -distance;
	}
	if (distance >= 0.0f && setup.m_turnToTargetThreshold > distance)
	{
		const WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* const surface = GetVehicleSetupPtr();
		if (surface != 0)
		{
			setup.m_steeringYawRate = surface->m_steeringYawRate;
			setup.m_maxPitch = surface->m_maxPitch;
		}
	}
	else if (distance < 0.0f)
	{
		m_movementType = RCHomingMissileMovement_Free;
	}
}

// How far the direction to the target point leans along a row of the missile's matrix:
// the cosine, clamped to [-1, 1] (0 without a weapon object). The up row gives the pitch,
// the side row the yaw.
float WeaponObject_RCHomingMissile::CalculateSteeringPitch() const
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0.0f;
	}
	const float cosine = SlSimdMath::Dot3(SlSimdMath::Normalise3(SlSimdMath::SlVec(m_targetPoint) - SlSimdMath::SlVec(weapon->m_position)),
		SlSimdMath::SlVec(m_matrix.row[1])).X();
	if (cosine < -1.0f)
	{
		return -1.0f;
	}
	if (cosine > 1.0f)
	{
		return 1.0f;
	}
	return cosine;
}

void WeaponObject_RCHomingMissile::UpdateSteeringRollForAir(float dt)
{
	SlSimdMath::SlMatrix4 rotation;
	SlSimdMath::SlMat::Identity().Store(rotation);
	SlMatrix_RotateLocalZ(-m_setup.m_maxRoll * m_speed * GetAirTurnPart(dt), rotation);
	SlSimdMath::Multiply(rotation, SlSimdMath::SlMat(m_matrix)).Store(m_matrix);
}

void WeaponObject_RCHomingMissile::UpdateSteeringRollForWater(float dt)
{
	if (m_pWeaponObject == 0)
	{
		return;
	}
	const float target = -m_setup.m_maxRoll * m_speed;
	if (m_fallSpeed != 0.0f)
	{
		return;
	}
	const float step = m_setup.m_rollRateRPS * m_setup.m_maxRoll * dt;
	if (target >= 0.0f && m_roll < target)
	{
		m_roll += step;
		if (m_roll > target)
		{
			m_roll = target;
		}
	}
	else if (target <= 0.0f && m_roll > target)
	{
		m_roll -= step;
		if (m_roll < target)
		{
			m_roll = target;
		}
	}
	SlSimdMath::SlMatrix4 rotation;
	SlSimdMath::SlMat::Identity().Store(rotation);
	SlMatrix_RotateLocalZ(m_roll, rotation);
	SlSimdMath::Multiply(rotation, SlSimdMath::SlMat(m_matrix)).Store(m_matrix);
}

float WeaponObject_RCHomingMissile::CalculateSteeringYaw() const
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0.0f;
	}
	const float cosine = SlSimdMath::Dot3(SlSimdMath::Normalise3(SlSimdMath::SlVec(m_targetPoint) - SlSimdMath::SlVec(weapon->m_position)),
		SlSimdMath::SlVec(m_matrix.row[0])).X();
	if (cosine < -1.0f)
	{
		return -1.0f;
	}
	if (cosine > 1.0f)
	{
		return 1.0f;
	}
	return cosine;
}

void WeaponObject_RCHomingMissile::UpdateVelocity(float dt)
{
	using namespace SlSimdMath;
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	// the per-frame rates (mph per second to metres per second per frame) as SIMD scalars
	const float acceleration = m_setup.m_acceleration * kMphToMetresPerSecond * 0.016666668f;
	const float deceleration = m_setup.m_avoidDccn * kMphToMetresPerSecond * 0.016666668f;
	const SlVec time = _mm_load_ss(&dt);
	if (m_avoiding == 0)
	{
		const float delay = m_boostDelay - dt;
		m_boostDelay = delay;
		if (delay < 0.0f)
		{
			m_matchSpeed = m_matchSpeed + (SlVec(_mm_load_ss(&acceleration)) * time).X();
			if (m_chaseMode.m_active != 0)
			{
				m_matchSpeed = (1.0f / dt) * Sqrt(LengthSq3(SlVec(m_chaseMode.m_velocity))).X();
			}
		}
		else if (weapon->m_pOwnerRacer != 0)
		{
			UpdateMatchSpeed();
		}
	}
	else
	{
		m_matchSpeed = m_matchSpeed - (SlVec(_mm_load_ss(&deceleration)) * time).X();
		if (m_matchSpeed < m_setup.m_matchSpeedMin)
		{
			m_matchSpeed = m_setup.m_matchSpeedMin;
		}
	}
	const float top = m_setup.m_maxSpeedMPH * kMphToMetresPerSecond;
	if (top < m_matchSpeed)
	{
		m_matchSpeed = top;
	}
	if (m_matchSpeed < 0.0f)
	{
		m_matchSpeed = 0.0f;
	}
	SeAudio_Wwise_ParamControl_InstanceNode* const audio = m_pWeaponObject->m_pAudio;
	if (audio != 0)
	{
		const float share = m_matchSpeed / top > 0.2f ? m_matchSpeed / top : 0.2f;
		audio->SetParameter(AudioGameSyncs::GetRTCP(AudioRTCP_CarEngineRPM), share * 12000.0f);
	}
	m_velocity = SlVec::Splat(m_matchSpeed) * SlVec(m_matrix.row[2]);
	m_velocity = SlVec::Splat(dt) * SlVec(m_velocity);
}

// A track wall hit: the setup of the launch kind may kill the missile on walls. Otherwise
// a contact (the point's first or second, by which object it belongs to) not well below the
// missile (cos to the up row not under -0.15), hit while moving into the wall, pushes the weapon
// object out along the wall normal by its radius; the missile then runs along
// the wall (the side of the normal and the up row facing the target point) and the target point
// moves to the same distance ahead, 1.5 radii off the wall.
void WeaponObject_RCHomingMissile::HandleTrackWallCollision(const SlCollisionPoint& point, const SlCollisionObject& object)
{
	static float offsetMul = 1.5f;  // 0x00B929C0
	using namespace SlSimdMath;
	const WeaponSetup_RCHomingMissile* const setup = WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(static_cast<RCHomingVarients>(m_launchKind));
	if (setup->m_explodeOnWallCollsion != 0)
	{
		m_pWeaponObject->SetKill(0);
		return;
	}
	const SlVector4& contact = &object == point.m_pObjectA ? point.m_worldA : point.m_worldB;
	const SlVec toContact = SlVec(contact) - SlVec(m_pWeaponObject->m_position);
	const SlVec direction = Normalise3(toContact);
	if (AllLess(SplatX(Dot3(direction, SlVec(m_matrix.row[1]))), SlVec::Splat(-0.15f)))
	{
		return;
	}
	const SlVec normal = SlVec(point.m_normal);
	if (Dot3(SlVec(m_velocity), normal).X() > SlVec(_mm_set_ss(0.0f)).X())
	{
		return;
	}
	const SlVec toTarget = SlVec(m_targetPoint) - SlVec(m_pWeaponObject->m_position);
	const SlVec distance = Sqrt(LengthSq3(toTarget));
	const SlVec pushed = SlVec::Splat(m_pWeaponObject->m_hitRadius) * normal + SlVec(contact);
	m_pWeaponObject->m_position = pushed;
	SlVec side = Normalise3(Cross3(SlVec(point.m_normal), SlVec(m_matrix.row[1])));
	const float facing = Dot3(side, toTarget).X();
	if (facing < 0.0f)
	{
		side = SlVec::Zero() - side;
	}
	const float offset = m_pWeaponObject->m_hitRadius * offsetMul;
	const SlVec aim = SetW(SplatX(distance) * side + pushed + SlVec::Splat(offset) * SlVec(point.m_normal), SlVec(cOne));
	m_targetPoint = aim;
	m_steerGoal = aim;
	m_matrix.row[2] = side;
	m_matrix.row[0] = Cross3(SlVec(m_matrix.row[2]), SlVec(m_matrix.row[1]));
	m_matrix.row[1] = Cross3(SlVec(m_matrix.row[0]), SlVec(m_matrix.row[2]));
	m_matrix.row[3] = pushed;
}

void WeaponObject_RCHomingMissile::ProcessTransform(TriggerPhantomCollisionListener* listener)
{
	if (listener == 0)
	{
		return;
	}
	const TriggerPhantomInstanceNode* const gate = listener->m_pObject;
	if (gate == 0 || gate->m_messageHashes == 0)
	{
		return;
	}

	// the gate's transform types pick the drive mode the vehicle continues in
	const unsigned int* const hashes = gate->m_messageHashes;
	for (int i = 0; i < 8; ++i)
	{
		if (hashes[i] == HASH_TransformPlane)
		{
			m_driveMode = eDriveMode_Plane;
		}
		else if (hashes[i] == HASH_TransformBoat)
		{
			m_driveMode = eDriveMode_Boat;
		}
		else if (hashes[i] == HASH_TransformCar)
		{
			m_driveMode = eDriveMode_Car;
		}
	}
}

void WeaponObject_RCHomingMissile::OnRacerEvade(Racer* racer, unsigned int destroyed, unsigned int award)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0 || racer == 0)
	{
		return;
	}

	if (destroyed == 0)
	{
		// the vehicle drives on without a target
		m_movementType = RCHomingMissileMovement_Free;
		weapon->m_lifetime = weapon->m_age;
		if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote && award == 1)
		{
			SMS::MsgParam weaponType(KWPN_RC_HOMING_MISSILE);
			racer->HandleScoringMessage(HASH_Score_TechnicalEvaded, &weaponType, 1);
			::User* const user = racer->m_pUser;
			if (user != 0 && user->m_tutorialShown == TUTORIAL_EVASION_AIR)
			{
				user->SetTutorialState(TUTORIAL_EVASION_AIR, 1);
			}
		}
	}
	else
	{
		weapon->SetKill(0);
		if (racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI && racer->m_control != EControlType_Remote && award != 0)
		{
			racer->HandleScoringMessage(HASH_Score_TechnicalBlocked, 0, 1);
			::User* const user = racer->m_pUser;
			if (user != 0 && user->m_tutorialShown == TUTORIAL_BLOCKING)
			{
				user->SetTutorialState(TUTORIAL_BLOCKING, 1);
			}
		}
	}
}

void WeaponObject_RCHomingMissile::UpdateRacerAvoid(float)
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	Racer* const target = weapon->m_targetting.m_pTarget;
	if (target == 0)
	{
		return;
	}
	int blocked = 0;
	if (weapon->m_pOwnerRacer != 0)
	{
		const SlSimdMath::SlVec targetDistance = SlSimdMath::SlVec::Splat(CalcDistanceToTarget(target));
		for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
		{
			if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
			{
				continue;
			}
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer == 0 || racer == m_pWeaponObject->m_pOwnerRacer || racer == target)
			{
				continue;
			}
			const SlSimdMath::SlVec distance = SlSimdMath::SlVec::Splat(CalcDistanceToTarget(racer));
			if (SlSimdMath::AllLess(SlSimdMath::SlVec::Zero(), distance) && SlSimdMath::AllLess(distance, targetDistance) &&
				SlSimdMath::AllLess(distance, SlSimdMath::SlVec::Splat(m_setup.m_maxAvoidLookAhead)) && CheckHitVehicle(racer))
			{
				blocked = 1;
				break;
			}
		}
	}
	if (m_avoiding != 0 && blocked == 0)
	{
		m_avoiding = 0;
	}
	else if (m_avoiding == 0 && blocked != 0)
	{
		m_avoiding = 1;
	}
}

void WeaponObject_RCHomingMissile::Reset()
{
	m_matrix = sSlMatrix4Identity;
	m_speed = 0.0f;
	m_pitch = 0.0f;
	m_velocity = g_SlVector4_Zero;
	m_targetPoint = g_SlVector4_Zero;
	m_steerGoal = g_SlVector4_Zero;
	m_matchSpeed = 0.0f;
	m_fallSpeed = 0.0f;
	m_pParticlesA = 0;
	m_pParticlesB = 0;
	m_pParticlesC = 0;
	m_pBoostParticles = 0;
	m_pParticlesE = 0;
	m_trail = 0;
	m_roll = 0.0f;
	m_lineOffset = 0.0f;
	m_pEffectA = 0;
	m_travel = 0.0f;
	m_pEffectB = 0;
	m_surfaceTimer = 0.0f;
	m_pEffectC = 0;
	m_driveMode = eDriveMode_Car;
	m_appliedDriveMode = 0;
	m_launchKind = RCHomingVarients_Normal;
	m_movementType = RCHomingMissileMovement_Free;
	m_setup = WeaponHelpers::GetWeaponSetupManager()->GetRCHomingMissileSetup(RCHomingVarients_Normal)->m_car;
	m_boostDelay = -1.0f;
	m_avoiding = 0;
	m_measuresOnTrack = 1;
	m_boostStarted = 0;
	m_chaseMode.Reset();
	m_location.Clear();
}

// the share of the way back to level the original takes at an update: none while the missile travels straight ahead, from
// none to all of it over the last 0.25 s of that, all of it after
float WeaponObject_RCHomingMissile::GetAirLevelShare()
{
	float limit = 0.25f;
	const WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* const setup = GetVehicleSetupPtr();
	if (setup == 0)
	{
		return 0.0f;
	}
	if (setup->m_travelForwardsDuration < 0.25f)
	{
		limit = setup->m_travelForwardsDuration;
	}
	const float timer = m_setup.m_travelForwardsDuration;
	if (!(timer < limit))
	{
		return 0.0f;
	}
	return timer > 0.0f ? 1.0f - timer / limit : 1.0f;
}

// The part of the original's turn an update (its pitch and roll in the air) to take in dt seconds. The turns add up while
// the missile is not levelled, and are taken whole when each update levels it; between the two they settle where the
// levelling takes away what they add, so they are scaled as it is.
float WeaponObject_RCHomingMissile::GetAirTurnPart(float dt)
{
	const float share = GetAirLevelShare();
	return share > 0.0f ? SeTickRate::FractionOfShare(share, dt) / share : 60.0f * dt;
}

void WeaponObject_RCHomingMissile::UpdateAirOrientation()
{
	const float levelShare = GetAirLevelShare();
	if (!(levelShare > 0.0f))
	{
		return;
	}
	SlSimdMath::SlVector4 lineUp;
	GetTrackUp(&lineUp);
	SlSimdMath::SlVec up(lineUp);
	if (levelShare < 1.0f)
	{
		const SlSimdMath::SlVec current(m_matrix.row[1]);
		// (the share is an update's in the original, from the up it left the last time: by the time here)
		const float share = SeTickRate::FractionOfShare(levelShare, SeTickRate::Dt());
		up = (up - current) * share + current;
	}
	const SlSimdMath::SlVec side = SlSimdMath::Normalise3(SlSimdMath::Cross3(up, SlSimdMath::SlVec(m_matrix.row[2])));
	const SlSimdMath::SlVec ahead = SlSimdMath::Normalise3(SlSimdMath::Cross3(side, up));
	side.Store(&m_matrix.row[0].X());
	up.Store(&m_matrix.row[1].X());
	ahead.Store(&m_matrix.row[2].X());
}

// On land and water: both frames start as the identity. A surface below stops the fall, and so
// does water. With both, the higher wins: the surface point (at or above the water) with its frame,
// else the water's height with the water's frame; with only one, that one. With neither the
// missile falls: the fall speed grows, and it drops along the track's up (launch kinds
// 0 and 1) or (0, 1, 0), normalised.
void WeaponObject_RCHomingMissile::UpdateLandWaterOrientation()
{
	using namespace SlSimdMath;
	const float kFallAcceleration = 57.6f;  // metres a second squared (the original's drop grew by 0.016 each step)
	if (m_pWeaponObject == 0)
	{
		return;
	}
	SlMatrix4 surfaceFrame;
	SlMatrix4 waterFrame;
	SetSharedIdentity(surfaceFrame, waterFrame);
	SlVector4 surfacePoint;
	SlSimdFloat waterHeight;
	int onSurface = 0;
	if (HitGround(surfacePoint, surfaceFrame) != 0)
	{
		m_fallSpeed = 0.0f;
		onSurface = 1;
	}
	if (HitWater(waterHeight, waterFrame) != 0)
	{
		m_fallSpeed = 0.0f;
		if (onSurface == 0 || SlVec(waterHeight).X() > SlVec(surfacePoint).Y())
		{
			SlVector4& position = m_pWeaponObject->m_position;
			SetY(SlVec(position), SplatX(SlVec(waterHeight))).Store(&position.X());
			m_matrix.row[0] = waterFrame.row[0];
			m_matrix.row[1] = waterFrame.row[1];
			m_matrix.row[2] = waterFrame.row[2];
			m_matrix.row[3] = waterFrame.row[3];
			return;
		}
	}
	else if (onSurface == 0)
	{
		const float dt = SeTickRate::Dt();
		m_fallSpeed += kFallAcceleration * dt;
		SlVector4 up;
		GetTrackUp(&up);
		Normalise3(SlVec(up)).Store(&up.X());
		SlVector4& position = m_pWeaponObject->m_position;
		(SlVec(position) - SlVec::Splat(SeTickRate::MoveSpeed(m_fallSpeed, kFallAcceleration, dt) * dt) * SlVec(up)).Store(&position.X());
		return;
	}
	SlVector4& position = m_pWeaponObject->m_position;
	(SlVec(surfacePoint) - SlVec(position) + SlVec(position)).Store(&position.X());
	m_matrix.row[0] = surfaceFrame.row[0];
	m_matrix.row[1] = surfaceFrame.row[1];
	m_matrix.row[2] = surfaceFrame.row[2];
	m_matrix.row[3] = surfaceFrame.row[3];
}

// not a function of the original's: the target point goes part of the way to the steering goal, by the travel share. The
// original's share an update as a rate a second (SeTickRate).
void WeaponObject_RCHomingMissile::EaseTargetPoint()
{
	const float share = SeTickRate::FractionOfShare(m_travel, SeTickRate::Dt());
	SlSimdMath::Lerp(SlSimdMath::SlVec(m_targetPoint), SlSimdMath::SlVec(m_steerGoal), share).Store(m_targetPoint);
}

void WeaponObject_RCHomingMissile::UpdateSteering_Rear()
{
	bool chase = true;
	if (m_movementType == RCHomingMissileMovement_Free)
	{
		const WeaponObject* const weapon = m_pWeaponObject;
		if (weapon != 0)
		{
			(SlSimdMath::SlVec(m_matrix.row[2]) * kTargetPointDistance + SlSimdMath::SlVec(weapon->m_position)).Store(m_steerGoal);
		}
		m_targetPoint = m_steerGoal;
		chase = weapon == 0;
	}
	if (chase)
	{
		Racer* const racer = m_pWeaponObject->m_targetting.m_pTarget;
		if (racer != 0)
		{
			m_steerGoal = racer->GetPhysPosition();
			TurnToTarget_Rear(GetDistanceToTarget(racer), m_setup);
		}
	}
	EaseTargetPoint();
}

void WeaponObject_RCHomingMissile::UpdateSteering_Forward()
{
	int haveGoal = 0;
	if (m_movementType == RCHomingMissileMovement_Free)
	{
		if (m_setup.m_travelForwardsDuration > 0.0f)
		{
			const WeaponObject* const weapon = m_pWeaponObject;
			if (weapon == 0)
			{
				m_targetPoint = m_steerGoal;
			}
			else
			{
				const SlSimdMath::SlVector4& forward = m_matrix.row[2];
				const SlSimdMath::SlVector4& position = weapon->m_position;
				(kTargetPointDistance * SlSimdMath::SlVec(forward) + SlSimdMath::SlVec(position)).Store(m_steerGoal);
				m_targetPoint = m_steerGoal;
				haveGoal = 1;
			}
		}
		else
		{
			haveGoal = GetTargetSplinePoint(m_steerGoal);
		}
		if (haveGoal != 0 && m_movementType != RCHomingMissileMovement_Chase)
		{
			EaseTargetPoint();
			return;
		}
	}
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon != 0)
	{
		Racer* const target = weapon->m_targetting.m_pTarget;
		if (target != 0)
		{
			m_steerGoal = target->GetPhysPosition();
		}
		else if (haveGoal == 0)
		{
			GetTargetPointInZDirection(m_targetPoint);
			m_steerGoal = m_targetPoint;
		}
		const WeaponSetup_RCHomingMissile::WeaponSetup_RCVehicle* const vehicle = GetVehicleSetupPtr();
		if (m_movementType == RCHomingMissileMovement_Chase && vehicle != 0)
		{
			m_setup.m_steeringYawRate = m_chaseMode.m_yawTurnSpeed;
			m_setup.m_maxPitch = vehicle->m_maxPitch;
		}
	}
	EaseTargetPoint();
}

void WeaponObject_RCHomingMissile::UpdateSteeringPitch(float dt)
{
	if (m_pWeaponObject == 0)
	{
		return;
	}
	const float pitch = CalculateSteeringPitch();
	m_pitch = pitch;
	SlSimdMath::SlMatrix4 turn;
	SlSimdMath::SlMat::Identity().Store(turn);
	SlMatrix_RotateLocalX(-m_setup.m_maxPitch * pitch * GetAirTurnPart(dt), turn);
	SlSimdMath::Multiply(turn, SlSimdMath::SlMat(m_matrix)).Store(m_matrix);
}

void WeaponObject_RCHomingMissile::UpdateSteeringYaw(float dt)
{
	if (m_pWeaponObject == 0)
	{
		return;
	}
	const float yaw = CalculateSteeringYaw();
	m_speed = yaw;
	SlSimdMath::SlMatrix4 turn;
	SlSimdMath::SlMat::Identity().Store(turn);
	SlMatrix_RotateLocalY(yaw * m_setup.m_steeringYawRate * dt, turn);
	SlSimdMath::Multiply(turn, SlSimdMath::SlMat(m_matrix)).Store(m_matrix);
}

void WeaponObject_RCHomingMissile::Destroy()
{
	WeaponHelpers::StopParticleSystem(m_pParticlesA);
	WeaponHelpers::StopParticleSystem(m_pParticlesB);
	WeaponHelpers::StopParticleSystem(m_pParticlesC);
	WeaponHelpers::StopParticleSystem(m_pBoostParticles);
	WeaponHelpers::StopParticleSystem(m_pParticlesE);
	if (m_pEffectA != 0)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->RemoveGameEffect(m_pEffectA);
		m_pEffectA = 0;
	}
	if (m_pEffectB != 0)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->RemoveGameEffect(m_pEffectB);
		m_pEffectB = 0;
	}
	if (m_pEffectC != 0)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->RemoveGameEffect(m_pEffectC);
		m_pEffectC = 0;
	}
	SeInstanceNodeVapourTrail* const trail = m_trail.Get();
	if (trail != 0)
	{
		trail->Stop();
		m_trail->m_lingerTime = kTrailFadeTime;
		m_trail = 0;
	}
}

void WeaponObject_RCHomingMissile::HitTriggerPhantom(TriggerPhantomCollisionListener* listener)
{
	if (listener == 0 || listener->m_pObject == 0 || m_pWeaponObject == 0)
	{
		return;
	}
	const Racer* const owner = m_pWeaponObject->m_pOwnerRacer;
	if (owner == 0)
	{
		return;
	}
	const RacerStats* const stats = owner->m_pRacerStats;
	if (stats == 0)
	{
		return;
	}
	// the gate must be active on the owner's lap
	const int lap = stats->m_currentLap;
	if (lap >= 0 && listener->m_pObject->m_lapEnabled[lap] != 0)
	{
		ProcessTransform(listener);
	}
}

// The setup, trail, racing line location and chase mode built; no weapon object yet; the rest
// reset.
WeaponObject_RCHomingMissile::WeaponObject_RCHomingMissile()
{
	m_pWeaponObject = 0;
	Reset();
}

// an empty effect slot gets a new animation effect, handed to the world's effects; with the weapon manager's effects
// node it instances the model under it and the answer is 1, else 0 (the slot keeps the effect either way).
int WeaponObject_RCHomingMissile::CreateAnimEffect(GameEffectAnimation** slot, unsigned int model)
{
	if (slot == 0 || *slot != 0)
	{
		return 0;
	}
	*slot = new (16) GameEffectAnimation();
	if (*slot == 0)
	{
		return 0;
	}
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(*slot);
	const SePtr<SeGraphNode> root(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode.Get());
	if (root.Get() == 0)
	{
		return 0;
	}
	(*slot)->m_options = GameEffectAnimation::kOption_KeepAlive;
	(*slot)->Instance(model, root.Get());
	return 1;
}

// The missile's trail: an instance of the game effects' vapour trail definition, attached to the
// parent at its origin in the colour of the owner's slipstream.
void WeaponObject_RCHomingMissile::SetupVapourTrail(SeInstanceTransformNode* parent, const char* material, const char* texture, SePtr<SeInstanceNodeVapourTrail>& trail)
{
	trail = static_cast<SeInstanceNodeVapourTrail*>(0);
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	const SePtr<SeDefinitionNode> definition = RaceHandler::m_pWorld->m_pEffectsManager->GetVapourTrailDefinition();
	if (definition.Get() == 0)
	{
		return;
	}
	const SePtr<SeInstanceNodeVapourTrail> instance(definition->Instance(0, parent, 1));
	if (instance.Get() == 0)
	{
		return;
	}
	instance->m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
	const SlSimdMath::SlVector4 origin = SlSimdMath::SlVec(g_SlVector4_Zero);
	instance->Attach(parent, origin);
	instance->m_segmentLength = 0.2f;
	instance->m_trailParam3C = 0.1f;
	unsigned int colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
	if (m_pWeaponObject != 0 && m_pWeaponObject->m_pOwnerRacer != 0)
	{
		colour = m_pWeaponObject->m_pOwnerRacer->GetCharacterColour().m_packed;
	}
	instance->m_colour = colour;
	instance->m_trailParam30 = 0.25f;
	trail = instance;
	trail->m_fadeStart = 0.1f;
	trail->m_fadeEnd = 0.5f;
	trail->m_fadeDuration = 5.0f;
	trail->SetMaterial(material);
	trail->SetTexture(texture);
	trail->m_mode = 2;
	trail->Start(0.5f);
}

void WeaponObject_RCHomingMissile::UpdateModelTransforms()
{
	const GameEffectAnimation* effect;
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		effect = m_pEffectA;
		break;
	case eDriveMode_Plane:
		effect = m_pEffectC;
		break;
	case eDriveMode_Boat:
		effect = m_pEffectB;
		break;
	default:
		return;
	}
	if (effect == 0)
	{
		return;
	}
	SeInstanceTransformNode* const node = effect->m_pRoot;
	if (node == 0)
	{
		return;
	}
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::CopyMatrix(matrix, m_matrix);
	if (m_pWeaponObject != 0)
	{
		const SlSimdMath::SlVector4 scale = SlSimdMath::SimdFloat(m_setup.m_modelScale);
		const SlSimdMath::SlVector4 scaleY = scale;
		const SlSimdMath::SlVector4 scaleZ = scale;
		WeaponObject::CreateScaleModel(&matrix, SlSimdMath::SimdFloatArg(scale), SlSimdMath::SimdFloatArg(scaleY), SlSimdMath::SimdFloatArg(scaleZ));
	}
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	SlSimdMath::CopyMatrix(node->m_local, matrix);
}

// the racing line's up at the missile (launch kinds 0 / 1), otherwise straight up
void WeaponObject_RCHomingMissile::GetTrackUp(SlSimdMath::SlVector4* up)
{
	const int kind = m_launchKind;
	if (kind == RCHomingVarients_Normal || kind == RCHomingVarients_Rear)
	{
		m_location.GetTrackUp(up);
	}
	else
	{
		*up = SlSimdMath::SlVector4(SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 1.0f));
	}
}

void WeaponObject_RCHomingMissile::UpdateSteering(float dt)
{
	if (m_launchKind != RCHomingVarients_Rear && m_launchKind != RCHomingVarients_ArenaRear)
	{
		UpdateSteering_Forward();
	}
	else
	{
		UpdateSteering_Rear();
	}
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		UpdateSteeringYaw(dt);
		break;
	case eDriveMode_Plane:
		UpdateSteeringYaw(dt);
		UpdateSteeringPitch(dt);
		UpdateSteeringRollForAir(dt);
		break;
	case eDriveMode_Boat:
		UpdateSteeringYaw(dt);
		UpdateSteeringRollForWater(dt);
		break;
	default:
		break;
	}
}

SePtr<SeNodeBase> WeaponObject_RCHomingMissile::GetParentNode() const
{
	SePtr<SeNodeBase> parent;
	const int mode = m_driveMode;
	const GameEffectAnimation* effect;
	if (mode == eDriveMode_Boat)
	{
		effect = m_pEffectB;
	}
	else if (mode == eDriveMode_Plane)
	{
		effect = m_pEffectC;
	}
	else
	{
		effect = m_pEffectA;
	}
	parent = effect->m_pRoot.Get();
	return parent;
}

void WeaponObject_RCHomingMissile::ShowEntity(GameEffectAnimation* effect, unsigned int show)
{
	if (effect == 0)
	{
		return;
	}
	SeNodeBase* const raw = effect->m_pRoot;
	if (raw == 0)
	{
		return;
	}
	const SePtr<SeNodeBase> node(raw);
	if (show != 0)
	{
		raw->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
	else
	{
		raw->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
	}
}

// The launch: the pooled trail effect, the three vehicle models of whoever last owned the weapon (a deflector, or
// the racer that launched it), a vapour trail from the first model's locator, and a particle system on the launcher
// at the launch point that lasts twice the weapon's age.
void WeaponObject_RCHomingMissile::InitialiseVFX(WeaponLaunchProperties* properties)
{
	if (m_pWeaponObject == 0 || properties == 0)
	{
		return;
	}
	if (m_pParticlesA == 0)
	{
		m_pParticlesA = static_cast<GameEffectParticleSystem*>(RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_Node_RCCarSparks));
	}
	Racer* racer = properties->m_pRacer;
	if (m_pWeaponObject->m_pLastDeflector != 0)
	{
		racer = m_pWeaponObject->m_pLastDeflector;
	}
	CreateAnimEffect(&m_pEffectA, GetVehicleModelDefinitionUid(racer, CarHash));
	if (m_trail.Get() == 0 && m_pEffectA->m_pRoot != 0)
	{
		const SePtr<SeInstanceTransformNode> root(m_pEffectA->m_pRoot);
		const SePtr<SeGraphNode> locator(root->FindFirstDecendantByPartialName("se_locator_trail_01").Get());
		if (locator.Get() != 0 && locator->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI))
		{
			SetupVapourTrail(static_cast<SeInstanceTransformNode*>(locator.Get()),
				"materials/genericfx/slipstream_constant.dae:slipstream_constant.material",
				"assets/default/genericfx/sourceimages/slipstream_a_diff.tga.texture", m_trail);
		}
	}
	CreateAnimEffect(&m_pEffectB, GetVehicleModelDefinitionUid(racer, BoatHash));
	CreateAnimEffect(&m_pEffectC, GetVehicleModelDefinitionUid(racer, PlaneHash));
	const SePtr<SeInstanceNode> parent(properties->m_pRacer != 0 ? properties->m_pRacer->GetAttachNode(eVehicleType_Current) : 0);
	if (parent.Get() != 0)
	{
		const float age = m_pWeaponObject->m_age;
		WeaponHelpers::CreateParticleSystem(m_pParticlesE, GameEffectHash_RCSpawn, parent, age + age);
		if (m_pParticlesE != 0 && m_pParticlesE->IsValid())
		{
			m_pParticlesE->SetParticleSystemWorldTransform(properties->m_vectorA, 0);
			m_pParticlesE->Restart();
			m_pParticlesE->Start(0.0f);
		}
	}
}

// The effects for the drive mode it is in now (once its three animated effects exist, under the
// vehicle's parent node): the boost particles made afresh at twice the age (and left inactive),
// the sparks moved under "se_locator_sparks" and restarted for the age, the vapour trail moved
// under "se_locator_trail_01", the transform particles made afresh after a change of drive mode, and
// the boat spray made in the boat drive mode, stopped otherwise.
void WeaponObject_RCHomingMissile::ChangeVFXForSurfaceType()
{
	if (m_pEffectA == 0 || m_pEffectB == 0 || m_pEffectC == 0)
	{
		return;
	}
	const SePtr<SeInstanceNode> parent = GetParentNode();
	if (parent.Get() == 0)
	{
		return;
	}
	if (m_pWeaponObject != 0)
	{
		const float age = m_pWeaponObject->m_age;
		WeaponHelpers::CreateParticleSystem(m_pBoostParticles, GameEffectHash_RC_Boost, parent, age + age);
		if (m_pBoostParticles != 0 && m_pBoostParticles->IsValid() != 0)
		{
			m_pBoostParticles->SetSystemActive(m_pBoostParticles->GetSystem()->Get(), false);
		}
	}
	SePtr<SeInstanceTransformNode> locator = parent->FindFirstDecendantByPartialName("se_locator_sparks");
	if (locator.Get() != 0 && locator->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0 && m_pParticlesA != 0)
	{
		if (m_pParticlesA->GetSystem()->Get() != 0)
		{
			SeInstanceParticleSystemNode* const system = m_pParticlesA->GetSystem()->Get();
			if (system->GetParent().Get() != locator.Get())
			{
				m_pParticlesA->Reparent(locator.Get());
			}
		}
		m_pParticlesA->Restart();
		m_pParticlesA->Start(0.0f);
		m_pParticlesA->SetDuration(m_pWeaponObject->m_age);
	}
	locator = SePtr<SeInstanceTransformNode>(parent->FindFirstDecendantByPartialName("se_locator_trail_01"));
	if (locator.Get() != 0 && locator->DerivesFrom(SeInstanceTransformNode::m_SE_RTTI) != 0 && m_trail.Get() != 0)
	{
		const SlSimdMath::SlVector4 origin = SlSimdMath::SlVec(SlSimdMath::cZero);
		m_trail->Attach(locator.Get(), origin);
		m_trail->RemoveFromGraph(0);
		locator->AddChildTail(SePtr<SeGraphNode>(m_trail));
	}
	if (m_driveMode != m_appliedDriveMode)
	{
		WeaponHelpers::StopParticleSystem(m_pParticlesB);
		WeaponHelpers::CreateParticleSystem(m_pParticlesB, GameEffectHash_RC_Transform, parent, m_pWeaponObject->m_age);
	}
	if (m_driveMode == eDriveMode_Boat)
	{
		WeaponHelpers::CreateParticleSystem(m_pParticlesC, GameEffectHash_Node_RC_BoatSpray, parent, m_pWeaponObject->m_age);
	}
	else
	{
		WeaponHelpers::StopParticleSystem(m_pParticlesC);
	}
}

void WeaponObject_RCHomingMissile::ChangeModelForSurfaceType()
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		ShowEntity(m_pEffectC, 0);
		ShowEntity(m_pEffectB, 0);
		ShowEntity(m_pEffectA, 1);
		break;
	case eDriveMode_Plane:
		ShowEntity(m_pEffectC, 1);
		ShowEntity(m_pEffectB, 0);
		ShowEntity(m_pEffectA, 0);
		break;
	case eDriveMode_Boat:
		ShowEntity(m_pEffectC, 0);
		ShowEntity(m_pEffectB, 1);
		ShowEntity(m_pEffectA, 0);
		break;
	default:
		break;
	}
}

void WeaponObject_RCHomingMissile::UpdateSurfaceType(float dt)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	if (m_appliedDriveMode != m_driveMode)
	{
		weapon->m_surfaceType = static_cast<WeaponSurfaceTypes>(m_driveMode);
		if (m_driveMode == eDriveMode_Plane)
		{
			m_surfaceTimer = kAirSurfaceDelay;
		}
		SetupSurfaceVehicle();
		WeaponObject* const current = m_pWeaponObject;
		current->InitRacingLine(current->m_targetting.m_pTarget);
		m_appliedDriveMode = m_driveMode;
	}
	const float left = m_surfaceTimer - dt;
	m_surfaceTimer = left;
	if (left < 0.0f)
	{
		m_surfaceTimer = 0.0f;
	}
}

void WeaponObject_RCHomingMissile::InitialiseSurfaceVariables(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	m_driveMode = eDriveMode_Car;
	const eDriveMode mode = racer->m_driveMode;
	if (mode == eDriveMode_Boat)
	{
		m_driveMode = mode;
	}
	else if (mode == eDriveMode_Plane)
	{
		m_driveMode = mode;
	}
	m_appliedDriveMode = m_driveMode;
	SetupSurfaceVehicle();
}

void WeaponObject_RCHomingMissile::Update_RCHomingMissile(float dt)
{
	if (m_pWeaponObject == 0)
	{
		return;
	}
	UpdateTravelForward(dt);
	UpdateSurfaceType(dt);
	UpdateTargets(dt);
	UpdateRacerAvoid(dt);
	UpdateMovementType(dt);
	UpdateNavTracker();
	UpdateChaseMode(dt);
	UpdateSurfaceOrientation();
	UpdateRacingLineOffset(dt);
	UpdateSteering(dt);
	UpdateVelocity(dt);
	UpdateParticles();
	UpdatePosition();
	UpdateCollision();
	m_matrix.row[3] = m_pWeaponObject->m_position;
	UpdateModelTransforms();
}

void WeaponObject_RCHomingMissile::Init_RCHomingMissile(WeaponLaunchProperties* properties)
{
	if (m_pWeaponObject == 0)
	{
		return;
	}
	m_launchPosition = properties->m_vectorA;
	Reset();
	m_launchKind = DetermineVarient(m_pWeaponObject->m_launcherSlot);
	InitialiseWeaponObject();
	InitialiseVFX(properties);
	InitialiseSurfaceVariables(properties->m_pRacer);
	InitialiseMovementVariables(properties->m_pRacer);
	InitialiseNavTracker();
	InitialiseTargetting(properties);
	GetTargetPointInZDirection(m_targetPoint);
}

void WeaponObject_RCHomingMissile::SetupSurfaceVehicle()
{
	m_setup = *GetVehicleSetupPtr();
	ChangeModelForSurfaceType();
	ChangeVFXForSurfaceType();
	m_chaseMode.m_setup = m_setup.m_chaseMode;
}
