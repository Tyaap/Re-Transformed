#include "GameCamera.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "GameEffectsManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "CameraApprovalViewerSubject.h"
#include "Libraries/Race/Source/WeaponEffectSetup.h"
#include "WeaponEffect_Base.h"
#include "SlMaths/Common/SlSimd.h"
#include "RaceHandler.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/World.h"
#include "SlowdownSeverity.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "SlMaths/Common/SlVector4.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/GenHashTable_AnimationHashes.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "WeaponObject.h"
#include "GameEffectParticleSystem.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/WeaponEffect_1stPlaceAttack.h"
#include "WeaponEffect_Blast.h"
#include "WeaponEffect_Explosion.h"
#include "Libraries/Race/Source/WeaponEffect_HomingMissile.h"
#include "Libraries/Race/Source/WeaponEffect_IceCannon.h"
#include "Libraries/Race/Source/WeaponEffect_Squash.h"
#include "Libraries/Race/Source/WeaponEffect_SlowdownShunt.h"
#include "Libraries/Race/Source/WeaponEffect_SpinOut.h"
#include "Libraries/Race/Source/WeaponEffect_Stun.h"
#include "Libraries/Race/Source/WeaponEffect_UFO.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>
#include <new>

WeaponEffectSetup WeaponEffect_Base::m_setup; // 0x00C550C0
int g_WeaponEffect_Base_m_setupLoaded;  // 0x00C55078

void WeaponEffect_Base::InitialiseService()
{
	// the setup shared by all effects is loaded once
	if (g_WeaponEffect_Base_m_setupLoaded == 0)
	{
		m_setup.Serialise();
	}
	g_WeaponEffect_Base_m_setupLoaded = 1;
	InitialiseSetupParams(&WeaponEffect_Base::m_setup);
}

void WeaponEffect_Base::TriggerLocalHitEffect(GenHashTable_GameEffectHashes effect, GenHashTable_GameEffectHashes planeEffect)
{
	SeInstanceNode* node = m_pRacer->GetVehicleBodyLocator(eVehicleType_Current);
	if (node == 0)
	{
		node = m_pRacer->GetAttachNode(eVehicleType_Current);
		if (node == 0)
		{
			return;
		}
	}

	GameEffect* const instance = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(m_pRacer->m_driveMode == eDriveMode_Plane ? planeEffect : effect);
	if (instance != 0)
	{
		instance->Reparent(node);
		instance->Restart();
		instance->Start(0);
		instance->SetDuration(2.0f);
	}
}

unsigned int WeaponEffect_Base::StatusActive()
{
	return m_pRacer->m_statusController.m_activeStatusMask & m_statusMask;
}

// An effect that wants to be on is switched on once (the flag set, then EffectEnabled); one that is ready to go off
// and is on has its status effect service taken off the racer (the service of the status) and is reset, and is then
// off.
void WeaponEffect_Base::CheckForEnable()
{
	if (StatusActive() != 0)
	{
		if (m_effectEnabled == 0)
		{
			m_effectEnabled = 1;
			EffectEnabled();
		}
		return;
	}
	if (ReadyToDisable() == 0)
	{
		return;
	}
	if (m_effectEnabled != 0)
	{
		const int service = WeaponObject::GetWeaponEffectHash(static_cast<status_type>(m_statusMask));
		m_pRacer->m_services.DeactivateService(static_cast<unsigned int>(service));
		Reset();
	}
	m_effectEnabled = 0;
}

void WeaponEffect_Base::GetCollisionInfo(unsigned int* infoA, unsigned int* infoB)
{
	if (infoA != 0 && infoB != 0 && static_cast<char>(m_effectEnabled) != 0)
	{
		*infoA = m_hitInfoA;
		*infoB = m_hitInfoB;
	}
}

WeaponEffectSetupParams* WeaponEffect_Base::GetVehicleSetup()
{
	const Racer* const racer = m_pRacer;
	DriveModeWeaponEffectSetupParams* const setup = m_pSetup;
	if (racer != 0 && setup != 0)
	{
		switch (racer->m_driveMode)
		{
		case eDriveMode_Car:
			return &setup->m_car;
		case eDriveMode_Plane:
			return &setup->m_plane;
		case eDriveMode_Boat:
			return &setup->m_boat;
		}
	}
	return 0;
}

void WeaponEffect_Base::ApplyStatus(unsigned int status)
{
	Racer* const racer = m_pRacer;
	const WeaponEffectSetupParams* const block = GetVehicleSetup();
	racer->m_statusController.SetStatus(static_cast<status_type>(status),
		block->m_playerDurationModifier * block->m_totalDuration);
}

void WeaponEffect_Base::StartParticleSystem(char* system, float life, float stopSpawnTime)
{
	if (m_pRacer == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4 origin = SlSimdMath::SlVec(g_SlVector4_Zero);
	GameEffectParticleSystem* const effect = new (16) GameEffectParticleSystem();
	SeInstanceNode* const node = m_pRacer->GetAttachNode(eVehicleType_Current);
	if (node == 0)
	{
		return;
	}
	effect->OnInstance(node, system, 0, 1);
	effect->SetParticleSystemWorldTransform(origin, 0);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
	if (life >= 0.0f)
	{
		effect->m_timeLeft = life;
		effect->m_spawnTimeEnd = life;
	}
	if (stopSpawnTime >= 0.0f)
	{
		effect->SetStopSpawnTime(stopSpawnTime);
	}
	effect->m_pRacer = m_pRacer;
	effect->m_parentMode = 2;
	effect->Start(0.0f);
}

void WeaponEffect_Base::InitialiseSetupParams(WeaponEffectSetup* setup)
{
	if (m_pSetup == 0)
	{
		m_pSetup = &setup->m_effects[0];
	}
}

// the status particle effect stopped
void WeaponEffect_Base::CancelEffects()
{
	StopStatusParticleEffect();
}

void WeaponEffect_Base::StartStatusParticleEffect(GenHashTable_GameEffectHashes effect)
{
	if (effect == GameEffectHash_None)
	{
		return;
	}
	GameEffect* const instance = RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(effect);
	m_pStatusEffect = instance;
	if (instance != 0 && m_pRacer != 0)
	{
		m_pStatusEffect->Reparent(m_pRacer->GetAttachNode(eVehicleType_Current));
		m_pStatusEffect->Restart();
		m_pStatusEffect->Start(0);
		m_pStatusEffect->SetDuration(-1.0f);
	}
}

void WeaponEffect_Base::StopStatusParticleEffect()
{
	if (m_pStatusEffect != 0)
	{
		m_pStatusEffect->Stop();
		m_pStatusEffect->Reparent(0);
		m_pStatusEffect = 0;
	}
}

WeaponEffect_Base::WeaponEffect_Base(GenHashTable_GameEffectHashes effect)
{
	m_pSetup = 0;
	m_unknown18 = 0;
	m_effectEnabled = 0;
	m_pRacer = 0;
	m_hitPending = 0;
	m_origin = g_SlVector4_Zero;
	m_hitPoint = g_SlVector4_Zero;
	m_direction = g_SlVector4_Zero;
	m_unknown60 = g_SlVector4_Zero;
	m_unknown70 = 0.0f;
	m_hitInfoA = 0;
	m_statusMask = 0;
	m_unknown80 = 0;
	m_playHitAnim = 0;
	m_level = 0;
	m_hitInfoB = 0;
	m_pStatusEffect = 0;
	m_originator = SlowdownOriginator_None;
	m_effectHash = static_cast<unsigned int>(effect);
	m_stepped = 0;
	m_statusParticles = GameEffectHash_None;
	m_severity = -1;
}

void WeaponEffect_Base::UpdateService(float deltaTime)
{
	if (m_stepped != 0)
	{
		// the physics steps since the last update ran it (StepService)
		m_stepped = 0;
		return;
	}
	if (m_pRacer != 0)
	{
		++SeTickRate::g_statServiceTicks[SeTickRate::kStepService_WeaponEffects];
		CheckForEnable();
		UpdateEffect(deltaTime);
	}
}

void WeaponEffect_Base::StepService(float dt)
{
	if (m_pRacer != 0)
	{
		m_stepped = 1;
		++SeTickRate::g_statServiceSteps[SeTickRate::kStepService_WeaponEffects];
		CheckForEnable();
		UpdateEffect(dt);
	}
}

void WeaponEffect_Base::TriggerSlowdown()
{
	const Racer* const racer = m_pRacer;
	const int control = racer->m_control;
	unsigned int halved = 0;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		const int attacker = racer->m_pRacerStats->m_fruitItem;
		if (attacker != -1)
		{
			halved = GetSlowdownHalved(attacker);
		}
	}

	SlowdownSeverity severity;
	severity.m_value = static_cast<unsigned int>(m_severity);
	m_pRacer->StartRacerSlowDown(severity, halved, m_originator);

	// rumble and camera kick by severity
	float kick;
	switch (m_severity)
	{
	case SlowdownSeverity::kSeverity_Medium:
		m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_2, 0);
		kick = 0.4f;
		break;
	case SlowdownSeverity::kSeverity_Heavy:
		m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_3, 0);
		kick = 0.6f;
		break;
	default:
		m_pRacer->PostRumbleEvent(kPlay_Rumble_Level_1, 0);
		kick = 0.2f;
		break;
	}

	// the current camera's shake takes a share of the body's velocity
	const GameCamera* const camera = m_pRacer->m_pGameCamera;
	SlCameraSubject* const shake = camera->m_pCameras[camera->m_type]->m_pSubject;
	shake->m_shake = m_pRacer->GetPhysicsBody()->m_velocity.m_linear;
	(SlSimdMath::SlVec::Splat(kick) * SlSimdMath::SlVec(shake->m_shake)).Store(shake->m_shake);
}

int WeaponEffect_Base::GetCollisionDir(const SlSimdMath::SlVector4& delta)
{
	using namespace SlSimdMath;
	if (m_pRacer == 0)
	{
		return 0;
	}
	const SlBody* body = m_pRacer->GetPhysicsBody();
	const SlVec direction = Normalise3(SlVec(delta));
	const SlVec ahead = SplatX(Dot4(SlVec(body->m_shapeTransform.row[2]), direction));
	if (AllLess(SlVec::Splat(0.7f), ahead))
	{
		return 4;
	}
	if (AllLess(ahead, SlVec::Splat(-0.7f)))
	{
		return 8;
	}
	body = m_pRacer->GetPhysicsBody();
	const SlVec side = SplatX(Dot4(SlVec(body->m_shapeTransform.row[0]), direction));
	if (AllLess(SlVec::Splat(0.7f), side))
	{
		return 1;
	}
	return AllLess(side, SlVec::Splat(-0.7f)) ? 2 : 0;
}

// takes the shared setup's exposed variables down once it is loaded, and marks the setup unloaded
WeaponEffect_Base::~WeaponEffect_Base()
{
	if (g_WeaponEffect_Base_m_setupLoaded != 0)
	{
		WeaponEffect_Base::m_setup.DestroyExposedVars();
	}
	g_WeaponEffect_Base_m_setupLoaded = 0;
}

// The hit's kick: up, and away from where it came from. It is asked for once, when the effect starts, and is a change of
// speed: kKickSeconds of the setup's accelerations, given in one tick (not in the original, whose update was that long).
void WeaponEffect_Base::ApplyPhysicsForce()
{
	using namespace SlSimdMath;
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}
	const WeaponEffectSetupParams* const block = GetVehicleSetup();
	const float kKickSeconds = 1.0f / 60.0f;
	const float kick = kKickSeconds / SeTickRate::Dt();
	SlVector4 lift = SlVec(0.0f, block->m_accnUp * kick, 0.0f, 0.0f);
	lift = SlVec::Splat(racer->GetPhysicsBody()->m_mass) * SlVec(lift);
	m_pRacer->GetPhysicsBody()->AddWorldForce(lift, m_hitPoint);
	const SlVec d = SlVec(m_pRacer->GetPhysPosition()) - m_origin;
	SlVector4 push = SplatX(InvLength(Dot3(d, d))) * d;
	push = SlVec::Splat(block->m_accnAway * kick) * SlVec(push);
	push = SlVec::Splat(m_pRacer->GetPhysicsBody()->m_mass) * SlVec(push);
	SlVector4 at = m_pRacer->GetPhysicsBody()->m_shapeTransform.row[2];
	at = SlVec::Splat(block->m_accnAwayComOffsetZ) * SlVec(at);
	m_pRacer->GetPhysicsBody()->AddWorldForce(push, at);
}

// a status the racer does not have yet starts when there is a setup for its vehicle;
// once the racer has it, the slowdown is triggered
void WeaponEffect_Base::SetStatusEffect(status_type status)
{
	if (m_pRacer == 0)
	{
		return;
	}
	if ((m_pRacer->m_statusController.m_activeStatusMask & status) == 0 && GetVehicleSetup() != 0)
	{
		ApplyStatus(status);
	}
	if ((m_pRacer->m_statusController.m_activeStatusMask & status) != 0)
	{
		TriggerSlowdown();
	}
}

// When a racer transforms the weapon effects on it end.

namespace
{
	// the racer's effect of a class cancelled, when it has one
	template <class T>
	void CancelRacerWeaponEffect(Racer& racer, GenHashTable_ServiceHashes hash)
	{
		T* const effect = static_cast<T*>(racer.m_services.GetService(hash));
		if (effect != 0)
		{
			effect->CancelEffects();
		}
	}
}

void WeaponEffectHelpers::CancelRacerWeaponEffects(Racer& racer)
{
	CancelRacerWeaponEffect<WeaponEffect_SpinOut>(racer, ServiceHash_EFFECT_SPINOUT);
	CancelRacerWeaponEffect<WeaponEffect_1stPlaceAttack>(racer, ServiceHash_EFFECT_1STPLACEATTACK);
	CancelRacerWeaponEffect<WeaponEffect_Stun>(racer, ServiceHash_EFFECT_STUN);
	CancelRacerWeaponEffect<WeaponEffect_Explosion>(racer, ServiceHash_EFFECT_EXPLOSION);
	CancelRacerWeaponEffect<WeaponEffect_HomingMissile>(racer, ServiceHash_EFFECT_HOMINGMISSILE);
	CancelRacerWeaponEffect<WeaponEffect_IceCannon>(racer, ServiceHash_EFFECT_ICECANNON);
	// WeaponEffect_AirMachineGun and WeaponEffect_ChargeLaser have no class of their own, so their base class stands for them.
	CancelRacerWeaponEffect<WeaponEffect_Base>(racer, ServiceHash_EFFECT_AIRMACHINEGUN);
	CancelRacerWeaponEffect<WeaponEffect_Blast>(racer, ServiceHash_EFFECT_BLAST);
	CancelRacerWeaponEffect<WeaponEffect_Base>(racer, ServiceHash_EFFECT_CHARGELASER);
	CancelRacerWeaponEffect<WeaponEffect_Squash>(racer, ServiceHash_EFFECT_SQUASH);
	CancelRacerWeaponEffect<WeaponEffect_SlowdownShunt>(racer, ServiceHash_EFFECT_SLOWDOWNSHUNT);
	CancelRacerWeaponEffect<WeaponEffect_UFO>(racer, ServiceHash_EFFECT_UFO);
}

void WeaponEffect_Base::UpdateEffect(float)
{
}

int WeaponEffect_Base::GetCollisionMag(const SlSimdMath::SlVector4&)
{
	return 1;
}

void WeaponEffect_Base::EffectEnabled()
{
	using namespace SlSimdMath;
	if (m_pRacer == 0)  // not in the original: the test (made only further down)
	{
		return;
	}
	const SlVector4 delta = SlVec(m_origin) - SlVec(m_pRacer->GetPhysPosition());
	m_hitInfoA = static_cast<unsigned int>(GetCollisionDir(delta));
	m_hitInfoB = static_cast<unsigned int>(GetCollisionMag(delta));
	const WeaponEffectSetupParams* setup = 0;
	if (m_pRacer != 0 && m_pSetup != 0)
	{
		switch (m_pRacer->m_driveMode)
		{
		case eDriveMode_Car:
			setup = &m_pSetup->m_car;
			break;
		case eDriveMode_Plane:
			setup = &m_pSetup->m_plane;
			break;
		case eDriveMode_Boat:
			setup = &m_pSetup->m_boat;
			break;
		}
	}
	if (setup != 0 && setup->m_applyPhysicsForce != 0)
	{
		ApplyPhysicsForce();
	}
	m_pRacer->m_hitState = Racer::kHitState_Weapon;
	const GenHashTable_AnimationHashes reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_WeaponHitMe);
	m_pRacer->RequestRacerReaction(reaction, 0.0f, 1);
	if (!RaceHandler::GetIsFinished(m_pRacer->m_index))
	{
		RaceHandler::m_pWorld->m_pAudioManager->AddCharacterVoiceEvent(m_pRacer, 70, 450, 128, 2000);
	}
	if (m_statusParticles == GameEffectHash_None)
	{
		StartStatusParticleEffect(static_cast<GenHashTable_GameEffectHashes>(m_effectHash));
		return;
	}
	StartStatusParticleEffect(static_cast<GenHashTable_GameEffectHashes>(m_statusParticles));
	m_statusParticles = GameEffectHash_None;
}
