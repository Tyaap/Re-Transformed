// The blast weapon's setup group: WeaponSetup_BlastGroup::Serialise saves the group, three
// surface setups (WeaponSetup_Blast: land, water, air), each in a child attribute of its own;
// the boost step keys "Boost_Level_%u" / "Boost_Time_%u" are built in an SlStringT.
// The XML names are the original strings.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "WeaponSetup_Blast.h"

// One surface's blast defaults (debug name "unknown"); the XML may override them.
WeaponSetup_Blast::WeaponSetup_Blast()
{
	m_pDebugName = "unknown";
	m_timer = 4.0f;
	m_collisionDuration = 0.0f;
	m_vFXDuration = 4.0f;
	m_repulsionDelay = 0.0f;
	m_hitRadiusMaxStart = 6.0f;
	m_hitRadiusMinStart = 3.0f;
	m_strengthMaxStart = 75.0f;
	m_strengthMinStart = 30.0f;
	m_hitRadiusMaxEnd = 6.0f;
	m_hitRadiusMinEnd = 3.0f;
	m_strengthMaxEnd = 75.0f;
	m_strengthMinEnd = 30.0f;
	m_arenaStrengthMultiplier = 1.25f;
	m_animOffset = 1.0f;
	m_continuousImpulses = 1;
	m_baseMass = 1000.0f;
	m_massMultiplier = 0.0f;
	m_parentToOwner = 1;
	m_launchSpeed = 0.0f;
	m_boostLevel[0] = 2;
	m_boostLevel[1] = 3;
	m_boostLevel[2] = 4;
	m_boostTime[0] = 0.0f;
	m_boostTime[1] = 2.0f;
	m_boostTime[2] = 4.0f;
	m_boostTotal = 5.0f;
	m_useBoost = 1;
	m_implodeSlowdown = 0;
	m_defaultNumShots = 1;
	m_maxConcurrentShots = 1;
	m_minConcurrentShots = 1;
	m_reloadTime = 1.0f;
	m_boostCameraEffect = 0;
	m_flameVelMin = 1.0f;
	m_flameVelMax = 3.0f;
	m_flameSpawnMin = 1.0f;
	m_flameSpawnMax = 2.0f;
	m_flameScaleMin = 1.0f;
	m_flameScaleMax = 1.25f;
	m_flameRMin = 1.0f;
	m_flameGMin = 1.0f;
	m_flameBMin = 1.0f;
	m_flameAMin = 1.0f;
	m_flameRMax = 1.0f;
	m_flameGMax = 1.0f;
	m_flameBMax = 1.0f;
	m_flameAMax = 1.0f;
	m_warningBeepTime = 2.5f;
	m_driverStatusEffect = 0;
	m_driverStatusDuration = 0.0f;
	m_doScale = 0;
	m_doTranslation = 1;
}

void WeaponSetup_Blast::Serialise(SlXMLAttribute* parent, const char* name, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, name, flags, 1);
	SlXML::AccessF32(group, "Timer", &m_timer, flags, 0.0f, 50.0f, 0.125f);
	SlXML::AccessF32(group, "Collision_Duration", &m_collisionDuration, flags, 0.0f, 50.0f, 0.01f);
	SlXML::AccessF32(group, "VFX_Duration", &m_vFXDuration, flags, 0.0f, 50.0f, 0.01f);
	SlXML::AccessF32(group, "Repulsion_Delay", &m_repulsionDelay, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Hit_Radius_Max_Start", &m_hitRadiusMaxStart, flags, 0.0f, 350.0f, 0.5f);
	SlXML::AccessF32(group, "Hit_Radius_Min_Start", &m_hitRadiusMinStart, flags, 0.0f, 350.0f, 0.5f);
	SlXML::AccessF32(group, "Strength_Max_Start", &m_strengthMaxStart, flags, 0.0f, 200.0f, 0.5f);
	SlXML::AccessF32(group, "Strength_Min_Start", &m_strengthMinStart, flags, 0.0f, 200.0f, 0.5f);
	SlXML::AccessF32(group, "Hit_Radius_Max_End", &m_hitRadiusMaxEnd, flags, 0.0f, 350.0f, 0.5f);
	SlXML::AccessF32(group, "Hit_Radius_Min_End", &m_hitRadiusMinEnd, flags, 0.0f, 350.0f, 0.5f);
	SlXML::AccessF32(group, "Strength_Max_End", &m_strengthMaxEnd, flags, 0.0f, 200.0f, 0.5f);
	SlXML::AccessF32(group, "Strength_Min_End", &m_strengthMinEnd, flags, 0.0f, 200.0f, 0.5f);
	SlXML::AccessF32(group, "ArenaStrengthMultiplier", &m_arenaStrengthMultiplier, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Anim_Offset", &m_animOffset, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessBool(group, "Continuous_Impulses", &m_continuousImpulses, flags);
	SlXML::AccessF32(group, "Base_Mass", &m_baseMass, flags, 0.0f, 5000.0f, 10.0f);
	SlXML::AccessF32(group, "Mass_Multiplier", &m_massMultiplier, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessBool(group, "Parent_To_Owner", &m_parentToOwner, flags);
	SlXML::AccessF32(group, "Launch_Speed", &m_launchSpeed, flags, 0.01f, 300.0f, 0.01f);
	SlXML::AccessF32(group, "WarningBeepTime", &m_warningBeepTime, flags, 0.0f, 4.0f, 0.01f);
	SlStringT<char> key;
	for (unsigned int i = 0; i < 3; ++i)
	{
		key.Sprintf("Boost_Level_%u", i);
		SlXML::AccessU32(group, key.AsChar(), &m_boostLevel[i], flags, 0, 6);
		if (i != 0)
		{
			key.Sprintf("Boost_Time_%u", i);
			SlXML::AccessF32(group, key.AsChar(), &m_boostTime[i], flags, 0.0f, 10.0f, 0.01f);
		}
	}
	SlXML::AccessF32(group, "Boost_Total", &m_boostTotal, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessBool(group, "Use_Boost", &m_useBoost, flags);
	SlXML::AccessBool(group, "Boost_Camera_Effect", &m_boostCameraEffect, flags);
	SlXML::AccessS32(group, "Implode_Slowdown", &m_implodeSlowdown, flags, 0, 2);
	SlXML::AccessS32(group, "Default_num_shots", &m_defaultNumShots, flags, -1, 1000);
	SlXML::AccessS32(group, "Max_concurrent_shots", &m_maxConcurrentShots, flags, -1, 1000);
	SlXML::AccessS32(group, "Min_concurrent_shots", &m_minConcurrentShots, flags, 1, 1000);
	SlXML::AccessF32(group, "Reload_Time", &m_reloadTime, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessGap(group, "Side_Flame_Effects", flags);
	SlXML::AccessF32(group, "Flame_Scale_Min", &m_flameScaleMin, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_Scale_Max", &m_flameScaleMax, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_Spawn_Min", &m_flameSpawnMin, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_Spawn_Max", &m_flameSpawnMax, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_Vel_Min", &m_flameVelMin, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_Vel_Max", &m_flameVelMax, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_R_Min", &m_flameRMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_G_Min", &m_flameGMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_B_Min", &m_flameBMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_A_Min", &m_flameAMin, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_R_Max", &m_flameRMax, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_G_Max", &m_flameGMax, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_B_Max", &m_flameBMax, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(group, "Flame_A_Max", &m_flameAMax, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessGap(group, "DriverStatusAnim", flags);
	SlXML::AccessS32(group, "Driver_Status_Effect", &m_driverStatusEffect, flags, 0, 5);
	SlXML::AccessF32(group, "Driver_Status_Duration", &m_driverStatusDuration, flags, 0.0f, 5.0f, 0.01f);
	SlXML::AccessGap(group, "Transformation", flags);
	SlXML::AccessBool(group, "Do_Scale", &m_doScale, flags);
	SlXML::AccessBool(group, "Do_Translation", &m_doTranslation, flags);
}

void WeaponSetup_BlastGroup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Blast", flags, 1);
	m_land.Serialise(group, "Land", flags);
	m_water.Serialise(group, "Water", flags);
	m_air.Serialise(group, "Air", flags);
}
