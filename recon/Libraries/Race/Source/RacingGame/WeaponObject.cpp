#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "Libraries/Race/Source/RaceEventHashes.h"

#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerAnimation.h"
#include "Libraries/Race/Source/RacerCompressedPosition.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeRender/Common/SeEntity.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "WeaponEffect_Blast.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "Libraries/Race/Source/WeaponObjectCollision.h"
#include "WeaponObject_Mine.h"
#include "WeaponObject_RCHomingMissile.h"
#include "WeaponObject_Rocket.h"
#include "WeaponObject_Shield.h"
#include "Libraries/Race/Source/WeaponObject_UFO.h"
#include "Libraries/Race/Source/WeaponSetup_Explosion.h"
#include "Libraries/Race/Source/WeaponSetup_Mine.h"
#include "WeaponTargetAquisition.h"
#include "ATG/SumoEngine/Sdk/SeAudio_Wwise/Common/Wwise_ControlEvent.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"

#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "WeaponType.h"
#include <string.h>
#include "GameStringHashes.h"
#include "RaceHandler.h"
#include "Race_GameTypeBase.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"
#include "SeSceneGraph/Common/SeDefinitionNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/World.h"
#include "SlowdownSeverity.h"
#include "AllStarCoinManager.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "eMixType.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimdFloat.h"
#include "SlCore/Common/SlStringT.h"
#include "Track.h"
#include "Libraries/Race/Source/WeaponFx.h"   // this file's copies: Context_OnExplosionStatus
#include "Libraries/Race/Source/WeaponSetupManager.h"
#include "WeaponHelpers.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include <math.h>
#include "WeaponObject_MachineGun.h"
#include "WeaponObject_Blast.h"
#include "Libraries/Race/Source/WeaponObject_Boost.h"
#include "WeaponObject_1stPlaceAttack.h"
#include "Libraries/Race/Source/WeaponObject_Explosion.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "Libraries/Race/Source/RacingGame/WeaponSinMovement.h"
#include "WeaponLaunchProperties.h"

#include "Libraries/Race/Source/WeaponHitSetup.h"
#include "Libraries/Race/Source/WeaponSetup_AllStar.h"
#include "Libraries/Race/Source/WeaponObjectSetup.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "GenericWeaponEffect.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "Libraries/Race/Source/NetCollisionManager.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"

#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Message.h"
#include "Libraries/Race/Source/RaceDirector.h"
#include <new>
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "ATG/SumoEngine/Sdk/SeRender/Common/SeEntityManager.h"
#include "Libraries/Race/Source/WeaponObject_AllStarRocket.h"
#include "Libraries/Race/Source/WeaponObject_AllStarMine.h"
#include "Libraries/Race/Source/WeaponObject_AllStarBlast.h"
#include "Libraries/Race/Source/WeaponObject_Pursuit.h"
#include "WeaponObject_Firework.h"
#include "Libraries/Race/Source/GameManager.h"
#include "Libraries/Race/Source/WeaponEffect_IceCannon.h"
#include "WeaponEffect_Explosion.h"
#include "RacerLives.h"
#include "Libraries/Race/Source/DriftBoostService.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/RacingGame/GenHashTable_GameEffectHashes.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include <float.h>
#include "Libraries/Race/Source/WeaponFx_functions.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "Libraries/Race/Source/RacingGame/WeaponFxClasses.h"

namespace SMS { class MsgParam; }

// Collisions: the collision helper does the phantom check; a racer that is hit is kept
// once in the hit list (at most ten) while every hit is counted. Racers with the flags
// 0x2000000 or 0x1000000 cannot be hit; rockets and the RC vehicle (type 0x24) decide
// for themselves. The racing line tracker follows the racing line of the racer (or of
// the owner) it is given.
namespace
{
	const unsigned int kNumSceneNodes = 3;

	// the model's identity rows
	__declspec(align(16)) const float kModelIdentity[4][4] = {
		{ 1.0f, 0.0f, 0.0f, 0.0f },{ 0.0f, 1.0f, 0.0f, 0.0f },{ 0.0f, 0.0f, 1.0f, 0.0f },{ 0.0f, 0.0f, 0.0f, 1.0f } };

	const unsigned int kCollisionMask = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Racer | CollisionTypes_Weapon | CollisionTypes_Trigger;

	const unsigned int kTrigger_KillWeaponAlt = 0x40A075DE;
	const unsigned int kBodySize = 0x2F0;
}

unsigned int g_SeEntityBombModelHash = FnvHashString("assets/default/weapons/scenes/weapons.mb:em_entity_weapons|se_entity_bomb.model");                                     // 0x00BCF794
unsigned int g_WeaponObject_RocketModelHash = FnvHashString("assets/default/weapons/scenes/weapons.mb:em_entity_weapons|se_entity_homing_projectile.model");                                 // 0x00BCF798
unsigned int g_SeEntityRcBombModelHash = FnvHashString("assets/default/weapons/scenes/rc_bomb_entity.mb:se_entity_rc_bomb.model");                                   // 0x00BCF79C
unsigned int g_WeaponObject_MineModelHash = FnvHashString("assets/default/weapons/scenes/firework_entity.mb:se_entity_root_firework.model");                           // 0x00BCF7A0

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

// WeaponLaunchProperties(): an empty launch (type -1, no owner or target, position and the second position NaN, firing along +Z
// with +Y up, one launch, the launcher slot 0, flags 1, source type -1). The generated class has no members (and so no size):
// the 0xA8 bytes are written by offset, and Explode builds one in an aligned buffer of that size.
WeaponLaunchProperties::WeaponLaunchProperties()
{
	m_type = static_cast<WeaponType>(-1);
	m_pRacer = 0;
	m_pTarget = 0;
	ms_DefaultPosition.Store(m_position);
	m_vectorA = g_SlVector4_Zero;
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(m_direction);
	m_fireDelay = 0.0f;
	m_direction2 = g_SlVector4_YAxis;
	m_surface = WeaponSurfaceTypes_Land;
	m_launcher = 1;
	m_alternate = 0;
	m_flags = 1;
	m_targetIndex = -1;
	m_vectorB = g_SlVector4_Zero;
	ms_DefaultPosition.Store(m_targetPosition);
	m_pOther = 0;
	m_variant = -1;
	m_shots = 1;
	m_launchGroup = 0;
	m_ignoreMask = 0;
}

// the blast's parameters and setup
inline void WeaponEffect_Blast::SetBlastParameters(const BlastParameters& parameters, WeaponSetup_Blast* setup)
{
	m_parameters = parameters;
	m_pBlastSetup = setup;
}

unsigned int WeaponObject::GetMaxWeaponObjectSize()
{
	const unsigned int sizes[16] = { 0x760, 0x18, 0x590, 0xA0, 0x1E0, 0x360, 0x380, 0x300, 0x1D0, 0x380, 0x8C0, 0x690, 0xA90, 0x1C, 0x690, 0 };
	unsigned int largest = 0;
	for (int i = 0; sizes[i] != 0; ++i)
	{
		if (sizes[i] > largest)
		{
			largest = sizes[i];
		}
	}
	return largest;
}

void WeaponObject::PlaySound(int kind, AudioNodesType onRacer, unsigned int once, unsigned int flags)
{
	GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
	if (onRacer == AudioNodesType_Weapon && m_pAudio != 0)
	{
		const int event = audio->GetEventId(kind, m_type, m_pOwnerRacer->m_pRacerInfo->m_hash);
		if (once == 0 || m_pAudio->IsPlaying(event) == 0)
		{
			m_pAudio->PlayEvent(event, 1);
			if (audio->m_debugEventsOn != 0)
			{
				const Wwise_ControlEvent* const control = m_pAudio->GetEvent(event);
				if (control != 0)
				{
					audio->DebugAddEvent(control->m_name);
				}
			}
		}
		RaceHandler::m_pWorld->m_pAudioManager->RemoveSoundFromDistanceMixer(m_pAudio);
		if (kind == ::kPlay_PerformAction)
		{
			if (m_type != ::kWPN_BOOST)
			{
				RaceHandler::m_pWorld->m_pAudioManager->AddSoundToDistanceMixer(m_pAudio, 0, ::kMix_Explosions);
			}
		}
		else
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddSoundToDistanceMixer(m_pAudio, 0, ::kMix_WeaponFlight);
		}
	}
	if (m_pOwnerRacer != 0 && onRacer == AudioNodesType_Racer)
	{
		audio->PlaySoundOnRacer(kind, m_type, m_pOwnerRacer, once, flags);
	}
}

// SlowdownSeverity is only forward declared in Types.h; it is passed as one 32-bit value.

int WeaponObject::ExtendTime(unsigned int type)
{
	const int myType = m_type;
	if (myType == ::kWPN_AIR_MACHINEGUN)
	{
		return 1;
	}
	if (myType != ::kWPN_SHIELD && myType != ::kWPN_SUPER_GLOVE)
	{
		return 0;
	}
	return m_pShield->ExtendTime(type);
}

namespace
{
	// a weapon hit's coins dropped by the racer
	// kept: a function of the original's anonymous namespace
	void DropCoins(Racer& racer, unsigned int count, WeaponType, Racer*)
	{
		if (count == 0)
		{
			return;
		}
		RaceHandler::m_pWorld->m_pWeaponManager->m_allStarCoins.DropCoins(racer, count);
	}

	// a status effect's particles from the racer's effects context, when it has one
	// kept: a function of the original's anonymous namespace
	void OverrideStatusEffectParticles(::WeaponEffect_Base* effect, Racer* racer)
	{
		if (effect == 0 || racer == 0)
		{
			return;
		}
		const unsigned int hash = WeaponFx::GetFirstAssetHashInContext(*racer, WeaponFx::FxDefinitionType_AllStar, WeaponFx::Context_OnExplosionStatus);
		if (hash != 0)
		{
			effect->m_statusParticles = hash;
		}
	}
}

int WeaponObject::HasCollidedWithRacerBefore(Racer* racer)
{
	if (racer != 0)
	{
		for (int i = 0; i < m_numHitRacers; ++i)
		{
			if (m_pHitRacers[i] == racer)
			{
				return 1;
			}
		}
	}
	return 0;
}

void WeaponObject::RegisterCollidedRacer(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	const int count = m_numHitRacers;
	int found = 0;
	for (int i = 0; i < count; ++i)
	{
		if (m_pHitRacers[i] == racer)
		{
			found = 1;
		}
	}
	if (found == 0 && count <RaceHandler::kMaxRacers)
	{
		m_pHitRacers[count] = racer;
		++m_numHitRacers;
	}
	++m_numHits;
}

void WeaponObject::OnWorldUpdate(float dt)
{
	const int type = m_type;
	if (type == ::kWPN_AIR_MACHINEGUN)
	{
		m_pMachineGun->OnWorldUpdate(dt);
	}
	else if (type == ::kWPN_SHIELD || type == ::kWPN_SUPER_GLOVE)
	{
		m_pShield->OnWorldUpdate(dt);
	}
}

// OnDestroy / Destroy: the type's behaviour object is destroyed, the nav object info reset (type -1), the collision phantom taken out
// of the network collision manager (unless the weapon is local only) and the generic effect destroyed; then the collision listener
// is deleted, the body told, the weapon removed from the world, its scene nodes taken out of the graph and released, the behaviour
// object destructed in place and the type set to -1.

void WeaponObject::Destroy(unsigned int flags)
{
	switch (m_type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER: case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT:
		m_pRocket->Destroy();
		break;
	case KWPN_1ST_PLACE_ATTACK:
		m_pFirstPlace->Destroy(flags);
		break;
	case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
		m_pMine->Destroy_Mine(static_cast<int>(flags));
		break;
	case ::kWPN_SHIELD: case ::kWPN_SUPER_GLOVE:
		m_pShield->Destroy();
		break;
	case ::kWPN_BLAST: case ::kWPN_BLAST_ALLSTAR:
		m_pBlast->Destroy();
		break;
	case ::kWPN_AIR_MACHINEGUN:
		m_pMachineGun->Destroy();
		break;
	case ::kWPN_WARP:
		m_pUFO->Destroy();
		break;
	case ::kWPN_BOOST:
		m_pBoost->Destroy();
		break;
	case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET: case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		m_pExplosion->Destroy();
		break;
	case KWPN_RC_HOMING_MISSILE:
		m_pRCVehicle->Destroy();
		break;
	default:
		break;
	}
	m_tracker.m_navObjectInfo.Setup(::eNavObjectType_None, 0.0f, 0.0f, 0.0f, 0x102, 0.0f);
	const int type = m_type;
	if (-1 < type && type < 0x2F && RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0 && WeaponManager::IsTypeContinualFiring(type) == 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.RemoveCollidablePhantom(NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON,
			&m_collision, s_WeaponTypeNames[m_type]);
	}
	m_effect.Destroy();
}

void WeaponObject::Detonate(Racer* victim)
{
	switch (m_type)
	{
	case ::kWPN_ROCKET:
	case ::kWPN_ROCKET_ALT:
	case ::kWPN_ARENA_ROCKET:
	case ::kWPN_TORPEDO:
	case ::kWPN_TORPEDO_ALT:
	case ::kWPN_ARENA_TORPEDO:
	case ::kWPN_AIR_HOMINGBOLT:
	case ::kWPN_NON_HOMING_ROCKET:
	case ::kWPN_NON_HOMING_ROCKET_ALT:
	case ::kWPN_ARENA_NON_HOMING_ROCKET:
	case ::kWPN_WATER_ICE_CANNON:
	case ::kWPN_WATER_ICE_CANNON_ALT:
	case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER:
	case ::kWPN_ROCKET_ALLSTAR:
	case ::kWPN_FLIPPY:
	case ::kWPN_FLIPPY_ALT:
	case ::kWPN_AIR_ICE_CANNON_ALT:
		m_pRocket->Detonate(victim);
		break;
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
		m_pRocket->Detonate1stPlace();
		break;
	case ::kWPN_MINE:
	case ::kWPN_MINE_ALLSTAR:
	case ::kWPN_FIREWORK:
	case ::kWPN_PURSUIT:
		m_pMine->Detonate_Mine(victim);
		break;
	case KWPN_RC_HOMING_MISSILE:
		m_pRCVehicle->Detonate_RCHomingMissile(victim);
		break;
	default:
		break;
	}
}

void WeaponObject::CheckCollision(unsigned int flags, const SlSimdMath::SlVector4& position, const SlSimdMath::SlMatrix4* matrix)
{
	m_collision.DoPhantomCheck(flags, position, matrix);
}

// 0x006C2740
void Local_RotateMatrixZ(const SlSimdMath::SlMatrix4& matrix, float angle, SlSimdMath::SlMatrix4& result)
{
	using namespace SlSimdMath;
	const float c = cosf(angle);
	const float s = sinf(angle);
	const SlMat rotation(SlVec(c, s, 0.0f, 0.0f), SlVec(-s, c, 0.0f, 0.0f), SlVec(cZAxis), SlVec(cWAxis));
	Multiply(matrix, rotation).Store(result);
}

void WeaponObject::CreateScaleModel(SlSimdMath::SlMatrix4* matrix, const SlSimdMath::SlSimdFloat& x, const SlSimdMath::SlSimdFloat& y, const SlSimdMath::SlSimdFloat& z)
{
	using namespace SlSimdMath;
	const SlVec sx(x);
	const SlVec sy(y);
	const SlVec sz(z);
	const SlVec translation(matrix->row[3]);
	MultiplyN(SlMatN(SplatX(sx) * SlVec(g_SlVector4_XAxis), SplatX(sy) * SlVec(g_SlVector4_YAxis), SplatX(sz) * SlVec(g_SlVector4_ZAxis), SlVec(g_SlVector4_Origin)), *matrix).Store(*matrix);
	translation.Store(matrix->row[3]);
}
int WeaponObject::IsTypeRocket(int type)
{
	if (type != ::kWPN_ROCKET && type != ::kWPN_ROCKET_ALT && type != ::kWPN_ARENA_ROCKET &&
		type != ::kWPN_AIR_HOMINGBOLT && type != ::kWPN_TORPEDO && type != ::kWPN_TORPEDO_ALT &&
		type != ::kWPN_ARENA_TORPEDO && type != ::kWPN_ROCKET_ALLSTAR &&
		type != ::kWPN_FLIPPY && type != ::kWPN_FLIPPY_ALT)
	{
		return 0;
	}
	return 1;
}
int WeaponObject::IsTypeMine(int type)
{
	if (type != ::kWPN_MINE && type != ::kWPN_MINE_ALLSTAR && type != ::kWPN_FIREWORK && type != ::kWPN_PURSUIT)
	{
		return 0;
	}
	return 1;
}

int WeaponObject::IsTypeNonHomingRocket(int type)
{
	if (type != ::kWPN_NON_HOMING_ROCKET && type != ::kWPN_NON_HOMING_ROCKET_ALT && type != ::kWPN_WATER_ICE_CANNON &&
		type != ::kWPN_WATER_ICE_CANNON_ALT && type != ::kWPN_AIR_ICE_CANNON && type != ::kWPN_AIR_ICE_CANNON_ALT &&
		type != ::kWPN_ARENA_NON_HOMING_ROCKET)
	{
		return 0;
	}
	return 1;
}

int WeaponObject::IsTypeBlast(int type)
{
	if (type != ::kWPN_BLAST && type != ::kWPN_BLAST_ALLSTAR)
	{
		return 0;
	}
	return 1;
}

// the weapon's racing line tracker placed at a point; the tracker as the location when it is on a line
int WeaponObject::GetSurfacePointInfo(const SlSimdMath::SlVector4& point, NavRacingLineLocation** location)
{
	m_tracker.UpdatePosition(point, 0);
	if (m_tracker.m_location.m_pLine != 0)
	{
		*location = &m_tracker.m_location;
		return 1;
	}
	return 0;
}

int WeaponObject::GetWeaponEffectHash(::status_type status)
{
	// the weapon effect class used for a status (hashes of the effect names)
	switch (status)
	{
	case ::status_1stPlaceAttack:
		return ServiceHash_EFFECT_1STPLACEATTACK;
	case ::status_WavePush:
		return ServiceHash_EFFECT_WAVEPUSH;
	case ::status_SpinOut:
		return ServiceHash_EFFECT_SPINOUT;
	case ::status_IceCannon:
		return ServiceHash_EFFECT_ICECANNON;
	case ::status_Stun:
		return ServiceHash_EFFECT_STUN;
	case ::status_Explosion:
		return ServiceHash_EFFECT_EXPLOSION;
	case ::status_HomingMissile:
		return ServiceHash_EFFECT_HOMINGMISSILE;
	case ::status_UFO:
		return ServiceHash_EFFECT_UFO;
	case ::status_Blast:
		return ServiceHash_EFFECT_BLAST;
	case ::status_ChargeLaser:
		return ServiceHash_EFFECT_CHARGELASER;
	case ::status_Warp:
		return ServiceHash_EFFECT_WARP;
	case ::status_Flippy:
		return ServiceHash_EFFECT_FLIPPY;
	case ::status_Squash:
		return ServiceHash_EFFECT_SQUASH;
	case ::status_SlowdownShunt:
		return ServiceHash_EFFECT_SLOWDOWNSHUNT;
	default:
		return 0;
	}
}

// the racer's service for the weapon effect
::WeaponEffect_Base* WeaponObject::GetWeaponEffectPtr(Racer* racer, ::status_type effect)
{
	if (racer == 0)
	{
		return 0;
	}
	return static_cast<::WeaponEffect_Base*>(racer->m_services.GetService(static_cast<unsigned int>(GetWeaponEffectHash(effect))));
}

int WeaponObject::CheckRacingLineChange(Siff::NavData::NavRacingLine* line, unsigned int param)
{
	NavRacingLineTracker* const tracker = &m_tracker;
	if (line != 0 && tracker != 0 && tracker->m_location.m_pLine != line)
	{
		tracker->SetFixedRacingLine(line, param, 0);
		return 1;
	}
	return 0;
}

void WeaponObject::GetWeaponHitResult(WeaponType type, WeaponHitLevel level, Racer* racer, SlowdownSeverity& severity, unsigned int& coins)
{
	const int kind = static_cast<int>(type);
	if (kind == ::kWPN_EXPLOSION_ALL_STAR_MINE || kind == ::kWPN_EXPLOSION_ALL_STAR_ROCKET)
	{
		static_cast<const WeaponSetup_AllStar*>(WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer))->GetExplosionHitSetup(severity, coins);
		return;
	}
	if (kind != ::kWPN_BLAST_ALLSTAR && kind != ::kWPN_MINE_ALLSTAR && kind != ::kWPN_ROCKET_ALLSTAR)
	{
		WeaponManager::m_weaponSetupManager->m_weaponHit.GetWeaponHitSetup(type, static_cast<unsigned int>(level), severity, coins);
		return;
	}
	static_cast<const WeaponSetup_AllStar*>(WeaponHelpers::GetWeaponSetupManager()->GetAllStarSetup(racer))->GetWeaponHitSetup(severity, coins, level);
}

int WeaponObject::IsFiringBackwards() const
{
	return RaceHandler::m_pWorld->m_pWeaponManager->IsWeaponFiringBackwards(m_type, m_launcherSlot, m_pOwnerRacer);
}

int WeaponObject::AllowCollisionWithSurface()
{
	const unsigned int type = static_cast<unsigned int>(m_type);
	if (type == ::kWPN_ROCKET || type == ::kWPN_ROCKET_ALT || type == ::kWPN_ARENA_ROCKET ||
		type == ::kWPN_AIR_HOMINGBOLT || type == ::kWPN_TORPEDO || type == ::kWPN_TORPEDO_ALT ||
		type == ::kWPN_ARENA_TORPEDO || type == ::kWPN_ROCKET_ALLSTAR || type == ::kWPN_FLIPPY ||
		type == ::kWPN_FLIPPY_ALT)
	{
		Racer* const owner = m_pOwnerRacer;
		return WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, owner)->m_objectSetup.m_collideWithTrackEdges;
	}
	if (type == ::kWPN_MINE || type == ::kWPN_MINE_ALLSTAR || type == ::kWPN_FIREWORK || type == ::kWPN_PURSUIT)
	{
		Racer* const owner = m_pOwnerRacer;
		const WeaponSurfaceTypes surface = m_surfaceType;
		return WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(static_cast<WeaponType>(type), surface, owner)->m_objectSetup.m_collideWithTrackEdges;
	}
	switch (type)
	{
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE: case ::kWPN_BLAST: case ::kWPN_BLAST_ALLSTAR: case KWPN_1ST_PLACE_ATTACK:
	case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET:
	case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		return 0;
	case KWPN_RC_HOMING_MISSILE:
		return m_pRCVehicle->AllowCollisionWithSurface();
	default:
		return 1;
	}
}

int WeaponObject::AllowLockOn(Racer* racer)
{
	const int type = m_type;
	if (type == KWPN_RC_HOMING_MISSILE)
	{
		return m_pRCVehicle->AllowLockOn(racer);
	}
	if (type == ::kWPN_WARP)
	{
		return m_pUFO->AllowLockOn(racer);
	}
	if (type != ::kWPN_MINE && type != ::kWPN_MINE_ALLSTAR)
	{
		return 0;
	}
	return 1;
}

const WeaponObjectSetup* WeaponObject::GetWeaponObjectSetup() const
{
	const unsigned int type = static_cast<unsigned int>(m_type);
	if (type == ::kWPN_ROCKET || type == ::kWPN_ROCKET_ALT || type == ::kWPN_ARENA_ROCKET ||
		type == ::kWPN_AIR_HOMINGBOLT || type == ::kWPN_TORPEDO || type == ::kWPN_TORPEDO_ALT ||
		type == ::kWPN_ARENA_TORPEDO || type == ::kWPN_ROCKET_ALLSTAR || type == ::kWPN_FLIPPY ||
		type == ::kWPN_FLIPPY_ALT || type == ::kWPN_NON_HOMING_ROCKET || type == ::kWPN_NON_HOMING_ROCKET_ALT ||
		type == ::kWPN_WATER_ICE_CANNON || type == ::kWPN_WATER_ICE_CANNON_ALT || type == ::kWPN_AIR_ICE_CANNON ||
		type == ::kWPN_AIR_ICE_CANNON_ALT || type == ::kWPN_ARENA_NON_HOMING_ROCKET)
	{
		Racer* const owner = m_pOwnerRacer;
		return &WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, owner)->m_objectSetup;
	}
	if (WeaponObject::IsTypeMine(static_cast<int>(type)) != 0)
	{
		Racer* const owner = m_pOwnerRacer;
		const WeaponSurfaceTypes surface = m_surfaceType;
		return &WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(static_cast<WeaponType>(type), surface, owner)->m_objectSetup;
	}
	static WeaponObjectSetup defaultSetup;
	return &defaultSetup;
}

WeaponFx::FxDefinitionType WeaponObject::GetFxDefinitionType() const
{
	switch (m_type)
	{
	case ::kWPN_ROCKET_ALLSTAR:
	case ::kWPN_MINE_ALLSTAR:
	case ::kWPN_BLAST_ALLSTAR:
	case ::kWPN_EXPLOSION_ALL_STAR_ROCKET:
	case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		return WeaponFx::FxDefinitionType_AllStar;
	case ::kWPN_PURSUIT:
		return WeaponFx::FxDefinitionType_Pursuit;
	default:
		return WeaponFx::FxDefinitionType_None;
	}
}

void WeaponObject::SetKill(unsigned int)
{
	m_age = -1.0f;
}

int WeaponObject::GetIsInBlockingDistance() const
{
	const int type = m_type;
	if (type == ::kWPN_ROCKET || type == ::kWPN_TORPEDO || type == ::kWPN_FLIPPY || type == ::kWPN_ROCKET_ALLSTAR)
	{
		return m_pRocket->GetIsInBlockingDistance();
	}
	if (type == KWPN_RC_HOMING_MISSILE || type == ::kWPN_WARP)
	{
		return m_targetting.GetIsInBlockingDistance();
	}
	return 0;
}

// the blast's source: the body's matrix rows and its velocity
inline void WeaponEffect_Blast::SetBlastSource(const SlBody* body)
{
	SlSimdMath::SlMat(body->m_shapeTransform).Store(m_sourceMatrix);
	m_sourceVelocity = body->m_velocity.m_linear;
}

void WeaponObject::RemoveFromWorld()
{
	for (unsigned int i = 0; i < kNumSceneNodes; ++i)
	{
		if (m_sceneNodes[i] == 0)
		{
			continue;
		}
		SlDebugPrintfNoLevel("WeaponObject::RemoveFromWorld() %s\n", m_sceneNodes[i]->GetShortName());
		static_cast<SeGraphNode*>(m_sceneNodes[i].Get())->RemoveFromGraph(0);
	}
}

int WeaponObject::IsPlayerCentric()
{
	Racer* const owner = m_pOwnerRacer;
	if (owner != 0)
	{
		const int control = owner->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			return 1;
		}
	}
	int result = 0;
	switch (m_type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT:
	{
		Racer* const target = m_pRocket->m_pTarget;
		if (target != 0 && target->IsHumanControlled())
		{
			result = 1;
		}
		break;
	}
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE: case ::kWPN_MINE: case ::kWPN_FIREWORK: case KWPN_1ST_PLACE_ATTACK: case KWPN_RC_HOMING_MISSILE: case ::kWPN_PURSUIT: case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET: case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		result = 1;
		break;
	default:
		break;
	}
	return result;
}

void WeaponObject::AddEffects_WeaponCancelledOut()
{
	const SlSimdMath::SlVector4 position = m_position;
	const int type = m_type;
	unsigned int effectHash = GameEffectHash_CANCEL_01;
	if (type == ::kWPN_MINE || type == ::kWPN_MINE_ALLSTAR || type == ::kWPN_FIREWORK || type == ::kWPN_PURSUIT)
	{
		effectHash = GameEffectHash_PufferBlock_01;
	}
	GameEffectParticleSystem* const effect = static_cast<GameEffectParticleSystem*>(
		RaceHandler::m_pWorld->m_pEffectsManager->GetFreeFromPool(static_cast<GenHashTable_GameEffectHashes>(effectHash)));
	if (effect != 0 && RaceHandler::m_pTrack->m_pEffectsNode != 0)
	{
		effect->Reparent(RaceHandler::m_pTrack->m_pEffectsNode);
		effect->Restart();
		effect->SetParticleSystemWorldTransform(position, 0);
		effect->Start(0.0f);
		effect->SetDuration(2.0f);
	}
}

void WeaponObject::RessolveCollisionWithWeapon(WeaponObjectCollision* collision)
{
	if (collision == 0)
	{
		return;
	}
	WeaponObject* const other = collision->m_pWeapon;
	if (other == 0)
	{
		return;
	}
	NetCollisionManager* const net = &RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager;
	Racer* const owner = m_pOwnerRacer;
	Racer* const otherOwner = owner != 0 ? other->m_pOwnerRacer : 0;
	if (owner == 0 || otherOwner == 0)
	{
		if (Network_IsNetworkGame() && !Network_AmIHost())
		{
			return;
		}
	}
	else
	{
		int decider = otherOwner->m_index;
		if (static_cast<unsigned int>(owner->m_index) < static_cast<unsigned int>(decider))
		{
			decider = owner->m_index;
		}
		if (otherOwner == owner && other->m_type == m_type)
		{
			if (IsTypeMine(m_type) == 0 || IsTypeMine(other->m_type) == 0)
			{
				return;
			}
			if (m_pMine->m_dropped == other->m_pMine->m_dropped)
			{
				return;
			}
		}
		switch (m_type)
		{
		case KWPN_1ST_PLACE_ATTACK:
			if (!(other->m_type == ::kWPN_NON_HOMING_ROCKET || other->m_type == ::kWPN_NON_HOMING_ROCKET_ALT || other->m_type == ::kWPN_WATER_ICE_CANNON || other->m_type == ::kWPN_WATER_ICE_CANNON_ALT || other->m_type == ::kWPN_AIR_ICE_CANNON
				|| other->m_type == ::kWPN_AIR_ICE_CANNON_ALT || other->m_type == KWPN_RC_HOMING_MISSILE || IsTypeRocket(other->m_type) != 0 || IsTypeMine(other->m_type) != 0
				|| other->m_type == ::kWPN_BLAST || other->m_type == ::kWPN_BLAST_ALLSTAR))
			{
				return;
			}
			break;
		case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
			if (!(IsTypeMine(other->m_type) != 0 || IsTypeRocket(other->m_type) != 0 || other->m_type == ::kWPN_BLAST || other->m_type == ::kWPN_BLAST_ALLSTAR
				|| other->m_type == KWPN_1ST_PLACE_ATTACK))
			{
				return;
			}
			break;
		case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_MACHINEGUN: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
		case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT: case KWPN_RC_HOMING_MISSILE:
			if (!(IsTypeMine(other->m_type) != 0 || other->m_type == ::kWPN_NON_HOMING_ROCKET || other->m_type == ::kWPN_NON_HOMING_ROCKET_ALT || other->m_type == ::kWPN_WATER_ICE_CANNON
				|| other->m_type == ::kWPN_WATER_ICE_CANNON_ALT || other->m_type == KWPN_RC_HOMING_MISSILE || other->m_type == KWPN_1ST_PLACE_ATTACK || IsTypeRocket(other->m_type) != 0
				|| other->m_type == ::kWPN_BLAST || other->m_type == ::kWPN_BLAST_ALLSTAR))
			{
				return;
			}
			break;
		default:
			if (other->m_type != ::kWPN_BLAST && other->m_type != ::kWPN_BLAST_ALLSTAR)
			{
				return;
			}
			break;
		}
		if (RaceHandler::GetCar(decider)->IsLocallyControlled() == 0)
		{
			return;
		}
	}
	net->SendNetMessage_PhantomCollision(net->GetWeaponNetCollidableType(this), &m_collision,
		net->GetWeaponNetCollidableType(other),
		&other->m_collision);
}

int WeaponObject::AllowCollisionWithRacer(Racer* racer)
{
	if (racer == 0)
	{
		return 0;
	}
	const unsigned int flags = racer->m_statusController.m_activeStatusMask;
	if ((flags & ::status_Ghost) != 0)
	{
		return 0;
	}
	if ((flags & ::status_Immune) != 0)
	{
		return 0;
	}
	const int type = m_type;
	if (IsTypeRocket(type) != 0)
	{
		return m_pRocket->AllowCollision(racer);
	}
	if (type == KWPN_RC_HOMING_MISSILE)
	{
		return m_pRCVehicle->AllowCollisionWithRacer(racer);
	}
	return 1;
}

void WeaponObject::CancelOutWith(WeaponObject* other)
{
	if (other != 0 && other->m_type != ::kWPN_BLAST && other->m_type != ::kWPN_BLAST_ALLSTAR)
	{
		other->m_scoreBlock = 0;
		other->m_age = -1.0f;
		if (m_pOwnerRacer != 0)
		{
			void* params[2] = { this, other };
			m_pOwnerRacer->HandleScoringMessage(HASH_Score_WeaponHitWeapon, reinterpret_cast<const SMS::MsgParam*>(params), 2);
		}
	}
	m_scoreBlock = 0;
	m_age = -1.0f;
}

void WeaponObject::UpdateWeaponBlocking()
{
	if (m_pOwnerRacer == 0 || m_blocked == 1)
	{
		return;
	}
	WeaponManager* const weapons = RaceHandler::m_pWorld->m_pWeaponManager;
	if (weapons->IsWeaponFiringBackwards(m_type, m_launcherSlot, m_pOwnerRacer) != 0)
	{
		WeaponObject* chasing[8];
		unsigned int count = 0;
		weapons->GetClosestWeaponsTargetedAtPlayer(m_pOwnerRacer, chasing, 8, count);
		for (unsigned int i = 0; i < count; ++i)
		{
			WeaponObject_Rocket* const rocket = chasing[i]->m_pRocket;
			if (rocket != 0 && rocket->CanBeCancelled())
			{
				WeaponObject* const evaded = chasing[i];
				m_age = -1.0f;
				weapons->SendNetMessage_EvadeWeapon(m_pOwnerRacer, evaded, 1, 1);
			}
		}
	}
	m_blocked = 1;
}

// Explode: a weapon that blew up (and was not cancelled out) launches its explosion weapon: mines 0x18 and 0x19 their own (0x2C;
// 0x2E for the all star mine, which takes the last racer it hit as target once it has hit as many as its setup asks), the
// rockets, the RC vehicle, the pursuit mine, the firework, type 0x23 and the machine gun 0x2A, the non homing rockets 0x2B, the all
// star rocket 0x2D. Positions outside the network compression box (its centre and half size) are not exploded. The explosion is
// launched when the hit racer is local, or -- with no hit racer -- by the host for flagged (bit 4) launches, or when the owner is
// local.
void WeaponObject::Explode(Racer* hitRacer)
{
	if (m_scoreBlock == 0)
	{
		AddEffects_WeaponCancelledOut();
		return;
	}
	const SlSimdMath::SlVector4 position = m_position;
	const SlSimdMath::SlVec offset = SlSimdMath::SlVec(position) - SlSimdMath::SlVec(RacerCompressedPosition::ms_absoluteBox.m_centre);
	if ((SlSimdMath::MoveMask(SlSimdMath::CmpLe(SlSimdMath::Abs(offset), SlSimdMath::SlVec(RacerCompressedPosition::ms_absoluteBox.m_extent))) & 7) != 7)
	{
		SlDebugPrintfNoLevel("Warning: Not exploding weapon as it's outside the box used for position compression.\n");
		return;
	}
	Racer* const firstHit = 0 < m_numHitRacers ? m_pHitRacers[0] : 0;
	WeaponLaunchProperties props;
	const int type = m_type;
	Racer* const owner = m_pOwnerRacer;
	const WeaponSurfaceTypes surface = m_surfaceType;
	props.m_pTarget = firstHit;
	props.m_pRacer = owner;
	props.m_surface = surface;
	props.m_position = position;
	props.m_type = static_cast<WeaponType>(-1);
	props.m_variant = type;
	if (type == ::kWPN_MINE)
	{
		props.m_type = ::kWPN_EXPLOSION_PUFFERFISH;
		props.m_alternate = m_launcherSlot;
	}
	else if (type == ::kWPN_MINE_ALLSTAR)
	{
		props.m_type = ::kWPN_EXPLOSION_ALL_STAR_MINE;
		props.m_alternate = m_launcherSlot;
		const int needed = WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(static_cast<WeaponType>(type), surface, owner)->m_maxRacerCollisions;
		if (needed < 0 || m_numHits < needed)
		{
			props.m_pTarget = 0;
		}
		else
		{
			const int hits = m_numHitRacers;
			if (0 < hits && hits - 1 < 10)
			{
				props.m_pTarget = m_pHitRacers[hits - 1];
			}
		}
		if (props.m_type == -1)
		{
			return;
		}
	}
	else if (type == ::kWPN_TORPEDO || type == ::kWPN_TORPEDO_ALT || type == ::kWPN_ARENA_TORPEDO ||
		type == ::kWPN_ROCKET_ALT || type == ::kWPN_ROCKET || type == ::kWPN_AIR_HOMINGBOLT ||
		type == KWPN_RC_HOMING_MISSILE || type == ::kWPN_ARENA_ROCKET || type == ::kWPN_FLIPPY ||
		type == ::kWPN_FLIPPY_ALT || type == ::kWPN_PURSUIT || type == ::kWPN_FIREWORK)
	{
		props.m_type = ::kWPN_EXPLOSION_ROCKET;
	}
	else if (IsTypeNonHomingRocket(type) != 0)
	{
		props.m_type = ::kWPN_EXPLOSION_NON_HOMING_ROCKET;
	}
	else if (type == ::kWPN_NON_HOMING_STICKY)
	{
		props.m_type = ::kWPN_EXPLOSION_ROCKET;
	}
	else if (type == ::kWPN_ROCKET_ALLSTAR)
	{
		props.m_type = ::kWPN_EXPLOSION_ALL_STAR_ROCKET;
	}
	else if (type == ::kWPN_AIR_MACHINEGUN)
	{
		props.m_type = ::kWPN_EXPLOSION_ROCKET;
	}
	else
	{
		return;
	}
	WeaponManager* const weapons = RaceHandler::m_pWorld->m_pWeaponManager;
	if (hitRacer != 0)
	{
		if (hitRacer->IsRemotePlayer())
		{
			return;
		}
		weapons->LaunchEX(&props);
		return;
	}
	if ((props.m_flags & 4) != 0)
	{
		if (Network_IsNetworkGame() && !Network_AmIHost())
		{
			return;
		}
		weapons->LaunchEX(&props);
		return;
	}
	if (owner != 0 && owner->IsLocallyControlled() != 0)
	{
		weapons->LaunchEX(&props);
	}
}

// Casts the weapon's ray from position + direction * offset along direction * length;
// on a hit the ray's result gives the point and the surface normal.
int WeaponObject::GetSurfacePoint(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& direction,
	const SlSimdMath::SlVector4& length, const SlSimdMath::SlVector4& offset,
	SlSimdMath::SlVector4& point, SlSimdMath::SlVector4& normal)
{
	using namespace SlSimdMath;
	const SlVector4 start = SplatX(SlVec(offset)) * SlVec(direction) + SlVec(position);
	const SlVector4 ray = SplatX(SlVec(length)) * SlVec(direction);
	if (m_ray.RayCast(start, ray, CollisionTypes_World, 0, 0, 0.0f, 1) == 0)
	{
		return 0;
	}
	normal = m_ray.m_pResults->m_normal;
	point = m_ray.m_pResults->m_point;
	return 1;
}

void WeaponObject::PickRandomSafeRacingLineForDriveMode(::eDriveMode mode, unsigned int useOwnersLine)
{
	if (useOwnersLine != 0)
	{
		if (m_pOwnerRacer != 0 && m_pOwnerRacer->m_lineTracker.m_location.m_pLine != 0)
		{
			m_tracker.m_location.m_pLine = m_pOwnerRacer->m_lineTracker.m_location.m_pLine;
		}
		return;
	}
	int surface;
	unsigned int flags;
	switch (mode)
	{
	case ::eDriveMode_Plane:
		surface = 8;
		flags = 0x30;
		break;
	case ::eDriveMode_Boat:
		surface = 0x20;
		flags = 0x18;
		break;
	default:
		surface = 0x10;
		flags = 0x28;
		break;
	}
	flags |= 0x280;
	FindRacingLineParams query;
	query.m_trackDist = 0;
	query.m_maxTrackDistance = 0;
	query.m_pCurrentLine = 0;
	query.m_takeFirst = 0;
	query.m_heightAbove = FLT_MAX;
	query.m_heightBelow = FLT_MAX;
	query.m_up = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
	query.m_position = m_position;
	query.m_options = FindRacingLineParams::kOption_CheckFacing;
	query.m_lineMask = surface;
	query.m_lineExcludeMask = flags;
	query.m_lineMaskPicked = surface;
	query.m_lineExcludeMaskPicked = flags;
	NavRacingLineTracker& tracker = m_tracker;
	FindRacingLineParams& params = query;
	if (tracker.PickRandomSafeRacingLine(params) != 1)
	{
		query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		if (tracker.PickRandomSafeRacingLine(params) != 1)
		{
			query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
			query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
			if (tracker.PickRandomSafeRacingLine(params) != 1)
			{
				query.m_lineMaskPicked = -1;
				query.m_lineMask = -1;
				tracker.PickRandomSafeRacingLine(params);
			}
		}
	}
}

void WeaponObject::InitRacingLine(Racer* racer)
{
	Siff::NavData::NavRacingLine* line = 0;
	unsigned int lineData = 0;
	if (racer != 0)
	{
		line = racer->m_lineTracker.m_location.m_pLine;
		lineData = racer->m_lineTracker.m_location.m_segment;
	}
	if (line == 0)
	{
		Racer* const owner = m_pOwnerRacer;
		if (owner == 0)
		{
			return;
		}
		line = owner->m_lineTracker.m_location.m_pLine;
		lineData = owner->m_lineTracker.m_location.m_segment;
		if (line == 0)
		{
			return;
		}
	}
	NavRacingLineTracker* const tracker = &m_tracker;
	if (tracker == 0 || tracker->m_location.m_pLine == line)
	{
		return;
	}
	tracker->SetFixedRacingLine(line, lineData, 0);
	tracker->UpdatePosition(m_position, 1);
}

void WeaponObject::ChangeNetRacingLine(unsigned int lineIndex)
{
	Siff::NavData::NavRacingLine* const line = &Siff::NavData::Navigation::s_pNavigation->m_pRacingLines[lineIndex];
	if (line != 0)
	{
		// a remotely controlled owner's weapon follows the line right away
		if (m_pOwnerRacer->IsRemotePlayer())
		{
			m_tracker.SetFixedRacingLine(line, 0xFFFFFFFF, 0);
		}
		m_pNetRacingLine = line;
	}
}

void WeaponObject::ApplyFullWeaponEffect(Racer* racer, ::status_type status, SlowdownSeverity severity)
{
	if (racer != 0)
	{
		const SlSimdMath::SlVector4& hitDirection = racer->GetPhysPosition();
		const SlSimdMath::SlVector4& hitPosition = racer->GetPhysPosition();
		ApplyFullWeaponEffect(racer, status, severity, hitPosition, hitDirection, 0, 0);
	}
}

void WeaponObject::HandleCollisionWithTriggerPhantom(TriggerPhantomInstanceNode*)
{
	const int type = m_type;
	if (type == ::kWPN_MINE || type == ::kWPN_MINE_ALLSTAR || type == ::kWPN_FIREWORK || type == ::kWPN_PURSUIT ||
		type == ::kWPN_NON_HOMING_ROCKET || type == ::kWPN_NON_HOMING_ROCKET_ALT || type == ::kWPN_WATER_ICE_CANNON ||
		type == ::kWPN_WATER_ICE_CANNON_ALT
		|| type == ::kWPN_AIR_ICE_CANNON || type == ::kWPN_AIR_ICE_CANNON_ALT || type == ::kWPN_ARENA_NON_HOMING_ROCKET)
	{
		m_age = -1.0f;
	}
}

void WeaponObject::HandleCollisionWithSurface(const SlCollisionPoint& point, const SlCollisionObject& object)
{
	switch (m_type)
	{
	case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON: case ::kWPN_FLIPPY: case ::kWPN_AIR_ICE_CANNON_ALT:
		if (m_pRocket->HandleCollisionWithSurface(point, object) && m_pRocket->m_noAcceleration == 0)
		{
			const SlCollisionObject* const surface = point.m_pObjectA;
			SlSimdMath::SlVec hitAt;
			if (surface == 0 || (static_cast<unsigned char>(surface->m_pShape->m_collisionType) & CollisionTypes_Weapon) == 0)
			{
				hitAt = SlSimdMath::SlVec(point.m_worldA);
			}
			else
			{
				hitAt = SlSimdMath::SlVec(point.m_worldB);
			}
			if (SlSimdMath::Dot3(SlSimdMath::SlVec(point.m_normal), SlSimdMath::SlVec(m_model.row[2])).X() <SlSimdMath::SlVec(_mm_set_ss(0.0f)).X())
			{
				hitAt.Store(m_position);
				m_age = 0.016f;
				m_pRocket->m_noAcceleration = 1;
			}
		}
		break;
	case ::kWPN_FLIPPY_ALT: case ::kWPN_WARP:
		break;
	case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
		if (m_pMine->RessolveTrackCollision(&point, &object) == 0)
		{
			m_age = -1.0f;
		}
		break;
	case KWPN_RC_HOMING_MISSILE:
		m_pRCVehicle->HandleTrackWallCollision(point, object);
		break;
	default:
		m_age = -1.0f;
		break;
	}
}

void WeaponObject::OnCreate()
{
	m_age = 0.0f;
	m_age0 = 0.0f;
	m_scale = 1.0f;
	m_hitRadius = 4.0f;
	for (unsigned int i = 0; i < 3; ++i)
	{
		m_sceneNodes[i] = static_cast<SeNodeBase*>(0);
	}
	m_armDelay = 1.0f;
	m_scoreBlock = 1;
	m_dropBack = 0.0f;
	m_lifetime = 0.0f;
	m_modelScale = 1.0f;
	m_model.row[0] = SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f);
	m_model.row[1] = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
	m_model.row[2] = SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f);
	m_model.row[3] = SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f);
	m_pTarget = 0;
	m_blocked = 0;
	m_ownerIsAI = 0;
	m_direction = g_SlVector4_Zero;
	m_pLastOwner = 0;
	m_numHitRacers = 0;
	m_numHits = 0;
	SlSimdMath::SlVec::Zero().Store(m_position);
	m_vector20.X() = 0.0f;
	m_vector20.Y() = 0.0f;
	m_vector20.Z() = 0.0f;
	m_vector20.W() = 0.0f;
	for (unsigned int i = 0; i < 10; ++i)
	{
		m_pHitRacers[i] = 0;
	}
	m_pAnimation = 0;
	m_collision.OnCreate();
	m_audioRange = 500.0f;
	m_pAudio = 0;
	m_unknown568 = 0;
	m_quietDestroy = 0;
	m_launchedHolding = 0;
	m_holdingDrift = 0;
	m_pLastDeflector = 0;
	m_driveMode = ::eDriveMode_Any;
}
void WeaponObject::ApplyWeaponEffect(Racer* racer, ::status_type status, WeaponHitLevel level,
	::uAnimFlags::sStatusEffects extra, float time)
{
	if (racer == 0)
	{
		return;
	}
	if ((racer->m_statusController.m_activeStatusMask & ::status_Shield) != 0)
	{
		Racer* credit = m_pLastDeflector;
		if (credit != racer)
		{
			credit = m_pOwnerRacer;
		}
		RaceHandler::m_pWorld->m_pWeaponManager->ShieldHit(racer, m_type, m_position, credit);
		racer->PostRumbleEvent(::kPlay_Rumble_Level_1, 0);
		return;
	}
	if ((racer->m_statusController.m_activeStatusMask & ::status_AllStar) != 0)
	{
		return;
	}
	SlowdownSeverity severity;
	severity.m_value = static_cast<unsigned int>(level);
	unsigned int coins;
	GetWeaponHitResult(m_type, level, m_pOwnerRacer, severity, coins);
	DropCoins(*racer, coins, m_type, m_pOwnerRacer);
	ApplyFullWeaponEffect(racer, status, severity, m_position, m_direction, 0, m_pOwnerRacer);
	const unsigned int extraFlags = static_cast<unsigned int>(extra);
	if (extraFlags != 0 && time > 0.0f)
	{
		RacerAnimation* const stun = static_cast<RacerAnimation*>(racer->m_services.GetService(ServiceHash_RACERANIMATION));
		if (stun != 0)
		{
			stun->m_reaction = extraFlags;
			stun->m_reactionTimer = time;
		}
	}
}

WeaponObject::WeaponObject()
{
	const unsigned int size = GetMaxWeaponObjectSize();
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	m_pLaunchBlock = g_pGlobalAllocator->Alloc(size, 0x10, 1, 0);
	m_collision.m_pWeapon = this;
	m_pPhysicsBody = 0;
	m_pTarget = 0;
	m_launchDeflector = 0;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world
		.Add(&m_ray);
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(kBodySize, 0x10);
	m_pPhysicsBody = new (memory) SlBody();
	void* const block = m_pLaunchBlock;
	m_type = static_cast<WeaponType>(-1);
	m_extra0 = -1;
	m_launchGroup = -1;
	m_pNetRacingLine = 0;
	m_driveMode = ::eDriveMode_Any;
	m_pBlast = static_cast<WeaponObject_Blast*>(block);
	m_pMine = static_cast<WeaponObject_Mine*>(block);
	m_pRocket = static_cast<WeaponObject_Rocket*>(block);
	m_pBoost = static_cast<WeaponObject_Boost*>(block);
	m_pMachineGun = static_cast<WeaponObject_MachineGun*>(block);
	m_pRCVehicle = static_cast<WeaponObject_RCHomingMissile*>(block);
	m_pUFO = static_cast<WeaponObject_UFO*>(block);
	m_pShield = static_cast<WeaponObject_Shield*>(block);
	m_pMine1A = static_cast<WeaponObject_Mine*>(block);
	m_pExplosion = static_cast<WeaponObject_Explosion*>(block);
	m_pFirstPlace = static_cast<WeaponObject_1stPlaceAttack*>(block);
	m_pMine27 = static_cast<WeaponObject_Mine*>(block);
	OnCreate();
}

// AddToWorld: every scene node without a parent goes under the track's effects node (the call that adds a child),
// logged with both short names. A node flagged as a root (bit 0x1000000) counts as parented
// (SeGraphNode::ms_EmptyParent).
void WeaponObject::AddToWorld()
{
	SeInstanceNode* const effects = RaceHandler::m_pTrack->m_pEffectsNode;
	for (unsigned int i = 0; i < 3; ++i)
	{
		SeNodeBase* const node = m_sceneNodes[i];
		if (node == 0)
		{
			continue;
		}
		if (static_cast<SeGraphNode*>(node)->GetParent().Get() != 0 || effects == 0)
		{
			continue;
		}
		SlDebugPrintfNoLevel("WeaponObject::AddToWorld()%s -> %s\n", node->GetShortName(), effects->GetShortName());
		effects->AddChildTail(SePtr<SeGraphNode >(m_sceneNodes[i]));
	}
}

void WeaponObject::SetUpAudioInstance(const SlSimdMath::SlVector4& position)
{
	SeAudio_Wwise_ParamControl_InstanceNode* const audio = m_pAudio;
	if (audio == 0)
	{
		return;
	}

	audio->SignalDirty();
	audio->m_world.row[3] = position;

	// start the instance
	m_pAudio->OnUpdateWorldTransform();
}

// AddEffects: the launch effects of the type's behaviour object -- rockets (with the three scene nodes), mines, the shield, the UFO,
// the 1st place attack and the explosions; the all star explosions (0x2D, 0x2E) put the generic impact effect under the weapon
// manager's effects node, or -- with a target -- under the target's shadow node, raised along its up axis by the explosion setup's
// height.
// WeaponObject_UFO::AddEffects is empty.
void WeaponObject::AddEffects(WeaponLaunchProperties* props, const SlSimdMath::SlVector4&)
{
	if (props == 0)
	{
		return;
	}
	switch (props->m_type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER: case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT:
		m_pRocket->AddEffects(static_cast<SeInstanceEntityNode*>(m_sceneNodes[0].Get()),
			static_cast<SeInstanceEntityNode*>(m_sceneNodes[1].Get()),
			static_cast<SeInstanceEntityNode*>(m_sceneNodes[2].Get()), *props);
		break;
	case ::kWPN_SHIELD: case ::kWPN_SUPER_GLOVE:
		m_pShield->AddEffects(props->m_type);
		break;
	case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
		m_pMine->AddEffects(*props);
		break;
	case ::kWPN_WARP:
		m_pUFO->AddEffects();
		break;
	case KWPN_1ST_PLACE_ATTACK:
		m_pFirstPlace->AddEffects();
		break;
	case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET: case ::kWPN_EXPLOSION_PUFFERFISH:
		m_pExplosion->AddEffects_Explosion(props);
		break;
	case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
	{
		SePtr<SeInstanceNode > parent = RaceHandler::m_pWorld->m_pWeaponManager->m_pEffectsNode;
		SlSimdMath::SlVector4 position = m_position;
		Racer* const target = props->m_pTarget;
		if (target != 0)
		{
			parent = SePtr<SeInstanceNode >(target->GetNode().Get());
			const SlSimdMath::SlVector4& up = props->m_pTarget->GetPhysicsBody()->m_shapeTransform.row[1];
			const float height = m_pExplosion->m_pSetup->m_racerOffsetY;
			(SlSimdMath::SlVec::Splat(height) * SlSimdMath::SlVec(up) + SlSimdMath::SlVec(kModelIdentity[3])).Store(position);
		}
		WeaponHelpers::CreateGenericEffect_Impact(parent, m_effect, *this, position);
		break;
	}
	default:
		break;
	}
}
// OnCollisionNetMessage: the weapon hit a racer (as agreed over the network). Racers that are immune (bit 0x1000000, or
// a friend by the game type's own rule) are only registered; shielded racers (bit 8) cancel the weapon out but still
// take the hit below. Each type applies its status effect: the spinning rockets theirs (or the rocket setup's status
// 0x100000), the machine gun its own hit, the homing (ice) rockets a strengthening freeze, the mines, the all star mine
// (dying once it has hit as often as its setup says), the blasts (with the blast's position, the owner's body and the
// blast parameters), the UFO (unless the racer is boosting), the 1st place attack, the RC vehicle and the explosions
// (which do no damage). Then the stickers ("Puyo Pop'ed", "Burning Ranger", "Sky Tiger Trap!", "Toy Racer", "Menacer",
// "Spinball", "Blast Processing", "Catcher Pitcher", "Edelweiss", "Crack Down", "Justice Shot", "Eyes On The Road")
// for the players involved, the owner's hit count for the counted kinds, a life lost (service 0x57880208) and the race
// event 0x8CD52F25; for a hit, message 0x22, the scoring message Score_WeaponHitRacer and the drift boost reset.
void WeaponObject::OnCollisionNetMessage(Racer* racer)
{
	if (racer == 0)
	{
		return;
	}
	const unsigned int status = racer->m_statusController.m_activeStatusMask;
	unsigned int immune = status & ::status_Immune;
	const unsigned int shielded = status & ::status_Shield;
	int hit = 0;
	bool damages = true;
	int counted = 0;
	int removeAttached = 1;
	if (RaceHandler::m_pGameType != 0)
	{
		const int friendly = RaceHandler::m_pGameType->IsRacerImmuneInGamMode(racer->m_index, m_pOwnerRacer->m_index);
		if (immune != 0 || friendly != 0)
		{
			immune = 1;
		}
	}
	if (shielded != 0)
	{
		m_scoreBlock = 0;
	}
	if (immune == 0 || shielded != 0)
	{
		const int type = m_type;
		switch (type)
		{
		case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_TORPEDO:
		case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_ENEMY_LASER:
		case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT:
		{
			Racer* const owner = m_pOwnerRacer;
			m_age = -1.0f;
			WeaponSetup_Rocket* const setup = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, owner);
			if (setup->m_flippyEnabled == 0)
			{
				if (m_type == ::kWPN_ROCKET_ALLSTAR)
				{
					OverrideStatusEffectParticles((GetWeaponEffectPtr(racer, ::status_HomingMissile)), m_pOwnerRacer);
				}
				const float anim = m_pRocket->GetDriverStatusAnim();
				const int duration = m_pRocket->GetDriverStatusDuration();
				ApplyWeaponEffect(racer, ::status_HomingMissile, WeaponHitLevel_1,
					static_cast<::uAnimFlags::sStatusEffects>(duration), anim);
			}
			else
			{
				static_cast<WeaponEffect_Flippy*>(GetWeaponEffectPtr(racer, ::status_Flippy))->m_pSetup = setup;
				ApplyWeaponEffect(racer, ::status_Flippy, WeaponHitLevel_1,
					static_cast<::uAnimFlags::sStatusEffects>(0), -1.0f);
			}
			hit = 1;
			break;
		}
		case ::kWPN_AIR_MACHINEGUN:
			if (m_scoreBlock != 0)
			{
				m_pMachineGun->OnHitObject(racer);
			}
			hit = 1;
			break;
		case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON: case ::kWPN_AIR_ICE_CANNON_ALT:
		{
			m_age = -1.0f;
			counted = 1;
			hit = 1;
			int level = 0;
			WeaponEffect_IceCannon* const ice = static_cast<WeaponEffect_IceCannon*>(racer->m_services.GetService(ServiceHash_EFFECT_ICECANNON));
			if (ice != 0)
			{
				if (ice->m_frozen == WeaponEffect_IceCannon::kStrength_First)
				{
					removeAttached = 0;
				}
				if (shielded == 0 && (racer->m_statusController.m_activeStatusMask & ::status_AllStar) == 0)
				{
					ice->IncrementStrength();
					level = ice->GetWeaponHitLevel();
				}
			}
			const float anim = m_pRocket->GetDriverStatusAnim();
			const int duration = m_pRocket->GetDriverStatusDuration();
			ApplyWeaponEffect(racer, ::status_IceCannon, static_cast<WeaponHitLevel>(level),
				static_cast<::uAnimFlags::sStatusEffects>(duration), anim);
			break;
		}
		case ::kWPN_MINE:
		case ::kWPN_FIREWORK:
		{
			if (type == ::kWPN_MINE)
			{
				Racer* const owner = m_pOwnerRacer;
				if (owner->IsPlayerRacer() != 0 && owner->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(owner->m_pUser, "Puyo Pop'ed", 1, 0);
				}
			}
			m_age = -1.0f;
			const float anim = m_pMine->GetDriverStatusAnim();
			const int duration = m_pMine->GetDriverStatusDuration();
			ApplyWeaponEffect(racer, ::status_SpinOut, WeaponHitLevel_1,
				static_cast<::uAnimFlags::sStatusEffects>(duration), anim);
			hit = 1;
			break;
		}
		case ::kWPN_MINE_ALLSTAR:
		{
			const WeaponSetup_Mine* const setup = WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(::kWPN_MINE_ALLSTAR, m_surfaceType, m_pOwnerRacer);
			const int needed = setup->m_maxRacerCollisions;
			if (needed >= 0 && needed <= m_numHits + 1)
			{
				m_age = -1.0f;
			}
			OverrideStatusEffectParticles((GetWeaponEffectPtr(racer, ::status_HomingMissile)), m_pOwnerRacer);
			const float anim = m_pMine->GetDriverStatusAnim();
			const int duration = m_pMine->GetDriverStatusDuration();
			ApplyWeaponEffect(racer, ::status_HomingMissile, WeaponHitLevel_1,
				static_cast<::uAnimFlags::sStatusEffects>(duration), anim);
			hit = 1;
			break;
		}
		case ::kWPN_BLAST:
		case ::kWPN_BLAST_ALLSTAR:
		{
			if (type == ::kWPN_BLAST)
			{
				const int attacker = m_pOwnerRacer->m_index;
				const unsigned long ticks = GetTickCount();
				racer->m_burnAttacker = attacker;
				racer->m_burnTime = static_cast<float>(ticks) / 1000.0f;
				Racer* const owner = m_pOwnerRacer;
				if (owner->IsPlayerRacer() != 0 && owner->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(owner->m_pUser, "Burning Ranger", 1, 0);
				}
			}
			WeaponEffect_Blast* const effect =
				static_cast<WeaponEffect_Blast*>(GetWeaponEffectPtr(racer, ::status_Blast));
			int level = 0;
			if (effect != 0)
			{
				WeaponObject_Blast* const blast = m_pBlast;
				effect->m_blastOrigin = blast->GetPosition();
				effect->SetBlastSource(m_pOwnerRacer->GetPhysicsBody());
				BlastParameters parameters;
				parameters.m_allStar = m_type == ::kWPN_BLAST_ALLSTAR;
				parameters.m_timeRemaining = m_pBlast->GetTimeRemaining();
				parameters.m_radiusMin = m_pBlast->CalcHitRadiusMin();
				parameters.m_radiusMax = m_pBlast->CalcHitRadiusMax();
				parameters.m_strengthMin = m_pBlast->CalcHitStrengthMin();
				parameters.m_strengthMax = m_pBlast->CalcHitStrengthMax();
				effect->SetBlastParameters(parameters, m_pBlast->m_pSetup);
				if (m_type == ::kWPN_BLAST_ALLSTAR)
				{
					OverrideStatusEffectParticles(effect, m_pOwnerRacer);
				}
				level = static_cast<WeaponEffect_Blast*>(effect)->DetermineHitLevel() ? 1 : 0;
			}
			const float anim = m_pBlast->GetDriverStatusAnim();
			const int duration = m_pBlast->GetDriverStatusDuration();
			ApplyWeaponEffect(racer, ::status_Blast, static_cast<WeaponHitLevel>(level),
				static_cast<::uAnimFlags::sStatusEffects>(duration), anim);
			hit = 1;
			break;
		}
		case ::kWPN_WARP:
			if (!racer->IsBoosting())
			{
				const int level = m_pUFO->CollideWithRacer(racer);
				ApplyWeaponEffect(racer, ::status_UFO, static_cast<WeaponHitLevel>(level),
					static_cast<::uAnimFlags::sStatusEffects>(0), -1.0f);
			}
			break;
		case KWPN_1ST_PLACE_ATTACK:
			if (m_pFirstPlace->AllowCollision())
			{
				m_age = -1.0f;
				ApplyWeaponEffect(racer, ::status_1stPlaceAttack, WeaponHitLevel_1,
					static_cast<::uAnimFlags::sStatusEffects>(0), -1.0f);
				if (racer->IsPlayerRacer() != 0 && racer->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Sky Tiger Trap!", 1, 0);
				}
				hit = 1;
			}
			break;
		case KWPN_RC_HOMING_MISSILE:
		{
			m_age = -1.0f;
			ApplyWeaponEffect(racer, ::status_HomingMissile, WeaponHitLevel_1,
				static_cast<::uAnimFlags::sStatusEffects>(0), -1.0f);
			Racer* const owner = m_pOwnerRacer;
			if (owner->IsPlayerRacer() != 0 && owner->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(owner->m_pUser, "Toy Racer", 1, 0);
			}
			hit = 1;
			break;
		}
		case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET: case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		{
			const WeaponSurfaceTypes surface = m_pExplosion->m_surfaceType;
			const WeaponSetup_Explosion* const setup =
				WeaponHelpers::GetWeaponSetupManager()->GetExplosionSetup(static_cast<WeaponType>(type), surface, m_pOwnerRacer);
			if (static_cast<int>(setup->m_hasCollision) != 0)
			{
				static_cast<WeaponEffect_Explosion*>(GetWeaponEffectPtr(racer, ::status_Explosion))
					->SetExplosionData(m_pOwnerRacer, m_type, static_cast<WeaponType>(m_extra0), setup);
				if (m_type == ::kWPN_EXPLOSION_ALL_STAR_MINE || m_type == ::kWPN_EXPLOSION_ALL_STAR_ROCKET)
				{
					OverrideStatusEffectParticles((GetWeaponEffectPtr(racer, ::status_Explosion)), m_pOwnerRacer);
				}
				ApplyWeaponEffect(racer, ::status_Explosion, WeaponHitLevel_1,
					static_cast<::uAnimFlags::sStatusEffects>(0), -1.0f);
			}
			damages = false;
			break;
		}
		default:
			break;
		}
		const int kind = m_type;
		if (kind == ::kWPN_FIREWORK || kind == ::kWPN_AIR_ICE_CANNON || kind == ::kWPN_WATER_ICE_CANNON ||
			kind == ::kWPN_NON_HOMING_ROCKET || kind == ::kWPN_NON_HOMING_ROCKET_ALT ||
			kind == ::kWPN_WATER_ICE_CANNON_ALT || kind == ::kWPN_AIR_ICE_CANNON_ALT)
		{
			counted = 1;
		}
		else if (IsFiringBackwards() == 0)
		{
			if (m_type == ::kWPN_MINE)
			{
				counted = 1;
			}
		}
		else if (m_type == ::kWPN_FLIPPY || m_type == KWPN_RC_HOMING_MISSILE || m_type == ::kWPN_FLIPPY_ALT)
		{
			counted = 1;
		}
	}
	Racer* const owner = m_pOwnerRacer;
	if (m_type == ::kWPN_FIREWORK && owner->m_pUser != 0)
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(owner->m_pUser, "Menacer", 1, 0);
	}
	RegisterCollidedRacer(racer);
	if (removeAttached != 0)
	{
		racer->RemoveAttachedWeapons(0);
	}
	if (counted != 0)
	{
		++m_pOwnerRacer->m_pRacerStats->m_weaponHits;
	}
	if ((m_type == ::kWPN_FLIPPY || m_type == ::kWPN_FLIPPY_ALT) && !(m_pOwnerRacer->IsUnderAiControl() || m_pOwnerRacer->m_control == EControlType_Remote))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pOwnerRacer->m_pUser, "Spinball", 1, 0);
	}
	if (m_numHitRacers == 2 && m_type == ::kWPN_BLAST && !(m_pOwnerRacer->IsUnderAiControl() || m_pOwnerRacer->m_control == EControlType_Remote))
	{
		GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pOwnerRacer->m_pUser, "Blast Processing", 1, 0);
	}
	Racer* const attacker = m_pOwnerRacer;
	const int lastAttacker = attacker->m_lastAttacker;
	if (lastAttacker != -1 && lastAttacker != attacker->m_index)
	{
		const int control = attacker->m_control;
		if (lastAttacker == racer->m_index && control != EControlType_AI && control != EControlType_RemoteAI &&
			attacker->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(attacker->m_pUser, "Catcher Pitcher", 1, 0);
		}
		m_pOwnerRacer->m_lastAttacker = -1;
	}
	if (RaceHandler::GetIsFinished(racer->m_index) == 0)
	{
		if (!(racer->IsUnderAiControl() || racer->m_control == EControlType_Remote) && racer->m_pUser != 0 && m_type != KWPN_1ST_PLACE_ATTACK)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Edelweiss", 1, 0);
		}
		if (!(m_pOwnerRacer->IsUnderAiControl() || m_pOwnerRacer->m_control == EControlType_Remote) && m_pOwnerRacer->m_pUser != 0)
		{
			GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pOwnerRacer->m_pUser, "Crack Down", 1, 0);
			if (RaceHandler::m_pWorld->m_pWeaponManager->IsWeaponFiringBackwards(m_type, m_launcherSlot, m_pOwnerRacer) != 0 &&
				m_type != ::kWPN_MINE)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pOwnerRacer->m_pUser, "Justice Shot", 1, 0);
				if (m_pOwnerRacer->m_stuntPressed != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(m_pOwnerRacer->m_pUser, "Eyes On The Road", 1, 0);
				}
			}
		}
	}
	if (damages && shielded == 0 && immune == 0)
	{
		RacerLives* const lives = static_cast<RacerLives*>(racer->m_services.GetService(ServiceHash_RACERLIVES));
		if (lives != 0)
		{
			lives->Damage(1.0f, this, -1);
		}
		if (m_pOwnerRacer != 0)
		{
			const Racer* const deflector = m_pLastOwner;
			const int by = deflector == 0 ? m_pOwnerRacer->m_index : deflector->m_index;
			RaceHandler::RaceEventInterface(racer->m_index, ::kRaceEvent_WeaponHit, by, this);
		}
	}
	if (hit != 0)
	{
		::MessageManager::Send(MSG_WEAPON_HIT, this, 0, 4, 1);
		void* params[2] = { this, racer };
		Racer::ForwardScoringMessage(HASH_Score_WeaponHitRacer, reinterpret_cast<const SMS::MsgParam*>(params), 2);
		if (shielded == 0)
		{
			DriftBoostService* const drift = static_cast<DriftBoostService*>(racer->m_services.GetService(ServiceHash_DRIFTBOOSTSERVICE));
			if (drift != 0)
			{
				drift->Reset();
			}
		}
	}
}

// SetModelTransform: the weapon's display matrix by type -- the rocket's, the owner's physics body (the attached weapons
// 7, 0x16, 0x17, 0x1E, 0x1F, 0x26), the RC homing missile's, or the weapon's own (its position put in; type 0x1B first
// resets it) -- scaled by its own value. The three scene nodes (eight bytes apart) follow it: rockets spin their nodes a
// third of a turn apart (the rocket setup's spin rate times the weapon's age), pushed out along the rocket's spline basis
// by half its closeness to the target (within 10 m); type 0xB spins two nodes half a turn apart at three turns a second,
// half a metre up; the others take the matrix as it is. Unless the weapon has no audio transform (0x20, 0x22) the audio
// instance is placed at the matrix too and told (a virtual call). Changed nodes are flagged (bit 4, the dirty bits by
// node id when bit 0x8000 is set; edit mode keeps the initial copy).
// A matrix times a rotation about Z (the rows (c, s), (-s, c)).
void WeaponObject::SetModelTransform()
{
	using namespace SlSimdMath;
	SlMatrix4A identity;
	SlMatrix4A model;
	const SlVec x = SlVec(kModelIdentity[0]);
	x.Store(identity.r0);
	x.Store(model.r0);
	const SlVec y = SlVec(kModelIdentity[1]);
	y.Store(identity.r1);
	y.Store(model.r1);
	const SlVec z = SlVec(kModelIdentity[2]);
	z.Store(identity.r2);
	z.Store(model.r2);
	SlVec(kModelIdentity[3]).Store(model.r3);
	int noAudioTransform = 0;
	switch (m_type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER: case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT:
		SlMat(m_pRocket->m_matrix).Store(model);
		break;
	case ::kWPN_AIR_MACHINEGUN: case ::kWPN_BOOST: case ::kWPN_SHIELD: case ::kWPN_BLAST: case ::kWPN_BLAST_ALLSTAR: case ::kWPN_SUPER_GLOVE:
		if (m_pOwnerRacer != 0)
		{
			SlMat(m_pOwnerRacer->GetPhysicsBody()->m_shapeTransform).Store(model);
		}
		break;
	case ::kWPN_WATER_WAVEPUSH:
		CopyMatrix(m_model, g_SlMatrix4_Identity);
		// fall through
	case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
		m_model.row[3] = m_position;
		SlMat(m_model).Store(model);
		break;
	case ::kWPN_WARP:
		noAudioTransform = 1;
		break;
	case KWPN_RC_HOMING_MISSILE:
		SlMat(m_pRCVehicle->m_matrix).Store(model);
		break;
	default:
		break;
	}
	const SlVector4 scale = SimdFloat(m_modelScale);
	const SlVector4 scaleY = scale;
	const SlVector4 scaleZ = scale;
	CreateScaleModel(&model.AsMatrix4(), SimdFloatArg(scale), SimdFloatArg(scaleY), SimdFloatArg(scaleZ));
	const int kind = m_type;
	if (kind == ::kWPN_TORPEDO || kind == ::kWPN_TORPEDO_ALT || kind == ::kWPN_ARENA_TORPEDO || kind == ::kWPN_ROCKET ||
		kind == ::kWPN_AIR_HOMINGBOLT || kind == ::kWPN_ROCKET_ALT || kind == ::kWPN_ARENA_ROCKET ||
		kind == ::kWPN_FLIPPY || kind == ::kWPN_FLIPPY_ALT)
	{
		for (unsigned int i = 0; i < 3; ++i)
		{
			SeNodeBase* const node = m_sceneNodes[i];
			if (node == 0)
			{
				continue;
			}
			Racer* const owner = m_pOwnerRacer;
			const unsigned int weapon = static_cast<unsigned int>(m_type);
			const WeaponSetup_Rocket* const setup = (WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(weapon, owner));
			SlMatrix4A base;
			base.r0 = identity.r0;
			base.r1 = identity.r1;
			base.r2 = identity.r2;
			WeaponObject_Rocket* const rocket = m_pRocket;
			const float closeness = rocket->GetDistanceToTarget() / 10.0f;
			float push = closeness < 0.0f ? 0.0f : (closeness > 1.0f ? 1.0f : closeness);
			push = push * 0.5f;
			SlVec(0.0f, push, 0.0f, 1.0f).Store(base.r3);
			const float angle = static_cast<float>(m_age * setup->m_rotationsPerSecond + static_cast<int>(i) * 2.0943952f);
			SlMatrix4A spun;
			Local_RotateMatrixZ(base.AsMatrix4(), angle, spun.AsMatrix4());
			SlVector4 cross;
			SlVector4 basis;
			rocket->GetNearestSplineBasis(&cross, &basis);
			SlMatrix4A offset;
			(SlVec(push, push, push, 1.0f) * SlVec(basis)).Store(offset.r3);
			offset.r3.W() = 1.0f;
			const SlVec b0(identity.r0), b1(identity.r1), b2(identity.r2), b3(offset.r3);
			const SlVec s0(spun.r0), s1(spun.r1), s2(spun.r2), s3(spun.r3);
			const SlMatN turned((SplatW(s0) * b3 + SplatY(s0) * b1) + (SplatZ(s0) * b2 + SplatX(s0) * b0),
				(SplatW(s1) * b3 + SplatY(s1) * b1) + (SplatZ(s1) * b2 + SplatX(s1) * b0),
				(SplatW(s2) * b3 + SplatY(s2) * b1) + (SplatZ(s2) * b2 + SplatX(s2) * b0),
				(SplatW(s3) * b3 + SplatY(s3) * b1) + (SplatZ(s3) * b2 + SplatX(s3) * b0));
			const SlVec m0(model.r0), m1(model.r1), m2(model.r2), m3(model.r3);
			const SlMatN placed((SplatW(turned.r0) * m3 + SplatY(turned.r0) * m1) + (SplatZ(turned.r0) * m2 + SplatX(turned.r0) * m0),
				(SplatW(turned.r1) * m3 + SplatY(turned.r1) * m1) + (SplatZ(turned.r1) * m2 + SplatX(turned.r1) * m0),
				(SplatW(turned.r2) * m3 + SplatY(turned.r2) * m1) + (SplatZ(turned.r2) * m2 + SplatX(turned.r2) * m0),
				(SplatW(turned.r3) * m3 + SplatY(turned.r3) * m1) + (SplatZ(turned.r3) * m2 + SplatX(turned.r3) * m0));
			SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node);
			placed.Store(transform->m_local);
			transform->m_bLocalChanged = 1;
			transform->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				CopyMatrix(transform->m_initialMatrix, transform->m_local);
			}
		}
	}
	else if (kind == ::kWPN_ARENA_NON_HOMING_ROCKET)
	{
		for (int i = 0; i != 2; ++i)
		{
			SeNodeBase* const node = m_sceneNodes[i];
			if (node == 0)
			{
				continue;
			}
			SlMatrix4A base;
			base.r0 = identity.r0;
			base.r1 = identity.r1;
			base.r2 = identity.r2;
			const float half = 0.5f;
			SlVec(0.0f, half, 0.0f, 1.0f).Store(base.r3);
			const float angle = static_cast<float>(m_age * 18.849556f + i * static_cast<double>(kPi));
			SlMatrix4A spun;
			Local_RotateMatrixZ(base.AsMatrix4(), angle, spun.AsMatrix4());
			const SlVec s0(spun.r0), s1(spun.r1), s2(spun.r2), s3(spun.r3);
			const SlVec m0(model.r0), m1(model.r1), m2(model.r2), m3(model.r3);
			const SlMatN placed((SplatW(s0) * m3 + SplatY(s0) * m1) + (SplatZ(s0) * m2 + SplatX(s0) * m0),
				(SplatW(s1) * m3 + SplatY(s1) * m1) + (SplatZ(s1) * m2 + SplatX(s1) * m0),
				(SplatW(s2) * m3 + SplatY(s2) * m1) + (SplatZ(s2) * m2 + SplatX(s2) * m0),
				(SplatW(s3) * m3 + SplatY(s3) * m1) + (SplatZ(s3) * m2 + SplatX(s3) * m0));
			SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node);
			placed.Store(transform->m_local);
			transform->m_bLocalChanged = 1;
			transform->SignalDirty();
			if (SeNodeBase::ms_SystemIsInEditMode != 0)
			{
				CopyMatrix(transform->m_initialMatrix, transform->m_local);
			}
		}
	}
	else
	{
		for (unsigned int i = 0; i != 3; ++i)
		{
			SeNodeBase* const node = m_sceneNodes[i];
			if (node != 0)
			{
				SeInstanceTransformNode* const transform = static_cast<SeInstanceTransformNode*>(node);
				SlMatN(SlVec(model.r0), SlVec(model.r1), SlVec(model.r2), SlVec(model.r3)).Store(transform->m_local);
				transform->m_bLocalChanged = 1;
				transform->SignalDirty();
				if (SeNodeBase::ms_SystemIsInEditMode != 0)
				{
					CopyMatrix(transform->m_initialMatrix, transform->m_local);
				}
			}
		}
	}
	if (m_type == KWPN_1ST_PLACE_ATTACK)
	{
		noAudioTransform = 1;
	}
	SeAudio_Wwise_ParamControl_InstanceNode* const audio = m_pAudio;
	if (audio != 0 && noAudioTransform == 0)
	{
		CopyMatrix(audio->m_world, model.AsMatrix4());
		audio->SignalDirty();
		m_pAudio->OnUpdateWorldTransform();
	}
}

// SetupWeaponObject: the type's behaviour object constructed in place in the shared block
//: the rockets (the all star rocket for 0x10), the machine gun, the boost, the shields,
// the mines (the all star mine for 0x19, the firework for 0x1A, the pursuit mine for 0x27), the
// blasts (the all star blast for 0x1F), the UFO, the 1st place attack, the RC vehicle and the
// explosions. 0 for a type without one; 1 otherwise (also when there is no block).

int WeaponObject::SetupWeaponObject(WeaponType type)
{
	void* const block = m_pLaunchBlock;
	switch (type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
	case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT:
	case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET:
	case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT:
		if (block != 0)
		{
			new (block) WeaponObject_Rocket();
		}
		return 1;
	case ::kWPN_AIR_MACHINEGUN:
		if (block != 0)
		{
			new (block) WeaponObject_MachineGun();
		}
		return 1;
	case ::kWPN_ROCKET_ALLSTAR:
		if (block != 0)
		{
			new (block) WeaponObject_AllStarRocket();
		}
		return 1;
	case ::kWPN_BOOST:
		if (block != 0)
		{
			new (block) WeaponObject_Boost();
		}
		return 1;
	case ::kWPN_SHIELD: case ::kWPN_SUPER_GLOVE:
		if (block != 0)
		{
			new (block) WeaponObject_Shield();
		}
		return 1;
	case ::kWPN_MINE:
		if (block != 0)
		{
			new (block) WeaponObject_Mine();
		}
		return 1;
	case ::kWPN_MINE_ALLSTAR:
		if (block != 0)
		{
			new (block) WeaponObject_AllStarMine();
		}
		return 1;
	case ::kWPN_FIREWORK:
		if (block != 0)
		{
			new (block) WeaponObject_Firework();
		}
		return 1;
	case ::kWPN_BLAST:
		if (block != 0)
		{
			new (block) WeaponObject_Blast();
		}
		return 1;
	case ::kWPN_BLAST_ALLSTAR:
		if (block != 0)
		{
			new (block) WeaponObject_AllStarBlast();
		}
		return 1;
	case ::kWPN_WARP:
		if (block != 0)
		{
			new (block) WeaponObject_UFO();
		}
		return 1;
	case KWPN_1ST_PLACE_ATTACK:
		if (block != 0)
		{
			new (block) WeaponObject_1stPlaceAttack();
		}
		return 1;
	case KWPN_RC_HOMING_MISSILE:
		if (block != 0)
		{
			new (block) WeaponObject_RCHomingMissile();
		}
		return 1;
	case ::kWPN_PURSUIT:
		if (block != 0)
		{
			new (block) WeaponObject_Pursuit();
		}
		return 1;
	case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET:
	case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		if (block != 0)
		{
			new (block) WeaponObject_Explosion();
		}
		return 1;
	default:
		return 0;
	}
}

// 0x006C6390: stops every animation stream under a model's animator
void StopAllAnimations(SeInstanceEntityNode* model)
{
	if (model == 0)
	{
		return;
	}
	const SePtr<SeGraphNode > held(model->FindFirstDecendantInternalThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI).Get());
	SeGraphNode* const animator = held.Get();
	if (animator == 0)
	{
		return;
	}
	for (SeGraphNode* stream = animator->m_pFirstChild; stream != 0; stream = stream->m_pNextSibling)
	{
		if (stream->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0)
		{
			SeInstanceAnimationStreamNode* const animation = static_cast<SeInstanceAnimationStreamNode*>(stream);
			animation->Stop();
			animation->OnStopTrigger();
		}
	}
}

// CreateModelInstance: the rockets (0..2, 4..6, 8, 0xB, 0xF) and mine 0x1A have a model: its
// definition is looked up in the entity manager by hash and instanced
// into the scene nodes -- three for the spinning rockets, two for the homing ones (which never
// reach here on PC; the type list checks them anyway), one otherwise -- each with its animation
// streams stopped; then the weapon is added to the world. The two model hashes are globals
// (names descriptive).
void WeaponObject::CreateModelInstance(int type)
{
	SeDefinitionNode* definition;
	switch (type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT:
	case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_ENEMY_LASER:
		definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WeaponObject_RocketModelHash).Get();
		break;
	case ::kWPN_FIREWORK:
		definition = SeEntityManager::ms_pSE_RTTI_SINGLETON->FindDefinition(g_WeaponObject_MineModelHash).Get();
		break;
	default:
		return;
	}
	if (definition == 0)
	{
		return;
	}
	if (type == ::kWPN_TORPEDO || type == ::kWPN_TORPEDO_ALT || type == ::kWPN_ARENA_TORPEDO || type == ::kWPN_ROCKET ||
		type == ::kWPN_ROCKET_ALT || type == ::kWPN_ARENA_ROCKET || type == ::kWPN_FLIPPY || type == ::kWPN_FLIPPY_ALT)
	{
		for (unsigned int i = 0; i < 3; ++i)
		{
			m_sceneNodes[i] = SePtr<SeNodeBase >(definition->Instance(0, 0, 1));
			StopAllAnimations(static_cast<SeInstanceEntityNode*>(m_sceneNodes[i].Get()));
		}
	}
	else if (type == ::kWPN_NON_HOMING_ROCKET || type == ::kWPN_NON_HOMING_ROCKET_ALT ||
		type == ::kWPN_WATER_ICE_CANNON || type == ::kWPN_WATER_ICE_CANNON_ALT ||
		type == ::kWPN_ARENA_NON_HOMING_ROCKET || type == ::kWPN_AIR_ICE_CANNON || type == ::kWPN_AIR_ICE_CANNON_ALT)
	{
		for (unsigned int i = 0; i < 2; ++i)
		{
			m_sceneNodes[i] = SePtr<SeNodeBase >(definition->Instance(0, 0, 1));
			StopAllAnimations(static_cast<SeInstanceEntityNode*>(m_sceneNodes[i].Get()));
		}
	}
	else
	{
		m_sceneNodes[0] = SePtr<SeNodeBase >(definition->Instance(0, 0, 1));
	}
	AddToWorld();
}

// RessolveCollision: a racer's body touched the weapon -- mines hitting their owner tell the mine; a racer other than the owner and
// target (or the owner once the weapon is armed, for mines, the UFO and explosion 0x29; and always for the 1st place attack) that has
// not been hit yet and is local is hit now (local only weapons) or through the network collision manager. HandleCollisionWithSurface:
// the surface response by type. PickRandomSafeRacingLineForDriveMode: a safe racing line near the weapon for a vehicle mode, relaxing
// the flags step by step; or the owner's current line when asked. GetWeaponObjectSetup: the rocket's or mine's common setup, or a
// default one (a function-local static with a guard).
// IsTypeContinualFiring is called here with the weapon type (the header inline WeaponManager::IsTypeContinualFiring).
void WeaponObject::RessolveCollision(const SlBody* body)
{
	if (body == 0)
	{
		return;
	}
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
	if (racer == 0)
	{
		return;
	}
	if ((m_type == ::kWPN_MINE || m_type == ::kWPN_MINE_ALLSTAR || m_type == ::kWPN_FIREWORK || m_type == ::kWPN_PURSUIT) && racer == m_pOwnerRacer)
	{
		m_pMine->OnCollisionWithOwner();
	}
	bool hit = false;
	const int type = m_type;
	if ((racer != m_pOwnerRacer && racer != m_pTarget)
		|| ((type == ::kWPN_EXPLOSION_BOMB || (type == 0x18 || type == 0x19 || type == 0x1A || type == 0x27) || type == ::kWPN_WARP) && m_age0 > m_armTime)
		|| type == KWPN_1ST_PLACE_ATTACK)
	{
		hit = true;
	}
	const int kind = m_type;
	if (kind == ::kWPN_PURSUIT || !hit || HasCollidedWithRacerBefore(racer) != 0 || racer->IsLocallyControlled() == 0)
	{
		return;
	}
	if (WeaponManager::IsTypeContinualFiring(kind) != 0)
	{
		OnCollisionNetMessage(racer);
		return;
	}
	if (AllowCollisionWithRacer(racer) != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.SendNetMessage_PhantomRacerCollision(NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON,
			&m_collision, racer,
			s_WeaponTypeNames[m_type]);
	}
}

void WeaponObject::Update(float dt)
{
	m_age -= dt;
	m_age0 += dt;
	switch (m_type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER: case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT:
		m_pRocket->Update(dt);
		break;
	case ::kWPN_AIR_MACHINEGUN:
		m_pMachineGun->Update(dt);
		break;
	case ::kWPN_BOOST:
		m_pBoost->Update(dt);
		break;
	case ::kWPN_SHIELD: case ::kWPN_SUPER_GLOVE:
		m_pShield->Update(dt);
		break;
	case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
		m_pMine->Update_Mine(dt);
		break;
	case ::kWPN_BLAST: case ::kWPN_BLAST_ALLSTAR:
		m_pBlast->Update(dt);
		for (int i = 0; i < m_numHitRacers; ++i)
		{
			Racer* const victim = m_pHitRacers[i];
			if (victim == 0)
			{
				continue;
			}
			WeaponEffect_Blast* const blast = static_cast<WeaponEffect_Blast*>(victim->m_services.GetService(ServiceHash_EFFECT_BLAST));
			if (blast != 0)
			{
				blast->m_blastOrigin = m_pBlast->GetPosition();
			}
		}
		break;
	case ::kWPN_WARP:
		m_pUFO->Update(dt);
		break;
	case KWPN_1ST_PLACE_ATTACK:
		m_pFirstPlace->Update(dt);
		break;
	case KWPN_RC_HOMING_MISSILE:
		m_pRCVehicle->Update_RCHomingMissile(dt);
		break;
	case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET: case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		m_pExplosion->Update(dt);
		break;
	default:
		break;
	}
	SetModelTransform();
	UpdateWeaponBlocking();
	if (m_launchedHolding != 0 && m_holdingDrift != 0)
	{
		m_holdingDrift = m_pOwnerRacer->IsHoldingDrift();
	}
	Siff::NavData::NavRacingLine* const line = m_tracker.m_location.m_pLine;
	if (m_pOwnerRacer != 0 && line != 0 && line != m_pNetRacingLine)
	{
		if (m_pOwnerRacer->IsLocallyControlled())
		{
			RaceHandler::m_pWorld->m_pWeaponManager->SendNetMessage_WeaponChangeNavLine(this, line);
		}
	}
}

// Init: a weapon from its launch properties -- owner, target, position, type, and the rest copied in; scale 1, ten seconds to live.
// Rockets of the counted kinds bump the owner's player stats. The type's behaviour object is pointed back at the weapon and
// initialised. Weapons that do not play their own launch sounds get the launch sound on the racer (when it was launched by a racer
// as a non-mine, or the launcher fired it, or it has a delay) and the weapon's own launch event (PlaySound(2, ...)). The audio
// instance is put at the weapon's position.
void WeaponObject::Init(WeaponLaunchProperties* props)
{
	m_pOwnerRacer = props->m_pRacer;
	m_pTarget = props->m_pTarget;
	m_position = props->m_position;
	m_type = props->m_type;
	m_surfaceType = props->m_surface;
	m_launcherSlot = static_cast<unsigned int>(props->m_alternate);
	m_launchDeflector = props->m_flags;
	m_pLastDeflector = props->m_pOther;
	m_extra0 = static_cast<unsigned int>(props->m_variant);
	m_scale = 1.0f;
	m_launchGroup = static_cast<unsigned int>(props->m_launchGroup);
	m_age = 10.0f;
	m_age0 = 0.0f;
	const int launchType = m_type;
	if ((m_launcherSlot != 0 && (launchType == ::kWPN_FLIPPY_ALT || launchType == KWPN_RC_HOMING_MISSILE)) ||
		launchType == 0x18 || launchType == 0x1A || launchType == 0xE || launchType == 0xC || launchType == 9 || launchType == 10 || launchType == 0xD || launchType == 0x13)
	{
		++m_pOwnerRacer->m_pRacerStats->m_weaponsFired;
	}
	if (m_pOwnerRacer != 0)
	{
		m_driveMode = static_cast<::eDriveMode>(m_pOwnerRacer->GetDriveMode(1));
	}
	SlSimdMath::SlVector4 direction;
	direction = props->m_direction;
	int ownSounds = 0;
	bool launchEvent = false;
	switch (m_type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT: case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER: case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT: case ::kWPN_AIR_ICE_CANNON_ALT:
		m_pRocket->SetWeaponObject(this);
		m_pRocket->Init_Rocket(props, &direction);
		m_collision.InitCollision(kCollisionMask);
		if (m_type == ::kWPN_ROCKET_ALLSTAR && m_pOwnerRacer != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Extra_4, ::kWPN_ROCKET_ALLSTAR, m_pOwnerRacer, 0, 1);
		}
		break;
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
	{
		m_pRocket->SetWeaponObject(this);
		m_pRocket->Init_Rocket(props, &direction);
		m_collision.InitCollision(kCollisionMask);
		ownSounds = 1;
		Racer* const owner = m_pOwnerRacer;
		if (owner != 0)
		{
			// humans hear the launch, the AI's launch is the warning sound
			if (owner->IsHumanControlled())
			{
				RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Appear, m_type, owner, 0, 1);
			}
			else
			{
				RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Extra_1, m_type, owner, 0, 1);
			}
		}
		launchEvent = true;
		break;
	}
	case ::kWPN_AIR_MACHINEGUN:
		m_pMachineGun->m_pWeapon = this;   // WeaponObject_MachineGun::SetWeaponObject (folded)
		m_pMachineGun->Init(props);
		ownSounds = 1;
		break;
	case ::kWPN_BOOST:
		m_pBoost->m_pWeaponObject = this;        // WeaponObject_Boost::SetWeaponObject (folded)
		m_pBoost->Init_Boost(m_type, props->m_shots);
		ownSounds = 1;
		break;
	case ::kWPN_SHIELD: case ::kWPN_SUPER_GLOVE:
		m_pShield->m_pWeapon = this;
		m_pShield->Init_Shield(props);
		break;
	case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
		m_pMine->SetWeaponObject(this);
		m_pMine->Init_Mine(props, &direction);
		m_collision.InitCollision(kCollisionMask);
		if (m_type == ::kWPN_MINE_ALLSTAR && m_pOwnerRacer != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Extra_4, ::kWPN_MINE_ALLSTAR, m_pOwnerRacer, 0, 1);
		}
		break;
	case ::kWPN_BLAST: case ::kWPN_BLAST_ALLSTAR:
		m_pBlast->m_pWeaponObject = this;     // WeaponObject_Blast::SetWeaponObject (folded)
		m_pBlast->Init_Blast(props);
		ownSounds = 1;
		break;
	case ::kWPN_WARP:
		m_pUFO->SetWeaponObject(this);
		m_pUFO->Init_UFO(props, 0);
		m_collision.InitCollision(kCollisionMask);
		ownSounds = 1;
		break;
	case KWPN_1ST_PLACE_ATTACK:
		m_pFirstPlace->m_pWeapon = this;    // WeaponObject_1stPlaceAttack::SetWeaponObject (folded)
		m_pFirstPlace->Init(props);
		m_collision.InitCollision(kCollisionMask);
		ownSounds = 1;
		break;
	case KWPN_RC_HOMING_MISSILE:
	{
		m_pRCVehicle->SetWeaponObject(this);
		m_pRCVehicle->Init_RCHomingMissile(props);
		m_collision.InitCollision(kCollisionMask);
		ownSounds = 1;
		if (m_pAudio != 0 && m_pOwnerRacer != 0)
		{
			// the vehicle sound follows the owner's vehicle mode
			switch (m_pOwnerRacer->m_driveMode)
			{
			case ::eDriveMode_Car:
				m_pAudio->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Car));
				break;
			case ::eDriveMode_Plane:
				m_pAudio->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Plane));
				break;
			case ::eDriveMode_Boat:
				m_pAudio->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Vehicle_Mode), AudioGameSyncs::GetGameSync(AudioSwitch_Boat));
				break;
			}
		}
		if (m_pOwnerRacer != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Appear, m_type, m_pOwnerRacer, 0, 1);
		}
		launchEvent = true;
		break;
	}
	case ::kWPN_TIME:
	{
		RaceHandler::m_pGameType->TimePickupUsed(m_pOwnerRacer);
		break;
	}
	case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET: case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		m_pExplosion->m_pWeaponObject = this;
		m_pExplosion->Init(props);
		break;
	default:
		break;
	}
	if (launchEvent)
	{
		PlaySound(::kPlay_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	}
	CreateModelInstance(m_type);
	AddEffects(props, direction);
	SeAudio_Wwise_ParamControl_InstanceNode* const audio = m_pAudio;
	if (audio != 0)
	{
		audio->SignalDirty();
		audio->m_world.row[3] = m_position;
		audio->OnUpdateWorldTransform();
	}
	if (ownSounds == 0)
	{
		const unsigned int type = static_cast<unsigned int>(props->m_type);
		const bool isMine =
			type == ::kWPN_MINE || type == ::kWPN_MINE_ALLSTAR || type == ::kWPN_FIREWORK || type == ::kWPN_PURSUIT;
		if (props->m_pRacer != 0 && ((type >= 0x14 && !isMine) || props->m_launcher == props->m_shots || props->m_fireDelay > 0.0f)
			&& m_pOwnerRacer != 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySoundOnRacer(::kPlay_Appear, m_type, m_pOwnerRacer, 0, 1);
		}
		PlaySound(::kPlay_ActiveLoop, AudioNodesType_Weapon, 0, 1);
	}
	if (m_pOwnerRacer != 0)
	{
		m_pOwnerRacer->PostRumbleEvent(::kPlay_Rumble_Level_1, 0);
	}
	m_launchedHolding = (m_pOwnerRacer != 0 && m_pOwnerRacer->IsHoldingDrift() != 0);
	m_ownerIsAI = m_pOwnerRacer->m_stuntPressed;
	const WeaponObjectSetup* const setup = GetWeaponObjectSetup();
	m_sinMovement.Initialise(GetWeaponObjectSetup()->m_sinUp, setup->m_sinRight);
}

void WeaponObject::RessolveCollisionForObject(const SlCollisionPoint* point, const SlCollisionObject* object)
{
	if (object == 0 || point == 0)
	{
		return;
	}
	const unsigned int pointFlags = point->m_material[0];
	if ((pointFlags & 0x600000) != 0 && (pointFlags & 0xFF9FFFFF) == 0)
	{
		return;
	}
	const SlBody* const body = object->GetAsPhysicsBody();
	if (body == 0)
	{
		WeaponObjectCollision* const other = static_cast<WeaponObjectCollision*>(object->m_pListener);
		if (other == 0 || other == &m_collision)
		{
			return;
		}
		const unsigned int flags = object->m_pShape->m_collisionType;
		if ((flags & 0x80) != 0)
		{
			RessolveCollisionWithWeapon(other);
			return;
		}
		if ((flags & 0x1000) == 0)
		{
			return;
		}
		TriggerPhantomCollisionListener* const trigger = reinterpret_cast<TriggerPhantomCollisionListener*>(other);
		const int type = m_type;
		if (type == KWPN_RC_HOMING_MISSILE)
		{
			m_pRCVehicle->HitTriggerPhantom(trigger);
		}
		else if (type == KWPN_1ST_PLACE_ATTACK)
		{
			m_pFirstPlace->HitTriggerPhantom(trigger);
		}
		else if (type == ::kWPN_1ST_PLACE_ATTACK_PROJECTILE)
		{
			m_pRocket->HitTriggerPhantom(trigger);
		}
		const TriggerPhantomInstanceNode* const phantom = trigger->m_pObject;
		if (phantom == 0)
		{
			return;
		}
		const unsigned int* const hashes = phantom->m_messageHashes;
		if (hashes == 0)
		{
			return;
		}
		for (unsigned int i = 0; i < 8; ++i)
		{
			const unsigned int hash = hashes[i];
			if (hash == HASH_TimedTeleport || hash == kTrigger_KillWeaponAlt)
			{
				m_age = -1.0f;
			}
		}
		return;
	}
	const unsigned int bodyFlags = body->m_pShape->m_collisionType;
	if ((bodyFlags & 0x10) != 0)
	{
		RessolveCollision(body);
		return;
	}
	if ((bodyFlags & 2) == 0 || AllowCollisionWithSurface() == 0)
	{
		return;
	}
	if ((pointFlags & 4) == 0)
	{
		if (m_surfaceType == WeaponSurfaceTypes_Air)
		{
			HandleCollisionWithSurface(*point, *object);
		}
		else if ((pointFlags & 0x20) != 0 && m_type == KWPN_RC_HOMING_MISSILE)
		{
			m_age = -1.0f;
		}
	}
	else if (m_surfaceType != WeaponSurfaceTypes_Air)
	{
		HandleCollisionWithSurface(*point, *object);
	}
}

void WeaponObject::DestroyWeaponObject(WeaponType type)
{
	switch (type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
	case ::kWPN_TORPEDO: case ::kWPN_TORPEDO_ALT: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_HOMINGBOLT:
	case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET:
	case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ENEMY_LASER: case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT:
	case ::kWPN_AIR_ICE_CANNON_ALT:
		m_pRocket->~WeaponObject_Rocket();
		break;
	case ::kWPN_SHIELD: case ::kWPN_SUPER_GLOVE:
		m_pShield->~WeaponObject_Shield();
		break;
	case ::kWPN_MINE:
		m_pMine->~WeaponObject_Mine();
		break;
	case ::kWPN_PURSUIT:
		m_pMine27->~WeaponObject_Mine();
		break;
	case ::kWPN_FIREWORK:
		m_pMine1A->~WeaponObject_Mine();
		break;
	case ::kWPN_BLAST:
		m_pBlast->~WeaponObject_Blast();
		break;
	case ::kWPN_WARP:
		m_pUFO->~WeaponObject_UFO();
		break;
	case KWPN_RC_HOMING_MISSILE:
		m_pRCVehicle->~WeaponObject_RCHomingMissile();
		break;
	case ::kWPN_AIR_MACHINEGUN:
		m_pMachineGun->~WeaponObject_MachineGun();
		break;
	case ::kWPN_MINE_ALLSTAR:
		m_pMine->~WeaponObject_Mine();
		break;
	case ::kWPN_ROCKET_ALLSTAR:
		m_pRocket->~WeaponObject_Rocket();
		break;
	case ::kWPN_BLAST_ALLSTAR:
		m_pBlast->~WeaponObject_Blast();
		break;
	case ::kWPN_EXPLOSION_BOMB: case ::kWPN_EXPLOSION_ROCKET: case ::kWPN_EXPLOSION_NON_HOMING_ROCKET:
	case ::kWPN_EXPLOSION_PUFFERFISH: case ::kWPN_EXPLOSION_ALL_STAR_ROCKET: case ::kWPN_EXPLOSION_ALL_STAR_MINE:
		m_pExplosion->~WeaponObject_Explosion();
		break;
	default:
		break;
	}
}

WeaponObject::~WeaponObject()
{
	OnDestroy(0);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world
		.Remove(&m_ray);
	SlBody* const body = m_pPhysicsBody;
	if (body != 0)
	{
		body->SetActive(false);
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(m_pPhysicsBody);
		SlBody* const owned = m_pPhysicsBody;
		if (owned != 0)
		{
			owned->~SlBody();
			SlPhysicsAllocator::ms_pFreeFunc(owned);
		}
		m_pPhysicsBody = 0;
	}
	void* const launchBlock = m_pLaunchBlock;
	m_pAudio = 0;
	m_pNetRacingLine = 0;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	g_pGlobalAllocator->Free(launchBlock, 1);
}

void WeaponObject::OnDestroy(unsigned int flags)
{
	Destroy(flags);
	m_collision.OnDelete();
	SlBody* const body = m_pPhysicsBody;
	if (body != 0)
	{
		body->SetShape(0);
	}
	RemoveFromWorld();
	for (unsigned int i = 0; i < 3; ++i)
	{
		SeNodeBase* const node = m_sceneNodes[i];
		if (node != 0)
		{
			static_cast<SeGraphNode*>(node)->RemoveFromGraph(1);
		}
		SeNodeRelease::Release(m_sceneNodes[i]);
	}
	m_pNetRacingLine = 0;
	DestroyWeaponObject(m_type);
	m_type = static_cast<WeaponType>(-1);
}

void WeaponObject::ApplyFullWeaponEffect(Racer* racer, ::status_type status, SlowdownSeverity severity,
	const SlSimdMath::SlVector4& position,
	const SlSimdMath::SlVector4& direction, unsigned int force, Racer* attacker)
{
	if (racer == 0)
	{
		return;
	}
	if (force == 0 && (status == ::status_None || racer->CanBeAffectedBy(status) == 0))
	{
		return;
	}
	racer->m_hitByWeapon = 1;
	racer->m_hitTimer0 = 0.0f;
	racer->m_hitTimer1 = 0.0f;
	const unsigned int hash = static_cast<unsigned int>(GetWeaponEffectHash(status));
	::WeaponEffect_Base* const service = static_cast<::WeaponEffect_Base*>(racer->m_services.GetService(hash));
	if (service == 0)
	{
		return;
	}
	SlowdownOriginator cause = SlowdownOriginator_None;
	if (attacker != 0)
	{
		const int control = attacker->m_control;
		cause = (control == EControlType_AI || control == EControlType_RemoteAI) ? SlowdownOriginator_AI : SlowdownOriginator_Human;
	}
	service->SetSlowdownSeverity(severity, cause);
	service->SetStatusEffect(status);
	racer->m_services.ActivateService(hash);
	service->m_origin = position;
	service->m_direction = direction;
	Message* const message = ::MessageManager::Send(MSG_SET_COOLDOWN_EFFECT, 0, &RaceHandler::m_RaceDirector, 0, 1);
	message->m_racerHit.m_severity = severity.m_value;
	message->m_racerHit.m_pVictim = racer;
	message->m_racerHit.m_pAttacker = attacker;
}

// a rocket that can still be cancelled, or a chasing RC homing missile
int WeaponObject::CanBeCancelled() const
{
	if (IsTypeRocket(m_type) != 0 && m_pRocket->CanBeCancelled())
	{
		return 1;
	}
	return m_type == KWPN_RC_HOMING_MISSILE && m_pRCVehicle->IsChasing() != 0;
}
