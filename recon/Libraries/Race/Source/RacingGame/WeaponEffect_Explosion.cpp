#include "GenericWeaponEffect.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/WeaponEffectSetup.h"
#include "WeaponEffect_Base.h"
#include "WeaponEffect_Explosion.h"
#include "Libraries/Race/Source/WeaponSetup_Explosion.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "WeaponType.h"
#include "Libraries/Race/Source/GenHashTable_FruitMachineAwards.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "WeaponHelpers.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// An explosion hit: the weapon type picks which block of the weapon effect setup this effect uses (SetEffectSetup), the setup's
// reaction (of WeaponSetup_Explosion) decides in UpdateEffect whether the hit is blocked, detonated or both with collision kind
// 0x10.
// The members (m_bHitBlocked, m_bDetonated, m_collisionKind, m_pOwner, m_weaponType, m_secondaryType, m_pExplosionSetup) are named
// in w31.overrides.csv; kSetup_* are the block offsets of the setup table; g_WeaponEffect_Base_m_setup_Bytes is the static
// WeaponEffect_Base::m_setup (its type is not known).

namespace
{
	// weapon types whose setup block differs from the default one (3 * 0x80)

	// Guessed: the names.
	enum
	{
		kSetup_Default = 3,
		kSetup_A = 5,
		kSetup_B = 6,
		kSetup_C = 4,
		kSetup_D = 8,
		kSetup_E = 7
	};

	const unsigned int kCollisionKind_Reflect = 0x10;
}

void WeaponEffect_Explosion::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_Explosion;
	m_bHitBlocked = 0;
	m_bDetonated = 0;
	m_pOwner = 0;
	m_weaponType = kWPN_EXPLOSION_BOMB;
	m_pExplosionSetup = 0;
	m_collisionKind = 0;
}

void WeaponEffect_Explosion::UpdateEffect(float deltaTime)
{
	WeaponEffect_Base::UpdateEffect(deltaTime);

	if (m_effectEnabled == 0)
	{
		return;
	}

	unsigned int unused = 0;
	GetCollisionInfo(&m_collisionKind, &unused);

	const int reaction = m_pExplosionSetup->m_explosionReactionAnim;
	switch (reaction)
	{
	case WeaponSetup_Explosion::kReaction_Detonate:
		m_bDetonated = 1;
		break;
	case WeaponSetup_Explosion::kReaction_Block:
		m_bHitBlocked = 1;
		break;
	case WeaponSetup_Explosion::kReaction_Reflect:
		m_collisionKind = kCollisionKind_Reflect;
		m_bDetonated = 1;
		break;
	}
}

void WeaponEffect_Explosion::Reset()
{
	WeaponEffect_Base::Reset();
	m_bHitBlocked = 0;
	m_bDetonated = 0;
	m_collisionKind = 0;
	m_embeddedGenericEffect.Destroy();
}

void WeaponEffect_Explosion::InitialiseSetupParams(WeaponEffectSetup* setup)
{
	unsigned int offset = kSetup_Default;
	switch (m_weaponType)
	{
	case kWPN_EXPLOSION_BOMB: offset = kSetup_Default; break;
	case kWPN_EXPLOSION_ROCKET: offset = kSetup_A; break;
	case kWPN_EXPLOSION_NON_HOMING_ROCKET: offset = kSetup_B; break;
	case kWPN_EXPLOSION_PUFFERFISH: offset = kSetup_C; break;
	case kWPN_EXPLOSION_ALL_STAR_ROCKET: offset = kSetup_D; break;
	case kWPN_EXPLOSION_ALL_STAR_MINE: offset = kSetup_E; break;
	default: break;
	}
	m_pSetup = &setup->m_effects[offset];
}

void WeaponEffect_Explosion::SetExplosionData(Racer* owner, WeaponType type, WeaponType secondaryType,
	const WeaponSetup_Explosion* setup)
{
	m_pOwner = owner;
	m_weaponType = static_cast<int>(type);
	m_pExplosionSetup = setup;
	m_secondaryType = static_cast<unsigned int>(secondaryType);
	InitialiseSetupParams(&WeaponEffect_Base::m_setup);
}

unsigned int WeaponEffect_Explosion::GetSlowdownHalved(int effectHash)
{
	return effectHash == static_cast<int>(FM_BLOWFISHDEFENCE) && m_secondaryType == 0x18;
}
// DoBlastRepel pushes the hit racer away from the blast centre: its body's linear
// velocity gains the direction away from the centre times a strength blended by distance from the
// setup's near push at the centre to its far push at the blast radius; the
// body wakes unless it is practically still.

void WeaponEffect_Explosion::DoBlastRepel()
{
	using namespace SlSimdMath;
	if (m_pRacer == 0)
	{
		return;
	}
	Racer* const racer = m_pRacer;
	const SlVector4 away = SlVec(racer->GetPhysPosition()) - m_origin;
	const SlVector4 squared = SlVec(away) * SlVec(away);
	const float ratio = SlUnitRatio(Sqrt(Sum3(SlSimdMath::SlVec(squared))).X(), 0.0f, m_pExplosionSetup->m_blastRadius);
	const float strength = (1.0f - ratio) * m_pExplosionSetup->m_strengthMax + m_pExplosionSetup->m_strengthMin * ratio;
	const SlVector4 inverse = InvLength(Sum3(SlVec(squared)));
	const SlVector4 push = SlVec(_mm_set_ss(strength));
	const SlVector4 velocity = SplatX(SlVec(inverse)) * SlVec(away) * SplatX(SlVec(push)) + racer->GetPhysicsBody()->m_velocity.m_linear;
	SlBody* const body = racer->GetPhysicsBody();
	body->SetLinearVelocity(velocity);
}

void WeaponEffect_Explosion::TriggerStatusEffects()
{
	if (static_cast<unsigned int>(m_weaponType - 0x2D) > 1)
	{
		TriggerLocalHitEffect(GameEffectHash_LOCAL_HIT_01, GameEffectHash_LOCAL_HIT_01_FlySmall);
		return;
	}
	SeInstanceTransformNode* node = m_pRacer->GetVehicleBodyLocator(::eVehicleType_Current);
	if (node == 0)
	{
		node = m_pRacer->GetAttachNode(::eVehicleType_Current);
		if (node == 0)
		{
			return;
		}
	}
	WeaponHelpers::CreateGenericEffect_ExplosionStatus(m_embeddedGenericEffect,
		WeaponFx::FxDefinitionType_AllStar, *m_pOwner,
		static_cast<WeaponType>(m_weaponType), g_SlVector4_Zero,
		SePtr<SeInstanceNode >(node));
}

void WeaponEffect_Explosion::EffectEnabled()
{
	if (m_pRacer == 0)
	{
		return;
	}
	::WeaponEffect_Base::EffectEnabled();
	if (m_pRacer->m_driveMode == ::eDriveMode_Boat)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->TriggerScreenSplash(m_pRacer, false, true);
	}
	TriggerStatusEffects();
	if (m_pExplosionSetup->m_blastRepelEnabled != 0)
	{
		DoBlastRepel();
	}
}

void WeaponEffect_Explosion::UpdateService(float deltaTime)
{
	WeaponEffect_Base::UpdateService(deltaTime);
}
