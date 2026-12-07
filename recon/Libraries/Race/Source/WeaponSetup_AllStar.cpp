#include "SlPhysics/Common/SlXML.h"
#include "WeaponHitResult.h"
#include "WeaponSetup_AllStar.h"
#include "Libraries/Race/Source/WeaponSetup_Blast.h"
#include "WeaponSetup_ExplosionGroup.h"
#include "Libraries/Race/Source/WeaponManager.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "ATG/SumoEngine/Sdk/SePostFx/Common/SlLensFlareState.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

// The weapon group is deleted through its virtual destructor; the explosion group is plain data.
WeaponSetup_AllStar::~WeaponSetup_AllStar()
{
	delete m_pRocketGroup;
	delete m_pExplosionGroup;
	m_weaponType = -1;
	m_pRocketGroup = 0;
	m_pExplosionGroup = 0;
	m_pRacerInfo = 0;
}
// Guessed: the k* names, the parameter names.

// The hit result stores the severity one up (0 = none).
void WeaponSetup_AllStar::GetWeaponHitSetup(SlowdownSeverity& severity, unsigned int& coins, WeaponHitLevel) const
{
	severity.m_value = static_cast<unsigned int>(m_params.m_weaponHit.m_slowdownSeverity - 1);
	coins = m_params.m_weaponHit.m_numCoinsToDrop;
}

void WeaponSetup_AllStar::GetExplosionHitSetup(SlowdownSeverity& severity, unsigned int& coins) const
{
	severity.m_value = static_cast<unsigned int>(m_params.m_explosionHit.m_slowdownSeverity - 1);
	coins = m_params.m_explosionHit.m_numCoinsToDrop;
}

void WeaponSetup_AllStar::AllStarSetupParams::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "WeaponHit", flags);
	m_weaponHit.SerialiseSlowdownSeverity(parent, "WeaponHit_Slowdown", flags);
	m_weaponHit.SerialiseNumCoinsToDrop(parent, "WeaponHit_NumCoinsToDrop", flags);
	SlXML::AccessGap(parent, "ExplosionHit", flags);
	m_explosionHit.SerialiseSlowdownSeverity(parent, "ExplosionHit_Slowdown", flags);
	m_explosionHit.SerialiseNumCoinsToDrop(parent, "ExplosionHit_NumCoinsToDrop", flags);
	SlXML::AccessGap(parent, "WeaponLauncherEffects", flags);
	SlXML::AccessBool(parent, "LauncherFX_OrientToTrack", &m_launcherFx.m_orientToTrack, flags);
	SlXML::AccessF32(parent, "LauncherFX_MaxRoll", &m_launcherFx.m_maxRoll, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(parent, "LauncherFX_RollRate", &m_launcherFx.m_rollRate, flags, 0.0f, 360.0f, 1.0f);
	SlXML::AccessF32(parent, "LauncherFX_RollRatePow", &m_launcherFx.m_rollRatePow, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessGap(parent, "WeaponObjectEffects", flags);
	SlXML::AccessBool(parent, "ObjectFX_OrientToTrack", &m_objectFx.m_orientToTrack, flags);
	SlXML::AccessF32(parent, "ObjectFX_MaxRoll", &m_objectFx.m_maxRoll, flags, 0.0f, 90.0f, 1.0f);
	SlXML::AccessF32(parent, "ObjectFX_RollRate", &m_objectFx.m_rollRate, flags, 0.0f, 360.0f, 1.0f);
	SlXML::AccessF32(parent, "ObjectFX_RollRatePow", &m_objectFx.m_rollRatePow, flags, 0.0f, 5.0f, 0.1f);
	SlXML::AccessGap(parent, "WeaponTrail", flags);
	SlXML::AccessVector(parent, "Trail_LocalPos", &m_trail.m_offset, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessVector(parent, "Trail_Colour", &m_trail.m_colour, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(parent, "Trail_MaxAlpha", &m_trail.m_maxAlpha, flags, 0.0f, 1.0f, 0.001f);
	SlXML::AccessF32(parent, "Trail_Width", &m_trail.m_width, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "Trail_DecayRate", &m_trail.m_decayRate, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "Trail_FadeDistance", &m_trail.m_fadeDistance, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "Trail_FadeTime", &m_trail.m_fadeTime, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessU32(parent, "Trail_SplineIntervals", &m_trail.m_splineIntervals, flags, 0, 10);
	SlXML::AccessGap(parent, "Misc", flags);
	SlXML::AccessBool(parent, "HideDriverOnLaunch", &m_hideDriverOnLaunch, flags);
}

WeaponSetup_RocketGroup::~WeaponSetup_RocketGroup()
{
	// the rocket setup's curve (m_landWaterAir.m_autoAim.m_worldDistToSelectionDist) is destroyed as a member
}

// No weapon yet (-1), no setup or explosion group, no racer.
WeaponSetup_AllStar::WeaponSetup_AllStar()
{
	m_pRocketGroup = 0;
	m_pExplosionGroup = 0;
	m_pRacerInfo = 0;
	m_weaponType = -1;
}

// The weapon's own group and its explosion group, then (when asked for) the all-star parameters.
void WeaponSetup_AllStar::Serialise(SlXMLAttribute* parent, unsigned int flags, unsigned int withParams)
{
	if (m_pRocketGroup != 0)
	{
		const char* explosion = 0;
		if (m_weaponType == kWPN_ROCKET_ALLSTAR)
		{
			m_pRocketGroup->Serialise(parent, flags);
			explosion = "RocketExplosion";
		}
		else if (m_weaponType == kWPN_MINE_ALLSTAR)
		{
			m_pMineGroup->Serialise(parent, "Mine", flags);
			explosion = "MineExplosion";
		}
		else if (m_weaponType == kWPN_BLAST_ALLSTAR)
		{
			m_pBlastGroup->Serialise(parent, flags);
			explosion = "BlastExplosion";
		}
		if (explosion != 0 && m_pExplosionGroup != 0)
		{
			m_pExplosionGroup->Serialise(parent, explosion, flags);
		}
	}
	if (withParams != 0)
	{
		m_params.Serialise(parent, flags);
	}
}

// The mine group: the land, water and air mine setups, each with the defaults.
WeaponSetup_MineGroup::WeaponSetup_MineGroup()
{
}

// Made once: the weapon's setup group (the rocket and mine groups with an explosion group of
// their own; the blast group through MemAlloc), then, if there is one, the weapon type and the
// racer record linked both ways.

void WeaponSetup_AllStar::Create(WeaponType type, RacerInfo* racer)
{
	if (m_pRocketGroup != 0)
	{
		return;
	}
	if (type == kWPN_ROCKET_ALLSTAR)
	{
		m_pRocketGroup = new WeaponSetup_RocketGroup();
		m_pExplosionGroup = new WeaponSetup_ExplosionGroup();
	}
	else if (type == kWPN_MINE_ALLSTAR)
	{
		m_pMineGroup = new WeaponSetup_MineGroup();
		m_pExplosionGroup = new WeaponSetup_ExplosionGroup();
	}
	else if (type == kWPN_BLAST_ALLSTAR)
	{
		m_pBlastGroup = new (kMemAlloc) WeaponSetup_BlastGroup();
	}
	if (m_pRocketGroup != 0)
	{
		m_weaponType = type;
		if (racer != 0)
		{
			racer->m_pAllStar = this;
			m_pRacerInfo = racer;
		}
	}
}

// The setup of this weapon's groups copied from the setup of its kind (the group's three land /
// water / air setups, then the explosion group) where both have one; the params come from the
// last setup in every case.
void WeaponSetup_AllStar::CopySetup(const WeaponSetup_AllStar& blast, const WeaponSetup_AllStar& mine,
	const WeaponSetup_AllStar& rocket, const WeaponSetup_AllStar& params)
{
	const WeaponSetup_AllStar* from = 0;
	if (m_weaponType == kWPN_ROCKET_ALLSTAR)
	{
		if (m_pRocketGroup != 0 && rocket.m_pRocketGroup != 0)
		{
			m_pRocketGroup->m_landWaterAir = rocket.m_pRocketGroup->m_landWaterAir;
			from = &rocket;
		}
	}
	else if (m_weaponType == kWPN_MINE_ALLSTAR)
	{
		WeaponSetup_MineGroup* const to = m_pMineGroup;
		if (to != 0)
		{
			const WeaponSetup_MineGroup* const source = mine.m_pMineGroup;
			if (source != 0)
			{
				to->m_land = source->m_land;
				to->m_water = source->m_water;
				to->m_air = source->m_air;
				from = &mine;
			}
		}
	}
	else if (m_weaponType == kWPN_BLAST_ALLSTAR)
	{
		if (m_pBlastGroup != 0 && blast.m_pBlastGroup != 0)
		{
			m_pBlastGroup->m_land = blast.m_pBlastGroup->m_land;
			m_pBlastGroup->m_water = blast.m_pBlastGroup->m_water;
			m_pBlastGroup->m_air = blast.m_pBlastGroup->m_air;
			from = &blast;
		}
	}
	if (from != 0 && m_pExplosionGroup != 0 && from->m_pExplosionGroup != 0)
	{
		*m_pExplosionGroup = *from->m_pExplosionGroup;
	}
	m_params = params.m_params;
}

WeaponSetup_AllStar::AllStarSetupParams::AllStarSetupParams()
{
	m_launcherFx.m_orientToTrack = 1;
	m_launcherFx.m_maxRoll = 35.0f;
	m_launcherFx.m_rollRate = 90.0f;
	m_launcherFx.m_rollRatePow = 2.0f;
	m_objectFx.m_orientToTrack = 1;
	m_objectFx.m_maxRoll = 35.0f;
	m_objectFx.m_rollRate = 90.0f;
	m_objectFx.m_rollRatePow = 2.0f;
	m_weaponHit.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	m_weaponHit.m_numCoinsToDrop = 3;
	m_hit28.m_slowdownSeverity = WeaponHitResult::kSlowdown_Heavy;
	m_hit28.m_numCoinsToDrop = 3;
	m_explosionHit.m_slowdownSeverity = WeaponHitResult::kSlowdown_Light;
	m_explosionHit.m_numCoinsToDrop = 1;
	m_trail.m_offset = SlSimdMath::SlVector4(g_SlVector4_Zero);
	m_trail.m_colour = SlSimdMath::SlVector4(g_SlVector4_One);
	m_trail.m_maxAlpha = 0.75f;
	m_trail.m_width = 1.0f;
	m_trail.m_decayRate = 5.0f;
	m_trail.m_fadeDistance = 0.25f;
	m_trail.m_fadeTime = 0.5f;
	m_trail.m_splineIntervals = 2;
	m_hideDriverOnLaunch = 0;
}
