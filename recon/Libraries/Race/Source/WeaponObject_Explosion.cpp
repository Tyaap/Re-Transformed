#include "Libraries/Race/Source/RacingGame/GameEffectParticleSystem.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"

#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObjectCollision.h"
#include "WeaponObject_Explosion.h"
#include "WeaponSetupManager.h"
#include "World.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

namespace
{
	// Scoring messages sent to the racer that fired the weapon (name hashes; their strings are not known)
	const int kScoringMessage_TwoHits = 0x276CDF00;
	const int kScoringMessage_OtherHits = static_cast<int>(0xA67174BA);

	// Effect name hashes (GenHashTable_GameEffectHashes values; their strings are not known)

	// bit 2 of WeaponObject::m_launchDeflector: when set the surface type stays 0
	const unsigned int kWeaponFlagBit_NoSurfaceType = 2;

	const unsigned int kCollisionFlags_Explosion = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Racer | CollisionTypes_Weapon | CollisionTypes_Trigger;
	const float kEffectDuration = 2.0f;
	const float kField48Growth = 1.2f;
}

void WeaponObject_Explosion::SendBlastScoringMoveMessage()
{
	WeaponObject* const weapon = m_pWeaponObject;
	Racer* const firingRacer = weapon->m_pOwnerRacer;

	if (firingRacer != 0 && weapon->m_numHitRacers > 0)
	{
		const int count = weapon->m_numHitRacers;
		if (!weapon->HasCollidedWithRacerBefore(firingRacer))
		{
			Racer* const attachedRacer = m_pWeaponObject->m_pTarget;
			if (attachedRacer == 0 || attachedRacer == firingRacer)
			{
				if (count == 2)
				{
					firingRacer->HandleScoringMessage(kScoringMessage_TwoHits, 0, 1);
				}
				else
				{
					firingRacer->HandleScoringMessage(kScoringMessage_OtherHits, 0, 1);
				}
			}
		}
	}
}

void WeaponObject_Explosion::Update(float /*dt*/)
{
	const SlSimdMath::SlVector4 zero = SlSimdMath::SlVec(SlSimdMath::cZero);

	float& field48 = m_pWeaponObject->m_scale;
	field48 = static_cast<float>(field48 * kField48Growth);

	m_pWeaponObject->CheckCollision(0, zero, 0);

	if (m_pParticleSystem != 0)
	{
		if (m_pBodyLocator.Get() != 0)
		{
			if (m_pSetup->m_effectParentPositionOnly != 0)
			{
				m_pParticleSystem->SetParticleSystemWorldTransform(
					m_pBodyLocator->m_world.row[3], 0);
			}
			else
			{
				m_pParticleSystem->SetParticleSystemWorldTransform(
					m_pBodyLocator->m_world, 0);
			}
		}
		else
		{
			m_pParticleSystem->SetParticleSystemWorldTransform(
				m_pWeaponObject->m_position, 0);
		}
	}
}

void WeaponObject_Explosion::Init(WeaponLaunchProperties* properties)
{
	if (properties == 0)
	{
		return;
	}

	WeaponObject* const weapon = m_pWeaponObject;

	// a boat is on water and a plane in the air; every other drive mode, and any weapon with the flag set, is on land
	if ((~(weapon->m_launchDeflector >> kWeaponFlagBit_NoSurfaceType) & 1) != 0)
	{
		const ::eDriveMode mode = weapon->m_pOwnerRacer->m_driveMode;
		if (mode == ::eDriveMode_Boat)
		{
			m_surfaceType = WeaponSurfaceTypes_Water;
		}
		else if (mode == ::eDriveMode_Plane)
		{
			m_surfaceType = WeaponSurfaceTypes_Air;
		}
		else
		{
			m_surfaceType = WeaponSurfaceTypes_Land;
		}
	}
	else
	{
		m_surfaceType = WeaponSurfaceTypes_Land;
	}

	m_pSetup = WeaponHelpers::GetWeaponSetupManager()->GetExplosionSetup(
		properties->m_type, m_surfaceType, weapon->m_pOwnerRacer);

	if (m_pSetup != 0)
	{
		m_pWeaponObject->m_age = m_pSetup->m_time;
		m_pWeaponObject->m_hitRadius = m_pSetup->m_blastRadius;
		m_pWeaponObject->m_armTime = 0.0f;

		m_pWeaponObject->m_collision.m_active =
			m_pSetup->m_hasCollision;
		m_pWeaponObject->m_collision.m_collides = 1;
		m_pWeaponObject->m_collision.InitCollision(kCollisionFlags_Explosion);

		m_pBodyLocator = 0;
		m_pParticleSystem = 0;
	}
}

void WeaponObject_Explosion::Destroy()
{
	if (m_pSetup != 0 && m_pSetup->m_hasCollision != 0)
	{
		SendBlastScoringMoveMessage();
	}

	m_pBodyLocator = 0;
	m_pParticleSystem = 0;
}

void WeaponObject_Explosion::AddEffects_Explosion(GenHashTable_GameEffectHashes effect)
{
	m_pParticleSystem = static_cast<GameEffectParticleSystem*>(
		RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(effect));

	Racer* const attachedRacer = m_pWeaponObject->m_pTarget;
	if (attachedRacer != 0)
	{
		m_pBodyLocator = attachedRacer->GetVehicleBodyLocator(::eVehicleType_Current);
	}

	if (m_pParticleSystem != 0)
	{
		if (m_pBodyLocator.Get() != 0)
		{
			m_pParticleSystem->SetParticleSystemWorldTransform(
				m_pBodyLocator->m_world, 1);
		}
		else
		{
			m_pParticleSystem->SetParticleSystemWorldTransform(
				m_pWeaponObject->m_position, 1);
		}

		SeInstanceNode* const effectParent =
			RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode.Get();
		if (effectParent != 0)
		{
			m_pParticleSystem->Reparent(effectParent);
			m_pParticleSystem->Restart();
			m_pParticleSystem->SetDuration(kEffectDuration);
			m_pParticleSystem->Start(0.0f);
		}
	}
}

WeaponObject_Explosion::WeaponObject_Explosion()
{
	m_pSetup = 0;
	m_pBodyLocator = 0;
	m_pParticleSystem = 0;
}

WeaponObject_Explosion::~WeaponObject_Explosion()
{
}

void WeaponObject_Explosion::AddEffects_Explosion(WeaponLaunchProperties* properties)
{
	switch (properties->m_type)
	{
	case ::kWPN_EXPLOSION_BOMB:
		AddEffects_Explosion(GameEffectHash_BOMB_EXP);
		break;

	case ::kWPN_EXPLOSION_ROCKET:
	{
		const int variant = properties->m_variant;
		if (variant == 0x11 || variant == 0x12)
		{
			AddEffects_Explosion(GameEffectHash_FlippyDespawn_01);
		}
		else if (variant == 0x1A)
		{
			AddEffects_Explosion(GameEffectHash_FIREWORK_EXPLOSION_01);
		}
		else
		{
			AddEffects_Explosion(GameEffectHash_Homing_Impact_01);
		}
		break;
	}

	case ::kWPN_EXPLOSION_NON_HOMING_ROCKET:
		AddEffects_Explosion(GameEffectHash_Snowman_Impact_01);
		break;

	case ::kWPN_EXPLOSION_PUFFERFISH:
	{
		const unsigned int effect =
			properties->m_alternate != 0 ? GameEffectHash_PufferPopForward_01 : GameEffectHash_PufferPop_01;
		if (effect != GameEffectHash_None)
		{
			AddEffects_Explosion(static_cast<GenHashTable_GameEffectHashes>(effect));
		}
		break;
	}

	default:
		break;
	}
}
