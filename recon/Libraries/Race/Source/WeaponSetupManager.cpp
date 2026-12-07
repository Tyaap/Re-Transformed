#include "GameDatabase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponHitSetup.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_MachineGun.h"
#include "WeaponSetupManager.h"
#include "WeaponSetup_1stPlaceAttack.h"
#include "WeaponSetup_AllStar.h"
#include "Libraries/Race/Source/WeaponSetup_Blast.h"
#include "Libraries/Race/Source/WeaponSetup.h"
#include "WeaponSetup_ExplosionGroup.h"

#include "WeaponSetup_RCHomingMissile.h"
#include "WeaponSetup_Rocket.h"

#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "WeaponObject_MachineGunParams.h"
#include "WeaponManager.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "SlPhysics/Common/SlXMLFileLoader.h"
#include "SlCore/Common/SlStringT.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the weapon setups' XML names by WeaponType ("" for none)
const char* g_WeaponSetupTypeNames[47] =
{
	"Rocket", "RocketAlt", "ArenaRocket", "FirstPlaceAttackProjectile", "Torpedo", "TorpedoAlt",
	"ArenaTorpedo", "MachineGun", "AirHomingBolt", "IceCannon", "IceCannonAlt", "ArenaNonHomingRocket",
	"WaterIceCannon", "WaterIceCannonAlt", "AirIceCannon", "EnemyLaser", "AllStarEggmanRocket", "Flippy",
	"Flippy_Alt", "AirIceCannonAlt", "", "AllStar", "Boost", "Shield",
	"Mine", "AllStarMine", "Firework", "WaterWavePush", "StarPowerBoost", "ShowBoat",
	"Blast", "AllStarBlast", "Warp", "ChargeLaser", "FirstPlaceAttack", "NonHomingSticky",
	"RCHomingMissile", "Time", "SuperGlove", "Pursuit", "", "Bomb_Explosion",
	"Rocket_Explosion", "Non_Homing_Rocket_Explosion", "Mine_Explosion", "AllStarRocketExplosion", "AllStarMineExplosion"
};    // 0x00B93A10

// The weapon setups read from the weapons XML, held by value: the boost setup, the two
// shield setups (and one more for weapon type 0x26), the rocket setups (0x260 bytes per weapon
// type), the 1st place attack variants (0x6D8 bytes each) and the RC homing missile variants
// (0x2C4 bytes each).
// The boost setup ignores the surface type, as the PC
// code does.

WeaponSetup_Rocket* WeaponSetupManager::GetRocketSetup(WeaponType type) const
{
	return const_cast<WeaponSetup_Rocket*>(&m_rockets[static_cast<int>(type)]);
}

// the tuning listener's callback: the machine gun's parameters changed
void WeaponSetupManager_OnTuningChanged(void*)
{
	g_WeaponObject_MachineGun_params.OnChangeParams();
}

void WeaponSetupManager::Serialise(const char* name)
{
	if (m_pName == 0)
	{
		m_pName = name;
		SlXMLFileLoader loader(static_cast<const unsigned char*>(GameDatabase::m_pWeaponXMLFile), GameDatabase::m_weaponXMLFileSize);
		SlXMLAttribute* const root = loader.m_roots[0];
		Serialise(root, 1);
		SlXMLAttribute attribute((SlStringT<char>(m_pName)));
		Serialise(&attribute, 0);
		SerialiseAllStar(root, &attribute);
		attribute.ExposeVariabes(SlPhysicsManager::ms_pConnectionListener, 0, reinterpret_cast<void*>(WeaponSetupManager_OnTuningChanged), 0, 3);
	}
	SetDebugNames();
}

// The all-star setups: the defaults are saved to and loaded from "AllStar/Default"; each
// character setup starts as a copy of the defaults and is then overridden by its own block, which
// is marked as overriding the defaults and linked to them.
void WeaponSetupManager::SerialiseAllStar(SlXMLAttribute* saveRoot, SlXMLAttribute* loadRoot)
{
	WeaponSetup_AllStar* const blast = &m_allStarBlast;
	WeaponSetup_AllStar* const mine = &m_allStarMine;
	WeaponSetup_AllStar* const rocket = &m_allStarRocket;
	WeaponSetup_AllStar* const fourth = &m_allStarFourth;
	SlXMLAttribute* const saveAllStar = SlXML::AccessAttribute(saveRoot, "AllStar", 1, 1);
	SlXMLAttribute* const saveDefault = SlXML::AccessAttribute(saveAllStar, "Default", 1, 0);
	blast->Serialise(saveDefault, 1, 0);
	mine->Serialise(saveDefault, 1, 0);
	rocket->Serialise(saveDefault, 1, 0);
	fourth->Serialise(saveDefault, 1, 1);
	SlXMLAttribute* const loadAllStar = SlXML::AccessAttribute(loadRoot, "AllStar", 0, 0);
	SlXMLAttribute* const characters = SlXML::AccessAttribute(loadAllStar, "Characters", 0, 0);
	SlXMLAttribute* const loadDefault = SlXML::AccessAttribute(loadAllStar, "Default", 0, 0);
	blast->Serialise(loadDefault, 0, 0);
	mine->Serialise(loadDefault, 0, 0);
	rocket->Serialise(loadDefault, 0, 0);
	fourth->Serialise(loadDefault, 0, 1);
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		WeaponSetup_AllStar* const allStar = &m_allStarCharacters[i];
		if (allStar->m_pRacerInfo == 0)
		{
			continue;
		}
		allStar->CopySetup(*blast, *mine, *rocket, *fourth);
		const char* const name = allStar->m_pRacerInfo->m_pName;
		SlXMLAttribute* const save = SlXML::AccessAttribute(saveRoot, name, 1, 1);
		allStar->Serialise(save, 1, 1);
		SlXMLAttribute* const load = SlXML::AccessAttribute(characters, name, 0, 0);
		allStar->Serialise(load, 0, 1);
		SlXML::MarkOverriddenNodes(loadDefault, save, load);
		SlXML::LinkTree(loadDefault, load);
	}
}

// The per-weapon setup lookups that respect a racer's character all-star weapon.
WeaponSetup_Rocket* WeaponSetupManager::GetRocketSetup(unsigned int type, const Racer* racer) const
{
	if (type == kWPN_ROCKET_ALLSTAR && racer != 0)
	{
		const WeaponSetup_AllStar* const allStar = (*racer).m_pRacerInfo->m_pAllStar;
		WeaponSetup_Rocket* setup;
		if (allStar == 0 || allStar->m_weaponType != kWPN_ROCKET_ALLSTAR ||
			(setup = &allStar->m_pRocketGroup->m_landWaterAir) == 0)
		{
			return &m_allStarRocket.m_pRocketGroup->m_landWaterAir;
		}
		return setup;
	}
	return const_cast<WeaponSetup_Rocket*>(&m_rockets[type]);
}

WeaponSetup_Mine* WeaponSetupManager::GetAllStarMineSetup(WeaponSurfaceTypes surface, const Racer& racer) const
{
	const WeaponSetup_AllStar* const allStar = racer.m_pRacerInfo->m_pAllStar;
	WeaponSetup_MineGroup* group;
	if (allStar == 0 || allStar->m_weaponType != kWPN_MINE_ALLSTAR || (group = allStar->m_pMineGroup) == 0)
	{
		group = m_allStarMine.m_pMineGroup;
	}
	// the surface block: land, then water, then air
	switch (surface)
	{
	case WeaponSurfaceTypes_Air:
		return &group->m_air;
	case WeaponSurfaceTypes_Water:
		return &group->m_water;
	default:
		return &group->m_land;
	}
}

WeaponSetup_Blast* WeaponSetupManager::GetAllStarBlastSetup(WeaponSurfaceTypes surface, const Racer& racer) const
{
	const WeaponSetup_AllStar* const allStar = racer.m_pRacerInfo->m_pAllStar;
	WeaponSetup_BlastGroup* group;
	if (allStar == 0 || allStar->m_weaponType != kWPN_BLAST_ALLSTAR || (group = allStar->m_pBlastGroup) == 0)
	{
		group = m_allStarBlast.m_pBlastGroup;
	}
	// the surface block: land, then water, then air
	switch (surface)
	{
	case WeaponSurfaceTypes_Air:
		return &group->m_air;
	case WeaponSurfaceTypes_Water:
		return &group->m_water;
	default:
		return &group->m_land;
	}
}

WeaponSetup_Boost* WeaponSetupManager::GetBoostSetup(WeaponSurfaceTypes) const
{
	return const_cast<WeaponSetup_Boost*>(&m_boost);
}

WeaponSetup_1stPlaceAttack* WeaponSetupManager::Get1stPlaceAttackSetup(FirstPlaceAttackVarients variant) const
{
	return const_cast<WeaponSetup_1stPlaceAttack*>(&m_firstPlaceAttacks[static_cast<int>(variant)]);
}

WeaponSetup_RCHomingMissile* WeaponSetupManager::GetRCHomingMissileSetup(RCHomingVarients variant) const
{
	return const_cast<WeaponSetup_RCHomingMissile*>(&m_rcHomingMissiles[static_cast<int>(variant)]);
}

WeaponSetup_Shield* WeaponSetupManager::GetShieldSetup(WeaponType type, WeaponSurfaceTypes) const
{
	if (static_cast<int>(type) == kWPN_SUPER_GLOVE)
	{
		return const_cast<WeaponSetup_Shield*>(&m_shields[1]);
	}
	return const_cast<WeaponSetup_Shield*>(&m_shields[0]);
}

void WeaponSetupManager::SerialiseRocketVariants(SlXMLAttribute* parent, unsigned int flags)
{
	const char* names[20];
	names[0] = "Rocket";
	names[1] = "Alternate_Rocket";
	names[2] = "Arena_Rocket";
	names[3] = "First_Place_Attack_Projectile";
	names[4] = "Torpedo";
	names[5] = "Torpedo_Alt";
	names[6] = "Arena_Torpedo";
	names[7] = 0;
	names[8] = 0;
	names[9] = "Land_Ice_Cannon";
	names[10] = "Land_Ice_Cannon_Alt";
	names[11] = "Arena_Non_Homing_Rocket";
	names[12] = "Water_Ice_Cannon";
	names[13] = "Water_Ice_Cannon_Alt";
	names[14] = "Air_Ice_Cannon";
	names[15] = 0;
	names[16] = 0;
	names[17] = "Flippy";
	names[18] = "Flippy_Alt";
	names[19] = "Air_Ice_Cannon_Alt";
	for (int i = 0; i < 20; ++i)
	{
		if (names[i] != 0)
		{
			m_rockets[i].Serialise(parent, names[i], flags);
		}
	}
}

WeaponSetup_AllStar* WeaponSetupManager::GetAllStarSetup(const Racer* racer) const
{
	if (racer != 0)
	{
		const RacerInfo* const record = racer->m_pRacerInfo;
		if (record != 0)
		{
			WeaponSetup_AllStar* const allStar = record->m_pAllStar;
			if (allStar != 0)
			{
				return allStar;
			}
		}
	}
	return const_cast<WeaponSetup_AllStar*>(&m_allStarBlast);
}
void WeaponSetupManager::Serialise1stPlaceAttackVariants(SlXMLAttribute* parent, unsigned int flags)
{
	const char* names[2];
	names[0] = "First_Place_Attack";
	names[1] = "First_Place_Attack_Rear";
	for (int i = 0; i < 2; ++i)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, names[i], flags, 1);
		m_firstPlaceAttacks[i].Serialise(group, flags);
	}
}

void WeaponSetupManager::SerialiseRCHomingMissileVariants(SlXMLAttribute* parent, unsigned int flags)
{
	const char* names[4];
	names[0] = "RCHomingMissile";
	names[1] = "RCHomingMissile_Rear";
	names[2] = "RCHomingMissle_Arena";
	names[3] = "RCHomingMissle_Arena_Rear";
	for (int i = 0; i < 4; ++i)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, names[i], flags, 1);
		m_rcHomingMissiles[i].Serialise(group, flags);
	}
}

// The default all-star setups (blast, mine, rocket) and one per character from its record.
void WeaponSetupManager::Create()
{
	m_allStarBlast.Create(static_cast<WeaponType>(kWPN_BLAST_ALLSTAR), 0);
	m_allStarMine.Create(static_cast<WeaponType>(kWPN_MINE_ALLSTAR), 0);
	m_allStarRocket.Create(static_cast<WeaponType>(kWPN_ROCKET_ALLSTAR), 0);
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		RacerInfo* const record = GameDatabase::GetRacerFromIndex(i);
		if (record != 0)
		{
			m_allStarCharacters[i].Create(static_cast<WeaponType>(record->m_allStarBaseWeaponType), record);
		}
	}
}

void WeaponSetupManager::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	m_shields[0].Serialise(parent, g_WeaponSetupTypeNames[kWPN_SHIELD], flags);
	m_shields[1].Serialise(parent, g_WeaponSetupTypeNames[kWPN_SUPER_GLOVE], flags);
	m_mineGroups[0].Serialise(parent, g_WeaponSetupTypeNames[kWPN_MINE], flags);
	m_mineGroups[1].Serialise(parent, g_WeaponSetupTypeNames[kWPN_FIREWORK], flags);
	m_mineGroups[2].Serialise(parent, g_WeaponSetupTypeNames[kWPN_PURSUIT], flags);
	SerialiseRocketVariants(parent, flags);
	for (int type = kWPN_EXPLOSION_BOMB; type < kWPN_EXPLOSION_BOMB + 4; ++type)
	{
		m_explosions[type - kWPN_EXPLOSION_BOMB].Serialise(parent, g_WeaponSetupTypeNames[type], flags);
	}
	m_boost.Serialise(parent, flags);
	m_blasts.Serialise(parent, flags);
	Serialise1stPlaceAttackVariants(parent, flags);
	SerialiseRCHomingMissileVariants(parent, flags);
	g_WeaponObject_MachineGun_params.Serialise(parent, flags);
	SlXMLAttribute* const pushAndHold = SlXML::AccessAttribute(parent, "PushAndHold", flags, 1);
	SlXML::AccessF32(pushAndHold, "Trigger_Time", &WeaponManager::m_fPushAndHoldTriggerTime, flags, 0.01f, 5.0f, 0.01f);
	m_weaponHit.Serialise(parent, flags);
}

// the mine style groups: the mine (0x18, default), the all-star mine (0x19, with a racer), the
// firework (0x1A) and the pursuit weapon (0x27)
WeaponSetup_Mine* WeaponSetupManager::GetMineSetup(WeaponType type, WeaponSurfaceTypes surface, const Racer* racer) const
{
	WeaponSetup_MineGroup* group;
	if (type == kWPN_MINE_ALLSTAR)
	{
		if (racer != 0)
		{
			return GetAllStarMineSetup(surface, *racer);
		}
		group = const_cast<WeaponSetup_MineGroup*>(&m_mineGroups[0]);
	}
	else if (type == kWPN_FIREWORK)
	{
		group = const_cast<WeaponSetup_MineGroup*>(&m_mineGroups[1]);
	}
	else if (type == kWPN_PURSUIT)
	{
		group = const_cast<WeaponSetup_MineGroup*>(&m_mineGroups[2]);
	}
	else
	{
		group = const_cast<WeaponSetup_MineGroup*>(&m_mineGroups[0]);
	}
	// the surface block: land, then water, then air
	switch (surface)
	{
	case WeaponSurfaceTypes_Air:
		return &group->m_air;
	case WeaponSurfaceTypes_Water:
		return &group->m_water;
	default:
		return &group->m_land;
	}
}

WeaponSetup_Blast* WeaponSetupManager::GetBlastSetup(WeaponType type, WeaponSurfaceTypes surface, const Racer* racer) const
{
	if (type == kWPN_BLAST_ALLSTAR && racer != 0)
	{
		return GetAllStarBlastSetup(surface, *racer);
	}
	// the surface block: land, then water, then air
	switch (surface)
	{
	case WeaponSurfaceTypes_Air:
		return const_cast<WeaponSetup_Blast*>(&m_blasts.m_air);
	case WeaponSurfaceTypes_Water:
		return const_cast<WeaponSetup_Blast*>(&m_blasts.m_water);
	default:
		return const_cast<WeaponSetup_Blast*>(&m_blasts.m_land);
	}
}

WeaponSetup_Explosion* WeaponSetupManager::GetExplosionSetup(WeaponType type, WeaponSurfaceTypes surface, const Racer* racer) const
{
	WeaponSetup_ExplosionGroup* group;
	if ((type == ::kWPN_EXPLOSION_ALL_STAR_ROCKET || type == ::kWPN_EXPLOSION_ALL_STAR_MINE) && racer != 0)
	{
		const WeaponSetup_AllStar* const allStar = (*racer).m_pRacerInfo->m_pAllStar;
		if (allStar == 0 || (group = allStar->m_pExplosionGroup) == 0)
		{
			group = const_cast<WeaponSetup_ExplosionGroup*>(&m_explosions[0]);
		}
	}
	else
	{
		group = const_cast<WeaponSetup_ExplosionGroup*>(&m_explosions[type - kWPN_EXPLOSION_BOMB]);
	}
	switch (surface)
	{
	case WeaponSurfaceTypes_Air:
		return &group->m_air;
	case WeaponSurfaceTypes_Water:
		return &group->m_water;
	default:
		return &group->m_land;
	}
}

// Every weapon setup constructs itself with its defaults; the name is set by Serialise.
WeaponSetupManager::WeaponSetupManager()
{
	m_pName = 0;
}

// Debug names for the surface setups (the first word of each). The character all-star names are
// built in one SlStringT and its buffer is stored, on the default all-star groups.
void WeaponSetupManager::SetDebugNames() const
{
	WeaponSetupManager* const self = const_cast<WeaponSetupManager*>(this);
	WeaponSetup_BlastGroup* const allStarBlastGroup = m_allStarBlast.m_pBlastGroup;
	self->m_mineGroups[0].m_land.m_pDebugName = "Mine_Land";
	self->m_mineGroups[0].m_water.m_pDebugName = "Mine_Water";
	self->m_mineGroups[0].m_air.m_pDebugName = "Mine_Air";
	self->m_mineGroups[1].m_land.m_pDebugName = "Firework_Land";
	self->m_mineGroups[1].m_water.m_pDebugName = "Firework_Water";
	self->m_mineGroups[1].m_air.m_pDebugName = "Firework_Air";
	self->m_blasts.m_land.m_pDebugName = "Blast_Land";
	self->m_blasts.m_water.m_pDebugName = "Blast_Water";
	self->m_blasts.m_air.m_pDebugName = "Blast_Air";
	allStarBlastGroup->m_land.m_pDebugName = "Default_AllStar_Blast_Land";
	self->m_allStarBlast.m_pBlastGroup->m_water.m_pDebugName = "Default_AllStar_Blast_Water";
	self->m_allStarBlast.m_pBlastGroup->m_air.m_pDebugName = "Default_AllStar_Blast_Air";
	self->m_allStarMine.m_pMineGroup->m_land.m_pDebugName = "Default_AllStar_Mine_Land";
	self->m_allStarMine.m_pMineGroup->m_water.m_pDebugName = "Default_AllStar_Mine_Water";
	self->m_allStarMine.m_pMineGroup->m_air.m_pDebugName = "Default_AllStar_Mine_Air";
	self->m_allStarRocket.m_pRocketGroup->m_landWaterAir.m_pDebugName = "Default_AllStar_Rocket_LandWaterAir";
	SlStringT<char> name;
	for (unsigned int i = 0; i < GameDatabase::m_uNumRacers; ++i)
	{
		const WeaponSetup_AllStar& character = self->m_allStarCharacters[i];
		const RacerInfo* const record = character.m_pRacerInfo;
		if (record == 0)
		{
			continue;
		}
		const int type = character.m_weaponType;
		if (type == kWPN_ROCKET_ALLSTAR)
		{
			name.Sprintf("%u_%s_AllStar_Rocket_LandWaterAir", i, record->m_pName);
			self->m_allStarRocket.m_pRocketGroup->m_landWaterAir.m_pDebugName = name.AsChar();
		}
		else if (type == kWPN_MINE_ALLSTAR)
		{
			name.Sprintf("%u_%s_AllStar_Mine_Land", i, record->m_pName);
			self->m_allStarMine.m_pMineGroup->m_land.m_pDebugName = name.AsChar();
			name.Sprintf("%u_%s_AllStar_Mine_Water", i, character.m_pRacerInfo->m_pName);
			self->m_allStarMine.m_pMineGroup->m_water.m_pDebugName = name.AsChar();
			name.Sprintf("%u_%s_AllStar_Mine_Air", i, character.m_pRacerInfo->m_pName);
			self->m_allStarMine.m_pMineGroup->m_air.m_pDebugName = name.AsChar();
		}
		else if (type == kWPN_BLAST_ALLSTAR)
		{
			name.Sprintf("%u_%s_AllStar_Blast_Land", i, record->m_pName);
			self->m_allStarBlast.m_pBlastGroup->m_land.m_pDebugName = name.AsChar();
			name.Sprintf("%u_%s_AllStar_Blast_Water", i, character.m_pRacerInfo->m_pName);
			self->m_allStarBlast.m_pBlastGroup->m_water.m_pDebugName = name.AsChar();
			name.Sprintf("%u_%s_AllStar_Blast_Air", i, character.m_pRacerInfo->m_pName);
			self->m_allStarBlast.m_pBlastGroup->m_air.m_pDebugName = name.AsChar();
		}
	}
}
