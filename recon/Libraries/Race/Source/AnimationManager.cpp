#include "AnimStateInfo.h"
#include "AnimationManager.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "GameDatabase.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "GenHashTableAnimationHashes.h"
#include "SlMemory/Common/SlMemory.h"
#include <vector>
#include <string.h>
#include "Libraries/Race/Source/GameConfig.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The animation database: a std::vector of AnimationDatabaseEntry (AnimStateInfo.h), one per
// racer, vehicle type and animation file prefix, holding the state definitions made for it.
// AddStream fills one stream's description from the animation sheet's row (its name hash,
// "AnimName") and the optional parameter row (priority, looping, queue time). The vector's
// helpers are the MSVC 2010 library's, instantiated here.
// Names are descriptive.

std::vector<AnimationDatabaseEntry> g_AnimationManager_Database;         // 0x00C4C74C

namespace
{
	// one row of the state table (0x5C bytes)
	struct AnimStateTableRow
	{
		unsigned int m_hash;
		unsigned int m_unknown4;
		unsigned int m_unknown8;
		unsigned int m_columns[20];
	};
}

// the states: hash, two flags, the stream column hashes (ended by ::HASH_Anim_Unknown); the ::HASH_AnimStateUnknown row ends it
AnimStateTableRow g_AnimationManager_StateTable[27] =
{
	{ HASH_AnimStateGo, 0, 0,{ HASH_Anim_Go, HASH_Anim_Unknown } },
	{ HASH_AnimStateDriving, 0, 0,{ HASH_Anim_Drive, HASH_Anim_Startline_Idle, HASH_Anim_Drive_DriftLeft, HASH_Anim_Drive_DriftRight, HASH_Anim_Drive_SteerLeft, HASH_Anim_Drive_SteerRight, HASH_Anim_Unknown } },
	{ HASH_AnimStateReverse, 0, 0,{ HASH_Anim_IntoReverse, HASH_Anim_Reverse, HASH_Anim_OutOfReverse, HASH_Anim_Unknown } },
	{ HASH_AnimStateBoost, 1, 0,{ HASH_Anim_Boost, HASH_Anim_Unknown } },
	{ HASH_AnimStateFidget, 0, 1,{ HASH_Anim_DriveIdle_Fidget01, HASH_Anim_DriveIdle_Fidget02, HASH_Anim_DriveIdle_Fidget03, HASH_Anim_DriveIdle_Fidget04, HASH_Anim_Startline_Idle_01, HASH_Anim_Startline_Idle_02, HASH_Anim_Startline_Idle_03, HASH_Anim_Unknown } },
	{ HASH_AnimStateTransform, 3, 3,{ HASH_Anim_Transform_Car_Plane, HASH_Anim_Transform_Car_Boat, HASH_Anim_Transform_Plane_Car, HASH_Anim_Transform_Plane_Boat, HASH_Anim_Transform_Boat_Plane, HASH_Anim_Transform_Boat_Car, HASH_Anim_Unknown } },
	{ HASH_AnimStateAllStar, 3, 3,{ HASH_Anim_PowerUp, HASH_Anim_Unknown } },
	{ HASH_AnimStateSuperSonic, 3, 3,{ HASH_Anim_Happy_04, HASH_Anim_Unknown } },
	{ HASH_AnimStateAllStarAttack, 3, 3,{ HASH_Anim_Attack, HASH_Anim_Unknown } },
	{ HASH_AnimStateCollision, 2, 1,{ HASH_Anim_Spinout_Left, HASH_Anim_Spinout_Right, HASH_Anim_Flipout, HASH_Anim_Shunt_Left_Soft, HASH_Anim_Shunt_Right_Soft, HASH_Anim_Shunt_Front_Soft, HASH_Anim_Shunt_Back_Soft, HASH_Anim_Shunt_Left_Medium, HASH_Anim_Shunt_Right_Medium, HASH_Anim_Shunt_Front_Medium, HASH_Anim_Shunt_Back_Medium, HASH_Anim_Shunt_Left_Hard, HASH_Anim_Shunt_Right_Hard, HASH_Anim_Shunt_Front_Hard, HASH_Anim_Shunt_Back_Hard, HASH_Anim_Unknown } },
	{ HASH_AnimStateLanding, 0, 1,{ HASH_Anim_Land01, HASH_Anim_Land02, HASH_Anim_Land03, HASH_Anim_Land04, HASH_Anim_Unknown } },
	{ HASH_AnimStateDizzy, 0, 2,{ HASH_Anim_In_Dizzy, HASH_Anim_Dizzy, HASH_Anim_Out_Dizzy, HASH_Anim_Unknown } },
	{ HASH_AnimStateDancing, 0, 2,{ HASH_Anim_In_Dancing, HASH_Anim_Dancing, HASH_Anim_Out_Dancing, HASH_Anim_Unknown } },
	{ HASH_AnimStateElectrocuted, 0, 2,{ HASH_Anim_In_Electrocuted, HASH_Anim_Electrocuted, HASH_Anim_Out_Electrocuted, HASH_Anim_Unknown } },
	{ HASH_AnimStateSleepy, 0, 2,{ HASH_Anim_In_Sleepy, HASH_Anim_Sleepy, HASH_Anim_Out_Sleepy, HASH_Anim_Unknown } },
	{ HASH_AnimStateReaction, 0, 2,{ HASH_Anim_WinRace_01, 0x7E1D263B, 0xA4110A2B, 0xC6B13057, HASH_Anim_LoseRace_01, HASH_Anim_LoseRace_02, HASH_Anim_LoseRace_03, HASH_Anim_LoseRace_04, HASH_Anim_Happy_01, HASH_Anim_Happy_02, HASH_Anim_Happy_03, HASH_Anim_Happy_04, HASH_Anim_Sad_01, HASH_Anim_Sad_02, HASH_Anim_Sad_03, HASH_Anim_Sad_04, HASH_Anim_Taunt_01, HASH_Anim_Taunt_02, HASH_Anim_Taunt_03, HASH_Anim_Taunt_04 } },
	{ HASH_AnimStateOvertakeReaction, 0, 2,{ HASH_Anim_Overtake_Left, HASH_Anim_Overtake_Left_02, HASH_Anim_Overtake_Right, HASH_Anim_Overtake_Right_02, HASH_Anim_Unknown } },
	{ HASH_AnimStatePreRace, 0, 0,{ HASH_Anim_PreRace_Idle, 0x00C1B09C, HASH_Anim_PreRace_Anim_02, HASH_Anim_PreRace_Anim_03, HASH_Anim_Unknown } },
	{ HASH_AnimStateStartLine, 0, 0,{ HASH_Anim_Startline_Idle, HASH_Anim_Startline_Idle_01, HASH_Anim_Startline_Idle_02, HASH_Anim_Startline_Idle_03, HASH_Anim_Unknown } },
	{ HASH_AnimStateExplosion, 2, 0,{ HASH_Anim_Explosion_Left, HASH_Anim_Explosion_Right, HASH_Anim_Shunt_Front_Medium, HASH_Anim_Shunt_Back_Medium, HASH_Anim_Flipout, HASH_Anim_Unknown } },
	{ HASH_AnimStateTwoWheels, 2, 0,{ HASH_Anim_Into_Explosion_Left, HASH_Anim_Explosion_Left, HASH_Anim_Outof_Explosion_Left, HASH_Anim_Into_Explosion_Right, HASH_Anim_Explosion_Right, HASH_Anim_Outof_Explosion_Right, HASH_Anim_Unknown } },
	{ HASH_AnimStateSpinOut, 2, 0,{ HASH_Anim_Spinout_Left, HASH_Anim_Out_Spinout_Left, HASH_Anim_Spinout_Right, HASH_Anim_Out_Spinout_Right, HASH_Anim_Unknown } },
	{ HASH_AnimStateSquash, 2, 0,{ HASH_Anim_Squash_Into_Squash, HASH_Anim_Squash_Squash, HASH_Anim_Squash_Out_Of_Squash, HASH_Anim_Unknown } },
	{ HASH_AnimStateRaceEnd, 4, 4,{ HASH_Anim_RaceEndStart, HASH_Anim_RaceEndLoop, HASH_Anim_Unknown } },
	{ HASH_AnimStateRaceEndApplause, 4, 4,{ HASH_Anim_RaceEndApplause, HASH_Anim_Unknown } },
	{ HASH_AnimStateRaceEndLose, 3, 3,{ HASH_Anim_Startline_Idle, HASH_Anim_Startline_Idle_01, HASH_Anim_Startline_Idle_02, HASH_Anim_Startline_Idle_03, HASH_Anim_Drive, HASH_Anim_DriveIdle_Fidget01, HASH_Anim_DriveIdle_Fidget02, HASH_Anim_DriveIdle_Fidget03, HASH_Anim_DriveIdle_Fidget04, HASH_Anim_Sad_01, HASH_Anim_Sad_02, HASH_Anim_Sad_03, HASH_Anim_Sad_04, HASH_Anim_LoseRace_01, HASH_Anim_Unknown } },
	{ HASH_AnimStateUnknown },
};    // 0x00B901E8

::sAnimStateInfo g_AnimationManager_StateDefs[9];                            // 0x00C4C6C0

// zero-initialised data of this file (formerly mirrored from the executable)

bool AnimationManager::m_bAnimDefsCreated;                                    // 0x00C4C708

// Nothing loaded; the shared state definitions are made again by the next manager that needs them.
AnimationManager::AnimationManager()
{
	m_state = 0;
	m_unknown4 = 0;
	AnimationManager::m_bAnimDefsCreated = false;
}

void AnimationManager::Update()
{
}

void AddStream(AnimationControllerStreamInfo* info, Column* anim, Column* params)
{
	info->m_nameHash = anim->m_nameHash;
	info->m_animName = anim->GetString("AnimName", "");
	if (params != 0)
	{
		info->m_priority = params->GetInt("uPriority", 0);
		info->m_looping = params->GetInt("bLoopingAnim", 0) != 0;
		info->m_queueTime = params->GetFloat("fQueueTime", 0.0f);
	}
}

// CreateAnimStateDefsFor: the animation states (the table, ended by the hash
// ::HASH_AnimStateUnknown: a state hash, two flags and the stream column hashes, ended by ::HASH_Anim_Unknown) for
// one animation sheet (and an optional second one): each state gets the streams whose columns
// the sheets have and the "AnimParams" sheet describes (AddStream), ended by an empty stream
// (priority 0, looping, queue time 1). The state definitions end with the table's end hash.
// Returned in EDX:EAX with the file prefix given.
::sAnimStateInfo AnimationManager::CreateAnimStateDefsFor(const char* sheetName, const char* extraName, ExcelData* database, const char* prefix)
{
	Worksheet* const sheet = sheetName != 0 ? database->GetWorksheet(sheetName) : 0;
	Worksheet* const extra = extraName != 0 ? database->GetWorksheet(extraName) : 0;
	Worksheet* const params = GameDatabase::m_AnimParamsExcelData.GetWorksheet("AnimParams");
	::sAnimStateInfo result;
	result.m_pFilePrefix = prefix;
	result.m_pStates = 0;
	if (sheet == 0 || params == 0)
	{
		return result;
	}
	unsigned int states = 0;
	while (g_AnimationManager_StateTable[states].m_hash != HASH_AnimStateUnknown)
	{
		++states;
	}
	AnimStateDef* const defs = new AnimStateDef[states + 1];
	if (defs != 0)
	{
		unsigned int total = 0;
		for (unsigned int i = 0; g_AnimationManager_StateTable[i].m_hash != HASH_AnimStateUnknown; ++i)
		{
			unsigned int count = 0;
			for (const unsigned int* column = g_AnimationManager_StateTable[i].m_columns; *column != HASH_Anim_Unknown; ++column)
			{
				if (sheet->GetColumnByName(*column) != 0)
				{
					++count;
				}
				if (extra != 0 && extra->GetColumnByName(*column) != 0)
				{
					++count;
				}
			}
			total += count + 1;
		}
		AnimationControllerStreamInfo* const streams = new AnimationControllerStreamInfo[total + 1];
		unsigned int used = 0;
		unsigned int i = 0;
		for (; g_AnimationManager_StateTable[i].m_hash != HASH_AnimStateUnknown; ++i)
		{
			unsigned int count = 0;
			for (const unsigned int* column = g_AnimationManager_StateTable[i].m_columns; *column != HASH_Anim_Unknown; ++column)
			{
				if (sheet->GetColumnByName(*column) != 0)
				{
					++count;
				}
				if (extra != 0 && extra->GetColumnByName(*column) != 0)
				{
					++count;
				}
			}
			AnimationControllerStreamInfo* info = 0;
			if (count != 0)
			{
				info = &streams[used];
				used += 1 + count;
				if (info != 0)
				{
					unsigned int k = 0;
					for (const unsigned int* column = g_AnimationManager_StateTable[i].m_columns; *column != HASH_Anim_Unknown; ++column)
					{
						Column* const param = params->GetColumnByName(*column);
						if (param == 0)
						{
							continue;
						}
						Column* anim = sheet->GetColumnByName(*column);
						if (anim != 0)
						{
							AddStream(&info[k], anim, param);
							++k;
						}
						if (extra != 0 && (anim = extra->GetColumnByName(*column)) != 0)
						{
							AddStream(&info[k], anim, param);
							++k;
						}
					}
					AnimationControllerStreamInfo& end = info[k];
					end.m_queueTime = 1.0f;
					end.m_nameHash = HASH_Anim_Unknown;
					end.m_animName = 0;
					end.m_looping = 1;
					end.m_priority = 0;
				}
			}
			AnimStateDef& def = defs[i];
			def.m_hash = g_AnimationManager_StateTable[i].m_hash;
			def.m_unknownA = static_cast<unsigned char>(g_AnimationManager_StateTable[i].m_unknown4);
			def.m_pStreams = info;
			def.m_unknownB = static_cast<unsigned char>(g_AnimationManager_StateTable[i].m_unknown8);
			def.m_streamCount = static_cast<short>(count);
		}
		AnimStateDef& end = defs[i];
		end.m_hash = HASH_AnimStateUnknown;
		end.m_streamCount = 0;
		end.m_unknownA = 0;
		end.m_unknownB = 0;
		end.m_pStreams = 0;
	}
	result.m_pStates = defs;
	return result;
}

// The destructor: the state set to 2.
AnimationManager::~AnimationManager()
{
	m_state = 2;
}

::sAnimStateInfo* AnimationManager::GetAnimDefs(const char* type, const char* prefix)
{
	for (unsigned int i = 0; i < g_AnimationManager_Database.size(); ++i)
	{
		if (strcmp(type, g_AnimationManager_Database[i].m_type) == 0 && strcmp(prefix, g_AnimationManager_Database[i].m_pFilePrefix) == 0)
		{
			return &g_AnimationManager_Database[i].m_info;
		}
	}
	return 0;
}

// CreateDatabaseEntry: one database entry for a racer: the state definitions of the given set
// with the entry's animation file prefix.
void AnimationManager::CreateDatabaseEntry(int set, unsigned int racerHash, const char* type, const char* scenePath, const char* prefix)
{
	AnimationDatabaseEntry entry;
	entry.m_racerHash = racerHash;
	entry.m_type = type;
	entry.m_scenePath = scenePath;
	entry.m_pFilePrefix = prefix;
	entry.m_info = g_AnimationManager_StateDefs[set];
	entry.m_info.m_pFilePrefix = prefix;
	entry.m_loaded = false;
	g_AnimationManager_Database.push_back(entry);
}

// CreateCharacterAnimations: the shared state definitions are made once: the
// character over car, boat and plane, the transform, the car, boat, plane and transform
// vehicles and the real; then the racer's nine database entries (driver per vehicle model, the
// vehicles, the real model) under "Characters\<name>\Scenes\".
void AnimationManager::CreateCharacterAnimations(RacerInfo* info, ExcelData* database)
{
	if (!m_bAnimDefsCreated)
	{
		g_AnimationManager_StateDefs[0] = CreateAnimStateDefsFor("Character", "Car", database, "");
		g_AnimationManager_StateDefs[1] = CreateAnimStateDefsFor("Character", "Boat", database, "");
		g_AnimationManager_StateDefs[2] = CreateAnimStateDefsFor("Character", "Plane", database, "");
		g_AnimationManager_StateDefs[3] = CreateAnimStateDefsFor("Transform", 0, database, "");
		g_AnimationManager_StateDefs[4] = CreateAnimStateDefsFor("Car", 0, database, "");
		g_AnimationManager_StateDefs[5] = CreateAnimStateDefsFor("Boat", 0, database, "");
		g_AnimationManager_StateDefs[6] = CreateAnimStateDefsFor("Plane", 0, database, "");
		g_AnimationManager_StateDefs[7] = CreateAnimStateDefsFor("Transform", 0, database, "");
		g_AnimationManager_StateDefs[8] = CreateAnimStateDefsFor("Real", 0, database, "");
		m_bAnimDefsCreated = true;
	}
	SlStringT<char> scenes;
	scenes = "Characters\\";
	scenes += info->m_pName;
	scenes += "\\Scenes\\";
	CreateDatabaseEntry(0, info->m_hash, "driver", scenes.AsChar(), info->m_pCarAnimationFilePrefix);
	CreateDatabaseEntry(1, info->m_hash, "driver", scenes.AsChar(), info->m_pBoatAnimationFilePrefix);
	CreateDatabaseEntry(2, info->m_hash, "driver", scenes.AsChar(), info->m_pPlaneAnimationFilePrefix);
	CreateDatabaseEntry(3, info->m_hash, "driver", scenes.AsChar(), info->m_pTransformAnimationFilePrefix);
	CreateDatabaseEntry(4, info->m_hash, "car", scenes.AsChar(), info->m_pCarAnimationFilePrefix);
	CreateDatabaseEntry(5, info->m_hash, "boat", scenes.AsChar(), info->m_pBoatAnimationFilePrefix);
	CreateDatabaseEntry(6, info->m_hash, "plane", scenes.AsChar(), info->m_pPlaneAnimationFilePrefix);
	CreateDatabaseEntry(7, info->m_hash, "transform", scenes.AsChar(), info->m_pTransformAnimationFilePrefix);
	CreateDatabaseEntry(8, info->m_hash, "real", scenes.AsChar(), info->m_pRealAnimationFilePrefix);
}
