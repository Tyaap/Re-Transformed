#include "WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "GameEffectsManager.inl"
#include "SmsMsgParam.h"
#include "WeaponType.h"
#include "GameStringHashes.h"

#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeRender/Common/SeEntity.h"
#include "Libraries/Race/Source/RacingGame/GameEffectVapourTrail.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SeCore/Common/SePtrBase.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"

#include "Libraries/Race/Source/WeaponAnim_1stPlaceAttack.h"
#include "WeaponAnim_Flippy.h"
#include "WeaponAnim_IceCannon.h"
#include "WeaponHomingChaseMode.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject_1stPlaceAttack.h"
#include "WeaponObject_Rocket.h"
#include "WeaponTargetAquisition.h"
#include "Libraries/Race/Source/World.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <intrin.h>
#include <math.h>
#include <xmmintrin.h>
#include "Libraries/Race/Source/GameConfig.h"
#include "WeaponHelpers.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/ResourceList.h"
#include <new>

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "Libraries/Race/Source/RacingGame/WeaponSinMovement.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Message.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "TargetingSystem.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include <float.h>
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const int kMaxIgnored = 10;

	const float kNotifyForever = 3.4028235e37f;

	const float kRespotTrackMiddle = 0.5f;

	const int kSetup_RearFiringOn = 1;
	const char kTrailMaterial[] = "assets/default/genericfx/scenes/homing_trail_entity.mb:homingtrail_surfaceshader1.material";
	const char kTrailTexture[] = "assets/default/genericfx/sourceimages/homingtrail_a_diff.tga.texture";

	const float kMuzzleDuration = 2.0f;

	const unsigned int kSurface_Blocking = 0x90020;
	const int kNumTrails = 3;
	const float kTrailStart = 0.5f;

	const float kTrailFadeTime = 2.0f;

	const int kChaseMode_On = 1;

	const float kNoDistance = 3.4028235e37f;

	const float kTargetLookAhead = 20.0f;

	__declspec(align(16)) const float kStepXYZ[4] = { 1.0f, 1.0f, 1.0f, 0.0f };
	const float kOne = 1.0f;

	// the rocket's flight states (see ApplyDirectionChanges). Guessed: the names.
	enum State
	{
		kState_Launch = 0,
		kState_Straight = 1,
		kState_Arrived = 2,
		kState_FollowLine = 3,
		kState_Homing = 4,
		kState_SteerYaw = 5,
		kState_TurnToTarget = 6,
		kState_HoldOffset = 7,
		kState_ArenaTurn = 8,
		kState_ArenaStraight = 9,
		kState_TimedTurn = 10
	};
}

static const float kTwo = 2.0f;

int WeaponObject_Rocket::GetTargetRespotLocation(Racer* racer, NavRacingLineLocation& location)
{
	if (racer == 0)
	{
		return 0;
	}
	float adjust = kRespotTrackMiddle;
	racer->m_lineTracker.GetPointDownRacingLine(m_pSetup->m_catchUpArriveOffset, &location, &adjust, 0, 0);
	return 1;
}

void WeaponObject_Rocket::UpdateEffects(const SlSimdMath::SlMatrix4& transform)
{
	switch (static_cast<unsigned int>(m_pWeaponObject->m_type))
	{
	case ::kWPN_ROCKET: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON: case ::kWPN_AIR_ICE_CANNON_ALT:
		m_iceCannon.UpdateAnimTransform(m_pWeaponObject->m_pAnimation, m_pWeaponObject, transform);
		break;
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
		m_1stPlaceAttack.UpdateEffect(m_pWeaponObject->m_pAnimation, m_pWeaponObject);
		break;
	case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT:
		m_flippy.UpdateAnimTransform(m_pWeaponObject->m_pAnimation, m_pWeaponObject, transform);
		break;
	default:
		break;
	}
}

void WeaponObject_Rocket::UpdateBarrelRollStatus()
{
	if (m_pTarget != 0)
	{
		m_launchedInStunt = m_pTarget->GetIsPerformingStunt();
		if (m_pTarget->m_driveMode == ::eDriveMode_Car)
		{
			m_launchedInStunt = 1;
		}
	}
}

void WeaponObject_Rocket::UpdateMatchSpeed(SlSimdMath::SlSimdFloat& speed, float scale)
{
	if (!(!(m_matchSpeedTime <= 0.0f)))
	{
		return;
	}
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	Racer* const owner = weapon->m_pOwnerRacer;
	if (owner == 0)
	{
		return;
	}
	// the owner's speed times the match scale, at least the minimum, times the caller's scale
	using namespace SlSimdMath;
	const SlVec length = Sqrt(LengthSq3(SlVec(owner->GetLinVelocity())));
	length.Store(speed);
	const SlVec matched = SlVec::Scalar(m_matchSpeedScale) * length;
	matched.Store(speed);
	const SlVec minimum = SlVec::Scalar(m_matchSpeedMinimum);
	if (minimum.X() > matched.X())
	{
		minimum.Store(speed);
	}
	(SlVec::Scalar(scale) * SlVec(speed)).Store(speed);
}

void WeaponObject_Rocket::NotifyTargetPlayer()
{
	Racer* const target = m_pTarget;
	if (target != 0)
	{
		target->m_statusController.SetStatus(::status_Incoming, kNotifyForever);
	}
}

SlSimdMath::SlVector4 WeaponObject_Rocket::Distance(const SlSimdMath::SlVector4& a, const SlSimdMath::SlVector4& b, unsigned int withHeight)
{
	using namespace SlSimdMath;
	SlVec d = SlVec(a) - b;
	if (withHeight == 0)
	{
		d = d * (SlVec(g_SlVector4_One) - SlVec(g_SlVector4_YAxis));
	}
	return Sqrt(Dot3(d, d));
}

// CheckTurnToTargetThreshold: a rocket that picks its own targets (value 1) and is within its turn distance of the target (when
// positive, otherwise the reach on the target's racing line; the distance down the line when following it, state 3) starts turning
// toward it (state 4, the turn speed is the distance over the turn time per frame, at least the car or boat speed) and warns the
// target -- outside collision rocket races a fixed time rocket goes to state 7 and a rear firing setup to state 6, both taking the
// life when it is set. Upper lanes of the speed are written as 0 here.
void WeaponObject_Rocket::CheckTurnToTargetThreshold(float dt)
{
	WeaponObject* weapon = m_pWeaponObject;
	if (weapon == 0 || m_pTarget == 0 || m_picksTargets != 1)
	{
		return;
	}
	float distance = 0.0f;
	if (m_state == kState_FollowLine)
	{
		if (weapon->m_tracker.m_location.m_pLine != 0)
		{
			distance = m_targetTrackDist;
		}
	}
	else
	{
		const SlSimdMath::SlVector4& target = m_pTarget->GetPhysPosition();
		weapon = m_pWeaponObject;
		const SlSimdMath::SlVec d = SlSimdMath::SlVec(target) - weapon->m_position;
		distance = SlSimdMath::Sqrt(SlSimdMath::Dot3(d, d)).X();
	}
	if (m_turnDistance > 0.0f)
	{
		if (!(-m_turnDistance > distance))
		{
			return;
		}
	}
	else if (!(distance >= 0.0f) || !(distance <SlSimdMath::SlVec(m_turnToTargetThreshold).X())
		|| m_pTarget->m_lineTracker.m_location.m_pLine != weapon->m_tracker.m_location.m_pLine)
	{
		return;
	}
	SlSimdMath::SlSimdFloat speeds = m_speedThreshold;
	Racer* target = m_pTarget;
	if (target->m_driveMode == ::eDriveMode_Plane)
	{
		speeds = m_speedThresholdFlying;
	}
	if (RaceHandler::m_eRaceType != ::eRaceType_Arena)
	{
		if (m_fixedTime == 1)
		{
			m_state = kState_HoldOffset;
			if (m_retarget != 0)
			{
				weapon->m_age = m_life;
			}
			return;
		}
		if (m_pSetup->m_fireBackwards != 0)
		{
			m_state = kState_TurnToTarget;
			return;
		}
		if (m_retarget != 0)
		{
			weapon->m_age = m_life;
		}
		weapon = m_pWeaponObject;
		target = m_pTarget;
	}
	{
		using namespace SlSimdMath;
		const SlVec d = SlVec(target->GetPhysPosition()) - weapon->m_position;
		SlSimdFloat& turn = m_turnSpeed;
		(Sqrt(Dot3(d, d)) / SlVec(_mm_load_ss(&m_turnTime))).Store(turn);
		(SlVec(_mm_load_ss(&dt)) * SlVec(turn)).Store(turn);
		(SlVec(_mm_load_ss(&dt)) * SlVec(speeds)).Store(speeds);
		if (AllLess(SplatX(SlVec(turn)), SplatX(SlVec(speeds))))
		{
			m_turnSpeed = speeds;
		}
	}
	m_state = kState_Homing;
	NotifyTargetPlayer();
}

int WeaponObject_Rocket::GetSplineBasis(SlSimdMath::SlVector4* point, SlSimdMath::SlVector4* direction, SlSimdMath::SlVector4* up, SlSimdMath::SlVector4* crossSection)
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0 || weapon->m_tracker.m_location.m_pLine == 0)
	{
		return 0;
	}
	NavRacingLineLocation location = weapon->m_tracker.m_location;
	if (m_keepAcross == 0)
	{
		location.m_across = m_offset;
	}
	SlSimdMath::SlVec(location.LocalToWorldSurface()->m_position).Store(*point);
	location.GetTrackSide(up);
	location.GetTrackDir(direction);
	location.GetTrackUp(crossSection);
	return 1;
}

void WeaponObject_Rocket::GetTargetSplineBasis(SlSimdMath::SlVector4* position, SlSimdMath::SlVector4* direction, SlSimdMath::SlVector4* up,
	SlSimdMath::SlVector4* cross)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0 || weapon->m_tracker.m_location.m_pLine == 0)
	{
		return;
	}
	float offset = weapon->m_tracker.GetRacingLineOffset();
	NavRacingLineLocation location;
	m_pWeaponObject->m_tracker.GetPointDownRacingLine(kTargetLookAhead, &location, &offset, 0, 0);
	if (m_keepAcross == 0)
	{
		location.m_across = m_offset;
	}
	*position = location.LocalToWorldSurface()->m_position;
	location.GetTrackSide(up);
	location.GetTrackDir(direction);
	location.GetTrackUp(cross);
}

// UpdateDirectionToTarget: the flight direction turned toward a point (both normalised, the
// blend the frame's share at 60 Hz of the turn rate), renormalised and masked by the
// shared lane mask (the lanes it has set are cleared). GetTrackDistInMeters: the
// track distance from the weapon to a racing line tracker -- directly when the weapon's racing
// line leads to the other's, otherwise through a tracker on the weapon's line placed at the
// other's position (FLT_MAX / 10 when that is off the track); 0 without a weapon or tracker.
// SetBlend, the sine movement controller's blend setter (clamped to 0..1), is an inline
// member (Weapons::SinMovementController::SetBlend).
void WeaponObject_Rocket::UpdateDirectionToTarget(const SlSimdMath::SlVector4& target, float dt)
{
	using namespace SlSimdMath;
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	const SlVec d = Normalise3(SlVec(m_direction));
	const SlVec t = Normalise3(SlVec(target) - weapon->m_position);
	// the turn rate is an SlSimdFloat member, copied (dwords) before it multiplies the
	// per-frame step
	const SlSimdFloat rate = m_changeDirectionRate;
	const SlVec blend = SplatX(SlVec(_mm_set_ss(dt * 60.0f)) * SlVec(rate));
	ClearW(Normalise3((t - d) * blend + d)).Store(m_direction);
}

float WeaponObject_Rocket::GetTrackDistInMeters(NavRacingLineTracker* other)
{
	if (other == 0 || m_pWeaponObject == 0)
	{
		return 0.0f;
	}
	// the weapon's tracker is tested as a pointer (both builds test the address); the calls on it
	// read m_pWeaponObject again
	NavRacingLineTracker* const own = &m_pWeaponObject->m_tracker;
	if (own != 0)
	{
		if (own->m_location.DoesRacingLineHaveRefToTargetRacingLine(other->m_location.m_pLine) != 0)
		{
			return m_pWeaponObject->m_tracker.GetTrackDistToMetres(other);
		}
		const SlSimdMath::SlVector4 position = other->GetWorldPos();
		NavRacingLineTracker probe;
		WeaponObject* const weapon = m_pWeaponObject;
		probe.SetFixedRacingLine(weapon->m_tracker.m_location.m_pLine, weapon->m_tracker.m_location.m_segment, 1);
		probe.m_lookAhead = 20;
		probe.UpdatePosition(position, 1);
		if (probe.m_location.IsOnTrack(-0.5f, FLT_MAX, FLT_MAX) != 0)
		{
			return m_pWeaponObject->m_tracker.GetTrackDistToMetres(&probe);
		}
	}
	return kNoDistance;
}

int WeaponObject_Rocket::AllowLockOn(Racer* racer)
{
	if (m_pSetup->m_useChaseMode == kChaseMode_On && racer == m_chaseMode.m_pLostTarget)
	{
		return 0;
	}
	return 1;
}

int WeaponObject_Rocket::BlockedForLockOn(Racer* racer, unsigned int& lockStrength)
{
	if (racer == 0 || racer == m_pEvadedBy)
	{
		return true;
	}

	// a boost started just now shakes the rocket off
	if (racer->IsBoosting())
	{
		const float sinceBoost = racer->GetBoostTimeElapsedSinceLastBoostStart();
		if (sinceBoost > 0.0f && sinceBoost < 0.16f)
		{
			lockStrength = 0;
			return true;
		}
	}

	// so does a stunt away from the side the rocket comes from
	const int stunt = racer->GetIsPerformingStunt();
	if (stunt != 0 && m_launchedInStunt == 0)
	{
		const float direction = static_cast<float>(static_cast<unsigned int>(stunt));
		if ((direction < 0.0f && m_sideSpeed > m_sideLimit) || (direction > 0.0f && m_sideSpeed < -m_sideLimit))
		{
			lockStrength = 0;
			return true;
		}
	}
	return static_cast<unsigned char>(racer->m_statusController.m_activeStatusMask & 0x40) == 1;
}

void WeaponObject_Rocket::SetWeaponObject(WeaponObject* weapon)
{
	m_pWeaponObject = weapon;
	m_chaseMode.m_pWeapon = weapon;
}

void WeaponObject_Rocket::EndEffects()
{
	WeaponObject* const weapon = m_pWeaponObject;
	switch (static_cast<unsigned int>(weapon->m_type))
	{
	case ::kWPN_ROCKET: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON: case ::kWPN_AIR_ICE_CANNON_ALT:
		m_iceCannon.EndNonHoming(weapon->m_pAnimation);
		break;
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
		m_1stPlaceAttack.EndEffect(weapon->m_pAnimation);
		break;
	case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT:
		m_flippy.EndEffect(weapon->m_pAnimation);
		break;
	default:
		break;
	}
}

int WeaponObject_Rocket::CanBeCancelled() const
{
	return m_state == kState_SteerYaw;
}

void WeaponObject_Rocket::Detonate1stPlace()
{
	WeaponObject* weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	weapon->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	m_pWeaponObject->PlaySound(::kPlay_PerformAction, AudioNodesType_Weapon, 0, 1);
	Racer* const target = m_pTarget;
	if (target == 0)
	{
		return;
	}
	weapon = m_pWeaponObject;
	const float distance = fabsf(weapon->m_tracker.GetTrackDistTo(&target->m_lineTracker));
	if (!(distance <SlSimdMath::SlVec(m_turnToTargetThreshold).X()))
	{
		return;
	}
	WeaponObject_1stPlaceAttack::Launch(weapon->m_pOwnerRacer, m_pTarget,
		weapon->m_position, static_cast<unsigned int>(weapon->m_launchGroup), 0,
		static_cast<WeaponSurfaceTypes>(m_driveMode));
}

void WeaponObject_Rocket::ClearNotifyTargetPlayer()
{
	Racer* const target = m_pTarget;
	if (target != 0)
	{
		target->m_statusController.ClearStatus(::status_Incoming);
		m_pTarget = 0;
	}
}

void WeaponObject_Rocket::AddEffects_Rocket_Muzzle(const WeaponLaunchProperties& properties)
{
	const int type = properties.m_type;
	if (type != ::kWPN_NON_HOMING_ROCKET && type != ::kWPN_NON_HOMING_ROCKET_ALT && type != ::kWPN_WATER_ICE_CANNON &&
		type != ::kWPN_WATER_ICE_CANNON_ALT && type != ::kWPN_AIR_ICE_CANNON && type != ::kWPN_AIR_ICE_CANNON_ALT &&
		type != ::kWPN_ARENA_NON_HOMING_ROCKET)
	{
		return;
	}
	GameEffectParticleSystem* const effect = static_cast<GameEffectParticleSystem*>(
		RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(GameEffectHash_Snowman_MuzzleFlash_01));
	Racer* const racer = properties.m_pRacer;
	SeInstanceTransformNode* const entity = racer != 0 ? racer->GetEntity(::eVehicleType_Current) : 0;
	if (effect == 0 || entity == 0)
	{
		return;
	}
	effect->Reparent(entity);
	effect->Restart();
	effect->SetParticleSystemWorldTransform(properties.m_vectorA, 0);
	effect->Start(0.0f);
	effect->SetDuration(kMuzzleDuration);
}

void WeaponObject_Rocket::CreateEffects(const WeaponLaunchProperties& properties)
{
	AddEffects_Rocket_Muzzle(properties);
	switch (static_cast<unsigned int>(properties.m_type))
	{
	case ::kWPN_ROCKET: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON: case ::kWPN_AIR_ICE_CANNON_ALT:
		m_pWeaponObject->m_pAnimation = m_iceCannon.CreateAnimEffect(m_pWeaponObject, 0);
		m_iceCannon.StartNonHoming(m_pWeaponObject->m_pAnimation);
		break;
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
		m_pWeaponObject->m_pAnimation = m_1stPlaceAttack.CreateAnimEffect(m_pWeaponObject);
		break;
	case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT:
		m_pWeaponObject->m_pAnimation = m_flippy.CreateAnimEffect(m_pWeaponObject);
		break;
	default:
		break;
	}
}

float WeaponObject_Rocket::GetDistanceToTarget() const
{
	const Racer* const target = m_pTarget;
	if (target != 0)
	{
		using namespace SlSimdMath;
		const SlVec position(target->GetPhysPosition());
		return Sqrt(LengthSq3(position - SlVec(m_matrix.row[3]))).X();
	}
	return FLT_MAX;
}

void WeaponObject_Rocket::OnRacerEvade(Racer* racer, unsigned int destroyed, unsigned int award)
{
	m_pEvadedBy = racer;

	Racer* const target = m_pTarget;
	if (target != 0)
	{
		target->m_statusController.ClearStatus(::status_Incoming);
		m_pTarget = 0;
	}

	if (destroyed == 0)
	{
		// the rocket flies on without a target
		m_state = kState_FollowLine;
		m_pWeaponObject->m_lifetime = m_pWeaponObject->m_age;
		if (award != 0)
		{
			SMS::MsgParam param(kWPN_ROCKET);
			m_pEvadedBy->HandleScoringMessage(HASH_Score_TechnicalEvaded, &param, 1);
		}
	}
	else
	{
		m_pWeaponObject->SetKill(0);
		m_pEvadedBy->HandleScoringMessage(HASH_Score_TechnicalBlocked, 0, 1);
	}
}

int WeaponObject_Rocket::GetDriverStatusDuration()
{
	return m_pSetup->m_driverStatusEffect;
}

float WeaponObject_Rocket::GetDriverStatusAnim()
{
	return m_pSetup->m_driverStatusDuration;
}

// GetIsInBlockingDistance: see WeaponTargetAquisition's, which has the same name.
int WeaponObject_Rocket::GetIsInBlockingDistance() const
{
	Racer* const racer = m_pTarget;
	if (m_pWeaponObject != 0 && racer != 0)
	{
		const SlSimdMath::SlVector4& position = racer->GetPhysPosition();
		const WeaponObject* const weapon = m_pWeaponObject;
		if (!(SlSimdMath::LengthSq3(SlSimdMath::SlVec(weapon->m_position) - SlSimdMath::SlVec(position)).X() > m_blockingDistance * m_blockingDistance))
		{
			return 1;
		}
	}
	return 0;
}

void WeaponObject_Rocket::AddIgnoreRacer(Racer* racer)
{
	for (int i = 0; i < kMaxIgnored; ++i)
	{
		if (m_pIgnoreRacers[i] == racer)
		{
			return;
		}
	}
	for (int i = 0; i < kMaxIgnored; ++i)
	{
		if (m_pIgnoreRacers[i] == 0)
		{
			m_pIgnoreRacers[i] = racer;
			return;
		}
	}
}
void WeaponObject_Rocket::RemoveIgnoreRacer(Racer* racer)
{
	for (int i = 0; i < kMaxIgnored; ++i)
	{
		if (m_pIgnoreRacers[i] == racer)
		{
			m_pIgnoreRacers[i] = 0;
			return;
		}
	}
}

int WeaponObject_Rocket::ShouldIgnoreRacer(Racer* racer)
{
	for (int i = 0; i < kMaxIgnored; ++i)
	{
		if (m_pIgnoreRacers[i] == racer)
		{
			return 1;
		}
	}
	return 0;
}

bool WeaponObject_Rocket::GetIsRearFiring() const
{
	const WeaponSetup_Rocket* const setup = m_pSetup;
	return setup != 0 && setup->m_fireBackwards != 0;
}

void WeaponObject_Rocket::InitVelocityDirection()
{
	using namespace SlSimdMath;
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	Racer* const owner = weapon->m_pOwnerRacer;
	if (owner == 0)
	{
		return;
	}
	const SlBody* const body = owner->GetPhysicsBody();
	if (body == 0)
	{
		return;
	}
	SlSimdFloat speed;
	Sqrt(LengthSq3(SlVec(body->m_velocity.m_linear))).Store(speed);
	m_launchSpeed = speed;
	SlVector4& dir = m_velocityDirection;
	if (m_autoAim != 0)
	{
		dir = m_launchDirection;
		const SlBody* const frame = owner->GetPhysicsBody();
		const SlVec d(dir);
		(SplatY(d) * frame->m_shapeTransform.row[1] + SplatX(d) * frame->m_shapeTransform.row[0] + SplatZ(d) * frame->m_shapeTransform.row[2]).Store(dir);
	}
	else
	{
		dir = body->m_shapeTransform.row[2];
		if (owner->IsDrifting() != 0)
		{
			dir = WeaponHelpers::GetIdealFireDirection(*body, m_pSetup->m_objectSetup.m_driftLaunchAngle);
		}
		if (m_pSetup->m_fireBackwards != 0)
		{
			Xor(SlVec(dir), SignMask()).Store(dir);
		}
	}
	m_climbDirection = body->m_velocity.m_linear;
	m_climbDirection.W() = 0.0f;
	m_climbTime = m_pSetup->m_ownerVelocityFadeTime;
	SetW(SlVec(dir), SlVec::Splat(0.0f)).Store(dir);
	if (RaceHandler::m_eRaceType == ::eRaceType_Arena && m_pWeaponObject->m_driveMode == ::eDriveMode_Boat)
	{
		dir.Y() = 0.0f;
	}
	Normalise3(SlVec(dir)).Store(dir);
	m_direction = dir;
	const SlVec up(owner->GetPhysicsBody()->m_shapeTransform.row[1]);
	SlVector4& side = m_up;
	Cross3(up, SlVec(m_direction)).Store(side);
	Normalise3(SlVec(side)).Store(side);
}

void WeaponObject_Rocket::InitIgnoreTargets(WeaponLaunchProperties* properties)
{
	if (properties == 0)
	{
		return;
	}
	for (int i = 0; i < kMaxIgnored; ++i)
	{
		m_pIgnoreRacers[i] = 0;
		if ((properties->m_ignoreMask & (1u << i)) == 0)
		{
			continue;
		}
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		if (i == properties->m_targetIndex)
		{
			properties->m_targetIndex = -1;
		}
		bool listed = false;
		for (int j = 0; j < kMaxIgnored; ++j)
		{
			if (m_pIgnoreRacers[j] == racer)
			{
				listed = true;
				break;
			}
		}
		if (listed)
		{
			continue;
		}
		for (int j = 0; j < kMaxIgnored; ++j)
		{
			if (m_pIgnoreRacers[j] == 0)
			{
				m_pIgnoreRacers[j] = racer;
				break;
			}
		}
	}
}

void WeaponObject_Rocket::RespotWeapon()
{
	if (m_pWeaponObject == 0)
	{
		return;
	}
	NavRacingLineLocation location;
	if (!GetTargetRespotLocation(m_pTarget, location))
	{
		return;
	}
	const Racer* const target = m_pTarget;
	m_pWeaponObject->m_tracker
		.SetFixedRacingLine(target->m_lineTracker.m_location.m_pLine, target->m_lineTracker.m_location.m_segment, 0);
	const WeaponSetup_Rocket* const setup = m_pSetup;
	if (setup != 0)
	{
		m_respotOffset = setup->m_surfaceOffset;
	}
	m_pWeaponObject->m_position = location.m_position;
	SlSimdMath::SlVector4 across;
	location.GetTrackUp(&across);
	location.GetTrackDir(&m_direction);
	location.GetTrackSide(&m_up);
	(SlSimdMath::SlVec::Splat(m_respotOffset) * SlSimdMath::SlVec(across) + SlSimdMath::SlVec(m_pWeaponObject->m_position)).Store(m_pWeaponObject->m_position);
	m_pWeaponObject->m_position.W() = 1.0f;
	Racer* const racer = m_pTarget;
	if (racer == 0)
	{
		return;
	}
	m_driveMode = ::eDriveMode_Car;
	if (racer->GetDriveMode(1) == ::eDriveMode_Plane)
	{
		m_driveMode = ::eDriveMode_Plane;
		return;
	}
	if (m_pTarget->GetDriveMode(1) == ::eDriveMode_Boat)
	{
		m_driveMode = ::eDriveMode_Boat;
	}
}

float WeaponObject_Rocket::CalculateSteeringYaw()
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0.0f;
	}
	const Racer* const target = m_pTarget;
	if (target == 0)
	{
		return 0.0f;
	}
	const SlSimdMath::SlVec direction = SlSimdMath::Normalise3(SlSimdMath::SlVec(target->GetPhysPosition()) - weapon->m_position);
	const float yaw = SlSimdMath::Dot3(direction, SlSimdMath::SlVec(m_matrix.row[0])).X();
	if (yaw < -1.0f)
	{
		return -1.0f;
	}
	if (yaw > 1.0f)
	{
		return 1.0f;
	}
	return yaw;
}

void WeaponObject_Rocket::UpdateChaseMode(float dt)
{
	if (m_pSetup->m_useChaseMode == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 velocity;
	(SlSimdMath::SplatX(SlSimdMath::SlVec(m_speed)) * SlSimdMath::SlVec(m_direction)).Store(velocity);
	const float yaw = CalculateSteeringYaw();
	unsigned int evaded = 0;
	const unsigned int result = m_chaseMode.Update(dt, velocity, yaw, m_matrix, evaded);
	if (evaded == 0 && result == 0)
	{
		return;
	}
	RaceHandler::m_pWorld->m_pWeaponManager->SendNetMessage_EvadeWeapon(m_pTarget, m_pWeaponObject, 0, evaded);
}

void WeaponObject_Rocket::UpdateNavTracker(float dt)
{
	const Racer* const target = m_pTarget;
	if (target != 0)
	{
		const WeaponObject* const weapon = m_pWeaponObject;
		const WeaponSetup_Rocket* const setup = m_pSetup;
		if (weapon->m_age < weapon->m_lifetime - setup->m_lerpToTargetOffsetDelay)
		{
			const float blend = setup->m_lerpToTargetOffsetRate * dt + m_offsetBlend;
			m_offsetBlend = blend;
			float clamped = blend;
			if (clamped < 0.0f)
			{
				clamped = 0.0f;
			}
			else if (clamped > 1.0f)
			{
				clamped = 1.0f;
			}
			float angle = 1.0f - clamped;
			angle = static_cast<float>(angle * static_cast<double>(kHalfPi));
			const float weight = static_cast<float>(sin(angle));
			m_offset = (1.0f - weight) * m_targetOffset + weight * m_startOffset;
		}
		m_targetOffset = target->m_lineTracker.m_location.m_across;
	}
	WeaponObject* const weapon = m_pWeaponObject;
	weapon->m_tracker.UpdatePosition(weapon->m_position, 0);
}

void WeaponObject_Rocket::GetTrackUp(SlSimdMath::SlVector4* up)
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	if (weapon->m_tracker.m_location.m_pLine != 0)
	{
		SlSimdMath::SlVector4 a;
		SlSimdMath::SlVector4 b;
		SlSimdMath::SlVector4 c;
		GetSplineBasis(&a, &b, &c, up);
		return;
	}
	SlSimdMath::SlVec(SlSimdMath::cYAxis).Store(*up);
}

int WeaponObject_Rocket::HitWater(SlSimdMath::SlSimdFloat& height, SlSimdMath::SlMatrix4& m)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return 0;
	}
	WaterSurfaceProperties water(1);
	using namespace SlSimdMath;
	if (Racer::GetWaterProperties(weapon->m_position, SlSimdFloat(weapon->m_hitRadius + m_respotOffset), water) == 0)
	{
		return 0;
	}
	// the surface height is the y lane of the water's point, splatted
	height.m_value = SplatY(SlVec(water.m_surface)).m;
	{
		using namespace SlSimdMath;
		const SlVec n(water.m_normal);
		const SlVec side = Normalise3(Cross3(n, SlVec(m_direction)));
		const SlVec forward = Normalise3(Cross3(side, n));
		side.Store(m.row[0]);
		n.Store(m.row[1]);
		forward.Store(m.row[2]);
	}
	return 1;
}

int WeaponObject_Rocket::HitGround(SlSimdMath::SlVector4& point, SlSimdMath::SlMatrix4& m)
{
	using namespace SlSimdMath;
	if (m_pWeaponObject == 0)
	{
		return 0;
	}
	SlVec(g_SlVector4_Zero).Store(point);
	SlVector4 up;
	if (m_pWeaponObject != 0)
	{
		if (m_pWeaponObject->m_tracker.m_location.m_pLine != 0)
		{
			SlVector4 position;
			SlVector4 direction;
			SlVector4 side;
			GetSplineBasis(&position, &direction, &side, &up);
		}
		else
		{
			up = SlVec(cYAxis);
		}
	}
	const SlVector4 down = Xor(SlVec(up), SignMask());
	WeaponObject* const weapon = m_pWeaponObject;
	const SlVector4 start = SlVec(_mm_set_ss(-weapon->m_hitRadius));
	const SlVector4 range = SlVec(_mm_set_ss(weapon->m_hitRadius + weapon->m_hitRadius + m_respotOffset));
	SlVector4 normal;
	if (weapon->GetSurfacePoint(weapon->m_position, down, range, start, point, normal) == 0)
	{
		return 0;
	}
	normal = Normalise3(SlSimdMath::SlVec(normal));
	if (Abs(Dot3(SlVec(m_pWeaponObject->m_model.row[1]), SlVec(normal))).X() < SlVec(_mm_set_ss(0.001f)).X())
	{
		normal = up;
	}
	{
		using namespace SlSimdMath;
		const SlVec n(normal);
		const SlVec side = Normalise3(Cross3(n, SlVec(m_pWeaponObject->m_model.row[2])));
		const SlVec forward = Normalise3(Cross3(side, n));
		side.Store(m.row[0]);
		n.Store(m.row[1]);
		forward.Store(m.row[2]);
	}
	return 1;
}

void WeaponObject_Rocket::MoveDirectlyToTarget(float dt)
{
	Racer* const target = m_pTarget;
	if (target == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4 position(target->GetPhysPosition());
	UpdateDirectionToTarget(position, dt);
}
void WeaponObject_Rocket::MoveDirectlyToOffset(float dt)
{
	if (m_pTarget != 0)
	{
		UpdateDirectionToTarget(m_offsetPoint, dt);
	}
}

void WeaponObject_Rocket::UpdateChasePosition(float dt)
{
	using namespace SlSimdMath;
	if (m_pTarget == 0)
	{
		return;
	}
	const SlVector4 position = m_pTarget->GetPhysPosition();
	SlVector4 forward = m_pTarget->GetPhysicsBody()->m_shapeTransform.row[2];
	SlVector4 up = m_pTarget->GetPhysicsBody()->m_shapeTransform.row[1];
	SlVector4 side = m_pTarget->GetPhysicsBody()->m_shapeTransform.row[0];
	if (m_pTarget->IsDrifting() != 0)
	{
		const SlBody* const body = m_pTarget->GetPhysicsBody();
		if (body != 0)
		{
			forward = Normalise3(SlVec(body->m_velocity.m_linear));
			side = SetW(Normalise3(Cross3(SlVec(up), SlVec(forward))), SlVec::Splat(0.0f));
		}
	}
	if (m_snakingSpeed > 0.0f)
	{
		m_snakingPhase = m_snakingSpeed * 60.0f * dt + m_snakingPhase;
		m_sideSpeed = cosf(m_snakingPhase);
		side = SlVec::Splat(m_sideSpeed * m_snakingMaxOffsetX) * side;
	}
	else
	{
		side = SlVec(g_SlVector4_Zero);
	}
	if (m_retarget != 0)
	{
		SlVector4 splineUp;
		GetSplineBasis(&m_offsetPoint, &forward, &splineUp, &up);
	}
	const SlVec distance = SplatX(SlVec(m_chaseDistanceScale));
	(SplatX(SlVec(m_chaseOffsetY)) * up * distance + SplatX(SlVec(m_chaseOffsetZ)) * forward * distance + side + position)
		.Store(m_offsetPoint);
}

void WeaponObject_Rocket::GetNearestSplineBasis(SlSimdMath::SlVector4* side, SlSimdMath::SlVector4* up)
{
	using namespace SlSimdMath;
	SlVector4 position = SlVec(g_SlVector4_Zero);
	SlVector4 across = SlVec(g_SlVector4_XAxis);
	SlVector4 direction = SlVec(g_SlVector4_ZAxis);
	if (!GetSplineBasis(&position, &direction, &across, up))
	{
		SlVec(0.0f, 1.0f, 0.0f, 1.0f).Store(*up);
	}
	Cross3(SlVec(*up), SlVec(m_direction)).Store(*side);
}

float WeaponObject_Rocket::CalcDistanceToTarget(Racer* racer)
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
	if (weapon->m_tracker.m_location.m_pLine == 0)
	{
		return SlSimdMath::Sqrt(SlSimdMath::LengthSq3(
			SlSimdMath::SlVec(racer->GetPhysPosition()) - SlSimdMath::SlVec(m_pWeaponObject->m_pOwnerRacer->GetPhysPosition()))).X();
	}
	float distance = GetTrackDistInMeters(&racer->m_lineTracker);
	if (m_pSetup->m_fireBackwards == kSetup_RearFiringOn)
	{
		distance = -distance;
	}
	return distance;
}

void WeaponObject_Rocket::Detonate(Racer* victim)
{
	if (m_pWeaponObject == 0)
	{
		return;
	}

	Racer* const target = m_pTarget;
	if (target != 0)
	{
		target->m_statusController.ClearStatus(::status_Incoming);
		m_pTarget = 0;
	}

	m_pWeaponObject->PlaySound(::kStop_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	m_pWeaponObject->PlaySound(::kPlay_FadeAway, AudioNodesType_Weapon, 0, 1);
	m_pWeaponObject->PlaySound(::kPlay_PerformAction, AudioNodesType_Weapon, 0, 1);
	if (m_pWeaponObject->m_pOwnerRacer != 0 && m_pSetup != 0)
	{
		m_pWeaponObject->Explode(victim);
	}
}

void WeaponObject_Rocket::StartVapourTrails()
{
	for (int i = 0; i < kNumTrails; ++i)
	{
		SeInstanceNodeVapourTrail* const trail = m_trails[i].Get();
		if (trail == 0)
		{
			continue;
		}
		const int type = m_pWeaponObject->m_type;
		if (type == ::kWPN_NON_HOMING_ROCKET || type == ::kWPN_NON_HOMING_ROCKET_ALT ||
			type == ::kWPN_ARENA_NON_HOMING_ROCKET)
		{
			continue;
		}
		trail->Start(kTrailStart);
	}
}

int WeaponObject_Rocket::AllowCollision(Racer* racer)
{
	if (m_pEvadedBy == racer)
	{
		return 0;
	}
	if (m_pSetup->m_useChaseMode == kChaseMode_On && m_chaseMode.m_pLostTarget == racer)
	{
		return 0;
	}
	if (m_state != kState_SteerYaw)
	{
		unsigned int evade;
		if (BlockedForLockOn(racer, evade))
		{
			return 0;
		}
		return 1;
	}
	Racer* const target = m_pTarget;
	if (target != racer)
	{
		return 1;
	}
	const SlSimdMath::SlVector4& velocity = target->GetPhysicsBody()->m_velocity.m_linear;
	const SlSimdMath::SlVec speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(velocity)));
	SlSimdMath::SlSimdFloat threshold = m_speedThreshold;
	if (m_pTarget->m_driveMode == ::eDriveMode_Plane)
	{
		threshold = m_speedThresholdFlying;
	}
	// a target slower than the threshold is still hit (both paths allow the collision)
	if (SlSimdMath::MoveMask(SlSimdMath::CmpLt(SlSimdMath::SplatX(speed), SlSimdMath::SplatX(SlSimdMath::SlVec(threshold)))) != 0)
	{
		return 1;
	}
	return 1;
}

void WeaponObject_Rocket::ChangeLaunchGroupTargetting(Racer* racer, unsigned int release)
{
	// the other rockets of the same salvo must not pick (or may pick again) this racer
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}

	WeaponObject* group[3];
	int count = 0;
	RaceHandler::m_pWorld->m_pWeaponManager
		->GetActiveWeaponsFromLaunchGroup(weapon->m_pOwnerRacer, weapon->m_launchGroup, group, 3, count);
	for (int i = 0; i < count; ++i)
	{
		if (WeaponObject::IsTypeRocket(group[i]->m_type) != 0 && group[i] != m_pWeaponObject)
		{
			WeaponObject_Rocket* const other = group[i]->m_pRocket;
			if (release == 0)
			{
				other->AddIgnoreRacer(racer);
			}
			else
			{
				other->RemoveIgnoreRacer(racer);
			}
		}
	}
}

void WeaponObject_Rocket::ProcessTransform(TriggerPhantomCollisionListener* listener)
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

	// the gate's transform types pick the drive mode the rocket continues in
	const unsigned int* const hashes = gate->m_messageHashes;
	for (int i = 0; i < 8; ++i)
	{
		if (hashes[i] == HASH_TransformPlane)
		{
			m_driveMode = ::eDriveMode_Plane;
		}
		else if (hashes[i] == HASH_TransformBoat)
		{
			m_driveMode = ::eDriveMode_Boat;
		}
		else if (hashes[i] == HASH_TransformCar)
		{
			m_driveMode = ::eDriveMode_Car;
		}
	}
}

bool WeaponObject_Rocket::HandleCollisionWithSurface(const SlCollisionPoint& point, const SlCollisionObject&)
{
	const unsigned int flags = point.m_material[0];
	if (((flags & 8) | 0x200) != 0 && (flags & kSurface_Blocking) != 0)
	{
		return false;
	}
	return true;
}

void WeaponObject_Rocket::Init_Rocket(WeaponLaunchProperties* props, SlSimdMath::SlVector4* direction)
{
	using namespace SlSimdMath;
	SlVec(g_SlVector4_YAxis).Store(m_crossSection);
	if (m_pWeaponObject == 0 || props == 0)
	{
		return;
	}
	if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
	}
	Racer* const owner = props->m_pRacer;
	const unsigned int type = static_cast<unsigned int>(props->m_type);
	m_pSetup = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, owner);
	if (m_pSetup == 0)
	{
		return;
	}
	m_chaseMode.Reset();
	const WeaponSetup_Rocket* setup = m_pSetup;
	const WeaponSetupChaseMode* const chase = &setup->m_chaseMode;
	if (chase != 0)
	{
		m_chaseMode.m_setup = *chase;
	}
	m_fixedTime = setup->m_animatedWarning != 0;
	m_picksTargets = setup->m_homeOntoTarget != 0;
	m_launcher = static_cast<unsigned int>(props->m_launcher);
	m_state = kState_Launch;
	m_pTarget = 0;
	m_pEvadedBy = 0;
	m_launchDirection = props->m_direction;
	const int launched = props->m_type;
	if (setup->m_autoAim.m_enabled == 0 && launched != ::kWPN_AIR_MACHINEGUN && launched != ::kWPN_ENEMY_LASER &&
		launched != ::kWPN_ROCKET_ALLSTAR && (props->m_flags & 8) == 0)
	{
		m_autoAim = 0;
	}
	else
	{
		m_autoAim = 1;
		if (setup->m_autoAim.m_enabled != 0 && setup->m_homeOntoTarget == 0)
		{
			props->m_targetIndex = -1;
		}
	}
	SlVec(g_SlVector4_Zero).Store(m_launchOffset);
	InitIgnoreTargets(props);
	if (0 <= props->m_targetIndex)
	{
		m_pTarget = RaceHandler::GetCar(props->m_targetIndex);
	}
	if (m_pWeaponObject->m_pOwnerRacer != 0)
	{
		m_launchOffset = props->m_vectorA;
		InitVelocityDirection();
		*direction = m_velocityDirection;
		const SlBody* const body = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody();
		const SlMatrix4& m = body->m_shapeTransform;
		const SlVec o = SlVec(m_launchOffset);
		((SplatY(o) * SlVec(m.row[1]) + SplatX(o) * SlVec(m.row[0])) + (SplatZ(o) * SlVec(m.row[2]) + SlVec(m.row[3]))).Store(m_launchPosition);
		if (m_pTarget == 0)
		{
			const TargetingSystem* const lockOn = static_cast<TargetingSystem*>(
				m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_TARGETING));
			if (lockOn != 0)
			{
				m_pTarget = lockOn->m_targetingAllowed == 0 ? 0 : lockOn->m_pTargetRacer;
			}
		}
		if (m_pTarget != 0)
		{
			Message* const message = ::MessageManager::Send(MSG_SET_AI_WEAPONFIRED, 0, m_pTarget, 0, 1);
			message->m_incomingWeapon.m_pShooter = m_pWeaponObject->m_pOwnerRacer;
			message->m_incomingWeapon.m_pRocket = this;
		}
	}
	else
	{
		if (m_autoAim != 0)
		{
			const SlVec launch = SlVec(props->m_direction);
			launch.Store(m_direction);
			launch.Store(m_velocityDirection);
			*direction = m_direction;
		}
		m_climbTime = 0.0f;
		SlVec(g_SlVector4_Zero).Store(m_climbDirection);
	}
	m_noAcceleration = 0;
	m_pWeaponObject->m_age = m_pSetup->m_time;
	m_pWeaponObject->m_lifetime = m_pSetup->m_time;
	setup = m_pSetup;
	SlVec(g_SlVector4_YAxis).Store(m_splineUpSaved);
	m_changeDirectionRate = SlSimdFloat(setup->m_changeDirectionRate);
	m_turnToTargetThreshold = SlSimdFloat(setup->m_turnToTargetThreshold);
	{
		const float value = setup->m_initSpeed * kMphToMetresPerSecond;
		m_initSpeed = SlSimdFloat(value);
	}
	m_homingLead = setup->m_startHomingTime;
	{
		const float value = setup->m_acceleration * kMphToMetresPerSecond;
		m_acceleration = SlSimdFloat(value);
	}
	{
		const float value = setup->m_maxSpeed * kMphToMetresPerSecond;
		m_maxSpeed = SlSimdFloat(value);
	}
	{
		const float value = setup->m_maxSpeedAir * kMphToMetresPerSecond;
		m_maxSpeedAir = SlSimdFloat(value);
	}
	m_turnTime = setup->m_warningDuration;
	{
		const float value = setup->m_chaseMinSpeed * kMphToMetresPerSecond;
		m_speedThreshold = SlSimdFloat(value);
	}
	{
		const float value = setup->m_chaseMinSpeedAir * kMphToMetresPerSecond;
		m_speedThresholdFlying = SlSimdFloat(value);
	}
	m_targetDistance = SlSimdFloat(-1.0f);
	m_retargetTime = setup->m_maximumHomingTime;
	m_hitDistance = setup->m_stopHomingDistanceToTarget;
	m_pWeaponObject->m_hitRadius = 1.0f;
	setup = m_pSetup;
	m_launchDelay = setup->m_chargeUpDuration;
	m_chargeUpOffsetDistance = SlSimdFloat(setup->m_chargeUpOffsetDistance);
	m_chaseOffsetZ = SlSimdFloat(setup->m_chaseOffsetZ);
	m_chaseOffsetY = SlSimdFloat(setup->m_chaseOffsetY);
	m_offsetPoint = m_pWeaponObject->m_position;
	{
		const float value = setup->m_chaseAccn * kMphToMetresPerSecond;
		m_chaseAccn = SlSimdFloat(value);
	}
	m_chaseDuration = SlSimdFloat(setup->m_chaseDuration);
	m_snakingSpeed = setup->m_chaseSnakingSpeed;
	m_snakingMaxOffsetX = setup->m_chaseSnakingMaxOffsetX;
	m_sideLimit = setup->m_chaseSnakingBreakLockonLimit;
	m_diveSpeed = setup->m_chaseApproachSpeed * kMphToMetresPerSecond;
	m_blockingDistance = setup->m_boostBlockThreshold;
	m_respotOffset = setup->m_surfaceOffset;
	m_minHover = setup->m_surfaceOffsetMin;
	m_keepAcross = setup->m_followSplineUndulationsOnly;
	m_detectWaterSurface = setup->m_detectWaterSurface;
	m_expireDistFromTrack = setup->m_expireDistFromTrack;
	m_sideSpeed = 0.0f;
	m_offsetBlend = 0.0f;
	CopyMatrix(m_matrix, g_SlMatrix4_Identity);
	m_pWeaponObject->m_hitRadius = m_pSetup->m_hitRadius;
	m_pWeaponObject->m_modelScale = m_pSetup->m_modelScale;
	setup = m_pSetup;
	m_speedBlendTime = setup->m_modelScaleTime;
	m_chaseDistanceScale = SlSimdFloat(1.0f);
	m_turnRate = SlSimdFloat(0.0f);
	m_defaultFireForward = setup->m_defaultFireFWD;
	m_retarget = setup->m_targetFirstPlace;
	m_turnDistance = setup->m_passTargetDistance;
	m_life = setup->m_firstPlaceFollowTargetDuration;
	m_pWeaponObject->m_collision.m_collides = 1;
	setup = m_pSetup;
	m_respotTimer = 0.0f;
	m_targetTrackDist = 0.0f;
	m_matchSpeedTime = setup->m_matchSpeedDuration;
	m_matchSpeedMinimum = setup->m_matchSpeedMin * kMphToMetresPerSecond;
	WeaponObject* const weapon = m_pWeaponObject;
	m_matchSpeedScale = setup->m_matchSpeedMod;
	m_targetTimer = 0.0f;
	if (weapon->m_pOwnerRacer == 0)
	{
		return;
	}
	m_driveMode = ::eDriveMode_Car;
	const int mode = weapon->m_pOwnerRacer->m_driveMode;
	if (mode == ::eDriveMode_Plane)
	{
		m_driveMode = ::eDriveMode_Plane;
	}
	else if (mode == ::eDriveMode_Boat)
	{
		m_driveMode = ::eDriveMode_Boat;
	}
	NavRacingLineTracker* const tracker = &weapon->m_tracker;
	if (tracker != 0)
	{
		tracker->Reset();
	}
	m_pWeaponObject->InitRacingLine(m_pTarget);
	NavRacingLineLocation* location;
	if (m_pWeaponObject->GetSurfacePointInfo(m_launchPosition, &location) != 0)
	{
		setup = m_pSetup;
		m_offset = location->m_across;
		if (setup->m_targetOffsetRandMin != 0.0f || setup->m_targetOffsetRandMax != 0.0f)
		{
			float offset = m_offset + (0.5f - RandGame.genrand_f32(setup->m_targetOffsetRandMin, setup->m_targetOffsetRandMax));
			if (offset < 0.0f)
			{
				offset = 0.0f;
			}
			else if (offset > 1.0f)
			{
				offset = 1.0f;
			}
			m_offset = offset;
		}
		if (m_pWeaponObject->m_driveMode == ::eDriveMode_Plane)
		{
			location->m_across = m_offset;
			const SlVector4 surface = SlVec(location->LocalToWorldSurface()->m_position);
			m_respotOffset = m_pWeaponObject->m_position.Y() - surface.Y();
		}
	}
	else
	{
		m_offset = 0.5f;
	}
	m_startOffset = m_offset;
	float targetOffset = 0.0f;
	if (m_pTarget != 0)
	{
		targetOffset = m_pTarget->m_lineTracker.m_location.m_across;
	}
	m_targetOffset = targetOffset;
}

void WeaponObject_Rocket::UpdateRespot(float dt)
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	const WeaponSetup_Rocket* setup = m_pSetup;
	if (setup == 0 || weapon->m_type != kWPN_1ST_PLACE_ATTACK_PROJECTILE)
	{
		return;
	}
	if (m_pTarget != 0)
	{
		if (0.0f > m_respotTimer)
		{
			RespotWeapon();
			m_respotTimer = 0.0f;
		}
		else if (m_respotTimer == 0.0f
			&& (0.0f > m_targetTrackDist || setup->m_catchUpTriggerDist < m_targetTrackDist))
		{
			m_respotTimer = setup->m_catchUpLeaveTime;
		}
	}
	else
	{
		m_respotTimer = 0.0f;
	}
	if (!(m_respotTimer > 0.0f))
	{
		return;
	}
	const float left = m_respotTimer - dt;
	m_respotTimer = left;
	setup = m_pSetup;
	if (setup == 0)
	{
		return;
	}
	const float span = setup->m_catchUpLeaveTime - setup->m_catchUpStartMoveUpTime;
	if (!(span > left))
	{
		return;
	}
	float weight = 1.0f;
	if (span > 0.0f)
	{
		const float fraction = left / span;
		weight = 1.0f - (fraction < 0.0f ? 0.0f : (fraction < 1.0f ? fraction : 1.0f));
	}
	m_respotOffset = dt * setup->m_catchUpFlyUpRate * weight + m_respotOffset;
}

// MoveAboveGround: keeps the rocket at its hover height over ground or water (the higher of the two, with that surface's up), saving
// the up as the spline up. With neither under it, the rocket falls (gravity 9.8 in collision rocket races or the setup's value)
// along the track's down. The position's w ends as 1.
void WeaponObject_Rocket::MoveAboveGround(float dt)
{
	using namespace SlSimdMath;
	SlMatrix4A ground;
	SlMatrix4A water;
	CopyMatrix(ground, g_SlMatrix4_Identity);
	CopyMatrix(water, g_SlMatrix4_Identity);
	SlVector4 point;
	int onGround = 0;
	if (HitGround(point, ground.AsMatrix4()) != 0)
	{
		m_fallSpeed = 0.0f;
		onGround = 1;
	}
	SlSimdFloat level;
	SlVec at;
	SlVec up;
	bool hover = true;
	if (HitWater(level, water.AsMatrix4()) != 0)
	{
		m_fallSpeed = 0.0f;
		if (onGround == 0 || SlVec(level).X() > SplatY(SlVec(point)).X())
		{
			at = SetY(SlVec(m_pWeaponObject->m_position), SplatX(SlVec(level)));
			up = SlVec(water.r1);
		}
		else
		{
			at = SlSimdMath::SlVec(point);
			up = SlVec(ground.r1);
		}
	}
	else if (onGround)
	{
		at = SlSimdMath::SlVec(point);
		up = SlVec(ground.r1);
	}
	else
	{
		float gravity = RaceHandler::m_eRaceType == ::eRaceType_Arena ? 9.8f : 0.0f;
		const WeaponSetup_Rocket* const setup = m_pSetup;
		if (setup != 0 && setup->m_gravity != 0.0f)
		{
			gravity = setup->m_gravity;
		}
		m_fallSpeed = gravity * dt + m_fallSpeed;
		SlVector4 down;
		GetTrackUp(&down);
		down = Normalise3(SlSimdMath::SlVec(down));
		SlVector4& position = m_pWeaponObject->m_position;
		(SlVec(position) - SlVec::Splat(m_fallSpeed) * SlVec(down)).Store(position);
		hover = false;
	}
	if (hover)
	{
		SlVector4& position = m_pWeaponObject->m_position;
		if (Dot3(SlVec(position) - at, up).X() < m_respotOffset)
		{
			(SlVec::Splat(m_respotOffset) * up + at).Store(position);
		}
		up.Store(m_splineUpSaved);
	}
	SlVector4& position = m_pWeaponObject->m_position;
	SetW(SlVec(position), SlVec::Splat(1.0f)).Store(position);
}

void WeaponObject_Rocket::UpdateSteeringYaw(float dt)
{
	using namespace SlSimdMath;
	if (m_pWeaponObject == 0)
	{
		return;
	}
	const float yaw = CalculateSteeringYaw();
	SlMatrix4R m;
	StoreIdentity(m.AsMatrix4());
	SlMatrix_RotateLocalY(m_chaseMode.m_yawTurnSpeed * yaw * dt, m.AsMatrix4());
	SlVector4& dir = m_direction;
	const SlVec d(dir);
	((SplatX(d) * SlVec(m.row[0]) + SplatY(d) * SlVec(m.row[1])) + SplatZ(d) * SlVec(m.row[2])).Store(dir);
	SlVector4 side;
	GetNearestSplineBasis(&m_up, &side);
	Cross3(SlVec(m_up), SlVec(side)).Store(dir);
}

Racer* WeaponObject_Rocket::GetHomingTargetCar()
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0 || weapon->m_pOwnerRacer == 0)
	{
		return 0;
	}
	SlSimdMath::SlVec nearest = _mm_set_ss(kNoDistance);           // the distance in the x lane
	Racer* best = 0;
	for (int i = 0; i < g_GameConfig.m_numCars; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || racer == m_pWeaponObject->m_pOwnerRacer)
		{
			continue;
		}
		if ((racer->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) != 0)
		{
			continue;
		}
		unsigned int evade;
		if (BlockedForLockOn(racer, evade) || !AllowLockOn(racer) || ShouldIgnoreRacer(racer))
		{
			continue;
		}
		if (m_retarget == 0)
		{
			const SlSimdMath::SlVec distance = _mm_set_ss(CalcDistanceToTarget(racer));
			if (SlSimdMath::AllLess(SlSimdMath::SlVec::Splat(0.0f), SlSimdMath::SplatX(distance)) &&
				SlSimdMath::AllLess(SlSimdMath::SplatX(distance), SlSimdMath::SplatX(nearest)))
			{
				best = racer;
				nearest = distance;
			}
		}
		else
		{
			const RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0 && stats->m_position == 0)
			{
				return racer;
			}
		}
	}
	return best;
}

void WeaponObject_Rocket::Destroy()
{
	for (int i = 0; i < kNumTrails; ++i)
	{
		SeInstanceNodeVapourTrail* const trail = m_trails[i].Get();
		if (trail == 0)
		{
			continue;
		}
		trail->Stop();
		m_trails[i]->m_lingerTime = kTrailFadeTime;
		m_trails[i] = 0;
	}
	if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world
			.Remove(&m_ray);
	}
	EndEffects();
	m_pWeaponObject->m_pAnimation = 0;
}

void WeaponObject_Rocket::UpdateTransform()
{
	using namespace SlSimdMath;
	SlMatrix4& m = m_matrix;
	StoreIdentity(m);
	const SlVec side(m_up);
	Normalise3(Cross3(SlVec(m_direction), side)).Store(m.row[1]);
	side.Store(m.row[0]);
	m.row[2] = m_direction;
	m.row[3] = m_pWeaponObject->m_position;
	Normalise3(SlVec(m.row[0])).Store(m.row[0]);
	Normalise3(SlVec(m.row[1])).Store(m.row[1]);
	const SlVec r0(m.row[0]);
	Cross3(r0, SlVec(m.row[1])).Store(m.row[2]);
	Cross3(SlVec(m.row[2]), r0).Store(m.row[1]);
	const SlVector4 position = m_pWeaponObject->m_position;
	if (position.X() != position.X() || position.Y() != position.Y() || position.Z() != position.Z())
	{
		SlDebugPrintfNoLevel("Hello %f,%f,%f\n", static_cast<double>(position.X()), static_cast<double>(position.Y()), static_cast<double>(position.Z()));
	}
	WeaponObject* const weapon = m_pWeaponObject;
	const SlVector4 offset = weapon->m_sinMovement.CalculateSinMovementOffset(weapon->m_age0, m.row[1], m.row[2]);
	(SlSimdMath::SlVec(offset) + m.row[3]).Store(m.row[3]);
	SlBody* const body = m_pWeaponObject->m_pPhysicsBody;
	body->SetWorldTransformInternal(m, 1);
	CopyMatrix(body->m_previousTransform, body->m_bodyTransform);
	body->ResetConstraints();
	CopyMatrix(m_pWeaponObject->m_model, m);
}

void WeaponObject_Rocket::OnChangeTarget(Racer* target)
{
	Racer* const previous = m_pTarget;
	if (previous != 0)
	{
		ChangeLaunchGroupTargetting(previous, 1);
	}
	m_pTarget = target;
	if (target != 0)
	{
		ChangeLaunchGroupTargetting(target, 0);
	}
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon != 0)
	{
		weapon->InitRacingLine(target);
	}
}

void WeaponObject_Rocket::HitTriggerPhantom(TriggerPhantomCollisionListener* listener)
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

void WeaponObject_Rocket::UpdateCollision(float dt)
{
	using namespace SlSimdMath;
	WeaponObject* weapon = m_pWeaponObject;
	if (WeaponObject::IsTypeNonHomingRocket(weapon->m_type) != 0)
	{
		float length = SlVec(m_speed).X();
		if (m_pWeaponObject->m_age0 >= 0.0f &&
			m_pWeaponObject->m_age0 <= m_pSetup->m_chargeUpDuration)
		{
			length = m_pSetup->m_initSpeed * dt;
		}
		if (length < 1.0f)
		{
			length = 1.0f;
		}
		else if (100.0f < length)
		{
			length = 100.0f;
		}
		const float half = length * 0.5f;
		const SlMatrix4& m = m_matrix;
		SlMatrix4R box;
		Multiply(SlMat(SlVec(cXAxis), SlVec(cYAxis), SlVec(0.0f, 0.0f, half, 0.0f), SlVec(cWAxis)), m).Store(box.AsMatrix4());
		(SlVec::Splat(half) * m.row[2] + SlVec(box.row[3])).Store(box.row[3]);
		const SlVector4 offset = SlVec(cZero);
		m_pWeaponObject->CheckCollision(0, offset, &box.AsMatrix4());
	}
	else
	{
		const SlVector4 offset = SlVec(cZero);
		m_pWeaponObject->CheckCollision(0, offset, 0);
	}
	if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
	{
		const SlVector4 ahead = SlVec::Splat(2.5f) * m_direction;
		if (m_ray.RayCast(m_pWeaponObject->m_position, ahead, CollisionTypes_Unknown4, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
		{
			Detonate(0);
			Destroy();
		}
		return;
	}
	weapon = m_pWeaponObject;
	if (weapon->m_tracker.m_location.m_pLine != 0 && weapon->m_pOwnerRacer != 0 &&
		weapon->m_driveMode == ::eDriveMode_Car)
	{
		const float across = weapon->m_tracker.m_location.m_across;
		if (across < -m_expireDistFromTrack || m_expireDistFromTrack + 1.0 < across)
		{
			weapon->SetKill(0);
		}
	}
}

WeaponObject_Rocket::~WeaponObject_Rocket()
{
}

void WeaponObject_Rocket::UpdateTargets()
{
	WeaponManager* const manager = RaceHandler::m_pWorld->m_pWeaponManager;
	if (m_pSetup->m_fireBackwards != 0)
	{
		Racer* const car = GetHomingTargetCar();
		if (car != 0 && car != m_pTarget)
		{
			WeaponObject* const weapon = m_pWeaponObject;
			if (!weapon->m_pOwnerRacer->IsRemotePlayer())
			{
				manager->SendNetMessage_WeaponChangeTarget(weapon, car);
			}
		}
	}
	else
	{
		Racer* const target = m_pTarget;
		bool retarget = false;
		if (target == 0)
		{
			if (RaceHandler::m_eRaceType != ::eRaceType_Arena)
			{
				const WeaponObject* const weapon = m_pWeaponObject;
				retarget = weapon->m_lifetime - weapon->m_age < m_retargetTime;
			}
		}
		else if (m_retarget != 0)
		{
			if (m_state != kState_Homing)
			{
				const RacerStats* const stats = target->m_pRacerStats;
				retarget = stats != 0 && stats->m_position != 0;
			}
		}
		else
		{
			if (GetIsInBlockingDistance())
			{
				unsigned int evade = 0;
				if (BlockedForLockOn(m_pTarget, evade))
				{
					Racer* const blocked = m_pTarget;
					if (!blocked->IsRemotePlayer())
					{
						manager->SendNetMessage_EvadeWeapon(blocked, m_pWeaponObject, evade, 1);
					}
				}
			}
			UpdateBarrelRollStatus();
		}
		if (retarget)
		{
			Racer* const car = GetHomingTargetCar();
			if (car != 0 && car != m_pTarget)
			{
				WeaponObject* const weapon = m_pWeaponObject;
				if (!weapon->m_pOwnerRacer->IsRemotePlayer())
				{
					manager->SendNetMessage_WeaponChangeTarget(weapon, car);
				}
			}
		}
		if (m_pSetup->m_useChaseMode == kChaseMode_On)
		{
			m_chaseMode.SetTarget(m_pTarget);
		}
	}
	Racer* const target = m_pTarget;
	const WeaponObject* const weapon = m_pWeaponObject;
	if (target != 0 && weapon->m_tracker.m_location.m_pLine != 0)
	{
		m_targetTrackDist = weapon->m_tracker.GetTrackDistTo(&target->m_lineTracker);
	}
	else
	{
		m_targetTrackDist = 0.0f;
	}
}

void WeaponObject_Rocket::ApplyAcceleration(float dt)
{
	using namespace SlSimdMath;
	WeaponObject* weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	switch (m_state)
	{
	case kState_Homing:
	{
		Racer* const target = m_pTarget;
		if (target == 0)
		{
			return;
		}
		const SlVector4 velocity = SlVec(target->GetPhysicsBody()->m_velocity.m_linear);
		WeaponObject* const w = m_pWeaponObject;
		const SlVector4 step = SplatX(SlVec(_mm_load_ss(&dt))) * SlVec(kStepXYZ);
		if (w->m_type != ::kWPN_ARENA_ROCKET)
		{
			SlVector4& position = w->m_position;
			(SlSimdMath::SlVec(step) * SlSimdMath::SlVec(velocity) + position).Store(position);
			SlVector4& moved = m_pWeaponObject->m_position;
			(Normalise3(SlVec(m_direction)) * SplatX(SlVec(m_turnSpeed)) + moved).Store(moved);
			return;
		}
		const SlVec d = SlVec(target->GetPhysPosition()) - w->m_position;
		if (Sqrt(Dot3(d, d)).X() < m_pSetup->m_turnToTargetThreshold)
		{
			SlVector4& position = m_pWeaponObject->m_position;
			(SlSimdMath::SlVec(step) * SlSimdMath::SlVec(velocity) + position).Store(position);
		}
		SlVector4& position = m_pWeaponObject->m_position;
		(SlVec(m_direction) + position).Store(position);
		return;
	}
	case kState_HoldOffset:
	{
		Racer* const target = m_pTarget;
		if (target == 0)
		{
			return;
		}
		const SlVector4 velocity = SlVec(target->GetPhysicsBody()->m_velocity.m_linear);
		WeaponObject* const w = m_pWeaponObject;
		const SlVector4 step = SplatX(SlVec(_mm_load_ss(&dt))) * SlVec(kStepXYZ);
		const SlVec d = SlVec(target->GetPhysPosition()) - w->m_position;
		const SlVec squared = d * d;
		WeaponObject* const now = m_pWeaponObject;
		if (now->m_type != ::kWPN_ARENA_ROCKET || Sqrt(Sum3(squared)).X() < m_pSetup->m_turnToTargetThreshold)
		{
			SlVector4& position = now->m_position;
			(SlSimdMath::SlVec(step) * SlSimdMath::SlVec(velocity) + position).Store(position);
		}
		const SlSimdMath::SlSimdFloat reach = m_turnToTargetThreshold;
		const SlVec s = SlVec(reach) / SlVec(_mm_load_ss(&m_turnTime)) * SlVec(_mm_load_ss(&dt));
		SlVector4& position = m_pWeaponObject->m_position;
		const SlVec t = SlVec(m_offsetPoint) - position;
		(Normalise3(t) * SplatX(s) + position).Store(position);
		return;
	}
	case kState_SteerYaw:
	{
		if (m_pTarget == 0)
		{
			return;
		}
		SlSimdMath::SlSimdFloat speed;
		Sqrt(Dot3(SlVec(m_chaseMode.m_velocity), SlVec(m_chaseMode.m_velocity))).Store(&speed.x);
		if (m_chaseMode.m_active != 0 && m_respotOffset > 0.0f)
		{
			SlVector4 limit = SlVec(_mm_load_ss(&m_pSetup->m_chaseSurfaceOffsetModThreshold));
			const SlVector4 aim = (SlVec::Zero() - weapon->m_model.row[1]) * SplatX(SlVec(_mm_load_ss(&m_respotOffset)))
				+ weapon->m_position;
			const SlVec d = SlVec(m_pTarget->GetPhysPosition()) - SlVec(aim);
			const SlVec distance = Sqrt(Dot3(d, d));
			if (AllLess(SplatX(distance), SplatX(SlSimdMath::SlVec(limit))))
			{
				limit = distance / SlSimdMath::SlVec(limit);
				m_pWeaponObject->m_sinMovement.SetBlend(SlSimdMath::SlVec(limit).X());
				m_respotOffset = m_respotOffset * limit.X();
				if (m_respotOffset < m_minHover)
				{
					m_respotOffset = m_minHover;
				}
			}
		}
		UpdateMatchSpeed(speed, dt);
		SlVector4& position = m_pWeaponObject->m_position;
		(SplatX(SlVec(speed)) * m_direction + position).Store(position);
		weapon = m_pWeaponObject;
		if (weapon->m_driveMode == ::eDriveMode_Plane)
		{
			return;
		}
		MoveAboveGround(dt);
		return;
	}
	case kState_TimedTurn:
	{
		Racer* const target = m_pTarget;
		if (target == 0)
		{
			return;
		}
		const SlVec velocity = SlVec(target->GetPhysicsBody()->m_velocity.m_linear);
		const float dive = dt * m_diveSpeed;
		const SlVec speed = Sqrt(Dot3(velocity, velocity));
		SlSimdMath::SlSimdFloat one;
		SlVec(_mm_load_ss(&kOne)).Store(&one.x);
		m_chaseDistanceScale = one;
		SlVector4& position = m_pWeaponObject->m_position;
		const SlVec t = SlVec(m_offsetPoint) - position;
		const SlVec distance = Sqrt(Dot3(t, t));
		const SlVec toward = SplatX(InvLength(Dot3(t, t))) * t;
		SlVec divePart = SlVec(_mm_load_ss(&dive));
		const float full = 1.5f;
		if (AllLess(SplatX(distance), SplatX(SlVec(_mm_load_ss(&full)))))
		{
			const float low = 0.5f;
			const float clamped = distance.X() < low ? low : (distance.X() > full ? full : distance.X());
			const SlVec ease = (SlVec(_mm_load_ss(&clamped)) - SlVec(_mm_load_ss(&low))) / (SlVec(_mm_load_ss(&full)) - SlVec(_mm_load_ss(&low)));
			divePart = divePart * ease;
			if (ease.X() < 0.01f)
			{
				m_diveSpeed = 0.0f;
			}
		}
		(SplatX((divePart + speed) * SlVec(_mm_load_ss(&dt))) * toward + position).Store(position);
		return;
	}
	case kState_Arrived:
	{
		SlVector4& position = weapon->m_position;
		(Normalise3(SlVec(m_direction)) * SplatX(SlVec(m_speed)) + position).Store(position);
		return;
	}
	case kState_Launch:
	{
		if (weapon->m_pOwnerRacer == 0)
		{
			return;
		}
		const SlMatrix4R m(SlMatrix4R::At(&weapon->m_pOwnerRacer->GetPhysicsBody()->m_worldTransform));
		const SlVec o = SlVec(m_launchOffset);
		const SlVec placed = (SplatX(o) * SlVec(m.row[0]) + SplatY(o) * SlVec(m.row[1])) + (SplatZ(o) * SlVec(m.row[2]) + SlVec(m.row[3]));
		const SlSimdMath::SlSimdFloat forward = m_chargeUpOffsetDistance;
		SlVec f;
		if (m_pSetup->m_fireBackwards != 0)
		{
			f = SlVec::Zero() - SlVec(forward);
		}
		else
		{
			f = SlVec(forward);
		}
		(SplatX(f) * m_velocityDirection + placed).Store(m_pWeaponObject->m_position);
		return;
	}
	case kState_FollowLine:
	{
		const WeaponSetup_Rocket* const setup = m_pSetup;
		if (setup->m_useChaseMode != 0 && m_chaseMode.m_active == 0)
		{
			if (m_respotOffset < setup->m_surfaceOffset)
			{
				float blend = m_respotOffset / setup->m_surfaceOffset;
				if (blend < 0.0f)
				{
					blend = 0.0f;
				}
				else if (blend > 1.0f)
				{
					blend = 1.0f;
				}
				weapon->m_sinMovement.SetBlend(blend);
				m_respotOffset = m_respotOffset + dt;
			}
			if (m_pSetup->m_surfaceOffset < m_respotOffset)
			{
				m_respotOffset = m_pSetup->m_surfaceOffset;
			}
		}
		// fall through to the default movement
	}
	default:
	{
		const SlSimdMath::SlSimdFloat initSpeed = m_initSpeed;
		SlVec startSpeed;
		if (m_climbTime == 0.0f)
		{
			startSpeed = SlVec(m_launchSpeed) + SlVec(initSpeed);
		}
		else
		{
			startSpeed = SlVec(initSpeed);
		}
		SlSimdMath::SlSimdFloat cap = m_acceleration;
		weapon = m_pWeaponObject;
		const float remaining = weapon->m_lifetime - weapon->m_age;
		const SlVec dtVec = SlVec(_mm_load_ss(&dt));
		SlSimdMath::SlSimdFloat speed;
		(dtVec * SlVec(cap) * SlVec(_mm_load_ss(&remaining)) + dtVec * startSpeed).Store(&speed.x);
		cap = m_maxSpeed;
		Racer* const target = m_pTarget;
		if (target != 0)
		{
			if (target->m_driveMode == ::eDriveMode_Plane)
			{
				cap = m_maxSpeedAir;
			}
		}
		else if (weapon->m_pOwnerRacer != 0 && weapon->m_driveMode == ::eDriveMode_Plane)
		{
			cap = m_maxSpeedAir;
		}
		SlSimdMath::SlSimdFloat limit;
		(dtVec * SlVec(cap)).Store(&limit.x);
		if (AllLess(SplatX(SlVec(limit)), SplatX(SlVec(speed))))
		{
			speed = limit;
		}
		SlVector4 direction = SlVec(m_direction);
		const SlVec inverse = InvLength(Dot3(SlVec(direction), SlVec(direction)));
		m_speed = speed;
		SlVector4 heading = inverse;
		UpdateMatchSpeed(speed, dt);
		heading = SplatX(SlSimdMath::SlVec(heading)) * SlSimdMath::SlVec(direction);
		SlVector4& moved = m_pWeaponObject->m_position;
		(SlSimdMath::SlVec(heading) * SplatX(SlVec(speed)) + moved).Store(moved);
		const WeaponSetup_Rocket* const setup = m_pSetup;
		if (setup->m_matchSpeedDuration < 0.0f && 0.0f < m_climbTime && 0.0f < setup->m_ownerVelocityFadeTime)
		{
			float rise = static_cast<float>(pow(static_cast<double>(m_climbTime / setup->m_ownerVelocityFadeTime), 2.0));
			rise = rise < 0.0f ? 0.0f : (rise > 1.0f ? 1.0f : rise);
			SlMoveTowards(&m_climbTime, 0.0f, dt);
			const float step = rise * dt;
			SlVector4& position = m_pWeaponObject->m_position;
			(SlVec::Splat(step) * m_climbDirection + position).Store(position);
		}
		weapon = m_pWeaponObject;
		if (weapon->m_pOwnerRacer != 0 && weapon->m_driveMode == ::eDriveMode_Plane)
		{
			return;
		}
		MoveAboveGround(dt);
		return;
	}
	}
}

void WeaponObject_Rocket::ApplyDirectionChanges(float dt)
{
	using namespace SlSimdMath;
	WeaponObject* weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	SlVector4 target;
	SlVector4 direction;
	SlVector4 up;
	switch (m_state)
	{
	case kState_Launch:
		InitVelocityDirection();
		weapon = m_pWeaponObject;
		if (weapon->m_age < weapon->m_lifetime - m_launchDelay)
		{
			int state;
			if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
			{
				state = weapon->m_type != ::kWPN_ARENA_ROCKET ? kState_ArenaStraight : kState_ArenaTurn;
			}
			else
			{
				state = m_pSetup->m_followSpline != 0 ? kState_FollowLine : kState_Straight;
			}
			m_state = state;
			weapon->m_age = weapon->m_age + m_launchDelay;
			StartVapourTrails();
		}
		return;
	case kState_ArenaTurn:
		if (m_pTarget != 0)
		{
			target = SlVec(m_pTarget->GetPhysPosition());
			UpdateDirectionToTarget(target, dt);
		}
		// (falls through)
	case kState_Straight:
		CheckTurnToTargetThreshold(dt);
		return;
	case kState_FollowLine:
	{
		if (m_pWeaponObject->m_tracker.m_location.m_pLine == 0)
		{
			m_state = kState_Homing;
			m_picksTargets = 0;
			return;
		}
		target = SlVec(g_SlVector4_Origin);
		const SlVector4& u = m_splineUpSaved;
		SlVec desired;
		if (m_keepAcross != 0)
		{
			desired = Normalise3(Cross3(SlVec(u), Cross3(SlVec(m_direction), SlVec(u))));
		}
		else
		{
			GetTargetSplineBasis(&target, &direction, &up, &m_crossSection);
			const SlVec toward = Normalise3(SetW(SlVec(target) - m_pWeaponObject->m_position, SlVec::Splat(0.0f)));
			desired = Normalise3(Cross3(Cross3(SlVec(u), toward), SlVec(u)));
		}
		const float blend = dt * 60.0f;
		SlVector4& dir = m_direction;
		(SplatX(SlVec(_mm_load_ss(&blend)) * SlVec(m_changeDirectionRate)) * (desired - dir) + dir).Store(dir);
		if (m_keepAcross == 0)
		{
			Cross3(SlVec(u), SlVec(dir)).Store(m_up);
		}
		CheckTurnToTargetThreshold(dt);
		return;
	}
	case kState_Homing:
		if (m_pTarget != 0)
		{
			const SlVector4 distance = Distance(m_pWeaponObject->m_position, m_pTarget->GetPhysPosition(), 0);
			MoveDirectlyToTarget(dt);
			if (AllLess(SplatX(SlVec(distance)), SplatX(SlVec(_mm_load_ss(&m_hitDistance)))))
			{
				m_picksTargets = 0;
				m_state = kState_Arrived;
				ClearNotifyTargetPlayer();
				return;
			}
		}
		return;
	case kState_SteerYaw:
		UpdateSteeringYaw(dt);
		return;
	case kState_TurnToTarget:
	case kState_TimedTurn:
		if (m_pTarget == 0)
		{
			return;
		}
		target = SlVec(m_pTarget->GetPhysPosition());
		UpdateDirectionToTarget(target, dt);
		GetNearestSplineBasis(&m_up, &direction);
		return;
	case kState_HoldOffset:
	{
		MoveDirectlyToOffset(dt);
		if (m_pTarget == 0)
		{
			return;
		}
		const WeaponObject* const from = m_pWeaponObject;
		const SlVec d = SlVec(m_pTarget->GetPhysPosition()) - from->m_position;
		const SlVec distance = Sqrt(Dot3(d, d));
		if (m_retarget == 0)
		{
			if (m_chaseMode.m_active != 0)
			{
				m_state = kState_SteerYaw;
			}
		}
		else
		{
			const float reach = fabsf(SlVec(m_chaseOffsetZ).X());
			if (AllLess(SplatX(distance), SplatX(SlVec(_mm_load_ss(&reach)) * SlVec(_mm_load_ss(&kTwo)))))
			{
				m_state = kState_TimedTurn;
			}
		}
		GetNearestSplineBasis(&m_up, &direction);
		return;
	}
	default:
		return;
	}
}

// SetupVapourTrail: a vapour trail instanced from the effects manager's trail definition (GetVapourTrailDefinition,
// GameEffectsManager.inl) under the entity, white (the plain colour), attached to it at no offset, full width, with its material
// and texture, mode 2; the non-homing rockets (9 .. 0xB) start it at half. The out pointer is cleared first.
void WeaponObject_Rocket::SetupVapourTrail(SeInstanceEntityNode* entity, const char* material, const char* texture,
	SePtr<SeInstanceNodeVapourTrail >& trail, int)
{
	trail = static_cast<SeInstanceNodeVapourTrail*>(0);
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	const SePtr<SeDefinitionNode > definition(RaceHandler::m_pWorld->m_pEffectsManager->GetVapourTrailDefinition());
	if (definition.Get() == 0)
	{
		return;
	}
	const SePtr<SeInstanceNodeVapourTrail > node(definition.Get()->Instance(0, entity, 1));
	if (node.Get() == 0)
	{
		return;
	}
	node.Get()->m_colour = SlColourStatic<SlColourRGBA>::WHITE.m_packed;
	const SlSimdMath::SlVector4 offset = SlSimdMath::SlVec(SlSimdMath::cZero);
	node.Get()->Attach(entity, offset);
	trail = node;
	trail->m_fadeTime = 1.0f;
	trail.Get()->SetMaterial(material);
	trail.Get()->SetTexture(texture);
	trail->m_mode = 2;
	const int type = m_pWeaponObject->m_type;
	if (type == ::kWPN_NON_HOMING_ROCKET || type == ::kWPN_NON_HOMING_ROCKET_ALT ||
		type == ::kWPN_ARENA_NON_HOMING_ROCKET)
	{
		SeInstanceNodeVapourTrail* const t = trail.Get();
		t->Start(0.5f);
	}
}

void WeaponObject_Rocket::CreateVapourTrails(SeInstanceEntityNode* a, SeInstanceEntityNode* b, SeInstanceEntityNode* c, WeaponType type)
{
	switch (type)
	{
	case ::kWPN_ROCKET:
	case ::kWPN_ROCKET_ALT:
	case ::kWPN_ARENA_ROCKET:
	case ::kWPN_TORPEDO:
	case ::kWPN_TORPEDO_ALT:
	case ::kWPN_ARENA_TORPEDO:
	case ::kWPN_ARENA_NON_HOMING_ROCKET:
		SetupVapourTrail(a, kTrailMaterial, kTrailTexture, const_cast<WeaponObject_Rocket*>(this)->m_trails[0], 0);
		SetupVapourTrail(b, kTrailMaterial, kTrailTexture, const_cast<WeaponObject_Rocket*>(this)->m_trails[1], 0);
		SetupVapourTrail(c, kTrailMaterial, kTrailTexture, const_cast<WeaponObject_Rocket*>(this)->m_trails[2], 0);
		break;
	default:
		break;
	}
}

WeaponObject_Rocket::WeaponObject_Rocket()
{
	m_pWeaponObject = 0;
	using namespace SlSimdMath;
	SlVec(g_SlVector4_ZAxis).Store(m_direction);
	SlVec(g_SlVector4_YAxis).Store(m_velocityDirection);
	SlVec(g_SlVector4_Zero).Store(m_launchPosition);
	SlVec(g_SlVector4_YAxis).Store(m_launchDirection);
	m_autoAim = 0;
	m_changeDirectionRate = SlSimdFloat(0.0f);
	m_homingLead = 0.0f;
	m_turnToTargetThreshold = SlSimdFloat(0.0f);
	m_initSpeed = SlSimdFloat(0.0f);
	m_acceleration = SlSimdFloat(0.0f);
	m_maxSpeed = SlSimdFloat(0.0f);
	m_maxSpeedAir = SlSimdFloat(0.0f);
	m_launchSpeed = SlSimdFloat(0.0f);
	m_targetDistance = SlSimdFloat(-1.0f);
	SlVec(g_SlVector4_Zero).Store(m_climbDirection);
	m_climbTime = 0.0f;
	m_hitDistance = 0.0f;
	m_turnSpeed = SlSimdFloat(0.0f);
	m_launchDelay = 0.0f;
	m_chargeUpOffsetDistance = SlSimdFloat(0.0f);
	m_chaseOffsetZ = SlSimdFloat(0.0f);
	m_chaseOffsetY = SlSimdFloat(0.0f);
	SlVec(g_SlVector4_Zero).Store(m_offsetPoint);
	m_chaseAccn = SlSimdFloat(0.4f);
	m_snakingPhase = 0.0f;
	m_chaseDuration = SlSimdFloat(0.0f);
	m_sideSpeed = 0.0f;
	m_sideLimit = 0.9f;
	m_snakingMaxOffsetX = 1.0f;
	m_unknown140 = SlSimdFloat(0.0f);
	m_respotOffset = 0.0f;
	m_minHover = 0.0f;
	m_turnRate = SlSimdFloat(0.0f);
	m_keepAcross = 0;
	m_diveSpeed = 20.0f;
	m_chaseDistanceScale = SlSimdFloat(1.0f);
	m_speedThreshold = SlSimdFloat(0.0f);
	m_turnDistance = 0.0f;
	m_offset = 0.5f;
	m_targetOffset = 0.5f;
	m_startOffset = 0.5f;
	m_speedThresholdFlying = SlSimdFloat(0.0f);
	m_offsetBlend = 0.0f;
	m_life = 3.0f;
	m_expireDistFromTrack = 1.0f;
	m_retarget = 0;
	m_detectWaterSurface = 0;
	m_launchedInStunt = 0;
	CopyMatrix(m_matrix, g_SlMatrix4_Identity);
	m_targetTrackDist = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_launchOffset);
	m_blockingDistance = 0.0f;
	m_respotTimer = 0.0f;
	m_matchSpeedMinimum = 0.0f;
	m_matchSpeedScale = 1.0f;
	m_matchSpeedTime = -1.0f;
	m_targetTimer = 0.0f;
	m_targetInterval = 0.08f;
	Cross3(SlVec(m_direction), SlVec(g_SlVector4_YAxis)).Store(m_up);
	m_pSetup = 0;
	m_pTarget = 0;
	m_pEvadedBy = 0;
	m_speed = SlSimdFloat(0.0f);
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_trails[i] = static_cast<SeInstanceNodeVapourTrail*>(0);
	}
	m_fallSpeed = 0.0f;
	m_driveMode = ::eDriveMode_Car;
	m_speedBlendTime = 0.0f;
	SlVec(g_SlVector4_YAxis).Store(m_splineUpSaved);
	m_noAcceleration = 0;
}

void WeaponObject_Rocket::Update(float dt)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	const float matchTime = m_matchSpeedTime - dt;
	m_matchSpeedTime = matchTime;
	if (matchTime < 0.0f)
	{
		m_matchSpeedTime = 0.0f;
	}
	const WeaponSetup_Rocket* const setup = m_pSetup;
	if (m_speedBlendTime > 0.0f && setup != 0 && setup->m_modelScaleTime > 0.0f)
	{
		const float left = m_speedBlendTime - dt;
		m_speedBlendTime = left;
		if (left < 0.0f)
		{
			m_speedBlendTime = 0.0f;
		}
		const float blend = m_speedBlendTime / setup->m_modelScaleTime;
		weapon->m_modelScale = (1.0f - blend) * setup->m_modelScaleMax + blend * setup->m_modelScale;
	}
	const float targetTimer = m_targetTimer - dt;
	m_targetTimer = targetTimer;
	if (m_picksTargets == 1 && !(!(targetTimer <= 0.0f)))
	{
		UpdateTargets();
		m_targetTimer = m_targetInterval;
	}
	UpdateRespot(dt);
	if (RaceHandler::m_eRaceType != ::eRaceType_Arena)
	{
		UpdateNavTracker(dt);
	}
	UpdateChasePosition(dt);
	UpdateChaseMode(dt);
	if (m_noAcceleration == 0)
	{
		ApplyAcceleration(dt);
	}
	if (m_state == kState_Launch)
	{
		ApplyDirectionChanges(dt);
	}
	else
	{
		const WeaponObject* const current = m_pWeaponObject;
		if (current->m_lifetime - m_homingLead > current->m_age)
		{
			ApplyDirectionChanges(dt);
		}
	}
	UpdateTransform();
	UpdateEffects(m_matrix);
	UpdateCollision(dt);
}

void WeaponObject_Rocket::AddEffects(SeInstanceEntityNode* a, SeInstanceEntityNode* b, SeInstanceEntityNode* c, const WeaponLaunchProperties& properties)
{
	CreateEffects(properties);
	CreateVapourTrails(a, b, c, static_cast<WeaponType>(properties.m_type));
}
