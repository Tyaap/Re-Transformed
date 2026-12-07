// The service that turns what is happening to a racer into animation requests for the driver and vehicle. Its RacerAnimParams
// (m_params) keep last frame's request word, flags and inputs beside this frame's. The request word packs: bits 0..3 a pose,
// 4..8 a hit direction, 10 "pose set", 11..13 a reaction, 16 / 17 spin out, 18 blast, 20 squash, 21 / 25 hit, 21..23 the race
// situation, 24 reversing, 27 boosting. The weapon effect services of the racer are cached; m_poseRequest is a one frame pose
// request, m_reactionTimer / m_reaction a timed reaction. UpdateAnimationParams fills the inputs; ProcessAnimationParams turns
// new bits into one vehicle animation state (requested on the vehicle animator, or on the transform model's animator while
// transforming) and one driver animation, then updates every vehicle model's animator.
// The bit meanings above are inferred from the effects that set them. The animation names are hashes only (the strings are
// not known); the kAnim_* names are guesses from the bits that select them.
#include "Libraries/Race/Source/AnimationState.h"
#include "Libraries/Race/Source/Animator.h"

#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/RacerAnimParams.h"
#include "RacerAnimation.h"
#include "RacerCollisionListener.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "Libraries/Race/Source/WeaponEffect_1stPlaceAttack.h"
#include "WeaponEffect_Explosion.h"
#include "Libraries/Race/Source/WeaponEffect_Flippy.h"
#include "Libraries/Race/Source/WeaponEffect_HomingMissile.h"
#include "Libraries/Race/Source/WeaponEffect_IceCannon.h"
#include "Libraries/Race/Source/WeaponEffect_SlowdownShunt.h"
#include "Libraries/Race/Source/WeaponEffect_SpinOut.h"
#include "Libraries/Race/Source/WeaponEffect_Squash.h"
#include "Libraries/Race/Source/WeaponEffect_Stun.h"
#include "Libraries/Race/Source/WeaponEffect_UFO.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include <math.h>

#include "SlPhysics/Common/Shared/BoatDrift.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Car/SlCarInAir.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/RacerReactions.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "WeaponEffect_Base.h"
#include "WeaponEffect_Blast.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "Libraries/Race/Source/AnimSequenceManager.h"
#include "RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	const unsigned int kNumVehicleModels = 4;

	const unsigned int kService_B8 = 0x077920DE;
}

void RacerAnimation::InitialiseService()
{
	if (m_pRacer != 0)
	{
		m_pSpinOut = static_cast<WeaponEffect_SpinOut*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_SPINOUT));
		m_p1stPlaceAttack = static_cast<WeaponEffect_1stPlaceAttack*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_1STPLACEATTACK));
		m_pStun = static_cast<WeaponEffect_Stun*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_STUN));
		m_pExplosion = static_cast<WeaponEffect_Explosion*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_EXPLOSION));
		m_pHomingMissile = static_cast<WeaponEffect_HomingMissile*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_HOMINGMISSILE));
		m_pIceCannon = static_cast<WeaponEffect_IceCannon*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_ICECANNON));
		m_pExtraEffect = static_cast<::WeaponEffect_Base*>(m_pRacer->m_services.GetService(kService_B8));
		m_pBlast = static_cast<WeaponEffect_Blast*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_BLAST));
		m_pStatus2Effect = static_cast<::WeaponEffect_Base*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_CHARGELASER));
		m_pFlippy = static_cast<WeaponEffect_Flippy*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_FLIPPY));
		m_pSquash = static_cast<WeaponEffect_Squash*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_SQUASH));
		m_pSlowdownShunt = static_cast<WeaponEffect_SlowdownShunt*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_SLOWDOWNSHUNT));
		m_pUfo = static_cast<WeaponEffect_UFO*>(m_pRacer->m_services.GetService(ServiceHash_EFFECT_UFO));
	}
	m_params.Reset();
	m_reactionTimer = -1.0f;
	m_params.m_pRacer = m_pRacer;
	m_poseRequest = 0;
	m_reaction = kReaction_None;
}

void RacerAnimation::SetServiceObject(void* racer)
{
	m_pRacer = static_cast<Racer*>(racer);
}

void RacerAnimation::UpdateAnimFlags_Collisions(RacerCollisionListener* listener)
{
	m_params.m_request.m_all &= ~0xFu;
	unsigned int request = m_params.m_request.m_all;
	if (listener == 0 || listener->m_vehicleHit == RacerCollisionListener::kHit_None || listener->m_sustainedContact != 0)
	{
		return;
	}
	// the side of the shunt as the pose bits 0..3
	bool set = true;
	switch (listener->m_shuntDirection)
	{
	case RacerCollisionListener::kShunt_Front:
		request |= 4;
		break;
	case RacerCollisionListener::kShunt_Left:
		request |= 1;
		break;
	case RacerCollisionListener::kShunt_Right:
		request |= 2;
		break;
	case RacerCollisionListener::kShunt_Back:
		request |= 8;
		break;
	default:
		set = false;
		break;
	}
	if (set)
	{
		m_params.m_request.m_all = request;
	}
	m_params.m_request.m_shuntSeverity = listener->m_shuntSeverity;
	m_pRacer->HandleShunt(static_cast<::uAnimFlags::eShuntDirection>(m_params.m_request.m_shuntDirection),
		static_cast<::uAnimFlags::eShuntSeverity>(m_params.m_request.m_shuntSeverity));
}
void RacerAnimation::CheckWeaponEffects(::WeaponEffect_Base* effect)
{
	if (effect == 0)
	{
		return;
	}
	unsigned int direction = 0;
	unsigned int other = 0;
	effect->GetCollisionInfo(&direction, &other);
	if (direction != 0)
	{
		if (m_pRacer->GetIsPerformingStunt() != 0)
		{
			m_params.m_request.m_all &= 0xFDFFFE0F;
			return;
		}
		m_params.m_request.m_all |= ((direction & 0x1F) | 0x200000) << 4;
	}
}

void RacerAnimation::ProcessAnimationParams()
{
	if (m_pRacer == 0 || g_AnimSequence.m_entered != 0)
	{
		return;
	}
	const unsigned int request = m_params.m_request.m_all;
	const unsigned int previous = m_params.m_previousRequest;
	unsigned int driverAnim = HASH_AnimStateUnknown;
	unsigned int vehicleState = HASH_AnimStateUnknown;
	if ((request & 0x8000000) != 0 && (previous & 0x8000000) == 0)
	{
		vehicleState = HASH_AnimStateBoost;
		driverAnim = HASH_AnimStateBoost;
	}
	if ((request & 0x100000) != 0 && (previous & 0x100000) == 0)
	{
		vehicleState = HASH_AnimStateSquash;
	}
	else if ((request & 0x30000) != 0 && (previous & 0x30000) == 0)
	{
		vehicleState = HASH_AnimStateSpinOut;
	}
	else if ((request & 0x2000000) != 0 && (previous & 0x2000000) == 0)
	{
		vehicleState = HASH_AnimStateExplosion;
	}
	else if ((request & 0xC0000) != 0 && (previous & 0xC0000) == 0)
	{
		vehicleState = HASH_AnimStateTwoWheels;
	}
	else if ((m_params.m_flags & 1) == 0 && (m_params.m_previousFlags & 1) != 0)
	{
		vehicleState = HASH_AnimStateLanding;
		driverAnim = HASH_AnimStateLanding;
	}
	else if ((request & 0xF) != 0 && (previous & 0xF) == 0)
	{
		vehicleState = HASH_AnimStateCollision;
	}

	// a new reaction (bits 11..13) picks the driver animation
	const unsigned int reaction = request >> 11 & 7;
	if (reaction != 0 && (previous >> 11 & 7) != reaction)
	{
		switch (reaction)
		{
		case kReaction_Dizzy:
			driverAnim = HASH_AnimStateDizzy;
			break;
		case kReaction_Electrocuted:
			driverAnim = HASH_AnimStateElectrocuted;
			break;
		case kReaction_Sleepy:
			driverAnim = HASH_AnimStateSleepy;
			break;
		case kReaction_Dancing:
			driverAnim = HASH_AnimStateDancing;
			break;
		default:
			if (driverAnim == HASH_AnimStateUnknown && (request & 0x1000000) != 0)
			{
				driverAnim = HASH_AnimStateReverse;
			}
			break;
		}
	}
	else
	{
		if (m_params.m_current.m_animOverride != HASH_AnimStateUnknown)
		{
			driverAnim = m_params.m_current.m_animOverride;
		}
		if (driverAnim == HASH_AnimStateUnknown && (request & 0x1000000) != 0)
		{
			driverAnim = HASH_AnimStateReverse;
		}
	}

	Animator* animator = m_pRacer->GetVehicleAnimator();
	if ((m_params.m_flags & 8) != 0)
	{
		driverAnim = HASH_AnimStateAllStar;
	}
	else if (m_params.m_current.m_vehicleType != m_params.m_previous.m_vehicleType)
	{
		// while transforming the transform model's animator plays the transform
		VehicleModel* const model = m_pRacer->GetVehicleModel(::eVehicleType_Transform);
		if (model != 0 && m_pRacer->GetTransformState() != 1)
		{
			Animator* const transformAnimator = model->m_pAnimator;
			if (transformAnimator != 0)
			{
				vehicleState = HASH_AnimStateTransform;
				animator = transformAnimator;
			}
		}
	}
	const unsigned int lean = m_params.m_flags >> 4 & 3;
	switch (lean)
	{
	case 1:
		driverAnim = HASH_AnimStateAllStarAttack;
		break;
	case 2:
		driverAnim = HASH_AnimStateSuperSonic;
		break;
	}
	if ((m_params.m_request.m_all & 0x200000) != 0)
	{
		vehicleState = HASH_AnimStatePreRace;
		driverAnim = HASH_AnimStatePreRace;
	}
	if (animator != 0 && vehicleState != HASH_AnimStateUnknown)
	{
		animator->RequestAnimState(static_cast<GenHashTable_AnimationHashes>(vehicleState), false, true);
	}

	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	unsigned int stateBefore = HASH_Anim_Unknown;
	if (animator != 0)
	{
		const int index = animator->m_stateIndex;
		stateBefore = index < 0 ? HASH_AnimStateIdle : animator->m_stack[index]->m_hash;
	}
	for (unsigned int i = 0; i < kNumVehicleModels; ++i)
	{
		Animator* const modelAnimator = m_pRacer->m_models[i].m_pAnimator;
		if (modelAnimator != 0)
		{
			modelAnimator->Update(dt);
		}
	}

	Driver* const driver = m_pRacer->m_pDriver;
	if (driver == 0)
	{
		return;
	}
	// a vehicle state that changed this frame can be passed on to the driver
	unsigned int stateAfter = HASH_Anim_Unknown;
	if (animator != 0)
	{
		const int index = animator->m_stateIndex;
		stateAfter = index < 0 ? HASH_AnimStateIdle : animator->m_stack[index]->m_hash;
	}
	if (stateBefore != stateAfter)
	{
		if (driver->GetMyAnimator() != 0 &&
			m_pRacer->m_pDriver->GetMyAnimator()->m_stateIndex < 1 &&
			(stateAfter == HASH_AnimStateCollision || stateAfter == HASH_AnimStateExplosion || stateAfter == HASH_AnimStateTwoWheels))
		{
			driverAnim = stateAfter;
		}
		if (stateAfter == HASH_AnimStateRaceEnd || stateAfter == HASH_AnimStateRaceEndApplause || stateAfter == HASH_AnimStateRaceEndLose ||
			stateAfter == HASH_AnimStateTransform || g_AnimSequence.m_entered == 1)
		{
			driverAnim = stateAfter;
		}
	}
	m_pRacer->m_pDriver->RequestAnimation(static_cast<GenHashTable_AnimationHashes>(driverAnim));
}

RacerAnimation::RacerAnimation()
{
	m_pSpinOut = 0;
	m_p1stPlaceAttack = 0;
	m_pStun = 0;
	m_pExplosion = 0;
	m_pHomingMissile = 0;
	m_pIceCannon = 0;
	m_pExtraEffect = 0;
	m_pBlast = 0;
	m_pStatus2Effect = 0;
	m_pFlippy = 0;
	m_pSquash = 0;
	m_pSlowdownShunt = 0;
}

RacerAnimation::~RacerAnimation()
{
}

void RacerAnimation::UpdateService(float)
{
}

void RacerAnimation::UpdateAnimFlags_Explosions()
{
	unsigned int& request = m_params.m_request.m_all;

	if ((m_pSpinOut != 0 && m_pSpinOut->m_effectWasEnabled))
	{
		request = (request & 0xFFFDFFFF) | 0x10000;
		m_params.m_current.m_spinType = 3;
	}
	if ((m_pUfo != 0 && m_pUfo->m_effectWasEnabled))
	{
		request = (request & 0xFFFDFFFF) | 0x10000;
		m_params.m_current.m_spinType = 3;
	}
	if ((m_pSquash != 0 && m_pSquash->m_effectWasEnabled))
	{
		request |= 0x100000;
	}
	if ((m_pSlowdownShunt != 0 && m_pSlowdownShunt->m_effectWasEnabled))
	{
		request = (request & 0xFFFFFDF4) | 0x404;
	}

	const WeaponEffect_Explosion* const explosion = m_pExplosion;
	if (explosion != 0 && explosion->m_effectEnabled != 0)
	{
		if (explosion->m_bDetonated == 0)
		{
			if (explosion->m_bHitBlocked != 0)
			{
				request = (request & 0xFFFDFFFF) | 0x10000;
				m_params.m_current.m_spinType = 3;
			}
		}
		else
		{
			request |= 0x2000000;
			request = ((explosion->m_collisionKind << 4 ^ request) & 0x1F0) ^ request;
		}
	}

	WeaponEffect_Blast* const blast = m_pBlast;
	if (blast != 0 && static_cast<char>(blast->m_effectEnabled) != 0)
	{
		if (blast->GetPlayFlipAnim() == 0)
		{
			if (m_pBlast->m_playHitAnim == 0)
			{
				request = (request & 0xFFF7FFFF) | 0x40000;
				unsigned int direction;
				unsigned int other;
				m_pBlast->GetCollisionInfo(&direction, &other);
				request ^= (direction << 4 ^ request) & 0x1F0;
			}
			else
			{
				request = (request & 0xFFFDFFFF) | 0x10000;
				m_params.m_current.m_spinType = 3;
			}
		}
		else
		{
			request = (request & 0xFFFFFF0F) | 0x2000100;
		}
	}

	const WeaponEffect_Flippy* const flippy = m_pFlippy;
	if (flippy != 0)
	{
		if (flippy->m_flipping == 0)
		{
			if (flippy->m_landed != 0)
			{
				request = (request & 0xFFFFFDF4) | 0x404;
			}
		}
		else
		{
			request = (request & 0xFFFDFFFF) | 0x10000;
			m_params.m_current.m_spinType = 2;
			m_params.m_current.m_spinDirection = 0;
		}
	}
	if ((m_p1stPlaceAttack != 0 && m_p1stPlaceAttack->m_playHitAnim != 0))
	{
		request = (request & 0xFFFDFFFF) | 0x10000;
		m_params.m_current.m_spinType = 3;
	}
	if ((m_pStun != 0 && m_pStun->m_effectWasEnabled))
	{
		request = (request & 0xFFFFCFFF) | 0x800;
	}
	if ((m_pIceCannon != 0 && m_pIceCannon->m_playHitAnim != 0))
	{
		request = (request & 0xFFFDFFFF) | 0x10000;
		m_params.m_current.m_spinType = 1;
		m_params.m_current.m_spinDirection = 1;
	}

	if (m_poseRequest != 0)
	{
		request = (m_poseRequest & 0xF) | (request & 0xFFFFFDF0) | 0x400;
	}
	if (m_reaction != kReaction_None && m_reactionTimer > 0.0f)
	{
		request ^= (m_reaction << 11 ^ request) & 0x3800;
		const float remaining = m_reactionTimer - SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
		m_reactionTimer = remaining;
		if (remaining <= 0.0f)
		{
			m_reactionTimer = -1.0f;
		}
	}
	m_poseRequest = 0;

	CheckWeaponEffects(m_pHomingMissile);
	CheckWeaponEffects(m_pExtraEffect);
	CheckWeaponEffects(m_pStatus2Effect);
	CheckWeaponEffects(m_pFlippy);
}

// Fills this frame's animation inputs: last frame's request, flags and inputs move to the
// previous slots, then the race situation, vehicle and drive mode, a pending reaction from the
// reaction service, the boost / reverse / all-star bits, the clamped drift direction, the
// lean / power / turn / brake of the current vehicle's controls, the speed, and the collision
// and weapon effect bits. A reversing racer with no reaction and turning gets reaction 5.
void RacerAnimation::UpdateAnimationParams()
{
	static float k_WHEEL_SPEED = 5.0f;                                      // 0x00BAF98C
	static float k_STEER_ADJUST = 0.43633232f;                              // 0x00BAF990
	if (m_pRacer == 0)
	{
		return;
	}
	const CarControls* const carControls = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pControls;
	const unsigned int request = m_params.m_request.m_all;
	m_params.m_previousFlags = m_params.m_flags;
	m_params.m_request.m_all = 0;
	m_params.m_flags = 0;
	m_params.m_previousRequest = request;
	m_params.m_previous = m_params.m_current;

	unsigned int random = RandGame.genrand_u32();
	m_params.m_random = random;

	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_PreGame)
	{
		m_params.m_request.m_all |= 0x200000;
	}
	else if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Grid)
	{
		m_params.m_request.m_all |= 0x400000;
	}
	else if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Countdown)
	{
		m_params.m_request.m_all |= 0x400000;
	}
	else if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		m_params.m_request.m_all |= 0x800000;
	}

	m_params.m_current.m_vehicleType = m_pRacer->GetTransformVehicleType();
	m_params.m_current.m_driveMode = m_pRacer->m_driveMode;
	m_params.m_current.m_previousVehicle = m_pRacer->GetPreviousVehicle();
	m_params.m_current.m_nextVehicle = m_pRacer->GetNextVehicle();
	m_params.m_current.m_animOverride = HASH_AnimStateUnknown;
	m_params.m_current.m_reaction = 0;
	RacerReactionService* const reactions = static_cast<RacerReactionService*>(m_pRacer->m_services.GetService(ServiceHash_RACER_REACTIONS));
	if (reactions != 0 && reactions->m_nextState != HASH_AnimStateUnknown)
	{
		m_params.m_current.m_animOverride = reactions->m_nextState;
		m_params.m_current.m_reaction = reactions->m_nextParam;
		reactions->m_nextState = HASH_AnimStateUnknown;
	}

	m_params.m_flags &= ~1u;
	m_params.m_request.m_all ^= (m_pRacer->IsBoosting() << 27 ^ m_params.m_request.m_all) & 0x8000000;
	m_params.m_flags ^= (m_pRacer->m_unknownBit5 << 2 ^ m_params.m_flags) & 4;
	m_params.m_request.m_all ^= (m_pRacer->GetIsReversing() << 24 ^ m_params.m_request.m_all) & 0x1000000;
	m_params.m_flags ^= (m_pRacer->IsInAllStarIntro() << 3 ^ m_params.m_flags) & 8;
	const int allStarAnim = m_pRacer->m_pendingAllStarAnim;
	unsigned int flags = m_params.m_flags;
	if (allStarAnim == static_cast<int>(HASH_AnimStateSuperSonic))
	{
		flags = (flags & ~0x10u) | 0x20;
	}
	else if (allStarAnim == static_cast<int>(HASH_AnimStateAllStarAttack))
	{
		flags = (flags & ~0x20u) | 0x10;
	}
	else
	{
		flags &= ~0x30u;
	}
	m_params.m_flags = flags;

	const float driftDirection = m_pRacer->GetDriftDirection();
	m_params.m_current.m_driftDirection = driftDirection < -1.0f ? -1.0f : (driftDirection > 1.0f ? 1.0f : driftDirection);

	VehicleModel* model;
	switch (m_pRacer->m_driveMode)
	{
	case ::eDriveMode_Plane:
	{
		m_params.m_current.m_steer = static_cast<SlAeroplane*>(m_pRacer->m_models[::eVehicleType_Plane].m_pBody)->m_controls.m_rudderAxis;
		const SlAeroplane* const plane = static_cast<SlAeroplane*>(m_pRacer->m_models[::eVehicleType_Plane].m_pBody);
		m_params.m_current.m_throttle = plane->m_controls.m_throttleAxis > plane->m_controls.m_throttleAssist ? plane->m_controls.m_throttleAxis : plane->m_controls.m_throttleAssist;
		m_params.m_current.m_brake = carControls->m_brakeAxis;
		m_params.m_current.m_driftTime = 0.0f;
		model = m_pRacer->GetVehicleModel(::eVehicleType_Plane);
		break;
	}
	case ::eDriveMode_Boat:
	{
		const BoatPhysics* const boat = static_cast<BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody);
		const int state = boat->m_pDrift->m_state;
		float target;
		if (state == BoatDriftState_None || state == BoatDriftState_WaitingForWater)
		{
			target = boat->m_pControls->m_steer;
		}
		else
		{
			const float angle = boat->m_pMotor->GetAndCalcNoSlipSteerAngle();
			const float slip = angle < -1.0f ? -1.0f : (angle > 1.0f ? 1.0f : angle);
			const float steer = static_cast<BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody)->m_pControls->m_steer;
			target = slip;
			if ((slip > 0.0f && steer < 0.0f) || (slip < 0.0f && steer > 0.0f))
			{
				target = slip + k_STEER_ADJUST * steer;
			}
		}
		SlMoveTowards(&m_params.m_current.m_steer, target,
			fabs(target - m_params.m_current.m_steer) * SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime * k_WHEEL_SPEED);
		const BoatControls* const controls = static_cast<BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody)->m_pControls;
		const float throttle = controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist;
		m_params.m_current.m_throttle = throttle < 0.0f ? 0.0f : (throttle > 1.0f ? 1.0f : throttle);
		m_params.m_current.m_brake = throttle < -1.0f ? -1.0f : (throttle > 0.0f ? 0.0f : throttle);
		m_params.m_current.m_driftTime = 0.0f;
		model = m_pRacer->GetVehicleModel(::eVehicleType_Boat);
		break;
	}
	default:
		model = m_pRacer->GetVehicleModel(::eVehicleType_Car);
		if (model != 0)
		{
			m_params.m_current.m_steer = carControls->m_steer;
			const CarPhysics* const car = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody);
			m_params.m_current.m_driftTime = car->m_pArcadeDrift->m_totalDriftTime;
			m_params.m_current.m_throttle = carControls->m_throttleAxis > carControls->m_throttleAssist ? carControls->m_throttleAxis : carControls->m_throttleAssist;
			m_params.m_current.m_brake = carControls->m_brakeAxis;
			const CarInAir* const inAir = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pInAir;
			float airTime;
			if (inAir->m_groundTimer > 0.0f || !((airTime = inAir->m_airTime) > 0.3f))
			{
				m_params.m_flags ^= (m_params.m_flags ^ 0) & 1;
			}
			else
			{
				m_params.m_flags ^= (m_params.m_flags ^ 1) & 1;
			}
		}
		break;
	}

	m_params.m_current.m_speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_pRacer->GetLinVelocity()))).X();
	RacerCollisionListener* const listener = model != 0 ? model->m_pListener : 0;
	const unsigned int transforming = m_pRacer->GetTransformState() == 3 ? 2 : 0;
	m_params.m_request.m_all &= 0xFFFF060F;
	m_params.m_flags ^= (transforming ^ m_params.m_flags) & 2;
	m_params.m_current.m_racerIndex = m_pRacer->m_index;
	UpdateAnimFlags_Collisions(listener);
	UpdateAnimFlags_Explosions();
	const unsigned int current = m_params.m_request.m_all;
	if ((current & 0x1000000) != 0 && (current & 0x3800) == 0 && m_params.m_current.m_brake > 0.1f)
	{
		m_params.m_request.m_all = (current & 0xFFFFEFFF) | 0x2800;
	}
}

void RacerAnimation::SynchronisedUpdateService()
{
	if (m_pRacer != 0)
	{
		UpdateAnimationParams();
		ProcessAnimationParams();
	}
}
