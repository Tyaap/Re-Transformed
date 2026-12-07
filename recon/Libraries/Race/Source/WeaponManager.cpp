#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "NetCollisionManager.h"
#include "NetMessage_ChangeNavLine.h"
#include "NetMessage_DestroyWeapon.h"
#include "NetMessage_DetonateWeapon.h"
#include "NetMessage_EvadeWeapon.h"
#include "NetMessage_RacerCollision.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "RaceNetMessageFactory.h"
#include "RaceNetworkManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacingGame/WeaponHelpers.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "WeaponObjectCollision.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Mine.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_RCHomingMissile.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Rocket.h"
#include "WeaponSetupManager.h"
#include "WeaponSetup_Mine.h"
#include "WeaponSetup_RCHomingMissile.h"
#include "WeaponSetup_Rocket.h"
#include "Libraries/Race/Source/RacingGame/WeaponTargetAquisition.h"
#include "World.h"
#include "NetCollidableObject.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Race/Source/RacingGame/SmsMsgParam.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "Inventory.h"
#include "ServiceList.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Shield.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"

#include <stdio.h>
#include "NetMessage_LaunchWeapon.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/RacingGame/AllStarCoinManager.h"
#include "NetMessage_GenericCollidable.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Blast.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_1stPlaceAttack.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "SuMTRand.h"
#include "Libraries/StatManager/Common/Source/StatManager.h"
#include "Libraries/StatManager/Common/Source/StatSimple.h"
#include "User.h"

#include "Libraries/Race/Source/RacingGame/ShieldManager.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace Siff { namespace NavData { class NavRacingLine; }}

WeaponSetupManager* WeaponManager::m_weaponSetupManager;  // 0x00BCF940

namespace
{
	typedef WeaponFixedPoolItem<WeaponObject> PoolEntry;

	const unsigned int kNumRocketTypes = 0x14;
	// GetMineSetup / GetBlastSetup return the surface's setup untyped

	const int kNoTarget = 10;

	const unsigned int kAllWeaponTypes = kWPN_MAX_TYPES;
	const unsigned int kNoMoreWeapons = 0x20;

	const unsigned int kLaunchFlag_Network = 4;
	const unsigned int kNumLaunches = 10;

	const unsigned int kRacerFlags_NoWeapons = 0x0A000000;
}

// Telling the other players a weapon has (or has not) gone off: the race network manager's message
// factory makes message 0x1E (detonate weapon), which gets the weapon's network object (found by the
// weapon's collision listener in the weapon list of the network collision manager; the message keeps it),
// the flag, and the sender (Send(message, 0)) sends it.

extern const char* g_WeaponTypeNames[48] = { "kWPN_ROCKET", "kWPN_ROCKET_ALT", "kWPN_ARENA_ROCKET", "kWPN_1ST_PLACE_ATTACK_PROJECTILE", "kWPN_TORPEDO", "kWPN_TORPEDO_ALT", "kWPN_ARENA_TORPEDO", "kWPN_AIR_MACHINEGUN", "kWPN_AIR_HOMINGBOLT", "kWPN_NON_HOMING_ROCKET", "kWPN_NON_HOMING_ROCKET_ALT", "kWPN_ARENA_NON_HOMING_ROCKET", "kWPN_WATER_ICE_CANNON", "kWPN_WATER_ICE_CANNON_ALT", "kWPN_AIR_ICE_CANNON", "kWPN_ENEMY_LASER", "kWPN_ROCKET_ALLSTAR", "kWPN_FLIPPY", "kWPN_FLIPPY_ALT", "kWPN_AIR_ICE_CANNON_ALT", "KWPN_MAX_ROCKET_VARIENTS", "kWPN_ALLSTAR", "kWPN_BOOST", "kWPN_SHIELD", "kWPN_MINE", "kWPN_MINE_ALLSTAR", "kWPN_FIREWORK", "kWPN_WATER_WAVEPUSH", "kWPN_STARPOWERBOOST", "kWPN_SHOWBOAT", "kWPN_BLAST", "kWPN_BLAST_ALLSTAR", "kWPN_WARP", "kWPN_CHARGELASER", "KWPN_1ST_PLACE_ATTACK", "kWPN_NON_HOMING_STICKY", "KWPN_RC_HOMING_MISSILE", "kWPN_TIME", "kWPN_SUPER_GLOVE", "kWPN_PURSUIT", "kWPN_MAX_TYPES", "kWPN_EXPLOSION_BOMB", "kWPN_EXPLOSION_ROCKET", "kWPN_EXPLOSION_NON_HOMING_ROCKET", "kWPN_EXPLOSION_PUFFERFISH", "kWPN_EXPLOSION_ALL_STAR_ROCKET", "kWPN_EXPLOSION_ALL_STAR_MINE", "weapons\\weapons" }; // 0x00B69318 (descriptive name)
// the weapon setups' names by WeaponType, this file's own copy (WeaponSetupManager has g_WeaponSetupTypeNames)
static const char* s_WeaponManager_WeaponSetupNames[47] =
{
	"Rocket", "RocketAlt", "ArenaRocket", "FirstPlaceAttackProjectile", "Torpedo", "TorpedoAlt",
	"ArenaTorpedo", "MachineGun", "AirHomingBolt", "IceCannon", "IceCannonAlt", "ArenaNonHomingRocket",
	"WaterIceCannon", "WaterIceCannonAlt", "AirIceCannon", "EnemyLaser", "AllStarEggmanRocket", "Flippy",
	"Flippy_Alt", "AirIceCannonAlt", "", "AllStar", "Boost", "Shield",
	"Mine", "AllStarMine", "Firework", "WaterWavePush", "StarPowerBoost", "ShowBoat",
	"Blast", "AllStarBlast", "Warp", "ChargeLaser", "FirstPlaceAttack", "NonHomingSticky",
	"RCHomingMissile", "Time", "SuperGlove", "Pursuit", "", "Bomb_Explosion",
	"Rocket_Explosion", "Non_Homing_Rocket_Explosion", "Mine_Explosion", "AllStarRocketExplosion", "AllStarMineExplosion"
};    // 0x00B693D8 (descriptive name)

static int stopped;                                                 // 0x00BCF944 ("stopped", a static of the file)

// WeaponFixedPool<WeaponObject>::GetNextInUseObject is the shield's "can this weapon be absorbed"
// test: not the types 3, 0x10, 0x15, 0x19, 0x1F, 0x20, 0x22 and 0x2C, type 0x1E only from another racer.

unsigned int g_NetCollisionManager_SessionKey;                               // 0x00BCF988

float g_WeaponManager_DefaultReloadTime[3] = { 0.0f, 0.001f, 0.0f };                          // 0x00B69494  per drive mode (car, plane, boat)

float WeaponManager::m_fPushAndHoldTriggerTime = 0.5f;           // 0x00B69518

// the two unique weapons (one per owner, extended instead of fired again): defined here in the
// original, among the WeaponObject type tests
int WeaponManager::IsUniqueWeapon(unsigned int type)
{
	if (type != ::kWPN_SHIELD && type != ::kWPN_SUPER_GLOVE)
	{
		return 0;
	}
	return 1;
}

void WeaponManager::CreateSetupManager()
{
	if (m_weaponSetupManager == 0)
	{
		m_weaponSetupManager = new (0x10) WeaponSetupManager();
	}
}

void WeaponManager::Serialise()
{
	if (m_weaponSetupManager != 0)
	{
		m_weaponSetupManager->Create();
		m_weaponSetupManager->Serialise("WeaponManager");
	}
}

// whether a weapon type fires continually: none does on this platform
int WeaponManager::IsTypeContinualFiring(int)
{
	return 0;
}

// a shield's "can this weapon be absorbed" test
bool WeaponManager::ShieldCanCollectWeapon(int type, unsigned int fromOwner)
{
	switch (type)
	{
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
	case ::kWPN_ROCKET_ALLSTAR:
	case ::kWPN_ALLSTAR:
	case ::kWPN_MINE_ALLSTAR:
	case ::kWPN_BLAST_ALLSTAR:
	case ::kWPN_WARP:
	case KWPN_1ST_PLACE_ATTACK:
	case ::kWPN_EXPLOSION_PUFFERFISH:
		return false;
	case ::kWPN_BLAST:
		return fromOwner == 0;
	default:
		return true;
	}
}

int WeaponManager::GetMinConcurrentShotsForWeapon(WeaponType weapon, const Racer* racer)
{
	const unsigned int type = static_cast<unsigned int>(weapon);
	if (type < kNumRocketTypes)
	{
		return WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, const_cast<Racer*>(racer))->m_minConcurrentShots;
	}
	if (WeaponObject::IsTypeMine(static_cast<int>(type)) != 0)
	{
		return WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(weapon, WeaponHelpers::GetSurfaceTypeFromDriveMode(racer), racer)->m_minConcurrentShots;
	}
	if (WeaponObject::IsTypeBlast(static_cast<int>(type)) != 0)
	{
		return WeaponHelpers::GetWeaponSetupManager()->GetBlastSetup(weapon, WeaponHelpers::GetSurfaceTypeFromDriveMode(racer), racer)->m_minConcurrentShots;
	}
	return 1;
}

int WeaponManager::GetMaxConcurrentShotsForWeapon(WeaponType weapon, const Racer* racer)
{
	const unsigned int type = static_cast<unsigned int>(weapon);
	if (type < kNumRocketTypes)
	{
		return WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, const_cast<Racer*>(racer))->m_maxConcurrentShots;
	}
	if (WeaponObject::IsTypeMine(static_cast<int>(type)) != 0)
	{
		return WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(weapon, WeaponHelpers::GetSurfaceTypeFromDriveMode(racer), racer)->m_maxConcurrentShots;
	}
	if (WeaponObject::IsTypeBlast(static_cast<int>(type)) != 0)
	{
		return WeaponHelpers::GetWeaponSetupManager()->GetBlastSetup(weapon, WeaponHelpers::GetSurfaceTypeFromDriveMode(racer), racer)->m_maxConcurrentShots;
	}
	if (type != KWPN_RC_HOMING_MISSILE && type != ::kWPN_BOOST)
	{
		return 1;
	}
	return 3;
}

// -1 in the setup means unlimited (9999)
int WeaponManager::GetDefaultShotsForWeapon(WeaponType weapon, const Racer* racer)
{
	const unsigned int type = static_cast<unsigned int>(weapon);
	int shots;
	if (type < kNumRocketTypes)
	{
		shots = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, const_cast<Racer*>(racer))->m_defaultNumShots;
	}
	else if (WeaponObject::IsTypeMine(static_cast<int>(type)) != 0)
	{
		shots = WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(weapon, WeaponHelpers::GetSurfaceTypeFromDriveMode(racer), racer)->m_defaultNumShots;
	}
	else if (WeaponObject::IsTypeBlast(static_cast<int>(type)) != 0)
	{
		shots = WeaponHelpers::GetWeaponSetupManager()->GetBlastSetup(weapon, WeaponHelpers::GetSurfaceTypeFromDriveMode(racer), racer)->m_defaultNumShots;
	}
	else
	{
		return 1;
	}
	if (shots != -1)
	{
		return shots;
	}
	return 9999;
}

void WeaponManager::LaunchEX(WeaponLaunchProperties* launch)
{
	if (launch == 0)
	{
		return;
	}
	RaceNetworkManager* const manager = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	SumoNet::NetMessageManager* const sender = manager->m_pMessageManager;
	const bool network = (launch->m_flags & 4) != 0 || launch->m_pRacer != 0;
	if (manager->m_pMessageFactory == 0 || sender == 0 || !network)
	{
		return;
	}
	NetMessage_LaunchWeapon* const message = static_cast<NetMessage_LaunchWeapon*>(manager->m_pMessageFactory->CreateMessage(RaceNetMessageFactory::kMessage_LaunchWeapon));
	if (message == 0)
	{
		return;
	}
	if ((launch->m_flags & 0xC) == 0)
	{
		launch->m_direction = m_launchers.GetLauncherDirection(launch->m_type, launch->m_pRacer, launch->m_launchGroup);
	}
	m_launchers.UpdateMultiShot(launch);
	message->SetParameters(launch);
	RaceNetDebugPrintf("Sending launch weapon message (%s)...\n", g_WeaponTypeNames[launch->m_type]);
	sender->SendMessage(message, 0);
}

void WeaponManager::SendNetMessage_DestroyWeapon(WeaponObject* weapon, Racer* destroyer)
{
	RaceNetworkManager* const manager = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	RaceNetMessageFactory* const factory = manager->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = manager->m_pMessageManager;
	if (factory == 0 || sender == 0 || weapon == 0)
	{
		return;
	}
	NetCollidable::NetCollidableObject* const collidable = manager->m_collisionManager.FindCollidablePhantomObject(
			NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &weapon->m_collision);
	if (collidable == 0)
	{
		return;
	}
	NetMessage_DestroyWeapon* const message = static_cast<NetMessage_DestroyWeapon*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_DestroyWeapon));
	if (message == 0)
	{
		return;
	}
	message->SetObject(collidable);
	const unsigned int uid = collidable->m_uid.m_value;
	RaceNetDebugPrintf("Sending destroy weapon message for UID %d (%d, %d)...\n", uid, uid & 0xF, uid >> 4);
	if (destroyer != 0)
	{
		RaceNetDebugPrintf("Setting destroyer index: %d\n", destroyer->m_index);
		message->m_pRacer = destroyer;
	}
	sender->SendMessage(message, 0);
}

void WeaponManager::SendNetMessage_EvadeWeapon(Racer* racer, WeaponObject* weapon, unsigned int destroyWeapon, unsigned int evaded)
{
	RaceNetworkManager* const manager = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	RaceNetMessageFactory* const factory = manager->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = manager->m_pMessageManager;
	if (factory == 0 || sender == 0 || racer == 0 || weapon == 0)
	{
		return;
	}
	NetCollidable::NetCollidableObject* const collidable = manager->m_collisionManager.FindCollidablePhantomObject(
			NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &weapon->m_collision);
	if (collidable == 0)
	{
		return;
	}
	NetMessage_EvadeWeapon* const message = static_cast<NetMessage_EvadeWeapon*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_EvadeWeapon));
	if (message == 0)
	{
		return;
	}
	message->SetParameters(racer->m_index, collidable);
	message->m_destroyWeapon = destroyWeapon;
	message->m_evaded = evaded;
	RaceNetDebugPrintf("Sending evade weapon message...\n");
	sender->SendMessage(message, 0);
}

void WeaponManager::NotifyWeaponTypeOfEvadeMessage(WeaponObject* weapon, Racer* racer, unsigned int destroyed, unsigned int award)
{
	if (weapon == 0 || racer == 0)
	{
		return;
	}
	switch (weapon->m_type)
	{
	case ::kWPN_ROCKET:
	case ::kWPN_ROCKET_ALLSTAR:
	case ::kWPN_FLIPPY:
		weapon->m_pRocket->OnRacerEvade(racer, destroyed, award);
		break;
	case KWPN_RC_HOMING_MISSILE:
		weapon->m_pRCVehicle->OnRacerEvade(racer, destroyed, award);
		break;
	default:
		break;
	}
}

void WeaponManager::SendNetMessage_DetonateWeapon(WeaponObject* weapon, unsigned int detonated)
{
	RaceNetworkManager* const manager = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	RaceNetMessageFactory* const factory = manager->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = manager->m_pMessageManager;
	if (weapon == 0 || factory == 0 || sender == 0)
	{
		return;
	}
	NetCollidable::NetCollidableObject* const collidable = manager->m_collisionManager.FindCollidablePhantomObject(
		NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &weapon->m_collision);
	if (collidable == 0)
	{
		return;
	}
	NetMessage_DetonateWeapon* const message = static_cast<NetMessage_DetonateWeapon*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_DetonateWeapon));
	if (message == 0)
	{
		return;
	}
	message->SetObject(collidable);
	message->m_detonated = detonated;
	RaceNetDebugPrintf("Sending detonate weapon message...\n");
	sender->SendMessage(message, 0);
}

// A remote detonate request: only the blast weapon (type 0x1E) reacts to it.
void WeaponManager::OnNetMessage_DetonateWeapon(NetMessage_DetonateWeapon* message)
{
	NetCollidable::NetCollidableObject* const collidable = message->GetObject();
	if (collidable == 0)
	{
		return;
	}
	RaceNetDebugPrintf("Received detonate weapon message...\n");
	SlCollisionListener* const listener = collidable->m_pListener;
	if (listener == 0)
	{
		return;
	}
	WeaponObject* const weapon = static_cast<WeaponObjectCollision*>(listener)->m_pWeapon;
	if (weapon != 0 && weapon->m_type == ::kWPN_BLAST)
	{
		weapon->m_pBlast->OnDetonateRequest(message->m_detonated);
	}
}

// A remote racer's continual firing is kept per racer until its update reads it.
void WeaponManager::OnNetMessage_ContinualFiring(const NetMessage_ContinualFiring* message)
{
	int weaponType;
	int racerId;
	int fire;
	message->GetParameters(weaponType, racerId, fire);
	if (RaceHandler::m_ppCar == 0 || racerId < 0 || racerId >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	const Racer* const racer = RaceHandler::m_ppCar[racerId];
	if (racer != 0)
	{
		WeaponRemoteFiring& firing = m_remoteFiring[racer->m_index];
		firing.m_active = 1;
		firing.m_weaponType = weaponType;
		firing.m_firing = fire;
		firing.m_count = message->GetCount();
	}
}

// A remote racer stopped firing continually.
void WeaponManager::OnNetMessage_EndContinualFiring(Racer* racer)
{
	m_remoteFiring[racer->m_index].m_active = 0;
}

// A remote weapon's new racing line: the weapon the message names (through its collidable's
// listener) follows the line of that index.
void WeaponManager::OnNetMessage_WeaponChangeNavLine(NetMessage_ChangeNavLine* message)
{
	const int lineIndex = message->GetNavLineIndex();
	NetCollidable::NetCollidableObject* const collidable = message->GetWeapon();
	if (collidable == 0)
	{
		return;
	}
	SlCollisionListener* const owner = collidable->m_pListener;
	if (owner == 0)
	{
		return;
	}
	WeaponObject* const weapon = static_cast<WeaponObjectCollision*>(owner)->m_pWeapon;
	if (weapon == 0)
	{
		return;
	}
	weapon->ChangeNetRacingLine(static_cast<unsigned int>(lineIndex));
}

void WeaponManager::SendNetMessage_WeaponChangeTarget(WeaponObject* weapon, Racer* target)
{
	RaceNetworkManager* const manager = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	RaceNetMessageFactory* const factory = manager->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = manager->m_pMessageManager;
	if (factory == 0 || sender == 0 || weapon == 0)
	{
		return;
	}
	NetCollidable::NetCollidableObject* const collidable = manager->m_collisionManager.FindCollidablePhantomObject(
			NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &weapon->m_collision);
	if (collidable == 0)
	{
		return;
	}
	::NetMessage_RacerCollision* const message = static_cast<::NetMessage_RacerCollision*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_WeaponChangeTarget));
	if (message == 0)
	{
		return;
	}
	message->SetParameters(target != 0 ? target->m_index : kNoTarget, collidable);
	RaceNetDebugPrintf("Sending weapon change target message for weapon 0x%x (%s)\n", weapon, g_WeaponTypeNames[weapon->m_type]);
	sender->SendMessage(message, 0);
}

void WeaponManager::OnNetMessage_WeaponChangeTarget(::NetMessage_RacerCollision* message)
{
	int racerId;
	NetCollidable::NetCollidableObject* collidable = 0;
	message->GetParameters(racerId, collidable);

	// ids of 10 and above mean "no target"
	Racer* target = 0;
	if (racerId < 10)
	{
		if (RaceHandler::m_ppCar != 0 && racerId >= 0 && racerId < RaceHandler::m_iNumCarsInRace)
		{
			target = RaceHandler::m_ppCar[racerId];
		}
		else
		{
			target = 0;
		}
	}

	if (collidable == 0)
	{
		return;
	}
	SlCollisionListener* const owner = collidable->m_pListener;
	if (owner == 0)
	{
		return;
	}
	WeaponObject* const weapon = static_cast<WeaponObjectCollision*>(owner)->m_pWeapon;
	if (weapon == 0)
	{
		return;
	}

	RaceNetDebugPrintf("Changing weapon target to racer %d...\n", target == 0 ? 10 : target->m_index);
	if (WeaponObject::IsTypeRocket(weapon->m_type) != 0 || weapon->m_type == ::kWPN_1ST_PLACE_ATTACK_PROJECTILE)
	{
		weapon->m_pRocket->OnChangeTarget(target);
	}
	weapon->m_targetting.OnChangeTarget(target);
}

// whether the weapon is fired backwards by default (the rockets of the second group read the
// flag the other way round)
int WeaponManager::GetWeaponDefaultDirection(WeaponType weapon, WeaponSurfaceTypes surface, Racer* racer, unsigned int& backwards)
{
	const unsigned int type = static_cast<unsigned int>(weapon);
	switch (type)
	{
	case ::kWPN_ROCKET:
	case ::kWPN_ARENA_ROCKET:
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
	case ::kWPN_TORPEDO:
	case ::kWPN_ARENA_TORPEDO:
	case ::kWPN_NON_HOMING_ROCKET:
	case ::kWPN_ARENA_NON_HOMING_ROCKET:
	case ::kWPN_WATER_ICE_CANNON:
	case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_ROCKET_ALLSTAR:
	case ::kWPN_FLIPPY:
		backwards = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, racer)->m_defaultFireFWD;
		return 1;
	case ::kWPN_ROCKET_ALT:
	case ::kWPN_TORPEDO_ALT:
	case ::kWPN_NON_HOMING_ROCKET_ALT:
	case ::kWPN_WATER_ICE_CANNON_ALT:
	case ::kWPN_FLIPPY_ALT:
	case ::kWPN_AIR_ICE_CANNON_ALT:
		backwards = WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, racer)->m_defaultFireFWD ^ 1;
		break;
	case ::kWPN_MINE:
	case ::kWPN_MINE_ALLSTAR:
	case ::kWPN_FIREWORK:
	case ::kWPN_PURSUIT:
		backwards = m_weaponSetupManager->GetMineSetup(weapon, surface, racer)->m_defaultAsForwardStick;
		return 1;
	case KWPN_RC_HOMING_MISSILE:
		backwards = 1;
		return 1;
	}
	return 1;
}

// The aim assist (auto aim) block of the weapon's setup: rockets, the RC missile and the mine types have one.
const WeaponAutoAimSetup* WeaponManager::GetAimAssistSetupPtr(WeaponType type, const Racer* owner)
{
	switch (type)
	{
	case ::kWPN_ROCKET: case ::kWPN_ROCKET_ALT: case ::kWPN_ARENA_ROCKET: case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
	case ::kWPN_TORPEDO: case ::kWPN_ARENA_TORPEDO: case ::kWPN_AIR_MACHINEGUN: case ::kWPN_NON_HOMING_ROCKET:
	case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET: case ::kWPN_WATER_ICE_CANNON:
	case ::kWPN_AIR_ICE_CANNON: case ::kWPN_ROCKET_ALLSTAR: case ::kWPN_FLIPPY:
		return &WeaponHelpers::GetWeaponSetupManager()->GetRocketSetup(type, owner)->m_autoAim;
	case KWPN_RC_HOMING_MISSILE:
	{
		const WeaponSetup_RCHomingMissile* const setup = WeaponObject_RCHomingMissile::GetDefaultSetup();
		if (setup != 0)
		{
			return &setup->m_autoAim;
		}
		break;
	}
	case ::kWPN_MINE: case ::kWPN_MINE_ALLSTAR: case ::kWPN_FIREWORK: case ::kWPN_PURSUIT:
	{
		const WeaponSurfaceTypes surface = WeaponHelpers::GetSurfaceTypeFromDriveMode(owner);
		return &WeaponHelpers::GetWeaponSetupManager()->GetMineSetup(type, surface, owner)->m_autoAim;
	}
	}
	return 0;
}

int WeaponManager::GetMainWeaponTypeForAlt(int type)
{
	switch (type)
	{
	case ::kWPN_ROCKET_ALT:
		return 0;
	case ::kWPN_TORPEDO_ALT:
		return 4;
	case ::kWPN_NON_HOMING_ROCKET_ALT:
		return 9;
	case ::kWPN_WATER_ICE_CANNON_ALT:
		return 0xC;
	case ::kWPN_FLIPPY_ALT:
		return 0x11;
	case ::kWPN_AIR_ICE_CANNON_ALT:
		return 0xE;
	case KWPN_1ST_PLACE_ATTACK:
		return 3;
	default:
		return type;
	}
}

int WeaponManager::GetAltWeaponTypeFromMainType(WeaponType type)
{
	switch (type)
	{
	case ::kWPN_ROCKET:
	case ::kWPN_ARENA_ROCKET:
		return 1;
	case ::kWPN_TORPEDO:
		return 5;
	case ::kWPN_NON_HOMING_ROCKET:
		return 10;
	case ::kWPN_WATER_ICE_CANNON:
		return 0xD;
	case ::kWPN_AIR_ICE_CANNON:
		return 0x13;
	case ::kWPN_FLIPPY:
		return 0x12;
	default:
		return static_cast<int>(type);
	}
}

int WeaponManager::IsWeaponFiringBackwards(int type, unsigned int backwards, Racer* racer)
{
	unsigned int defaultBackwards = 1;
	if (WeaponObject::IsTypeMine(type) != 0)
	{
		const WeaponSurfaceTypes surface = WeaponHelpers::GetSurfaceTypeFromDriveMode(racer);
		const WeaponSetup_Mine* const setup = m_weaponSetupManager->GetMineSetup(static_cast<WeaponType>(type), surface, racer);
		return WeaponObject_Mine::IsWeaponFiringBackwards(backwards, *setup);
	}
	const WeaponSurfaceTypes surface = WeaponHelpers::GetSurfaceTypeFromDriveMode(racer);
	if (GetWeaponDefaultDirection(static_cast<WeaponType>(type), static_cast<WeaponSurfaceTypes>(surface), racer, defaultBackwards) != 1)
	{
		return 0;
	}
	return (defaultBackwards != 0 && backwards != 0) || (defaultBackwards == 0 && backwards == 0);
}

WeaponObject* WeaponManager::CreateWeaponObject(WeaponType type)
{
	WeaponObject* const weapon = m_pool.UseType(0);
	if (weapon == 0)
	{
		return 0;
	}
	if (weapon->SetupWeaponObject(type) == 0)
	{
		SlDebugPrintfNoLevel("WARNING: Failed to create weapon object.\n");
		return 0;
	}
	weapon->m_pAudio = RaceHandler::m_pWorld->m_pAudioManager->CreateWeaponAudio(weapon);
	return weapon;
}

// ShieldHit: each live unique weapon (a shield, its life above 1 s) the hit racer owns takes the hit
// at the point: an absorbable weapon from an attacker goes into the racer's inventory as its main
// type, the shield is told (a shield that gives way is left with a second of life) and either
// absorbs it (the racer notes the attacker) or the owner scores the shield block (HASH_Score_TechnicalBlocked).
// OnPostIntegrate (while the manager runs): the launcher manager updates; the ten queued multi-shot
// launches (0xC0 bytes each: the timer -0x10 and interval -0xC, the racer, the shots left, and
// flag 4 (network)) fire their due shots (a network launch on the host or offline, a local one for
// local racers) until done; then every live weapon updates and those out of time are ended.
void WeaponManager::ShieldHit(Racer* racer, int type, const SlSimdMath::SlVector4& point, Racer* attacker)
{
	if (racer == 0)
	{
		return;
	}
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (weapon == 0 || weapon->m_pOwnerRacer == 0 || IsUniqueWeapon(static_cast<unsigned int>(weapon->m_type)) == 0 ||
			weapon->m_pOwnerRacer != racer || !(weapon->m_age > 1.0f))
		{
			continue;
		}
		unsigned int absorbed = 0;
		Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
		if (inventory != 0 && attacker != 0 && ShieldCanCollectWeapon(type, attacker == weapon->m_pOwnerRacer ? 1u : 0u))
		{
			absorbed = static_cast<unsigned int>(inventory->AddWeapon(GetMainWeaponTypeForAlt(type), 0, attacker, 0, 0));
		}
		WeaponObject_Shield* const shield = weapon->m_pShield;
		if (shield->Hit(point, absorbed) == 0)
		{
			weapon->m_age = 1.0f;
		}
		if (absorbed == 0)
		{
			weapon->m_pOwnerRacer->HandleScoringMessage(HASH_Score_TechnicalBlocked, 0, 1);
		}
		else
		{
			weapon->m_pShield->OnAbsorbWeapon();
			if (attacker != 0)
			{
				racer->m_lastAttacker = attacker->m_index;
			}
		}
	}
}

// something that is not a weapon (a mine, a barrier) hit the racer: its live shields take it
void WeaponManager::ShieldHitNonWeapon(Racer* racer, const SlSimdMath::SlVector4& point)
{
	if (racer == 0)
	{
		return;
	}
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (weapon == 0 || weapon->m_pOwnerRacer == 0 || IsUniqueWeapon(static_cast<unsigned int>(weapon->m_type)) == 0 ||
			weapon->m_pOwnerRacer != racer || !(weapon->m_age > 1.0f))
		{
			continue;
		}
		racer->m_services.GetService(ServiceHash_INVENTORY);
		if (weapon->m_pShield->Hit(point, 0) == 0)
		{
			weapon->m_age = 1.0f;
		}
		weapon->m_pOwnerRacer->HandleScoringMessage(HASH_Score_TechnicalBlocked, 0, 1);
	}
}

// the homing weapons (rockets 0, 4, 0x10, 0x11 and the RC vehicle while it hunts) aimed at the
// racer, at most 'max' of them
void WeaponManager::GetClosestWeaponsTargetedAtPlayer(Racer* racer, WeaponObject** weapons, unsigned int max, unsigned int& count)
{
	count = 0;
	if (racer == 0)
	{
		return;
	}
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		const int type = weapon->m_type;
		const Racer* target;
		if (type == ::kWPN_ROCKET || type == ::kWPN_TORPEDO || type == ::kWPN_FLIPPY || type == ::kWPN_ROCKET_ALLSTAR)
		{
			target = weapon->m_pRocket->m_pTarget;
		}
		else if (type == KWPN_RC_HOMING_MISSILE)
		{
			const int state = weapon->m_pRCVehicle->m_launchKind;
			if (state != RCHomingVarients_Normal && state != RCHomingVarients_Arena)
			{
				continue;
			}
			target = weapon->m_targetting.m_pTarget;
		}
		else
		{
			continue;
		}
		if (target == racer && count < max)
		{
			weapons[count] = weapon;
			++count;
		}
	}
}

int WeaponManager::GetActiveWeaponsOfType(int type)
{
	int count = 0;
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (weapon->m_type == type)
		{
			++count;
		}
	}
	return count;
}

void WeaponManager::GetActiveWeaponsFromLaunchGroup(Racer* owner, int launchGroup, WeaponObject** weapons, int maxWeapons, int& numWeapons)
{
	numWeapons = 0;
	if (owner == 0 || launchGroup == -1)
	{
		return;
	}
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (weapon->m_launchGroup == launchGroup && weapon->m_pOwnerRacer == owner &&
			numWeapons < maxWeapons)
		{
			weapons[numWeapons] = weapon;
			++numWeapons;
		}
	}
}

int WeaponManager::GetNumActiveWeapons(unsigned int type)
{
	int count = 0;
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (static_cast<unsigned int>(weapon->m_type) == type || type == kAllWeaponTypes)
		{
			++count;
		}
	}
	return count;
}

WeaponObject* WeaponManager::GetActiveWeapon(unsigned int type, Racer* owner)
{
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (static_cast<unsigned int>(weapon->m_type) == type && weapon->m_pOwnerRacer == owner)
		{
			return weapon;
		}
	}
	return 0;
}

WeaponObject* WeaponManager::FindExistingWeapon(Racer* owner, unsigned int type)
{
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (static_cast<unsigned int>(weapon->m_type) == type && weapon->m_pOwnerRacer == owner)
		{
			return weapon;
		}
	}
	return 0;
}

WeaponObject* WeaponManager::GetFirstActiveWeapon(unsigned int& index)
{
	const PoolEntry* const entries = m_pool.m_pSlots;
	for (unsigned int i = 0; static_cast<int>(i) < m_pool.m_poolCount; ++i)
	{
		if (entries[i].m_inUse == 1)
		{
			index = i;
			return entries[i].m_pObject;
		}
	}
	index = 0x20;
	return 0;
}

WeaponObject* WeaponManager::GetNextActiveWeapon(unsigned int& index)
{
	const PoolEntry* const entries = m_pool.m_pSlots;
	++index;
	for (int i = static_cast<int>(index); i < m_pool.m_poolCount; ++i)
	{
		if (entries[i].m_inUse == 1)
		{
			index = static_cast<unsigned int>(i);
			return entries[i].m_pObject;
		}
	}
	index = kNoMoreWeapons;
	return 0;
}

void WeaponManager::OnNetMessage_EvadeWeapon(NetMessage_EvadeWeapon* message)
{
	int racerId = 0;
	NetCollidable::NetCollidableObject* collidable = 0;
	message->GetParameters(racerId, collidable);
	if (RaceHandler::m_ppCar == 0 || racerId < 0 || racerId >= RaceHandler::m_iNumCarsInRace)
	{
		return;
	}
	Racer* const racer = RaceHandler::m_ppCar[racerId];
	if (racer == 0 || collidable == 0)
	{
		return;
	}
	RaceNetDebugPrintf("Received evade weapon message...\n");
	SlCollisionListener* const listener = collidable->m_pListener;
	if (listener == 0)
	{
		return;
	}
	WeaponObject* const weapon = static_cast<WeaponObjectCollision*>(listener)->m_pWeapon;
	const unsigned int destroyWeapon = message->GetDestroyWeapon();
	const unsigned int evaded = message->GetEvaded();
	NotifyWeaponTypeOfEvadeMessage(weapon, racer, destroyWeapon, evaded);
}

void WeaponManager::SendNetMessage_WeaponChangeNavLine(WeaponObject* weapon, Siff::NavData::NavRacingLine* line)
{
	RaceNetworkManager* const manager = RaceNetworkManager::ms_pSE_RTTI_SINGLETON;
	RaceNetMessageFactory* const factory = manager->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = manager->m_pMessageManager;
	if (factory == 0 || sender == 0 || weapon == 0 || line == 0)
	{
		return;
	}
	NetCollidable::NetCollidableObject* const collidable = manager->m_collisionManager.FindCollidablePhantomObject(
			NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &weapon->m_collision);
	if (collidable == 0)
	{
		return;
	}
	NetMessage_ChangeNavLine* const message = static_cast<NetMessage_ChangeNavLine*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_WeaponChangeNavLine));
	if (message == 0)
	{
		return;
	}
	message->m_navLineIndex = Siff::NavData::Navigation::s_pNavigation->GetRacingLineIndex(line);
	message->m_pCollidable = collidable;
	RaceNetDebugPrintf("Sending weapon change nav line message for weapon 0x%x (%s)\n", weapon, g_WeaponTypeNames[weapon->m_type]);
	sender->SendMessage(message, 0);
}

void WeaponManager::KillAllWeapons()
{
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		weapon->SetKill(0);
	}
}

// Every first place attack in play looks at its racing lines again.

void WeaponManager::RecheckFirstPlaceAttackLines()
{
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (weapon != 0 && weapon->m_type == KWPN_1ST_PLACE_ATTACK)
		{
			weapon->m_pFirstPlace->RecheckLines();
		}
	}
}

// every weapon freed (the network's weapon collisions marked handled first, the weapon sounds
// reset), over 32 passes since freeing one can launch another; then the remote firing, the
// launchers, the firework counts, the shields' window callbacks and the All-Star coins
void WeaponManager::Reset()
{
	RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.ForceNetworkHandled(NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, 1);
	RaceHandler::m_pWorld->m_pAudioManager->ResetWeaponAudioPool();
	for (int pass = 0x20; pass != 0; --pass)
	{
		unsigned int index = 0;
		FixedPoolObjectBase<WeaponObject>* object = 0;
		while (m_pool.GetNextInUseObject(&index, &object))
		{
			WeaponObject* const weapon = static_cast<WeaponObject*>(object);
			m_pool.Free(weapon, 1);
		}
	}
	for (int i = 0; i < 10; ++i)
	{
		m_remoteFiring[i].m_active = 0;
	}
	m_launchers.Reset();
	m_forceReload = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_fireworkCounts[i] = 0;
	}
	g_ShieldManager.QueueReset();
	m_allStarCoins.Reset();
}

int WeaponManager::Launch(WeaponLaunchProperties* launch)
{
	if (launch == 0)
	{
		return 0;
	}
	const int index = launch->m_pRacer != 0 ? launch->m_pRacer->m_index : 0;
	m_launchQueue[index].m_props = *launch;
	m_launchQueue[index].m_timer = 0.0f;
	const unsigned int type = static_cast<unsigned int>(launch->m_type);
	const WeaponSurfaceTypes surface = launch->m_surface;
	m_launchQueue[index].m_props.m_launcher = launch->m_shots;
	float interval;
	if (type < kNumRocketTypes)
	{
		interval = m_weaponSetupManager->GetRocketSetup(type, launch->m_pRacer)->m_multShotDelay;
	}
	else if (WeaponObject::IsTypeMine(type) == 0)
	{
		interval = launch->m_fireDelay;
	}
	else
	{
		interval = m_weaponSetupManager->GetMineSetup(static_cast<WeaponType>(type), surface, launch->m_pRacer)->m_multShotDelay;
	}
	m_launchQueue[index].m_interval = interval;
	if ((~(launch->m_flags >> 2) & 1) != 0)
	{
		Inventory* const inventory = static_cast<Inventory*>(launch->m_pRacer->m_services.GetService(ServiceHash_INVENTORY));
		if (inventory != 0)
		{
			WeaponLauncherBase* const launcher = inventory->GetCurrentWeaponLauncher();
			if (launcher != 0)
			{
				if (launcher->GetWeaponType(static_cast<unsigned int>(launch->m_alternate)) == static_cast<unsigned int>(launch->m_type))
				{
					launcher->OnLaunch(static_cast<unsigned int>(launch->m_alternate));
					Racer* const racer = launcher->m_pOwner;
					if (racer->IsHumanControlled())
					{
						::User* const user = racer->m_pUser;
						SlStringT<char> stat("Wpns fired: ");
						SlStringT<char> name(g_WeaponTypeNames[launcher->GetWeaponType(static_cast<unsigned int>(launch->m_alternate))]);
						name.SetToUpper();
						stat += name.AsChar();
						Stat_Base* const entry = user->m_stats.Get(stat.GetHash(), 0);
						if (entry != 0)
						{
							++static_cast<StatSimple*>(entry)->m_params.m_value;
						}
					}
					SMS::MsgParam param;
					param.m_pLaunch = launch;
					launcher->m_pOwner->HandleScoringMessage(HASH_Score_WeaponFired, &param, 1);
					return 1;
				}
			}
			else if (launch->m_type == KWPN_1ST_PLACE_ATTACK)
			{
				SMS::MsgParam param;
				param.m_pLaunch = launch;
				launch->m_pRacer->HandleScoringMessage(HASH_Score_WeaponFired, &param, 1);
			}
		}
	}
	return 0;
}

void WeaponManager::Update(float dt)
{
	for (int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		racer->GetPhysPosition();
		Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
		const int control = racer->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote || inventory == 0)
		{
			continue;
		}
		if (RaceHandler::m_eRaceType != ::eRaceType_Arena && m_forceReload == 0)
		{
			continue;
		}
		const int selected = inventory->m_selectedSlot[inventory->m_context];
		if (inventory->GetWeaponInSlot(selected) != -1)
		{
			continue;
		}
		float timer = inventory->m_reloadTimer;
		if (timer > 0.0f)
		{
			timer = timer - dt;
			if (timer < 0.0f)
			{
				timer = 0.0f;
			}
		}
		float reloadTime;
		if (RaceHandler::m_pGameType->GetAutoReloadTimeOverride() > 0.0f)
		{
			reloadTime = RaceHandler::m_pGameType->GetAutoReloadTimeOverride();
		}
		else
		{
			reloadTime = g_WeaponManager_DefaultReloadTime[racer->m_driveMode];
		}
		if (((timer == 0.0f && reloadTime > 0.0f) || m_forceReload != 0) &&
			(racer->m_statusController.m_activeStatusMask & kRacerFlags_NoWeapons) == 0)
		{
			timer = reloadTime;
			if (racer->m_driveMode == ::eDriveMode_Plane)
			{
				inventory->AddWeapon(kWPN_AIR_MACHINEGUN, 1, 0, 1, 0);
			}
			else
			{
				inventory->AddWeapon(kWPN_FIREWORK, m_fireworkCounts[i], 0, 1, 0);
			}
		}
		inventory->m_reloadTimer = timer;
	}
	if (m_running != 0)
	{
		unsigned int index = 0;
		FixedPoolObjectBase<WeaponObject>* object = 0;
		while (m_pool.GetNextInUseObject(&index, &object))
		{
			WeaponObject* const weapon = static_cast<WeaponObject*>(object);
			weapon->OnWorldUpdate(dt);
		}
	}
	if (m_allStarCoins.m_enabled != 0)
	{
		m_allStarCoins.Update(dt);
	}
}

int WeaponManager::AttemptExtendWeapon(Racer* owner, unsigned int type)
{
	// an owner that already has this weapon (or the other shield kind) gets more time on it
	WeaponObject* weapon = FindExistingWeapon(owner, type);
	if (weapon == 0)
	{
		if (IsUniqueWeapon(type) == 0)
		{
			return 0;
		}
		weapon = FindExistingWeapon(owner, type != ::kWPN_SHIELD ? ::kWPN_SHIELD : ::kWPN_SUPER_GLOVE);
		if (weapon == 0)
		{
			return 0;
		}
	}
	return weapon->ExtendTime(type);
}

int WeaponManager::DoLaunchWeapon(WeaponLaunchProperties* props)
{
	if (props == 0)
	{
		return 0;
	}
	const bool local = (props->m_flags & 4) == 0;
	for (int i = 0; i < m_pool.m_poolCount; ++i)
	{
		const PoolEntry& slot = m_pool.m_pSlots[i];
		if (slot.m_type != 0 || slot.m_inUse != 0)
		{
			continue;
		}
		const int type = props->m_type;
		Racer* const owner = props->m_pRacer;
		WeaponObject* existing = 0;
		if (type == ::kWPN_AIR_MACHINEGUN && owner != 0 && (existing = FindExistingWeapon(owner, 7)) != 0)
		{
			existing->Init(props);
		}
		else if (!local || owner == 0 || IsUniqueWeapon(static_cast<unsigned int>(type)) == 0
			|| AttemptExtendWeapon(props->m_pRacer, static_cast<unsigned int>(props->m_type)) == 0)
		{
			WeaponObject* const weapon = CreateWeaponObject(props->m_type);
			if (weapon != 0)
			{
				weapon->Init(props);
				if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
				{
					const int ownerId = local ? props->m_pRacer->m_index + 1 : 0;
					RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager
						.AddCollidablePhantom(NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &weapon->m_collision,
							ownerId, g_WeaponTypeNames[weapon->m_type], g_NetCollisionManager_SessionKey, 0);
				}
				if (0x28 < weapon->m_type && weapon->m_type < 0x2F)
				{
					weapon->m_pLastOwner = props->m_pRacer;
					weapon->PlaySound(::kPlay_PerformAction, AudioNodesType_Weapon, 0, 1);
				}
				const WeaponObjectCallback callback = m_pLaunchCallback;
				if (callback != 0)
				{
					callback(weapon);
				}
			}
		}
		if (local)
		{
			char text[0x100];
			sprintf_s(text, 0x100, "OwnerID = %d, MSN = %d\n", props->m_pRacer->m_index, props->m_launcher);
			SlDebugPrintfNoLevel(text);
		}
		if (props->m_launcher == 1)
		{
			m_launchers.UpdateInventory(props);
			SlDebugPrintfNoLevel("UpdateInventory\n");
		}
		return 1;
	}
	return 0;
}

// WeaponLaunchProperties::operator=: the member-wise copy (written out because the vectors here are unaligned in a packed layout,
// which would copy the padding too).
WeaponLaunchProperties& WeaponLaunchProperties::operator=(const WeaponLaunchProperties& other)
{
	m_type = other.m_type;
	m_pRacer = other.m_pRacer;
	m_pTarget = other.m_pTarget;
	m_targetIndex = other.m_targetIndex;
	m_surface = other.m_surface;
	m_launcher = other.m_launcher;
	m_fireDelay = other.m_fireDelay;
	m_position = other.m_position;
	m_direction = other.m_direction;
	m_direction2 = other.m_direction2;
	m_alternate = other.m_alternate;
	m_vectorA = other.m_vectorA;
	m_vectorB = other.m_vectorB;
	m_targetPosition = other.m_targetPosition;
	m_flags = other.m_flags;
	m_pOther = other.m_pOther;
	m_variant = other.m_variant;
	m_shots = other.m_shots;
	m_launchGroup = other.m_launchGroup;
	m_ignoreMask = other.m_ignoreMask;
	return *this;
}

void WeaponManager::DestroyWeapon(WeaponObject* weapon, Racer* racer)
{
	if (weapon == 0)
	{
		return;
	}
	const WeaponObjectCallback callback = m_pDestroyCallback;
	if (callback != 0)
	{
		callback(weapon);
	}
	RaceHandler::m_pWorld->m_pAudioManager->OrphanWeaponAudio(weapon);
	weapon->Detonate(racer);
	m_pool.Free(weapon, 0);
}

// A weapon whose time is up: a weapon flagged to go quietly is destroyed here at once;
// otherwise the first local racer it hit before is told as its destroyer, or else (for a local
// owner, or with no owner on the host or offline) it is destroyed with no destroyer. Message 2
// (destroy weapon) carries the weapon's network object and the destroyer; the debug line splits
// the object's UID into its index and owner (low four bits).
void WeaponManager::WeaponTimeUp(WeaponObject* weapon)
{
	if (weapon == 0)
	{
		return;
	}
	if (weapon->m_quietDestroy != 0)
	{
		DestroyWeapon(weapon, 0);
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || weapon->HasCollidedWithRacerBefore(racer) == 0)
		{
			continue;
		}
		if (racer->IsLocallyControlled())
		{
			SendNetMessage_DestroyWeapon(weapon, racer);
			return;
		}
	}
	const Racer* const owner = weapon->m_pOwnerRacer;
	if (owner != 0)
	{
		if (owner->IsRemotePlayer())
		{
			return;
		}
	}
	else if (Network_IsNetworkGame() && !Network_AmIHost())
	{
		return;
	}
	SendNetMessage_DestroyWeapon(weapon, 0);
}

void WeaponManager::PlayWeaponAllocationAnnouncerShout(WeaponType weapon, unsigned int levelUp, unsigned int viewport)
{
	const unsigned int type = static_cast<unsigned int>(weapon);
	if (levelUp == 0)
	{
		switch (type)
		{
		case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
			if (0.8f > RandGame.genrand_f32(0.0f, 1.0f))
			{
				Announcer::PlayAnnouncerShout(HASH_Weapon_Swarm, 1, viewport, 2000);
				return;
			}
			Announcer::PlayAnnouncerShout(HASH_SkyTigers, 1, viewport, 2000);
			return;
		case ::kWPN_NON_HOMING_ROCKET:
		case ::kWPN_NON_HOMING_ROCKET_ALT:
		case ::kWPN_ARENA_NON_HOMING_ROCKET:
		case ::kWPN_WATER_ICE_CANNON:
		case ::kWPN_WATER_ICE_CANNON_ALT:
		case ::kWPN_AIR_ICE_CANNON:
		case ::kWPN_AIR_ICE_CANNON_ALT:
			Announcer::PlayAnnouncerShout(HASH_Weapon_Ice, 1, viewport, 2000);
			return;
		case ::kWPN_FLIPPY:
		case ::kWPN_FLIPPY_ALT:
			Announcer::PlayAnnouncerShout(HASH_Weapon_Twister, 1, viewport, 2000);
			return;
		case ::kWPN_ALLSTAR:
			return;
		case ::kWPN_BOOST:
			Announcer::PlayAnnouncerShout(HASH_Weapon_Boost, 1, viewport, 2000);
			return;
		case ::kWPN_SHIELD:
			Announcer::PlayAnnouncerShout(HASH_Weapon_Glove, 1, viewport, 2000);
			return;
		case ::kWPN_MINE:
			Announcer::PlayAnnouncerShout(HASH_Weapon_Blowfish, 1, viewport, 2000);
			return;
		case ::kWPN_FIREWORK:
			Announcer::PlayAnnouncerShout(HASH_HUD_Firework, 1, viewport, 2000);
			return;
		case ::kWPN_BLAST:
			Announcer::PlayAnnouncerShout(HASH_Weapon_HotRod, 1, viewport, 2000);
			return;
		case ::kWPN_WARP:
			Announcer::PlayAnnouncerShout(HASH_Weapon_UFO, 1, viewport, 2000);
			return;
		case KWPN_RC_HOMING_MISSILE:
			Announcer::PlayAnnouncerShout(HASH_Weapon_Drone, 1, viewport, 2000);
			return;
		case ::kWPN_SUPER_GLOVE:
			Announcer::PlayAnnouncerShout(HASH_HUD_SuperGlove, 1, viewport, 2000);
			return;
		case ::kWPN_PURSUIT:
			Announcer::PlayAnnouncerShout(HASH_Ammo, 1, viewport, 2000);
			return;
		default:
			SlDebugPrintfNoLevel("Failed to play weapon allocation announcer shout for weapon \"%s\", ID=%u.\n",
				type < 0x2F ? s_WeaponManager_WeaponSetupNames[type] : "UNKNOWN", type);
			return;
		}
	}
	if (type != ::kWPN_PURSUIT)
	{
		Announcer::PlayAnnouncerShout(HASH_Weapon_SuperPickUp, 1, viewport, 2000);
		return;
	}
	Announcer::PlayAnnouncerShout(HASH_Ammo, 1, viewport, 2000);
}

void WeaponManager::OnPostIntegrate(float dt)
{
	if (m_running == 0)
	{
		return;
	}
	m_launchers.Update(dt);
	for (unsigned int i = 0; i < kNumLaunches; ++i)
	{
		WeaponQueuedLaunch& queued = m_launchQueue[i];
		WeaponLaunchProperties* const launch = &queued.m_props;
		if (launch->m_pRacer == 0 && (static_cast<unsigned char>(launch->m_flags) & kLaunchFlag_Network) == 0)
		{
			continue;
		}
		queued.m_timer = queued.m_timer - dt;
		bool waiting = false;
		do
		{
			if (!(queued.m_timer <= 0.0f) && queued.m_interval != 0.0f)
			{
				waiting = true;
				break;
			}
			bool fire = false;
			if (launch != 0)
			{
				if ((static_cast<unsigned char>(launch->m_flags) & kLaunchFlag_Network) != 0)
				{
					fire = !Network_IsNetworkGame() || Network_AmIHost();
				}
				else
				{
					const Racer* const racer = launch->m_pRacer;
					fire = racer != 0 && racer->IsLocallyControlled();
				}
			}
			if (fire)
			{
				LaunchEX(launch);
			}
			--launch->m_launcher;
			queued.m_timer = queued.m_interval;
		} while (0 < launch->m_launcher);
		if (!waiting)
		{
			launch->m_flags &= 0xFFFFFFFB;
			launch->m_pRacer = 0;
		}
	}
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		weapon->Update(dt);
		if (weapon->m_age <= 0.0f)
		{
			WeaponTimeUp(weapon);
		}
	}
}

int WeaponManager::OnNetMessage_LaunchWeapon(NetMessage_LaunchWeapon* message)
{
	WeaponLaunchProperties props;
	message->GetParameters(&props);
	if (props.m_type < 0x2F)
	{
		if (props.m_pRacer != 0 || ((props.m_flags >> 2) & 1) != 0)
		{
			return DoLaunchWeapon(&props);
		}
		return 0;
	}
	if (RaceHandler::m_pGameType != 0)
	{
		RaceHandler::m_pGameType->WeaponNetMessage(&props);
	}
	return 0;
}

void WeaponManager::OnNetMessage_DestroyWeapon(NetMessage_DestroyWeapon* message)
{
	if (stopped != 0)
	{
		return;
	}
	NetCollidable::NetCollidableObject* const collidable = message->GetObject();
	if (collidable == 0)
	{
		return;
	}
	const unsigned int uid = collidable->m_uid.m_value;
	RaceNetDebugPrintf("Received destroy weapon message for UID %d (%d, %d)...\n", uid, uid & 0xF, uid >> 4);
	unsigned int index = 0;
	FixedPoolObjectBase<WeaponObject>* object = 0;
	while (m_pool.GetNextInUseObject(&index, &object))
	{
		WeaponObject* const weapon = static_cast<WeaponObject*>(object);
		if (static_cast<SlCollisionListener*>(&weapon->m_collision) == collidable->m_pListener)
		{
			collidable->m_handled = 1;
			DestroyWeapon(weapon, message->m_pRacer);
			return;
		}
	}
}

// the shields reset, the coins shut down, every weapon freed and then destroyed, the effects
// node taken out of the graph
WeaponManager::~WeaponManager()
{
	g_ShieldManager.QueueReset();
	m_allStarCoins.Shutdown();
	Reset();
	m_activeCount = 0;
	m_pool.DestroyAll();
	if (m_pEffectsNode != 0)
	{
		m_pEffectsNode->RemoveFromGraph(1);
		m_pEffectsNode = 0;
	}
}

void WeaponManager::DestroySetupManager()
{
	delete m_weaponSetupManager;
	m_weaponSetupManager = 0;
}

// The per-race state: the launch queue timers and the remote firing cleared, the effects node made
// under the scene root the first time.
void WeaponManager::Init()
{
	m_unknown7A0 = 1;
	for (int i = 0; i < 10; ++i)
	{
		m_launchQueue[i].m_timer = 0.0f;
		m_launchQueue[i].m_interval = 0.0f;
	}
	m_unknown7C4 = 1;
	m_unknown10 = -1.5f;
	m_unknownC = 0.3f;
	m_unknown4 = 2.5f;
	for (int i = 0; i < 10; ++i)
	{
		m_remoteFiring[i].m_active = 0;
	}
	if (m_pEffectsNode == 0)
	{
		const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
		m_pEffectsNode = SeCreateNode<SeInstanceTransformNode>();
		root->AddChildTail(SePtr<SeGraphNode>(m_pEffectsNode.Get()));
	}
}

WeaponManager::WeaponManager()
	: m_pool(0x20)
{
	m_unknown7A0 = 0;
	m_activeCount = 0;
	m_running = 0;
	m_unknown7C4 = 0;
	m_pLaunchCallback = 0;
	m_pDestroyCallback = 0;
	m_forceReload = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_fireworkCounts[i] = 0;
	}
}

// the launchers and the 32 weapon objects of the pool made (not when only restarting), then the
// All-Star coins; running, and the per-race state set
void WeaponManager::Create(unsigned int restart)
{
	if (restart == 0)
	{
		m_launchers.CreateLaunchers();
		for (int i = 0x20; i != 0; --i)
		{
			WeaponObject* const object = new (0x10) WeaponObject();
			if (object != 0)
			{
				m_pool.Add(object);
			}
		}
		m_allStarCoins.Create();
	}
	m_running = 1;
	Init();
}
