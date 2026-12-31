#pragma once
#include "AIProfileTypes.h"

class Column;

class AIProfileManager
{
public:
	static AIProfile_Opponent* ms_pOpponent;  // 0x00BD0CA0
	static AIProfile_Abilities* ms_pAbilities;  // 0x00BD0C98
	static AIProfile_CatchupSegment* ms_pCatchupSegment;  // 0x00BD0C9C
	static AIProfile_CatchupZone* ms_pCatchupZone;  // 0x00BD0CAC
	static AIProfile_CatchupZoneContainer* ms_pCatchupZoneContainer;  // 0x00BD0CB0
	static AIProfile_Game* ms_pGame;  // 0x00BD0CA8
	static AIProfile_OpponentContainer* ms_pOpponentContainer;  // 0x00BD0CA4
	static AIProfile_VehicleHandling* ms_pVehicleHandling;  // 0x00BD0C94
	static AIProfile_Weapons* ms_pWeapons;  // 0x00BD0C90
	static AIProfile_Weapons* AddWeapons(unsigned int hash);  // return type guessed
	static AIProfile_CatchupZoneContainer* AddCatchupZoneContainer(unsigned int hash);  // return type guessed
	static AIProfile_OpponentContainer* AddOpponentContainer(unsigned int hash);  // return type guessed
	static AIProfile_Opponent* AddOpponent(unsigned int hash);  // return type guessed
	static AIProfile_CatchupSegment* AddCatchupSegment(unsigned int hash);  // return type guessed
	static AIProfile_Game* AddGame(unsigned int hash);  // return type guessed
	static AIProfile_CatchupZone* AddCatchupZone(unsigned int hash);  // return type guessed
	static void Shutdown();  // 0x006FB6A0
	static unsigned int Count(AIProfile_Base* list);  // 0x006FB870
	static AIProfile_Base* FindByIndex(AIProfile_Base* list, unsigned int index);  // 0x006FB890
	static AIProfile_Base* FindByHash(AIProfile_Base* list, unsigned int hash);  // 0x006FB8C0
	static AIProfile_Base* AddVehicleHandling(unsigned int hash);  // 0x006FBC40
	static AIProfile_Base* AddAbilities(unsigned int hash);  // 0x006FBC90
	static void GetProjectileAimingSetup(ProjectileAimingSetup* setup, const char* weapon, const char* direction, Column* column);  // 0x006FBD20
	static void Init();  // 0x006FBFA0
};
