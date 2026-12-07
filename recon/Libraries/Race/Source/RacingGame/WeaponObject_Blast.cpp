#include "Libraries/Race/Source/BoostService.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RaceEventHashes.h"
#include "Libraries/Race/Source/ControlScheme.h"
#include "Libraries/Race/Source/GameEffectAnimation.h"
#include "GameEffectDriftBoostParticles.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/Inventory.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerAnimation.h"
#include "Libraries/Race/Source/RacerEffects.h"
#include "RacerLives.h"
#include "Libraries/Race/Source/RacerStunt.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlInput/Common/SlGamepad.h"
#include "Libraries/Race/Source/StatusEffect.h"

#include "WeaponHelpers.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/WeaponObjectCollision.h"
#include "WeaponObject_Blast.h"
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "Libraries/Race/Source/WeaponSetup_Blast.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include <new>
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/World.h"
#include "SlowdownSeverity.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// SlowdownSeverity is only forward declared in Types.h; it is passed as one 32-bit value (the same stand-in as Racer.cpp).

unsigned int g_Blast_DefaultModel = FnvHashString("assets/default/weapons/scenes/tntcountdown_entity.mb:se_entity_root_tnt_countdown.model");                                           // 0x00C4D1A4
unsigned int g_Blast_ModelC = FnvHashString("assets/default/weapons/scenes/tntcountdown_entityairalt.mb:se_entity_root_tnt_countdownairalt.model");                                                 // 0x00C4D1A8
unsigned int g_Blast_ModelB = FnvHashString("assets/default/weapons/scenes/tntcountdownhoveralt_entity.mb:se_entity_root_tnt_countdownhoveralt.model");                                                 // 0x00C4D1AC
unsigned int g_WeaponiconOnAnimHash = FnvHashString("assets/default/weapons/scenes/tntcountdown_entity.mb:se_entity_root_tnt_countdown|se_animator_tnt_countdown|se_anim_stream_tnt_countdown|weaponicon_on.anim");  // 0x00C4D1B0
// zero-initialised data of this file (formerly mirrored from the executable)
unsigned int g_WeaponiconIdleAnimHash_2 = FnvHashString("assets/default/weapons/scenes/tntcountdown_entity.mb:se_entity_root_tnt_countdown|se_animator_tnt_countdown|se_anim_stream_tnt_countdown|weaponicon_idle.anim");                                  // 0x00C4D1B4
unsigned int g_WeaponOffAnimHash_5 = FnvHashString("assets/default/weapons/scenes/tntcountdown_entity.mb:se_entity_root_tnt_countdown|se_animator_tnt_countdown|se_anim_stream_tnt_countdown|weapon_off.anim");                                       // 0x00C4D1B8
unsigned int g_WeaponExplodeAnimHash = FnvHashString("assets/default/weapons/scenes/tntcountdown_entity.mb:se_entity_root_tnt_countdown|se_animator_tnt_countdown|se_anim_stream_tnt_countdown|weapon_explode.anim");                                     // 0x00C4D1BC
unsigned int g_WeaponiconOnAnimHash_3 = FnvHashString("assets/default/weapons/scenes/tntcountdownhoveralt_entity.mb:se_entity_root_tnt_countdownhoveralt|se_animator_tnt_countdownhoveralt|se_anim_stream_tnt_countdownhoveralt|weaponicon_on.anim");  // 0x00C4D1C0
unsigned int g_WeaponiconIdleAnimHash_3 = FnvHashString("assets/default/weapons/scenes/tntcountdownhoveralt_entity.mb:se_entity_root_tnt_countdownhoveralt|se_animator_tnt_countdownhoveralt|se_anim_stream_tnt_countdownhoveralt|weaponicon_idle.anim");                                  // 0x00C4D1C4
unsigned int g_WeaponOffAnimHash_6 = FnvHashString("assets/default/weapons/scenes/tntcountdownhoveralt_entity.mb:se_entity_root_tnt_countdownhoveralt|se_animator_tnt_countdownhoveralt|se_anim_stream_tnt_countdownhoveralt|weapon_off.anim");                                       // 0x00C4D1C8
unsigned int g_WeaponExplodeAnimHash_2 = FnvHashString("assets/default/weapons/scenes/tntcountdownhoveralt_entity.mb:se_entity_root_tnt_countdownhoveralt|se_animator_tnt_countdownhoveralt|se_anim_stream_tnt_countdownhoveralt|weapon_explode.anim");                                   // 0x00C4D1CC
unsigned int g_WeaponiconOnAnimHash_4 = FnvHashString("assets/default/weapons/scenes/tntcountdown_entityairalt.mb:se_entity_root_tnt_countdownairalt|se_animator_tnt_countdownairalt|se_anim_stream_tnt_countdownairalt|weaponicon_on.anim");  // 0x00C4D1D0
unsigned int g_WeaponiconIdleAnimHash_4 = FnvHashString("assets/default/weapons/scenes/tntcountdown_entityairalt.mb:se_entity_root_tnt_countdownairalt|se_animator_tnt_countdownairalt|se_anim_stream_tnt_countdownairalt|weaponicon_idle.anim");                                  // 0x00C4D1D4
unsigned int g_WeaponOffAnimHash_7 = FnvHashString("assets/default/weapons/scenes/tntcountdown_entityairalt.mb:se_entity_root_tnt_countdownairalt|se_animator_tnt_countdownairalt|se_anim_stream_tnt_countdownairalt|weapon_off.anim");                                       // 0x00C4D1D8
unsigned int g_WeaponExplodeAnimHash_3 = FnvHashString("assets/default/weapons/scenes/tntcountdown_entityairalt.mb:se_entity_root_tnt_countdownairalt|se_animator_tnt_countdownairalt|se_anim_stream_tnt_countdownairalt|weapon_explode.anim");                                   // 0x00C4D1DC

namespace
{
	const unsigned int kNumBoostSystems = 6;
	const unsigned int kWeaponFlag_NoHandDetonate = 0x4;
	const double kMinHandDetonateTime = 0.1f;
	const float kInputHeld = 0.5f;

	const float kBoostLifetime = 9999.0f;
	const float kImplosionLifetime = 5.0f;
	const float kAnimationLinger = 5.0f;
}

void WeaponObject_Blast::Destroy()
{
	m_pWeaponObject->PlaySound(::kStop_ActiveLoop, AudioNodesType_Racer, 0, 1);
	EndExplosionEffects();
	m_pWeaponObject->m_pOwnerRacer->m_statusController
		.ClearStatus(::status_Blast);
}

void WeaponObject_Blast::GetAnimsForModel(unsigned int model, unsigned int* anims)
{
	if (model == g_Blast_ModelB)
	{
		anims[0] = g_WeaponiconOnAnimHash_3;
		anims[1] = g_WeaponiconIdleAnimHash_3;
		anims[2] = g_WeaponOffAnimHash_6;
		anims[3] = g_WeaponExplodeAnimHash_2;
	}
	else if (model == g_Blast_ModelC)
	{
		anims[0] = g_WeaponiconOnAnimHash_4;
		anims[1] = g_WeaponiconIdleAnimHash_4;
		anims[2] = g_WeaponOffAnimHash_7;
		anims[3] = g_WeaponExplodeAnimHash_3;
	}
	else
	{
		anims[0] = g_WeaponiconOnAnimHash;
		anims[1] = g_WeaponiconIdleAnimHash_2;
		anims[2] = g_WeaponOffAnimHash_5;
		anims[3] = g_WeaponExplodeAnimHash;
	}
}

void WeaponObject_Blast::UpdateAnimEffect(GameEffectAnimation* animation, WeaponObject*)
{
	SlSimdMath::SlVector4 offset;
	SlSimdMath::SlVec(_mm_setr_ps(0.0f, m_pSetup->m_animOffset, 0.0f, 1.0f)).Store(offset);
	animation->SetLocalTransform(offset);
}

SlSimdMath::SlVector4 WeaponObject_Blast::GetPosition()
{
	return m_pWeaponObject->m_position;
}

float WeaponObject_Blast::GetTimeRemaining()
{
	return m_pWeaponObject->m_age;
}

// while boosting, the detonation goes to the other players (not for replay or network racers)
void WeaponObject_Blast::SendDetonateRequest(unsigned int detonated)
{
	if (m_state != StateType_Boost)
	{
		return;
	}
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0)
	{
		return;
	}
	const Racer* const owner = weapon->m_pOwnerRacer;
	if (owner == 0)
	{
		return;
	}
	if (owner->IsLocallyControlled())
	{
		RaceHandler::m_pWorld->m_pWeaponManager->SendNetMessage_DetonateWeapon(weapon, detonated);
	}
}

int WeaponObject_Blast::GetDriverStatusDuration()
{
	return m_pSetup->m_driverStatusEffect;
}

float WeaponObject_Blast::GetDriverStatusAnim()
{
	return m_pSetup->m_driverStatusDuration;
}

int WeaponObject_Blast::GetModelForOwner()
{
	// the racer record names a hot rod model per drive mode
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon != 0)
	{
		const Racer* const owner = weapon->m_pOwnerRacer;
		if (owner != 0)
		{
			const RacerInfo* const record = owner->m_pRacerInfo;
			if (record != 0)
			{
				switch (owner->m_driveMode)
				{
				case ::eDriveMode_Car:
					return record->m_hotrodCar;
				case ::eDriveMode_Plane:
					return record->m_hotrodAir;
				case ::eDriveMode_Boat:
					return record->m_hotrodBoat;
				}
			}
		}
	}
	return static_cast<int>(g_Blast_DefaultModel);
}

void WeaponObject_Blast::InitState_Explosion()
{
	const bool handDetonate = (m_pWeaponObject->m_launchDeflector & kWeaponFlag_NoHandDetonate) == 0;
	m_state = StateType_Explosion;
	SetupForSurfaceType();
	m_pWeaponObject->m_age = m_explosionTime;
	m_pWeaponObject->m_lifetime = m_explosionTime;
	m_pWeaponObject->m_hitRadius = m_pSetup->m_hitRadiusMaxStart;
	// the weapon looks along the owner's heading
	SlBody* const upBody = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody();
	SlBody* const forwardBody = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody();
	SlMatrix4_FromDirection(&m_pWeaponObject->m_model, forwardBody->m_shapeTransform.row[2],
		upBody->m_shapeTransform.row[1], g_SlVector4_Origin);
	m_pWeaponObject->m_position = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform.row[3];
	m_pWeaponObject->m_collision.m_collides = 1;
	m_pWeaponObject->m_collision.InitCollision(CollisionTypes_Racer | CollisionTypes_Weapon | CollisionTypes_Trigger);
	m_speed = 0.0f;
	m_direction = SlSimdMath::SlVec(g_SlVector4_Zero);
	m_position = m_pWeaponObject->m_position;
	if (m_pSetup->m_parentToOwner == 0)
	{
		m_speed = m_pSetup->m_launchSpeed;
		if (handDetonate)
		{
			// flies off along the owner's velocity while drifting, else its heading, plus its speed
			if (m_pWeaponObject->m_pOwnerRacer->IsDrifting() != 0)
			{
				m_direction = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody()->m_velocity.m_linear;
			}
			else
			{
				m_direction = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform.row[2];
			}
			m_direction.W() = 1.0f;
			if (m_surface == WeaponSurfaceTypes_Water)
			{
				m_direction.Y() = 0.0f;
			}
			{
				SlSimdMath::SlVector4& direction = m_direction;
				SlSimdMath::Normalise3(SlSimdMath::SlVec(direction)).Store(direction);
			}
			const SlSimdMath::SlVec velocity(m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody()->m_velocity.m_linear);
			m_speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(velocity)).X() + m_speed;
		}
	}
	CreateExplosionEffects();
}

void WeaponObject_Blast::InitState_Implosion()
{
	m_state = StateType_Implosion;
	SetupForSurfaceType();
	m_pWeaponObject->m_age = kImplosionLifetime;
	m_pWeaponObject->m_lifetime = kImplosionLifetime;
	CreateExplosionEffects();
	WeaponObject* const weapon = m_pWeaponObject;
	Racer* const owner = weapon->m_pOwnerRacer;
	const unsigned int status = owner->m_statusController.m_activeStatusMask;
	if ((status & ::status_Immune) != 0)
	{
		return;
	}
	if ((status & ::status_Shield) != 0)
	{
		RaceHandler::m_pWorld->m_pWeaponManager->ShieldHit(owner, weapon->m_type,
			weapon->m_position, owner);
		m_pWeaponObject->m_pOwnerRacer->PostRumbleEvent(::kPlay_Rumble_Level_1, 0);
		return;
	}
	RacerLives* const lives = static_cast<RacerLives*>(owner->m_services.GetService(ServiceHash_RACERLIVES));
	if (lives != 0)
	{
		lives->Damage(1.0f, m_pWeaponObject, -1);
	}
	const int index = m_pWeaponObject->m_pOwnerRacer->m_index;
	RaceHandler::RaceEventInterface(index, ::kRaceEvent_WeaponHit, index, this);
	m_pWeaponObject->m_pOwnerRacer->PostRumbleEvent(::kPlay_Rumble_Level_2, 0);
	SlowdownSeverity severity;
	severity.m_value = m_pSetup->m_implodeSlowdown;
	m_pWeaponObject->m_pOwnerRacer->StartRacerSlowDown(severity, 0, SlowdownOriginator_None);
	RacerAnimation* const animation = static_cast<RacerAnimation*>(m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_RACERANIMATION));
	if (animation != 0)
	{
		animation->m_poseRequest = 4;
	}
}

// UpdatePFX: the effect timers count down (the effects, and the weapon's flag
// cleared when it runs out); while the effects run they are placed (virtual UpdateExplosionEffects) on the weapon node's matrix (the owner's body matrix
// when the setup asks), turned half a turn about y and raised by the given height.

void WeaponObject_Blast::UpdatePFX(float height, float dt)
{
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon->m_pOwnerRacer == 0)
	{
		return;
	}
	m_implosionTime -= dt;
	m_duration -= dt;
	if (m_duration < 0.0f)
	{
		weapon->m_collision.m_active = 0;
	}
	if (!(m_implosionTime >= 0.0f))
	{
		return;
	}
	using namespace SlSimdMath;
	SlMatrix4A base;
	if (m_pSetup->m_parentToOwner == 0)
	{
		CopyMatrix(base, m_pWeaponObject->m_pPhysicsBody->m_worldTransform);
	}
	else
	{
		CopyMatrix(base, m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform);
	}
	SlMatrix4A offset;
	SlMatrix4A rotation;
	SetIdentityRows(offset, rotation);
	SlVec(0.0f, height, 0.0f, 1.0f).Store(&offset.r3.X());
	SlMatrix_RotateLocalY(kPi, rotation.AsMatrix4());
	SlMatrix4A placed;
	Multiply(SlMat(offset.AsMatrix4()), Multiply(SlMat(rotation.AsMatrix4()), SlMat(base.AsMatrix4()))).Store(placed);
	UpdateExplosionEffects(placed.AsMatrix4(), dt);
}

// The same body as WeaponEffect_IceCannon::ChangeParent.
void WeaponObject_Blast::ChangeParent(SePtr<SeInstanceTransformNode > parent, SePtr<SeInstanceTransformNode > child)
{
	if (child.Get() != 0)
	{
		child->RemoveFromGraph(0);
	}
	if (parent.Get() != 0)
	{
		parent->AddChildTail(SePtr<SeGraphNode >(child.Get()));
	}
}

GameEffectAnimation* WeaponObject_Blast::CreateCountdownAnimEffect(WeaponObject* weapon)
{
	SeGraphNode* parent = 0;
	if (weapon == 0 || RaceHandler::m_pWorld == 0)
	{
		return 0;
	}
	GameEffectAnimation* animation = 0;
	if (RaceHandler::m_pWorld->m_pWeaponManager->m_running != 0)
	{
		animation = new (0x10u) GameEffectAnimation();
		if (animation != 0)
		{
			Racer* const owner = m_pWeaponObject->m_pOwnerRacer;
			if (owner != 0)
			{
				parent = owner->GetEntity(::eVehicleType_Current);
			}
			const unsigned int model = static_cast<unsigned int>(GetModelForOwner());
			if (model != 0)
			{
				unsigned int anims[4];
				GetAnimsForModel(model, anims);
				animation->Instance(model, parent);
				if (animation->m_pRoot != 0)
				{
					animation->AddAnimation(anims[0], 0);
					animation->AddAnimation(anims[1], 0);
					animation->AddAnimation(anims[2], 0);
					animation->AddAnimation(anims[3], 0);
					RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(animation);
					animation->Start(0.0f);
					animation->PlayAnimation(0, false);
					animation->PlayAnimation(1, true);
					animation->m_options = GameEffectAnimation::kOption_KeepAlive;
				}
				UpdateAnimEffect(animation, weapon);
			}
		}
	}
	return animation;
}

float WeaponObject_Blast::CalcHitRadiusMin()
{
	const float passed = (m_pWeaponObject->m_lifetime - m_pWeaponObject->m_age) / m_pWeaponObject->m_lifetime;
	return (1.0f - passed) * m_pSetup->m_hitRadiusMinStart + passed * m_pSetup->m_hitRadiusMinEnd;
}

float WeaponObject_Blast::CalcHitRadiusMax()
{
	const float passed = (m_pWeaponObject->m_lifetime - m_pWeaponObject->m_age) / m_pWeaponObject->m_lifetime;
	return (1.0f - passed) * m_pSetup->m_hitRadiusMaxStart + passed * m_pSetup->m_hitRadiusMaxEnd;
}

float WeaponObject_Blast::CalcHitStrengthMin()
{
	const float passed = (m_pWeaponObject->m_lifetime - m_pWeaponObject->m_age) / m_pWeaponObject->m_lifetime;
	float strength = (1.0f - passed) * m_pSetup->m_strengthMinStart + passed * m_pSetup->m_strengthMinEnd;
	if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
	{
		strength = m_pSetup->m_arenaStrengthMultiplier * strength;
	}
	return strength;
}

float WeaponObject_Blast::CalcHitStrengthMax()
{
	const float passed = (m_pWeaponObject->m_lifetime - m_pWeaponObject->m_age) / m_pWeaponObject->m_lifetime;
	float strength = (1.0f - passed) * m_pSetup->m_strengthMaxStart + passed * m_pSetup->m_strengthMaxEnd;
	if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
	{
		strength = m_pSetup->m_arenaStrengthMultiplier * strength;
	}
	return strength;
}

int WeaponObject_Blast::CheckDetonate()
{
	const WeaponObject* const weapon = m_pWeaponObject;
	const bool handDetonate = (weapon->m_launchDeflector & 4) == 0;
	if (!handDetonate)
	{
		return 0;
	}
	const Racer* const owner = weapon->m_pOwnerRacer;
	if (owner == 0)
	{
		return 0;
	}
	const int control = owner->m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return 0;
	}
	SlInputDevice* const pad = owner->GetGamepad();
	if (pad == 0)
	{
		return 0;
	}
	if (!(weapon->m_lifetime - weapon->m_age > kMinHandDetonateTime))
	{
		return 0;
	}
	const ControlScheme* const scheme = m_pWeaponObject->m_pOwnerRacer->GetControlScheme();
	if (scheme->GetInputAmount(::eControlFunction_UseWeapon, pad, ::eControlButtonType_Pressed, 0) > kInputHeld)
	{
		return 1;
	}
	return scheme->GetInputAmount(::eControlFunction_UseWeapon2, pad, ::eControlButtonType_Pressed, 0) > kInputHeld;
}

void WeaponObject_Blast::EndState_Boost()
{
	for (unsigned int i = 0; i < kNumBoostSystems; ++i)
	{
		WeaponHelpers::StopParticleSystem(m_boostSystems[i]);
	}
	Racer* const owner = m_pWeaponObject->m_pOwnerRacer;
	BoostService* const boost = static_cast<BoostService*>(owner->m_services.GetService(ServiceHash_BOOSTSERVICE));
	if (boost != 0)
	{
		boost->ResetBoostOfType(BoostType_TntBlast);
	}
	Inventory* const inventory = static_cast<Inventory*>(m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0 && m_pickupsTaken != 0)
	{
		inventory->m_hudEnabled = 1;
		inventory->SendWeaponToHUD(-1, 1, 1);
		m_pickupsTaken = 0;
	}
	GameEffectDriftBoostParticles& drift = m_driftParticles;
	drift.ResetEffect();
	drift.Destroy();
	RacerEffects* const effects = static_cast<RacerEffects*>(m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_RACEREFFECTS));
	if (effects != 0)
	{
		effects->EnableBoostTrails(1);
	}
	GameEffectParticleSystem* const overheat = m_pOverheatSystem;
	if (overheat != 0 && overheat->IsValid() != 0)
	{
		m_pOverheatSystem->SetSystemActive(*reinterpret_cast<SeInstanceParticleSystemNode**>(m_pOverheatSystem->GetSystem()), false);
	}
}

// the setup for the weapon's type on the owner's surface (re-read by every state)
void WeaponObject_Blast::SetupForSurfaceType()
{
	const WeaponSurfaceTypes surface = WeaponHelpers::GetSurfaceTypeFromDriveMode(m_pWeaponObject->m_pOwnerRacer);
	m_surface = surface;
	m_pSetup = WeaponHelpers::GetWeaponSetupManager()->GetBlastSetup(
		m_pWeaponObject->m_type, surface, m_pWeaponObject->m_pOwnerRacer);
}

// on water the blast rides the water level one unit below the weapon and stays upright
int WeaponObject_Blast::Update_Water(float)
{
	using namespace SlSimdMath;
	WaterSurfaceProperties water(1);
	const SlVector4 probe = SlVec(m_pWeaponObject->m_position) - SlVec(g_SlVector4_YAxis);
	if (Racer::GetWaterProperties3(probe, water) != 0)
	{
		SetY(SlVec(m_position), SlVec(water.m_surface)).Store(m_position);
	}
	SlMatrix4_FromDirection(&m_pWeaponObject->m_model, m_direction, const_cast<SlSimdMath::SlVector4&>(g_SlVector4_YAxis), g_SlVector4_Origin);
	{
		using namespace SlSimdMath;
		m_pWeaponObject->m_position = m_position;
		const WeaponObject* const weapon = m_pWeaponObject;
		const SlMatrix4& from = weapon->m_model;
		SlMatrix4R matrix;
		SlVec(from.row[0]).Store(matrix.row[0]);
		SlVec(from.row[1]).Store(matrix.row[1]);
		SlVec(from.row[2]).Store(matrix.row[2]);
		SetW(SlVec(m_position), SlVec(from.row[3])).Store(matrix.row[3]);
		SlBody* const body = weapon->m_pPhysicsBody;
		body->SetWorldTransformInternal(matrix.AsMatrix4(), 1);
		// the previous transform follows the new one
		CopyMatrix(body->m_previousTransform, body->m_bodyTransform);
		body->ResetConstraints();
	}
	return 0;
}

// on land the blast follows the ground under it (cast 4 down from 2 above, along the weapon's
// down axis) and turns the weapon to the surface normal
int WeaponObject_Blast::Update_Land(float)
{
	using namespace SlSimdMath;
	WeaponObject* const weapon = m_pWeaponObject;
	const SlVector4 down = Xor(SlVec(weapon->m_model.row[1]), SignMask());
	const SlVector4 length = SlVec(_mm_set_ss(4.0f));
	const SlVector4 offset = SlVec(_mm_set_ss(-2.0f));
	SlVector4 point;
	SlVector4 normal;
	SlVector4& position = m_position;
	if (weapon->GetSurfacePoint(position, down, length, offset, point, normal) != 0)
	{
		position = point;
		SlMatrix4_FromDirection(&m_pWeaponObject->m_model, m_direction, normal, g_SlVector4_Origin);
	}
	{
		using namespace SlSimdMath;
		m_pWeaponObject->m_position = m_position;
		const WeaponObject* const weapon = m_pWeaponObject;
		const SlMatrix4& from = weapon->m_model;
		SlMatrix4R matrix;
		SlVec(from.row[0]).Store(matrix.row[0]);
		SlVec(from.row[1]).Store(matrix.row[1]);
		SlVec(from.row[2]).Store(matrix.row[2]);
		SetW(SlVec(m_position), SlVec(from.row[3])).Store(matrix.row[3]);
		SlBody* const body = weapon->m_pPhysicsBody;
		body->SetWorldTransformInternal(matrix.AsMatrix4(), 1);
		// the previous transform follows the new one
		CopyMatrix(body->m_previousTransform, body->m_bodyTransform);
		body->ResetConstraints();
	}
	return 0;
}

int WeaponObject_Blast::Update_Air(float)
{
	{
		using namespace SlSimdMath;
		m_pWeaponObject->m_position = m_position;
		const WeaponObject* const weapon = m_pWeaponObject;
		const SlMatrix4& from = weapon->m_model;
		SlMatrix4R matrix;
		SlVec(from.row[0]).Store(matrix.row[0]);
		SlVec(from.row[1]).Store(matrix.row[1]);
		SlVec(from.row[2]).Store(matrix.row[2]);
		SetW(SlVec(m_position), SlVec(from.row[3])).Store(matrix.row[3]);
		SlBody* const body = weapon->m_pPhysicsBody;
		body->SetWorldTransformInternal(matrix.AsMatrix4(), 1);
		// the previous transform follows the new one
		CopyMatrix(body->m_previousTransform, body->m_bodyTransform);
		body->ResetConstraints();
	}
	return 0;
}

void WeaponObject_Blast::OnDetonateRequest(unsigned int explode)
{
	if (m_state == StateType_Boost)
	{
		EndState_Boost();
		if (explode != 0)
		{
			InitState_Explosion();
			return;
		}
		InitState_Implosion();
	}
}

void WeaponObject_Blast::EndExplosionEffects()
{
	WeaponHelpers::StopParticleSystem(m_pOverheatSystem);
	if (m_state == StateType_Boost)
	{
		EndState_Boost();
	}
	if (m_pWeaponObject->m_pAnimation != 0)
	{
		m_pWeaponObject->m_pAnimation->StopAllAnimation();
		m_pWeaponObject->m_pAnimation->Kill();
		m_pWeaponObject->m_pAnimation->Destroy();
		m_pWeaponObject->m_pAnimation = 0;
	}
	GameEffectParticleSystem* const explosion = m_pExplosionSystem;
	if (explosion != 0 && explosion->IsValid() != 0)
	{
		m_pExplosionSystem->SetSystemActive(*reinterpret_cast<SeInstanceParticleSystemNode**>(m_pExplosionSystem->GetSystem()), false);
	}
	m_pExplosionSystem = 0;
	m_state = StateType_Finished;
	m_pWeaponObject->PlaySound(::kStop_ActiveLoop, AudioNodesType_Racer, 0, 1);
	for (unsigned int i = 0; i < kNumBoostSystems; ++i)
	{
		m_boostSystems[i] = 0;
	}
	Inventory* const inventory = static_cast<Inventory*>(m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0 && m_pickupsTaken != 0)
	{
		inventory->m_hudEnabled = 1;
		inventory->SendWeaponToHUD(-1, 1, 1);
		m_pickupsTaken = 0;
	}
}

// everything cleared; the locator pointers are emptied and both locator frames start at identity
WeaponObject_Blast::WeaponObject_Blast()
{
	m_implosionTime = 0.0f;
	m_pWeaponObject = 0;
	m_duration = 0.0f;
	m_pExplosionSystem = 0;
	m_explosionTime = 0.0f;
	m_pOverheatSystem = 0;
	m_boostTime = 0.0f;
	m_pickupsTaken = 0;
	m_explosionOnLocator = 0;
	for (int i = 0; i < 6; ++i)
	{
		m_boostSystems[i] = 0;
	}
	for (int i = 0; i < 4; ++i)
	{
		SeNodeRelease::Release(m_locators[i]);
	}
	for (int i = 0; i < 3; ++i)
	{
		m_stageDone[i] = 0;
	}
	m_warningBeepPlayed = 0;
	const SlSimdMath::SlMat identity = SlSimdMath::SlMat::Identity();
	identity.Store(m_locatorFrom);
	identity.Store(m_locatorTo);
}

void WeaponObject_Blast::InitState_Boost()
{
	m_state = StateType_Boost;
	SetupForSurfaceType();
	RacerEffects* const effects = static_cast<RacerEffects*>(m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_RACEREFFECTS));
	if (effects != 0)
	{
		effects->EnableBoostTrails(0);
	}
	m_pWeaponObject->m_age = kBoostLifetime;
	m_pWeaponObject->m_lifetime = m_pWeaponObject->m_age;
	m_pWeaponObject->m_hitRadius = 0.0f;
	m_pWeaponObject->m_pAnimation = CreateCountdownAnimEffect(m_pWeaponObject);
	if (m_pWeaponObject != 0 && m_pWeaponObject->m_pAnimation != 0)
	{
		// the overheat smoke hangs off the countdown model for the weapon's life
		const float lifetime = m_pWeaponObject->m_age;
		GameEffectParticleSystem*& overheat = m_pOverheatSystem;
		WeaponHelpers::CreateParticleSystem(overheat, GameEffectHash_TNT_Smoke,
			SePtr<SeInstanceNode >(m_pWeaponObject->m_pAnimation->m_pRoot),
			lifetime);
		if (overheat != 0 && overheat->IsValid() != 0)
		{
			overheat->SetSystemActive(*reinterpret_cast<SeInstanceParticleSystemNode**>(overheat->GetSystem()), false);
		}
	}
	Inventory* const inventory = static_cast<Inventory*>(m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0)
	{
		inventory->m_hudEnabled = 0;
		inventory->SendWeaponToHUD(0x36, 1, 1);
		m_pickupsTaken = 1;
	}
	m_stageDone[0] = 0;
	m_stageDone[1] = 0;
	m_stageDone[2] = 0;
}

void WeaponObject_Blast::UpdateState_Explosion(float dt)
{
	Racer* const owner = m_pWeaponObject->m_pOwnerRacer;
	if (owner == 0 || m_pSetup->m_parentToOwner == 0)
	{
		// fly on: the direction becomes the step actually taken
		using namespace SlSimdMath;
		SlVector4& position = m_position;
		SlVector4& direction = m_direction;
		const SlVec old(position);
		const float step = m_speed * dt;
		(SlVec::Splat(step) * direction + position).Store(position);
		position.W() = 1.0f;
		(SlVec(position) - old).Store(direction);
		{
			SlSimdMath::SlVector4& direction = m_direction;
			SlSimdMath::Normalise3(SlSimdMath::SlVec(direction)).Store(direction);
		}
		const WeaponSurfaceTypes medium = m_pWeaponObject->m_surfaceType;
		int done = 0;
		if (medium == WeaponSurfaceTypes_Water)
		{
			done = Update_Water(dt);
		}
		else if (medium == WeaponSurfaceTypes_Land)
		{
			done = Update_Land(dt);
		}
		else if (medium == WeaponSurfaceTypes_Air)
		{
			done = Update_Air(dt);
		}
		if (done != 0)
		{
			return;
		}
	}
	else
	{
		m_pWeaponObject->m_position = owner->GetPhysicsBody()->m_shapeTransform.row[3];
	}
	m_pWeaponObject->m_hitRadius = CalcHitRadiusMax();
	WeaponObject* const weapon = m_pWeaponObject;
	if (weapon->m_lifetime - weapon->m_age > m_pSetup->m_repulsionDelay)
	{
		const SlSimdMath::SlVector4 zero = SlSimdMath::SlVec(SlSimdMath::cZero);
		weapon->CheckCollision(0, zero, 0);
	}
	UpdatePFX(0.0f, dt);
}

void WeaponObject_Blast::AddExplosionEffects(unsigned int imploded)
{
	m_pWeaponObject->PlaySound(::kStop_ActiveLoop, AudioNodesType_Racer, 0, 1);
	if (imploded != 0)
	{
		m_pWeaponObject->PlaySound(::kPlay_Extra_2, AudioNodesType_Racer, 0, 1);
	}
	else
	{
		m_pWeaponObject->PlaySound(::kPlay_FadeAway, AudioNodesType_Racer, 0, 1);
	}
	if (m_pWeaponObject != 0)
	{
		GameEffectAnimation* const animation = m_pWeaponObject->m_pAnimation;
		if (animation != 0)
		{
			animation->PlayAnimation(imploded != 0 ? 3 : 2, false);
			m_pWeaponObject->m_pAnimation->m_linger = kAnimationLinger;
			m_pWeaponObject->m_pAnimation = 0;
		}
	}
	unsigned int hash;
	if (imploded != 0)
	{
		hash = GameEffectHash_HotRod_Explosion;
	}
	else
	{
		switch (m_surface)
		{
		case WeaponSurfaceTypes_Air:
			hash = GameEffectHash_TNT_Shockwave_AIR;
			break;
		default:
			hash = GameEffectHash_TNT_Shockwave_01;
			break;
		}
	}
	if (hash != GameEffectHash_None)
	{
		SePtr<SeInstanceNode > parent(RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode);
		if (parent.Get() != 0)
		{
			WeaponHelpers::CreateParticleSystem(m_pExplosionSystem,
				static_cast<GenHashTable_GameEffectHashes>(hash), parent, -1.0f);
			m_explosionOnLocator = imploded;
		}
	}
	UpdatePFX(imploded != 0 ? m_pSetup->m_animOffset : 0.0f, 0.0f);
}

SlSimdMath::SlMatrix4A WeaponObject_Blast::GenerateLocatorOffset(::eVehicleTypes vehicle)
{
	using namespace SlSimdMath;
	Racer* const owner = m_pWeaponObject->m_pOwnerRacer;
	SlMatrix4A result;
	SlMat::Identity().Store(result.AsMatrix4());
	SePtr<SeInstanceNode > locator(m_locators[static_cast<unsigned int>(vehicle)].Get());
	if (locator.Get() == 0)
	{
		locator = owner->GetEntity(::eVehicleType_Current);
		if (locator.Get() == 0)
		{
			return result;
		}
	}
	SlMatrix4A inverse;
	Inverse(SlMat(&owner->GetEntity(vehicle)->m_world.row[0].X())).Store(inverse);
	Multiply(SlMat(*locator->GetWorldMatrix()), SlMat(inverse.AsMatrix4())).Store(result.AsMatrix4());
	return result;
}

void WeaponObject_Blast::CreateExplosionEffects()
{
	AddExplosionEffects(m_state == StateType_Implosion);
}

void WeaponObject_Blast::UpdateExplosionEffects(const SlSimdMath::SlMatrix4& matrix, float)
{
	if (m_pExplosionSystem == 0 || *m_pExplosionSystem->GetSystem() == 0)
	{
		return;
	}
	if (m_explosionOnLocator == 0)
	{
		m_pExplosionSystem->SetParticleSystemWorldTransform(matrix, 0);
		return;
	}
	// an implosion follows the locator of the owner's current vehicle
	const int vehicle = m_pWeaponObject->m_pOwnerRacer->GetVehicleModelType();
	if (vehicle < 4)
	{
		SePtr<SeInstanceNode > locator(m_locators[vehicle].Get());
		if (locator.Get() != 0)
		{
			m_pExplosionSystem->SetParticleSystemWorldTransform(
				*locator->GetWorldMatrix(), 0);
		}
	}
}

// AddBoostEffects: the boost's time is the setup's total less the weapon's remaining life. A boost
// particle system (for that remaining life) on each of the six side locators of the countdown
// model, and, for an owner with effects, the drift boost particles at its two exhaust locators.

void WeaponObject_Blast::AddBoostEffects()
{
	static const char* sideLocatorNames[6] = {
		"se_locator_side_pos_01", "se_locator_side_pos_02", "se_locator_side_pos_03", "se_locator_side_pos_04",
		"se_locator_side_pos_05", "se_locator_side_pos_06"
	};  // 0x00B9328C
	const float remaining = m_pWeaponObject->m_lifetime - m_pWeaponObject->m_age;
	m_boostTime = m_pSetup->m_boostTotal - remaining;
	GameEffectParticleSystem** system = m_boostSystems;
	for (const char* const* name = sideLocatorNames; name < sideLocatorNames + kNumBoostSystems; ++name, ++system)
	{
		SeGraphNode* const locator = m_pWeaponObject->m_pAnimation->m_pRoot->FindNodeByName(*name).Get();
		if (locator != 0)
		{
			WeaponHelpers::CreateParticleSystem(*system, GameEffectHash_HotRod_Flame_01,
				SePtr<SeInstanceNode>(static_cast<SeInstanceNode*>(locator)), remaining);
		}
	}
	if (m_pWeaponObject->m_pOwnerRacer->m_services.GetService(ServiceHash_RACEREFFECTS) == 0)
	{
		return;
	}
	SeGraphNode* const first = m_pWeaponObject->m_pAnimation->m_pRoot->FindNodeByName("se_locator_exhaustpos_01").Get();
	SeGraphNode* const second = m_pWeaponObject->m_pAnimation->m_pRoot->FindNodeByName("se_locator_exhaustpos_02").Get();
	Se_TPointerArray<SeInstanceTransformNode > exhausts;
	exhausts.Add(static_cast<SeInstanceTransformNode*>(first));
	exhausts.Add(static_cast<SeInstanceTransformNode*>(second));
	m_driftParticles.Init(m_pWeaponObject->m_pAnimation->m_pRoot.Get(), exhausts);
}

// The animation's node moves under the owner's current vehicle model when it is not already there.
void WeaponObject_Blast::CheckForParentChange()
{
	GameEffectAnimation* const animation = m_pWeaponObject->m_pAnimation;
	if (animation == 0 || animation->m_pRoot == 0 || m_pWeaponObject->m_pOwnerRacer == 0)
	{
		return;
	}
	const SePtr<SeInstanceTransformNode > model(m_pWeaponObject->m_pOwnerRacer->GetEntity(::eVehicleType_Current));
	if (model.Get() != SePtr<SeGraphNode >(m_pWeaponObject->m_pAnimation->m_pRoot->GetParent()).Get())
	{
		ChangeParent(model, SePtr<SeInstanceTransformNode >(m_pWeaponObject->m_pAnimation->m_pRoot));
	}
}

int WeaponObject_Blast::UpdateLocatorMatrix()
{
	using namespace SlSimdMath;
	const int vehicle = m_pWeaponObject->m_pOwnerRacer->GetVehicleModelType();
	if (vehicle < 4)
	{
		if (vehicle == 3)
		{
			// mid transformation: from the previous vehicle's locator to the next one's
			const int from = m_pWeaponObject->m_pOwnerRacer->GetPreviousVehicle();
			const int to = m_pWeaponObject->m_pOwnerRacer->GetNextVehicle();
			CopyMatrix(m_locatorFrom, GenerateLocatorOffset(static_cast<::eVehicleTypes>(from)).AsMatrix4());
			CopyMatrix(m_locatorTo, GenerateLocatorOffset(static_cast<::eVehicleTypes>(to)).AsMatrix4());
			return 1;
		}
		CopyMatrix(m_locatorFrom, GenerateLocatorOffset(static_cast<::eVehicleTypes>(vehicle)).AsMatrix4());
		CopyMatrix(m_locatorTo, m_locatorFrom);
		return 1;
	}
	return 0;
}

// ConfigureLocators: for each of the racer's four vehicle entities its "se_locator_hotrod" node
// becomes that vehicle's locator (8 bytes each), its world transforms brought up to date
// (TraverseUpdateWorldTransforms(false)).

void WeaponObject_Blast::ConfigureLocators(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	for (int vehicle = 0; vehicle < 4; ++vehicle)
	{
		if (racer->GetEntity(static_cast<::eVehicleTypes>(vehicle)) == 0)
		{
			continue;
		}
		SePtr<SeInstanceNode >& locator = m_locators[vehicle];
		{
			const SePtr<SeGraphNode > found =
				racer->GetEntity(static_cast<::eVehicleTypes>(vehicle))->FindNodeByName("se_locator_hotrod");
			const SePtr<SeInstanceNode > copy(static_cast<SeInstanceNode*>(found.Get()));
			locator = copy;
		}
		if (locator.Get() != 0)
		{
			locator->TraverseUpdateWorldTransforms(false);
		}
	}
}

void WeaponObject_Blast::UpdateHotRodModel()
{
	const WeaponObject* const weapon = m_pWeaponObject;
	if (weapon == 0 || weapon->m_pAnimation == 0)
	{
		return;
	}
	UpdateLocatorMatrix();
	float t = m_pWeaponObject->m_pOwnerRacer->CalcTransformationPerc();
	float scale = t < 0.5f ? 1.0f - (t + t) : (t - 0.5f) + (t - 0.5f);
	const WeaponSetup_Blast* const setup = m_pSetup;
	if (setup->m_doScale == 0)
	{
		scale = 1.0f;
	}
	if (setup->m_doTranslation == 0)
	{
		const float rounded = t + 0.5f;
		t = static_cast<float>(floor(rounded));
	}
	using namespace SlSimdMath;
	SlMatrix4R matrix;
	CopyMatrix(matrix.AsMatrix4(), m_locatorTo);
	WeaponObject::CreateScaleModel(&matrix.AsMatrix4(), SlSimdFloat(scale), SlSimdFloat(scale), SlSimdFloat(scale));
	const SlVec start(&m_locatorFrom.row[3].X());
	SetW((SlVec(m_locatorTo.row[3]) - start) * SlVec::Splat(t) + start, SlVec(matrix.row[3])).Store(matrix.row[3]);
	SeInstanceTransformNode* const node = m_pWeaponObject->m_pAnimation->m_pRoot;
	if (node == 0)
	{
		return;
	}
	node->SignalDirty();
	node->m_bLocalChanged = 1;
	CopyMatrix(node->m_local, matrix.AsMatrix4());
}

void WeaponObject_Blast::Init_Blast(WeaponLaunchProperties*)
{
	if (m_pWeaponObject == 0 || m_pWeaponObject->m_pOwnerRacer == 0)
	{
		return;
	}
	m_pSetup = 0;
	m_pExplosionSystem = 0;
	m_pOverheatSystem = 0;
	m_warningBeepPlayed = 0;
	m_explosionOnLocator = 0;
	SlSimdMath::StoreIdentity(m_locatorFrom);
	SlSimdMath::StoreIdentity(m_locatorTo);
	ConfigureLocators(m_pWeaponObject->m_pOwnerRacer);
	for (unsigned int i = 0; i < kNumBoostSystems; ++i)
	{
		m_boostSystems[i] = 0;
	}
	m_stageDone[0] = 0;
	m_stageDone[1] = 0;
	m_stageDone[2] = 0;
	m_state = StateType_Boost;
	m_pickupsTaken = 0;
	SetupForSurfaceType();
	const WeaponSetup_Blast* const setup = m_pSetup;
	if (setup != 0)
	{
		m_duration = setup->m_collisionDuration == 0.0f ? setup->m_timer
			: setup->m_collisionDuration;
		m_implosionTime = setup->m_vFXDuration;
		// the explosion lasts the longest of the three times
		const float longest = m_duration > m_implosionTime ? m_duration : m_implosionTime;
		m_explosionTime = longest > setup->m_timer ? longest : setup->m_timer;
		if (setup->m_useBoost != 0)
		{
			InitState_Boost();
		}
		else
		{
			InitState_Explosion();
		}
	}
	m_pWeaponObject->PlaySound(::kPlay_Appear, AudioNodesType_Racer, 0, 1);
	m_pWeaponObject->PlaySound(::kPlay_ActiveLoop, AudioNodesType_Racer, 0, 1);
	m_boostTime = 0.0f;
}

void WeaponObject_Blast::UpdateState_Boost(float dt)
{
	Racer* const owner = m_pWeaponObject->m_pOwnerRacer;
	if (owner != 0 && m_pSetup->m_parentToOwner != 0)
	{
		m_pWeaponObject->m_position = owner->GetPhysicsBody()->m_shapeTransform.row[3];
	}
	WeaponObject* const weapon = m_pWeaponObject;
	const float elapsed = weapon->m_lifetime - weapon->m_age;
	const float left = m_pSetup->m_boostTotal - elapsed;
	if (left <= m_pSetup->m_warningBeepTime && m_warningBeepPlayed == 0)
	{
		if (weapon->m_pOwnerRacer->m_control != EControlType_AI && weapon->m_pOwnerRacer->m_control != EControlType_RemoteAI && weapon->m_pOwnerRacer->m_control != EControlType_Remote)
		{
			weapon->PlaySound(::kPlay_Extra_3, AudioNodesType_Racer, 0, 1);
		}
		m_warningBeepPlayed = 1;
		GameEffectParticleSystem* const overheat = m_pOverheatSystem;
		if (overheat != 0 && overheat->IsValid() != 0)
		{
			m_pOverheatSystem->Restart();
			m_pOverheatSystem->Start(0.0f);
		}
	}
	const int detonate = CheckDetonate();
	if (detonate != 0 || elapsed > m_pSetup->m_boostTotal)
	{
		if (left < 1.0f && left > 0.01f && owner->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(owner->m_pUser, "Cosmic Smash", 1, 0);
		}
		SendDetonateRequest(static_cast<unsigned int>(detonate));
		if (owner != 0 && owner->m_control != EControlType_AI && owner->m_control != EControlType_RemoteAI && owner->m_control != EControlType_Remote)
		{
			owner->m_weaponDebounce = 1;
		}
	}
	const GameEffectAnimation* const animation = m_pWeaponObject->m_pAnimation;
	if (animation != 0 && animation->m_current == 1)
	{
		for (int stage = 0; stage < 3; ++stage)
		{
			if (m_stageDone[stage] == 0
				&& elapsed > m_pSetup->m_boostTime[stage])
			{
				if (stage == 0)
				{
					AddBoostEffects();
				}
				BoostService* const boost = static_cast<BoostService*>(owner->m_services.GetService(ServiceHash_BOOSTSERVICE));
				if (boost != 0)
				{
					boost->ResetBoostOfType(BoostType_TntBlast);
					boost->RequestBoost(BoostType_TntBlast,
						m_pSetup->m_boostLevel[stage], left,
						m_pSetup->m_boostCameraEffect, 1.0f);
				}
				m_stageDone[stage] = 1;
			}
		}
	}
	unsigned int level = static_cast<unsigned int>(owner->GetCurrentDriftLevel());
	RacerStunt* const stunt = static_cast<RacerStunt*>(owner->m_services.GetService(ServiceHash_RACERSTUNT));
	unsigned int holding = static_cast<unsigned int>(owner->IsHoldingDrift());
	if (owner->m_driveMode != ::eDriveMode_Plane)
	{
		if (static_cast<unsigned int>(stunt->GetNumStuntsThisJump()) > level)
		{
			level = static_cast<unsigned int>(stunt->GetNumStuntsThisJump());
		}
		const int stunting = owner->GetIsPerformingStunt() != 0 && stunt->m_active != 0;
		if (holding != 0 || stunting || owner->GetCurrentNumberOfStunts() != 0)
		{
			holding = 1;
		}
	}
	m_driftParticles.Update(level, holding, static_cast<unsigned int>(owner->GetCurrentBoostLevel()), dt);
	if (m_stageDone[0] != 0)
	{
		for (unsigned int i = 0; i < kNumBoostSystems; ++i)
		{
			const WeaponSetup_Blast* const setup = m_pSetup;
			float t = (elapsed - m_boostTime) / (setup->m_boostTotal - m_boostTime);
			if (t < 0.0f)
			{
				t = 0.0f;
			}
			else if (t > 1.0f)
			{
				t = 1.0f;
			}
			GameEffectParticleSystem* const trail = m_boostSystems[i];
			if (trail != 0)
			{
				const float s = 1.0f - t;
				trail->SetScaleModifier(trail->GetSystem()->Get(),
					s * setup->m_flameScaleMin + setup->m_flameScaleMax * t, -1);
				const WeaponSetup_Blast* const setup2 = m_pSetup;
				trail->SetVelModifier(trail->GetSystem()->Get(),
					setup2->m_flameVelMin * s + setup2->m_flameVelMax * t, -1);
				const WeaponSetup_Blast* const setup3 = m_pSetup;
				trail->SetSpawnModifier(trail->GetSystem()->Get(),
					setup3->m_flameSpawnMin * s + setup3->m_flameSpawnMax * t, -1);
				const WeaponSetup_Blast* const setup4 = m_pSetup;
				const float* const from = &setup4->m_flameRMin;
				const float* const to = &setup4->m_flameRMax;
				trail->SetColourModifier(trail->GetSystem()->Get(),
					t * to[0] + from[0] * s, from[1] * s + to[1] * t, from[2] * s + to[2] * t,
					t * to[3] + from[3] * s, -1);
			}
		}
	}
	UpdateHotRodModel();
}

// Boost and explosion have their own updates; afterwards the weapon just rides with the owner.
void WeaponObject_Blast::Update(float dt)
{
	CheckForParentChange();
	switch (m_state)
	{
	case StateType_Boost:
		UpdateState_Boost(dt);
		break;
	case StateType_Explosion:
		UpdateState_Explosion(dt);
		break;
	case StateType_Implosion:
		m_pWeaponObject->m_position = m_pWeaponObject->m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform.row[3];
		UpdatePFX(m_pSetup->m_animOffset, dt);
		break;
	}
}
