// What a hit does to the victim, per weapon: how much it slows the racer down (0..3) and how
// many coins it makes the racer drop (0..5). The setup is a table of 17 entries of
// {weapon name, WeaponHitResult}, 12 bytes each, saved in the "WeaponHits" XML attribute twice
// over: once as "Slowdown/SlowdownSeverity" and once as "CoinDrops/NumCoinsToDrop".
//
// Identifiers that are not from the matched symbols are
// descriptive guesses: WeaponHitEntry, m_entries, m_result, m_slowdownSeverity and m_numCoinsToDrop (named
// in w31.overrides.csv, after the XML names), kNumEntries, the ranges' constants and all
// parameter and local names. The weapon names are the strings the constructor stores; which
// weapon each is (Ice_Level1..3 for the ice weapon, UF0_* for the UFO) is read from the names only.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponHitResult.h"
#include "WeaponHitSetup.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"

class SlXMLAttribute;

namespace
{
	const int kNumEntries = 17;

	const int kCoinsMin = 0;
	const int kCoinsMax = 5;
}

void WeaponHitResult::SerialiseSlowdownSeverity(SlXMLAttribute* attribute, const char* name, unsigned int flags)
{
	SlXML::AccessS32(attribute, name, &m_slowdownSeverity, flags, kSlowdown_None, kSlowdown_Heavy);
}

void WeaponHitResult::SerialiseNumCoinsToDrop(SlXMLAttribute* attribute, const char* name, unsigned int flags)
{
	SlXML::AccessU32(attribute, name, &m_numCoinsToDrop, flags, kCoinsMin, kCoinsMax);
}

WeaponHitSetup::WeaponHitSetup()
{
	WeaponHitEntry* const entries = m_entries;  // the results zeroed by their constructors

	entries[0].m_pName = "Ice_Level1";
	entries[0].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Medium;
	entries[0].m_result.m_numCoinsToDrop = 1;
	entries[1].m_pName = "Ice_Level2";
	entries[1].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	entries[1].m_result.m_numCoinsToDrop = 2;
	entries[2].m_pName = "Ice_Level3";
	entries[2].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	entries[2].m_result.m_numCoinsToDrop = 3;
	entries[3].m_pName = "UF0_Level1";
	entries[3].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Light;
	entries[3].m_result.m_numCoinsToDrop = 1;
	entries[4].m_pName = "UF0_Level2";
	entries[4].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Medium;
	entries[4].m_result.m_numCoinsToDrop = 2;
	entries[5].m_pName = "UF0_Level3";
	entries[5].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	entries[5].m_result.m_numCoinsToDrop = 3;
	entries[6].m_pName = "Twister";
	entries[6].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Light;
	entries[6].m_result.m_numCoinsToDrop = 1;
	entries[7].m_pName = "Firework";
	entries[7].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	entries[7].m_result.m_numCoinsToDrop = 1;
	entries[8].m_pName = "Drone";
	entries[8].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	entries[8].m_result.m_numCoinsToDrop = 1;
	entries[9].m_pName = "Pufferfish";
	entries[9].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	entries[9].m_result.m_numCoinsToDrop = 1;
	entries[10].m_pName = "HotRod";
	entries[10].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Medium;
	entries[10].m_result.m_numCoinsToDrop = 1;
	entries[11].m_pName = "HotRodSidePush";
	entries[11].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Medium;
	entries[11].m_result.m_numCoinsToDrop = 1;
	entries[12].m_pName = "Swarm";
	entries[12].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	entries[12].m_result.m_numCoinsToDrop = 1;
	entries[13].m_pName = "IceExplosion";
	entries[13].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_None;
	entries[13].m_result.m_numCoinsToDrop = 0;
	entries[14].m_pName = "PufferfishExplosion";
	entries[14].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_None;
	entries[14].m_result.m_numCoinsToDrop = 0;
	entries[15].m_pName = "RocketExplosion";
	entries[15].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_None;
	entries[15].m_result.m_numCoinsToDrop = 0;
	entries[16].m_pName = "BombExplosion";
	entries[16].m_result.m_slowdownSeverity = WeaponHitResult::kSlowdown_Medium;
	entries[16].m_result.m_numCoinsToDrop = 0;
}

void WeaponHitSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	WeaponHitEntry* const entries = m_entries;

	SlXMLAttribute* const hits = SlXML::AccessAttribute(parent, "WeaponHits", flags, 1);

	SlXMLAttribute* const slowdown = SlXML::AccessAttribute(hits, "Slowdown", flags, 0);
	SlXML::AccessGap(slowdown, "SlowdownSeverity", flags);
	for (int i = 0; i < kNumEntries; ++i)
	{
		SlXML::AccessS32(slowdown, entries[i].m_pName, &entries[i].m_result.m_slowdownSeverity, flags, WeaponHitResult::kSlowdown_None, WeaponHitResult::kSlowdown_Heavy);
	}

	SlXMLAttribute* const coins = SlXML::AccessAttribute(hits, "CoinDrops", flags, 0);
	SlXML::AccessGap(coins, "NumCoinsToDrop", flags);
	for (int i = 0; i < kNumEntries; ++i)
	{
		SlXML::AccessU32(coins, entries[i].m_pName, &entries[i].m_result.m_numCoinsToDrop, flags, kCoinsMin, kCoinsMax);
	}
}

// GetWeaponHitSetup: the table entry for a weapon type and level (the ice and UFO weapons have
// three levels, the hot rod a side push); weapons without an entry get a shared empty result
// (a function-local static). The second overload hands back the
// severity one lower (the table's 0 means none, the game's -1) and the coins.
const WeaponHitResult* WeaponHitSetup::GetWeaponHitSetup(WeaponType type, unsigned int level) const
{
	const WeaponHitResult* result = 0;
	switch (type)
	{
	case ::kWPN_NON_HOMING_ROCKET: case ::kWPN_NON_HOMING_ROCKET_ALT: case ::kWPN_ARENA_NON_HOMING_ROCKET:
	case ::kWPN_WATER_ICE_CANNON: case ::kWPN_WATER_ICE_CANNON_ALT: case ::kWPN_AIR_ICE_CANNON:
	case ::kWPN_AIR_ICE_CANNON_ALT:
		switch (level)
		{
		case 0:
			result = &m_entries[0].m_result;
			break;
		case 1:
			result = &m_entries[1].m_result;
			break;
		case 2:
			result = &m_entries[2].m_result;
			break;
		}
		break;
	case ::kWPN_FLIPPY: case ::kWPN_FLIPPY_ALT:
		result = &m_entries[6].m_result;
		break;
	case ::kWPN_MINE:
		result = &m_entries[9].m_result;
		break;
	case ::kWPN_FIREWORK:
		result = &m_entries[7].m_result;
		break;
	case ::kWPN_BLAST:
		result = level == 0 ? &m_entries[10].m_result : &m_entries[11].m_result;
		break;
	case ::kWPN_WARP:
		switch (level)
		{
		case 0:
			result = &m_entries[3].m_result;
			break;
		case 1:
			result = &m_entries[4].m_result;
			break;
		case 2:
			result = &m_entries[5].m_result;
			break;
		}
		break;
	case KWPN_1ST_PLACE_ATTACK:
		result = &m_entries[12].m_result;
		break;
	case KWPN_RC_HOMING_MISSILE:
		result = &m_entries[8].m_result;
		break;
	case ::kWPN_EXPLOSION_BOMB:
		result = &m_entries[16].m_result;
		break;
	case ::kWPN_EXPLOSION_ROCKET:
		result = &m_entries[15].m_result;
		break;
	case ::kWPN_EXPLOSION_NON_HOMING_ROCKET:
		result = &m_entries[13].m_result;
		break;
	case ::kWPN_EXPLOSION_PUFFERFISH:
		result = &m_entries[14].m_result;
		break;
	default:
		break;
	}
	if (result == 0)
	{
		static WeaponHitResult defaultResult;
		return &defaultResult;
	}
	return result;
}

void WeaponHitSetup::GetWeaponHitSetup(WeaponType type, unsigned int level, SlowdownSeverity& severity, unsigned int& coins) const
{
	const WeaponHitResult* const result = GetWeaponHitSetup(type, level);
	severity.m_value = static_cast<unsigned int>(result->m_slowdownSeverity - 1);
	coins = result->m_numCoinsToDrop;
}
