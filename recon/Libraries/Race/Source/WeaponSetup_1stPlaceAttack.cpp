// The first place attack weapon (the swarm of bees that fly to mines laid ahead of the leader):
// the debug flag, a timer and a rear fire follow time, then one block of 0x244 bytes per
// surface (land mines, water mines, air mines): fire delay, mine radius and collision
// offsets, bee model scale and speed, fly away / avoid tuning and the time-to-hit and row
// distances of each mine, all saved as "<Surface>_<Name>".
// The XML names are the original strings.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlXML.h"
#include "WeaponSetup_1stPlaceAttack.h"
#include <stdio.h>

class SlXMLAttribute;

namespace
{
	const int kNumSurfaces = 3;
}

void WeaponSetup_1stPlaceAttack::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	WeaponSetup_1stPlaceAttack* const self = const_cast<WeaponSetup_1stPlaceAttack*>(this);
	if (flags == 0)
	{
		SlXML::AccessGap(parent, "Debug", 0);
		SlXML::AccessBool(parent, "RenderDebug", &self->m_renderDebug, 0);
	}
	SlXML::AccessGap(parent, "Misc", flags);
	SlXML::AccessF32(parent, "Timer", &self->m_timer, flags, 0.0f, 100.0f, 0.01f);
	SlXML::AccessF32(parent, "RearFireFollowOwnerTime", &self->m_rearFireFollowOwnerTime, flags, 0.0f, 10.0f, 0.01f);

	for (int index = 0; index < kNumSurfaces; ++index)
	{
		char prefix[32];
		char key[256];

		if (index == 0)
		{
			SlXML::AccessGap(parent, "LandMines", flags);
			sprintf_s(prefix, sizeof(prefix), "%s", "Land");
		}
		else if (index == 1)
		{
			SlXML::AccessGap(parent, "WaterMines", flags);
			sprintf_s(prefix, sizeof(prefix), "%s", "Water");
		}
		else if (index == 2)
		{
			SlXML::AccessGap(parent, "AirMines", flags);
			sprintf_s(prefix, sizeof(prefix), "%s", "Air");
		}

		sprintf_s(key, sizeof(key), "%s_Fire_Delay", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_fireDelay, flags, 0.0f, 10.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Mine_radius", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_mineRadius, flags, 0.0f, 100.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Mine_collisionYScale", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_mineCollisionYScale, flags, 0.0f, 50.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Mine_collisionYOffset", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_mineCollisionYOffset, flags, -100.0f, 100.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Mine_cell_radius", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_mineCellRadius, flags, 0.0f, 100.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Mine_Model_OffsetY", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_mineModelOffsetY, flags, -10.0f, 10.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Bee_Model_Scale", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_beeModelScale, flags, 0.0f, 10.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_travel_to_mine_speed", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_travelToMineSpeed, flags, 0.0f, 200.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_max_mines_per_row", prefix);
		SlXML::AccessU32(parent, key, &self->m_surfaces[index].m_maxMinesPerRow, flags, 0, 10);
		sprintf_s(key, sizeof(key), "%s_rear_fire_fixed_dist", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rearFireFixedDist, flags, -100.0f, 0.0f, 0.001f);
		sprintf_s(key, sizeof(key), "%s_FlyAwayAccn", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_flyAwayAccn, flags, 0.0f, 25000.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_FlyAwayMaxSpeed", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_flyAwayMaxSpeed, flags, 0.0f, 500.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_FlyAwayBeforeEndTime", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_flyAwayBeforeEndTime, flags, 0.0f, 10.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_FlyAwayBeforeEndAnimOffTime", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_flyAwayBeforeEndAnimOffTime, flags, 0.0f, 10.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_AvoidTriggerDist", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_avoidTriggerDist, flags, 0.0f, 500.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_AvoidAccn", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_avoidAccn, flags, 0.0f, 100000.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_AvoidDccn", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_avoidDccn, flags, 0.0f, 25000.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_AvoidYDist", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_avoidYDist, flags, 0.0f, 50.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_AvoidMaxSpeed", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_avoidMaxSpeed, flags, 0.0f, 500.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_AvoidPauseDuration", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_avoidPauseDuration, flags, 0.0f, 50.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Time_to_hit_mine_AllStar", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_timeToHitMineAllStar, flags, 0.0f, 30.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Time_to_hit_mine_A", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_timeToHitMineA, flags, 0.0f, 30.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Time_to_hit_mine_B", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_timeToHitMineB, flags, 0.0f, 30.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Time_to_hit_mine_C", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_timeToHitMineC, flags, 0.0f, 30.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Min_dist_Z_Mine_1", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_minDistZ, flags, 0.0f, 1000.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Max_dist_Z_Mine_1", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_maxDistZ, flags, 0.0f, 1000.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Row_dist_AllStar", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_rowDistAllStar, flags, 0.0f, 100.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Row_dist_A", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_rowDistA, flags, 0.0f, 100.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Row_dist_B", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_rowDistB, flags, 0.0f, 100.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Row_dist_C", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_rowDistC, flags, 0.0f, 100.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Min_rand_Y_offset_Mine_1", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_minRandYOffset, flags, -500.0f, 500.0f, 0.01f);
		sprintf_s(key, sizeof(key), "%s_Max_rand_Y_offset_Mine_1", prefix);
		SlXML::AccessF32(parent, key, &self->m_surfaces[index].m_rows[0].m_maxRandYOffset, flags, -500.0f, 500.0f, 0.01f);
	}
}

// One surface's defaults: the ten mine rows construct themselves, then the bee, fly away and
// avoid tuning.
WeaponSetup1stPlaceAttackSurface::WeaponSetup1stPlaceAttackSurface()
{
	m_fireDelay = 0.25f;
	m_unknown1E4 = 0.33333334f;
	m_unknown1E8 = 1.0f;
	m_unknown1EC = 4.0f;
	m_unknown1F0 = 3.0f;
	m_travelToMineSpeed = 1.0f;
	m_beeModelScale = 1.0f;
	m_maxMinesPerRow = 3;
	m_mineRadius = 1.0f;
	m_mineCellRadius = 1.0f;
	m_rearFireFixedDist = -5.0f;
	m_flyAwayAccn = 3000.0f;
	m_flyAwayMaxSpeed = 30.0f;
	m_flyAwayBeforeEndAnimOffTime = 1.8f;
	m_flyAwayBeforeEndTime = 2.0f;
	m_unknown21C = 25.0f;
	m_mineModelOffsetY = 0.0f;
	m_avoidTriggerDist = 5.0f;
	m_avoidAccn = 25000.0f;
	m_avoidMaxSpeed = 50.0f;
	m_avoidYDist = 3.0f;
	m_avoidDccn = 10000.0f;
	m_avoidPauseDuration = 2.0f;
	m_mineCollisionYScale = 1.0f;
	m_mineCollisionYOffset = 0.0f;
}

// No debug rendering, a 5 s timer and 1 s of rear fire following; the surfaces construct
// themselves.
WeaponSetup_1stPlaceAttack::WeaponSetup_1stPlaceAttack()
{
	m_renderDebug = 0;
	m_timer = 5.0f;
	m_rearFireFollowOwnerTime = 1.0f;
}
