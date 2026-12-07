#include "WTEventInfo.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "CharacterAnimationData.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "Libraries/Race/Source/AIProfile.h"
#include "Libraries/Race/Source/AudioStates.h"

#include "AnimationManager.h"

#include "SlPhysics/Common/Boat/BoatSetup.h"

#include "SlPhysics/Common/Car/SlCarSetup.h"

#include "CharacterXPInfo.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"

#include "Tools/ExcelConverter/GameFiles/ExcelData.h"

#include "Libraries/Race/Source/RacingGame/GameCameraChase.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"

#include "GameInfo.h"
#include "Libraries/Race/Source/GameManager.h"
#include "GameState_ShowCountdown.h"

#include "PositionXPInfo.h"

#include "Libraries/Race/Source/GameConfig.h"

#include "RacerParams.h"

#include "ResourceList.h"
#include "ResourceManager.h"

#include "SlPhysics/Common/Aeroplane/SlAeroplaneSetup.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"

#include "SlPhysics/Common/SlXML.h"
#include "SlPhysics/Common/SlXMLAttribute.h"
#include "SlPhysics/Common/SlXMLFileLoader.h"

#include "VehicleAudioInfo.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "GameDatabaseRecords.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/RacingGame/WeaponFxClasses.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include <vector>
#include "Libraries/Race/Source/RacingGame/GameStringHashes.h"
#include "RacerPhysicsOverrides.h"

#include "HUDSetup.h"
#include "Libraries/Race/Source/BoostSetup.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponPodMagnet.h"
#include "RacerSlowdownService.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "VehicleScalingSetup_functions.h"
#include "ScoringMoveSetup.h"
#include "SlFile/Common/SlFile.h"
#include "SlFile/Common/SlFileDevice.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/WeaponFxDatabase.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/Race/Source/BoostService.h"
#include <float.h>
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class half;

// The game's static data base, filled from the spreadsheets ("ExcelData" workbooks) at start up: tracks,
// racers, events, game modes, XP tables, audio tables and so on. Each table is an array of fixed size
// records whose first word is the hash of the row's name; the Get* functions are linear searches by that
// hash. The Setup*Data functions that take a column fill one record from one spreadsheet column (the
// function map files them under GameDatabase although "this" is the record).
// Record sizes: track 0x164, racer 0x360, event 0xB4, game 0x68, racer mods 0x20, position XP 8, weapon
// audio 0x54, rumble 0x58, vehicle audio 0x20C, character VO 0x78, All-Star weapon audio 0x60, reaction
// animations 0x43C, engine config 0xEC.
// Names of statics without a matched symbol are descriptive. The record fillers are members of their
// record classes here (BonusXPInfo, GameCompleteInfo, RacerModsInfo, GPInfo::PopulateEvent,
// WTChapterInfo::PopulateNode, AllStarWeaponAudioInfo, RumbleInfo, CharacterVOInfo). Assumed: those
// record class and member names (from the column names), GPEventInfo::m_loadCleared (a byte only cleared
// on load). A string cell is read with Column::GetInt, which returns the cell's pointer.
// SetupWorldTourChapterData reads "IntCriteria1" five times.

extern const char* g_WeaponAudioTypeNames[0x2F] = {
	"kWPN_ROCKET", "kWPN_ROCKET_ALT", "kWPN_ARENA_ROCKET", "kWPN_1ST_PLACE_ATTACK_PROJECTILE",
	"kWPN_TORPEDO", "kWPN_TORPEDO_ALT", "kWPN_ARENA_TORPEDO", "kWPN_AIR_MACHINEGUN",
	"kWPN_AIR_HOMINGBOLT", "kWPN_NON_HOMING_ROCKET", "kWPN_NON_HOMING_ROCKET_ALT", "kWPN_ARENA_NON_HOMING_ROCKET",
	"kWPN_WATER_ICE_CANNON", "kWPN_WATER_ICE_CANNON_ALT", "kWPN_AIR_ICE_CANNON", "kWPN_ENEMY_LASER",
	"kWPN_ROCKET_ALLSTAR", "kWPN_FLIPPY", "kWPN_FLIPPY_ALT", "kWPN_AIR_ICE_CANNON_ALT",
	"KWPN_MAX_ROCKET_VARIENTS", "kWPN_ALLSTAR", "kWPN_BOOST", "kWPN_SHIELD",
	"kWPN_MINE", "kWPN_MINE_ALLSTAR", "kWPN_FIREWORK", "kWPN_WATER_WAVEPUSH",
	"kWPN_STARPOWERBOOST", "kWPN_SHOWBOAT", "kWPN_BLAST", "kWPN_BLAST_ALLSTAR",
	"kWPN_WARP", "kWPN_CHARGELASER", "KWPN_1ST_PLACE_ATTACK", "kWPN_NON_HOMING_STICKY",
	"KWPN_RC_HOMING_MISSILE", "kWPN_TIME", "kWPN_SUPER_GLOVE", "kWPN_PURSUIT",
	"kWPN_MAX_TYPES", "kWPN_EXPLOSION_BOMB", "kWPN_EXPLOSION_ROCKET", "kWPN_EXPLOSION_NON_HOMING_ROCKET",
	"kWPN_EXPLOSION_PUFFERFISH", "kWPN_EXPLOSION_ALL_STAR_ROCKET", "kWPN_EXPLOSION_ALL_STAR_MINE"
};          // 0x00B69C68  "kWPN_ROCKET" ...

extern const char* g_AllStarWeaponAudioEvents[20] = {
	"kPlay_Appear", "kStop_Appear", "kPlay_ActiveLoop", "kStop_ActiveLoop",
	"kPlay_FadeAway", "kStop_FadeAway", "kPlay_PerformAction", "kStop_PerformAction",
	"kPlay_Extra_1", "kStop_Extra_1", "kPlay_Extra_2", "kStop_Extra_2",
	"kPlay_Extra_3", "kStop_Extra_3", "kPlay_Extra_4", "kStop_Extra_4",
	"kPlay_WiiUWC_1", "kStop_WiiUWC_1", "kPlay_WiiUWC_2", "kStop_WiiUWC_2"
};          // 0x00B69DE8  "kPlay_Appear" ...
extern const char* g_GameDatabase_racerXmlFiles[5] = {
	"GameData\\cars.zml", "GameData\\boats.zml", "GameData\\planes.zml", "GameData\\HoverPlane.zml",
	"GameData\\cameras.zml"
};        // 0x00B69EA8 cars, boats, planes, HoverPlane, cameras
extern const char* g_GameDatabase_racerParamsFile = "GameData\\RacerParams.zml"; // 0x00B69EBC "GameData\\RacerParams.zml"
unsigned char g_GameDatabase_zatKey[16] = { 255, 18, 52, 86, 120, 154, 188, 222, 187, 172, 157, 142, 127, 96, 81, 66 }; // 0x00B69EC0

TrackInfo* GameDatabase::m_pTrackData;                                          // 0x00BD026C
unsigned int GameDatabase::m_uNumTracks;                                    // 0x00BD0358
RacerInfo* GameDatabase::m_pRacerInfo;                                          // 0x00BD0268
unsigned int GameDatabase::m_uNumRacers;                                    // 0x00BD0318
EventInfo* GameDatabase::m_pEventData;                                        // 0x00BD0270
unsigned int GameDatabase::m_uNumEvents;                                    // 0x00BD035C
GameInfo* GameDatabase::m_pGameData;                                           // 0x00BD0174
unsigned int GameDatabase::m_uNumGames;                                     // 0x00BD0360
RacerModsInfo* GameDatabase::m_pRacerModsInfo;                            // 0x00BD0170
unsigned int GameDatabase::m_uNumRacerMods;                                 // 0x00BD031C
PositionXPInfo* GameDatabase::m_pPositionXPInfo;                          // 0x00BD016C
unsigned int GameDatabase::m_uNumPositionXPs;                                // 0x00BD0324
GameCompleteInfo* GameDatabase::m_pGameCompleteInfo;                      // 0x00BD0160
CharacterXPInfo* GameDatabase::m_pCharacterXPInfo;                        // 0x00BD0164
BonusXPInfo* GameDatabase::m_pBonusXPInfo;                                // 0x00BD0168

ExcelData GameDatabase::m_AIProfileExcelData;                    // 0x00BD03D0
ExcelData GameDatabase::m_RacerExcelData;                        // 0x00BD03E0
ExcelData GameDatabase::m_RacerModsExcelData;                     // 0x00BD03F0
ExcelData GameDatabase::m_PositionXPExcelData;                    // 0x00BD0400
ExcelData GameDatabase::m_GameCompleteExcelData;                  // 0x00BD0410
ExcelData GameDatabase::m_GPExcelData[12];                         // 0x00BD0420 (each constructed at start-up)
ExcelData GameDatabase::m_WTChapterExcelData[8];                   // 0x00BD04E0 (each constructed at start-up)

unsigned int GameDatabase::m_uNumWTChapters;                                // 0x00BD032C
unsigned int GameDatabase::m_uNumGPS;                                       // 0x00BD0330
void* GameDatabase::m_pRacerDatFile;                                            // 0x00BD027C (Racers.zat)
void* GameDatabase::m_pRacerModsDatFile;                                         // 0x00BD0280
void* GameDatabase::m_pPositionXPDatFile;                                        // 0x00BD0284
void* GameDatabase::m_pGameCompleteDatFile;                                      // 0x00BD0288
void* GameDatabase::m_pWTChapterDatFile[8];                        // 0x00BD01B8
void* GameDatabase::m_pGPDatFile[12];                              // 0x00BD0188
void* GameDatabase::m_pWTEventsDatFile;                                          // 0x00BD0184
void* GameDatabase::m_pPPEventsDatFile;                                          // 0x00BD0180
void* GameDatabase::m_pOPEventsDatFile;                                          // 0x00BD017C
void* GameDatabase::m_pFruitMachineAwardsDatFile;                                // 0x00BD0178
void* GameDatabase::m_VersusGameModeSetupFile;                                      // 0x00BD02E4
void* GameDatabase::m_pStickersDatFile;                                          // 0x00BD02B4
void* GameDatabase::m_pTutorialDatFile;                                          // 0x00BD02B8
void* GameDatabase::m_pAudioDatFile;                                             // 0x00BD028C
void* GameDatabase::m_pAnnouncerDatFile;                                         // 0x00BD0290
void* GameDatabase::m_pTrackDatFile;                                            // 0x00BD0294
void* GameDatabase::m_pModesDatFile;                                         // 0x00BD0298
void* GameDatabase::m_pGoldenAxeDatFile;                                   // 0x00BD02A0
void* GameDatabase::m_pAnimParamsDataFile;                                         // 0x00BD02AC
void* GameDatabase::m_pAIProfileDatFile;                                        // 0x00BD0278
void* GameDatabase::m_pPodAllocFile;                               // 0x00BD02B0 (WeaponPodAllocation.zat)
void* GameDatabase::m_pFrontendDataFile;                                           // 0x00BD02D4
void* GameDatabase::m_pWeaponXMLFile;                                      // 0x00BD02A4
void* GameDatabase::m_pWeaponEffectXMLFile;                                      // 0x00BD02A8
void* GameDatabase::m_pEffectXmlFile;                                      // 0x00BD02BC
void* GameDatabase::m_pScoringSystemFile;                                      // 0x00BD02CC
void* GameDatabase::m_boostSetupFile;                                         // 0x00BD02E8
void* GameDatabase::m_GameModesSetupFile;                                      // 0x00BD02DC
void* GameDatabase::m_HUDSetupFile;                                           // 0x00BD02F0
void* GameDatabase::m_WeaponPodSetupFile;                                          // 0x00BD02F8
void* GameDatabase::m_WeaponPodManagerSetupFile;                                   // 0x00BD0300
void* GameDatabase::m_RacerSlowdownSetupFile;                                      // 0x00BD0308
void* GameDatabase::m_VehicleScalingSetupFile;                                     // 0x00BD0310
ExcelData GameDatabase::m_WTEventsExcelData;                      // 0x00BD0560
ExcelData GameDatabase::m_PPEventsExcelData;                      // 0x00BD0570
ExcelData GameDatabase::m_OPEventsExcelData;                      // 0x00BD0580
ExcelData GameDatabase::m_FruitMachineAwardsExcelData;            // 0x00BD0590
ExcelData GameDatabase::m_AudioDatExcelData;                         // 0x00BD05A0
ExcelData GameDatabase::m_TrackExcelData;                         // 0x00BD05B0
ExcelData GameDatabase::m_ModesExcelData;                          // 0x00BD05C0
ExcelData GameDatabase::m_PursuitExcelData;                      // 0x00BD05D0
ExcelData GameDatabase::m_GoldenAxeExcelData;                     // 0x00BD05E0
ExcelData GameDatabase::m_TutorialExcelData;                      // 0x00BD05F0
ExcelData GameDatabase::m_AnnouncerExcelData;                     // 0x00BD0600
ExcelData GameDatabase::m_PodAllocationExcelData;           // 0x00BD0610
ExcelData GameDatabase::m_AnimParamsExcelData;                     // 0x00BD0620
ExcelData GameDatabase::m_StickersExcelData;                      // 0x00BD0630
ExcelData GameDatabase::m_VersusExcelData;                        // 0x00BD0640
// Small look-ups. A name is a valid XML name when every character is a letter (from 'A' to 'z'), a digit,
// '-', '_' or '.'. The events are found by the hash of their name (0xB4 bytes each), the groups (16 bytes
// each, in GameDatabase::m_GroupData) and the announcer lines (0x1C bytes each) by their first word; the
// all-star weapon audio entries are 0x60 bytes.
std::vector<DatabaseGroup> GameDatabase::m_GroupData;                  // 0x00BD0650
// the audio tables (std::vector statics; their zeroed storage is in .bss, so the dynamic
// initializers only register the destructors)
std::vector<VehicleAudioInfo> GameDatabase::m_VehicleAudioData;          // 0x00BD0660
std::vector<WeaponAudioInfo> GameDatabase::m_WeaponAudioData;            // 0x00BD0670
std::vector<AllStarWeaponAudioInfo> GameDatabase::m_AllStarWeaponAudio;  // 0x00BD0680
std::vector<RumbleInfo> GameDatabase::m_RumbleData;                      // 0x00BD0690
std::vector<AudioEngCfgInfo> GameDatabase::m_AudioEngCfgData;            // 0x00BD06A0
std::vector<CharacterVOInfo> GameDatabase::m_CharacterVOData;            // 0x00BD06B0
WeaponFx::WeaponFxDatabase* GameDatabase::m_weaponFxDatabase;  // 0x00BD0380
std::vector<CharacterReactionAnims> GameDatabase::m_CharacterReactAnims; // 0x00BD06C0

namespace
{
	// 32-bit FNV-1 of a string

	const unsigned int kAllStarWeapon_66B96BA3 = 0x66B96BA3;

	const unsigned int kMaxNumberedFiles = 30;     // WTChapter%d / GP_%d are tried for 1..29

	// the .zat files: the two halves are swapped, then every byte (mirrored pairs from both ends) has the
	// 16-byte key subtracted. PC only. The same form is used at all 15 sites.
	void Decrypt(unsigned char* data, unsigned int size)
	{
		const unsigned int half = size >> 1;
		unsigned char* swap = data;
		for (unsigned int n = half; n != 0; --n)
		{
			const unsigned char first = *swap;
			*swap = swap[half];
			swap[half] = first;
			++swap;
		}
		unsigned int i = 0;
		unsigned int j = size;
		for (; i < half; ++i)
		{
			--j;
			const unsigned char front = static_cast<unsigned char>(data[i] - g_GameDatabase_zatKey[i & 0xF]);
			data[i] = static_cast<unsigned char>(data[j] - g_GameDatabase_zatKey[j & 0xF]);
			data[j] = front;
		}
		if ((size & 1) != 0)
		{
			data[i] = static_cast<unsigned char>(data[i] - g_GameDatabase_zatKey[i & 0xF]);
		}
	}
}

std::vector<AnnouncerShout> GameDatabase::m_AnnouncerDatabase;         // 0x00BD06D0

// The audio tables kept in std::vectors (the begin / end pairs above are their first two words):
// each loader allocates a temporary array of records, fills one per spreadsheet column, appends
// it to the vector (push_back, with its reallocation) and frees the array.

// Record populates of the smaller sheets (each fills the record ECX points at from one column)
// and their loaders.
StickerInfo* GameDatabase::m_pStickerInfo;                                        // 0x00BD01D8
unsigned int GameDatabase::m_uNumStickers;                                  // 0x00BD0320
unsigned int GameDatabase::m_uNumCharacterXPs;                              // 0x00BD0328
unsigned int GameDatabase::m_uNumOPRaceEvents;                              // 0x00BD033C
unsigned int GameDatabase::m_uNumOPSingleRaceEventsNonMirrored;             // 0x00BD0340
unsigned int GameDatabase::m_uNumOPArenaEvents;                             // 0x00BD0344
unsigned int GameDatabase::m_uNumOPLuckyEvents;                             // 0x00BD0348
unsigned int GameDatabase::m_uNumOPLuckySingleRaceNonMirrored;              // 0x00BD034C
PPEventInfo* GameDatabase::m_pOPRaceEventsInfo;                                       // 0x00BD01EC
PPEventInfo* GameDatabase::m_pOPArenaEventsInfo;                                      // 0x00BD01E8
PPEventInfo* GameDatabase::m_pOPLuckyEventsInfo;                                      // 0x00BD01E4
unsigned int GameDatabase::m_uNumFruitMachineChallenges;                    // 0x00BD0354
FruitMachineChallengeInfo* GameDatabase::m_pFruitMachineChallengesInfo;                         // 0x00BD01DC
GPInfo* GameDatabase::m_pGPInfo[12];                        // 0x00BD0218

// World Tour: the events (WTEvents sheet), then per chapter workbook its info record (0x11E8
// bytes), its nodes ("Chapter<n>", SetupWorldTourChapterData), its grid ("Chapter<n>Grid") and its
// node links (the "Chapter<n>" sheet again).
unsigned int GameDatabase::m_uNumWTEvents;                                  // 0x00BD0334

WTChapterInfo* GameDatabase::m_pWTChapterInfo[8];                    // 0x00BD01F8

// The racer data: the Racers sheet, the racer parameters and the vehicle / camera XML files.
// Two shared blocks are allocated first (16-byte aligned): the default cameras (0x11A0 bytes) and the
// default vehicle setups with the stat curves (0x1C70 bytes).
// Every RacerInfo record gets its own override block (0x1B0 bytes) that points at both. The block and member
// names are descriptive guesses.
CharacterAnimationData* GameDatabase::m_pCharacterAnimationData;          // 0x00BD0158

RacerVehicleSetups* GameDatabase::m_pVehicleSetups;  // 0x00BD0384
RacerCameraSetups* GameDatabase::m_pCameraSetups;    // 0x00BD0388

int GameDatabase::m_CurrentState;                                              // 0x00BD0274
ResourceList GameDatabase::m_GameDatabaseResources;             // 0x00BD06E0
unsigned int GameDatabase::m_weaponXMLFileSize;                            // 0x00BD02C4
unsigned int GameDatabase::m_weaponEffectXMLFileSize;                            // 0x00BD02C8
unsigned int GameDatabase::m_scoringSystemFileSize;                            // 0x00BD02D0
unsigned int GameDatabase::m_frontEndXMLFileSize;                                 // 0x00BD02D8
unsigned int GameDatabase::m_GameModesSetupFileSize;                            // 0x00BD02E0
unsigned int GameDatabase::m_boostSetupFileSize;                               // 0x00BD02EC
unsigned int GameDatabase::m_HUDSetupFileSize;                                 // 0x00BD02F4
unsigned int GameDatabase::m_WeaponPodSetupFileSize;                                // 0x00BD02FC
unsigned int GameDatabase::m_WeaponPodManagerSetupFileSize;                         // 0x00BD0304
unsigned int GameDatabase::m_RacerSlowdownSetupFileSize;                            // 0x00BD030C
unsigned int GameDatabase::m_VehicleScalingSetupFileSize;                           // 0x00BD0314

void GameDatabase_LoadCharacterAnimationData();                                    // 0x006DA740

::stFrontEndExposedGlobals* GameDatabase::m_frontendSystemData;      // 0x00BD0364

ResourceList GameDatabase::m_VersusGameModeResources;               // 0x00BD06E4
ResourceList GameDatabase::m_AnimationDatabaseResources;              // 0x00BD06E8 (the animation spreadsheets)

VersusCharacterInfo* GameDatabase::m_pVersusCharacters[6];  // 0x00BD024C

ScoringSystemSetup* GameDatabase::m_scoringSystemData;  // 0x00BD0368

unsigned int GameDatabase::m_bDLC3Available;                                // 0x00BD0378  (DLC kind 3)
unsigned int GameDatabase::m_bDLC4Available;                                // 0x00BD037C  (DLC kind 4)

FruitMachineAwardInfo* GameDatabase::m_pFruitMachineAwardsInfo;                             // 0x00BD01E0  records of 0x28 bytes, name first
HUDSetup* GameDatabase::m_HUDSetup;                                            // 0x00BD0370  GameDatabase::m_HUDSetup
PPEventInfo* GameDatabase::m_pPPEventsInfo;                                       // 0x00BD01F0
RacerParams* GameDatabase::m_pRacerParams;                                        // 0x00BD0264
WTEventInfo* GameDatabase::m_pWTEventsInfo;                                       // 0x00BD01F4 (0x7C bytes per event)
unsigned int GameDatabase::m_bMetalSonicAndOutrunDLCAvailable;              // 0x00BD0374
unsigned int GameDatabase::m_uNumFruitMachineAwards;                        // 0x00BD0350
unsigned int GameDatabase::m_uNumPPEvents;                                  // 0x00BD0338

void DatabaseGroup::Populate(Column* column, const char* prefix)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_name = column->GetString("DisplayName", "");
	m_memberCount = 0;
	m_pMembers = 0;

	const unsigned int none = Hash("(none)");
	char name[0x100];
	for (unsigned int i = 0; i < column->m_cellCount; ++i)
	{
		sprintf(name, "%s%d", prefix, i);
		const ColumnCell* const cell = FindColumnCell(column, Hash(name));
		if (cell != 0 && cell->m_type == ExcelData::Hash_Uint && cell->m_uint != none)
		{
			++m_memberCount;
		}
	}
	if (m_memberCount == 0)
	{
		return;
	}

	m_pMembers = new unsigned int[m_memberCount];
	if (m_pMembers == 0)
	{
		return;
	}
	unsigned int count = 0;
	for (unsigned int i = 0; i < column->m_cellCount && count < m_memberCount; ++i)
	{
		sprintf(name, "%s%d", prefix, i);
		const ColumnCell* const cell = FindColumnCell(column, Hash(name));
		if (cell != 0 && cell->m_type == ExcelData::Hash_Uint && cell->m_uint != none)
		{
			m_pMembers[count] = cell->m_uint;
			++count;
		}
	}
}

void StickerInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	char text[64];
	m_pName = column->m_name;
	m_threshold = column->GetInt("Threshold", 0);
	m_achievement = column->GetInt("Achievement", 0) != 0;
	m_awardInGame = column->GetInt("AwardInGame", 0) != 0;
	m_include = column->GetInt("Include", 0) != 0;
	m_repeatable = column->GetInt("Repeatable", 0) != 0;
	m_resetThresh = column->GetInt("ResetThresh", 0);
	m_criteria = column->GetInt("Criteria", 0);
	m_useCriteria = column->GetInt("UseCriteria", 0) != 0;
	m_showProgression = column->GetInt("ShowProgression", 0) != 0;
	const int order = column->GetInt("Order", 0);
	m_order = order;
	sprintf_s(text, sizeof(text), "STICKER_%d_NAME", order);
	m_nameHash = Hash(text);
	sprintf_s(text, sizeof(text), "STICKER_%d_DESC", m_order);
	m_descHash = Hash(text);
	sprintf_s(text, sizeof(text), "AWARD_%d_DESC", m_order);
	m_awardDescHash = Hash(text);
}
void BonusXPInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_bonusXP[0] = column->GetInt("EasyBonus", 0);
	m_bonusXP[1] = column->GetInt("MediumBonus", 0);
	m_bonusXP[2] = column->GetInt("HardBonus", 0);
	m_bonusXP[3] = column->GetInt("VeryHardBonus", 0);
	m_bonusXP[4] = column->GetInt("WTEasy", 0);
	m_bonusXP[5] = column->GetInt("WTMed", 0);
	m_bonusXP[6] = column->GetInt("WTHard", 0);
	m_bonusXP[7] = column->GetInt("WTVeryHard", 0);
	m_bonusXP[8] = column->GetInt("TAEasy", 0);
	m_bonusXP[9] = column->GetInt("TAMed", 0);
	m_bonusXP[10] = column->GetInt("TAHard", 0);
	m_bonusXP[11] = column->GetInt("TAVeryHard", 0);
	m_bonusXP[12] = column->GetInt("TARabbit", 0);
}

void GameCompleteInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_values[0] = column->GetFloat("GPPercentEasy", 0.0f);
	m_values[1] = column->GetFloat("GPMediumModifier", 0.0f);
	m_values[2] = column->GetFloat("GPHardModifier", 0.0f);
	m_values[3] = column->GetFloat("GPVeryHardModifier", 0.0f);
	m_values[4] = column->GetFloat("TAPercentEasy", 0.0f);
	m_values[5] = column->GetFloat("TAMediumModifier", 0.0f);
	m_values[6] = column->GetFloat("TAHardModifier", 0.0f);
	m_values[7] = column->GetFloat("TAVeryHardModifier", 0.0f);
	m_values[8] = column->GetFloat("WTPercentEasy", 0.0f);
	m_values[9] = column->GetFloat("WTMediumModifier", 0.0f);
	m_values[10] = column->GetFloat("WTHardModifier", 0.0f);
	m_values[11] = column->GetFloat("WTVeryHardModifier", 0.0f);
	m_values[12] = column->GetFloat("AllCharactersAtLevel5", 0.0f);
	m_values[13] = column->GetFloat("AllStickers", 0.0f);
	m_values[14] = column->GetFloat("LicenseUpgrade1", 0.0f);
	m_values[15] = column->GetFloat("LicenseUpgrade2", 0.0f);
	m_values[16] = column->GetFloat("LicenseUpgrade3", 0.0f);
	m_values[17] = column->GetFloat("LicenseUpgrade4", 0.0f);
	m_values[18] = column->GetFloat("LicenseUpgrade5", 0.0f);
}

void RacerModsInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_displayHash = column->GetInt("DisplayHash", 0);
	m_speed = column->GetInt("Speed", 0);
	m_acceleration = column->GetInt("Acceleration", 0);
	m_handling = column->GetInt("Handling", 0);
	m_boost = column->GetInt("Boost", 0);
	m_allStar = column->GetInt("AllStar", 0);
	m_textureHash = column->GetInt("TextureHash", 0);
}

void EventInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	const char* const displayName = column->GetString("DisplayName", "");
	m_pName = column->m_name;
	m_displayName = displayName;
	m_sumoToolRefHash = column->GetInt("SumoToolRefHash", 0);
	m_sumoToolImageHash = column->GetInt("SumoToolImageHash", 0);
	m_sumoToolNavImageHash = column->GetInt("SumoToolNavImageHash", 0);
	m_objectiveHash = column->GetInt("ObjectiveHash", 0);
	m_completionHash = column->GetInt("CompletionHash", 0);
	m_targetHash = column->GetInt("TargetHash", 0);
	m_failHash = column->GetInt("FailHash", 0);
	m_maxRacers = column->GetInt("MaxRacers", 0);
	m_maxHumans = column->GetInt("MaxHumans", 0);
	m_maxAIRacers = column->GetInt("MaxAIRacers", 0);
	m_numRounds = column->GetInt("NumRounds", 0);
	m_round1 = column->GetInt("Round1", 0);
	m_round2 = column->GetInt("Round2", 0);
	m_round3 = column->GetInt("Round3", 0);
	m_round4 = column->GetInt("Round4", 0);
	m_tracks[0] = column->GetInt("Track1", 0);
	m_tracks[1] = column->GetInt("Track2", 0);
	m_tracks[2] = column->GetInt("Track3", 0);
	m_tracks[3] = column->GetInt("Track4", 0);
	m_mirrored[0] = column->GetInt("Mirrored1", 0) != 0;
	m_mirrored[1] = column->GetInt("Mirrored2", 0) != 0;
	m_mirrored[2] = column->GetInt("Mirrored3", 0) != 0;
	m_mirrored[3] = column->GetInt("Mirrored4", 0) != 0;
	m_humanRacer1 = column->GetInt("HumanRacer1", 0);
	m_humanRacer2 = column->GetInt("HumanRacer2", 0);
	m_humanRacer3 = column->GetInt("HumanRacer3", 0);
	m_humanRacer4 = column->GetInt("HumanRacer4", 0);
	m_aiRacer1 = column->GetInt("AIRacer1", 0);
	m_aiRacer2 = column->GetInt("AIRacer2", 0);
	m_aiRacer3 = column->GetInt("AIRacer3", 0);
	m_aiRacer4 = column->GetInt("AIRacer4", 0);
	m_aiRacer5 = column->GetInt("AIRacer5", 0);
	m_aiRacer6 = column->GetInt("AIRacer6", 0);
	m_aiRacer7 = column->GetInt("AIRacer7", 0);
	m_aiRacer8 = column->GetInt("AIRacer8", 0);
	m_aiRacer9 = column->GetInt("AIRacer9", 0);
	m_aiRacer10 = column->GetInt("AIRacer10", 0);
	m_aiRacer11 = column->GetInt("AIRacer11", 0);
	m_aiRacer12 = column->GetInt("AIRacer12", 0);

	// each flag is kept twice: the value the profile changes and the spreadsheet's default
	m_unlocked = column->GetInt("Unlocked", 0) != 0;
	m_played = column->GetInt("Played", 0) != 0;
	m_new = column->GetInt("New", 0) != 0;
	m_wiiUOnly = column->GetInt("WiiUOnly", 0) != 0;
	m_availableInFrontEnd = column->GetInt("AvailableInFrontEnd", 0) != 0;
	const bool customGame = column->GetInt("AvailableInCustomGame", 0) != 0;
	m_unlockedDefault = m_unlocked;
	m_playedDefault = m_played;
	m_availableInCustomGame = customGame;
	m_availableInCustomGameDefault = customGame;
	m_newDefault = m_new;
	m_availableInFrontEndDefault = m_availableInFrontEnd;
	m_wiiUOnlyDefault = m_wiiUOnly;
}

void FruitMachineAwardInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_pName = column->m_name;
	m_nameHash = column->m_nameHash;
	m_valid = column->GetInt("Valid", 0) != 0;
	m_chance = column->GetInt("Chance", 0);
	m_titleHash = column->GetInt("TitleHash", 0);
	m_restrictions = column->GetInt("Restrictions", 0);
	m_tracks = column->GetString("Tracks", "");
	m_iconHash = column->GetInt("IconHash", 0);
	m_icon = column->GetInt("Icon", 0);
	m_value = column->GetFloat("Value", 0.0f);
}

// the rival of this character in each of the five rounds (the round tables are 0x10 apart)
void VersusCharacterInfo::Populate(Column* column, unsigned int index)
{
	if (column == 0)
	{
		return;
	}
	char text[64];
	int* rival = &m_rivals[index];
	for (unsigned int round = 0; round < 5; ++round)
	{
		sprintf_s(text, sizeof(text), "Round_%d_rival", round + 1);
		*rival = column->GetInt(text, 0);
		rival += 4;
	}
	m_numberRounds = column->GetInt("Number_rounds", 0);
}

void FruitMachineChallengeInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_pName = column->m_name;
	m_nameHash = column->m_nameHash;
	m_valid = column->GetInt("Valid", 0) != 0;
	m_levels[0] = column->GetInt("Easy", 0);
	m_levels[1] = column->GetInt("Medium", 0);
	m_levels[2] = column->GetInt("Hard", 0);
	m_levels[3] = column->GetInt("VeryHard", 0);
	m_iconHash = column->GetInt("IconHash", 0);
}

void PPEventInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_eventType = column->GetInt("EventType", 0);
	m_modeSetupSheet = column->GetString("ModeSetupSheet", "");
	m_track = column->GetInt("Location", 0);
	m_laps = column->GetInt("Laps", 0);
	m_mirrored = column->GetInt("Mirrored", 0) != 0;
	m_rollingStart = column->GetInt("RollingStart", 0);
	m_maxAIOverride = column->GetInt("MaxAIOverride", 0);
	m_maxPlayersOverride = column->GetInt("MaxPlayersOverride", 0);
}

void WTEventInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_eventType = column->GetInt("EventType", 0);
	m_sumoToolRefHash = column->GetInt("SumoToolRefHash", 0);
	m_modeSetupSheet = column->GetString("ModeSetupSheet", "");
	m_location = column->GetInt("Location", 0);
	m_laps = column->GetInt("Laps", 0);
	m_mirrored = column->GetInt("Mirrored", 0) != 0;
	m_hDDescription = column->GetInt("HD_description", 0);
	m_hDGoal = column->GetInt("HD_goal", 0);
	m_dRCDescription = column->GetInt("DRC_description", 0);
	m_dRCGoal = column->GetInt("DRC_goal", 0);
	m_timeBased = column->GetInt("TimeBased", 0) != 0;
	m_targetScoreC = column->GetInt("TargetScore_C", 0);
	m_targetScoreB = column->GetInt("TargetScore_B", 0);
	m_targetScoreA = column->GetInt("TargetScore_A", 0);
	m_targetScoreAS = column->GetInt("TargetScore_AS", 0);
	m_targetTimeC = column->GetString("TargetTime_C", "");
	m_targetTimeB = column->GetString("TargetTime_B", "");
	m_targetTimeA = column->GetString("TargetTime_A", "");
	m_targetTimeAS = column->GetString("TargetTime_AS", "");
	m_aIProfileClassC = column->GetInt("AIProfileClassC", 0);
	m_aIProfileClassB = column->GetInt("AIProfileClassB", 0);
	m_aIProfileClassA = column->GetInt("AIProfileClassA", 0);
	m_aIProfileClassAllStar = column->GetInt("AIProfileClassAllStar", 0);
	m_rollingStart = column->GetInt("RollingStart", 0);
	m_startVehicle = column->GetString("StartVehicle", "");
	m_unknown68 = false;
	m_weaponAllocationSheet = column->GetString("WeaponAllocationSheet", "");
	m_allowSameWeaponTwiceInARow = column->GetInt("AllowSameWeaponTwiceInARow", 0) != 0;
	m_maxAIOverride = column->GetInt("MaxAIOverride", 0);
	m_maxPlayersOverride = column->GetInt("MaxPlayersOverride", 0);
}

// the flags and the best results are kept twice:
// the copy is the value as loaded
void GPInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_displayName = column->GetString("DisplayName", "");
	m_unlocked = column->GetInt("Unlocked", 0) != 0;
	m_played = column->GetInt("Played", 0) != 0;
	m_new = column->GetInt("New", 0) != 0;
	m_sumoToolRefString = column->GetString("SumoToolRefString", "");
	m_sumoToolIconHash = column->GetInt("SumoToolIconHash", 0);
	m_audio = column->GetInt("Audio", 0);
	m_bestTime = FLT_MAX;
	for (int i = 0; i < 4; ++i)
	{
		m_bestPositions[i] = 0x7FFFFFFF;
	}
	m_unlockedDefault = m_unlocked;
	m_playedDefault = m_played;
	m_newDefault = m_new;
	for (int i = 0; i < 4; ++i)
	{
		m_bestPositionsDefault[i] = m_bestPositions[i];
	}
	m_bestTimeDefault = m_bestTime;
}

// one event (round) of a grand prix record
void GPInfo::PopulateEvent(Column* column, int round)
{
	if (column == 0)
	{
		return;
	}
	m_events[round].m_nameHash = column->m_nameHash;
	m_events[round].m_displayName = column->GetString("DisplayName", "");
	m_events[round].m_track = column->GetInt("Track", 0);
	m_events[round].m_trackNameHash = column->GetInt("TrackNameHash", 0);
	m_events[round].m_trackImageHash = column->GetInt("TrackImageHash", 0);
	m_events[round].m_gameDifficulty = column->GetInt("GameDifficulty", 0);
	m_events[round].m_mirrored = column->GetInt("Mirrored", 0) != 0;
	m_events[round].m_loadCleared = false;
}

void WTChapterInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_displayName = column->GetString("DisplayName", "");
	m_sumoToolRefString = column->GetString("SumoToolRefString", "");
	m_backgroundHash = column->GetInt("BackgroundHash", 0);
	m_sumoToolIconHash = column->GetInt("SumoToolIconHash", 0);
	m_unlocked = column->GetInt("Unlocked", 0) != 0;
	m_played = column->GetInt("Played", 0) != 0;
	m_new = column->GetInt("New", 0) != 0;
	m_sceneFileName = column->GetString("SceneFileName", "");
	m_cameraNode = column->GetString("CameraNode", "");
	m_cameraEntityNode = column->GetString("CameraEntityNode", "");
	m_cameraAnimatorNode = column->GetString("CameraAnimatorNode", "");
	m_cameraAnimation = column->GetString("CameraAnimation", "");
	m_trophyTransformNode = column->GetString("TrophyTransformNode", "");
	m_audio = column->GetInt("Audio", 0);
	m_warpGateLockedImageHash = column->GetInt("WarpGateLockedImageHash", 0);
	m_warpGateImageHash = column->GetInt("WarpGateImageHash", 0);
	m_unlockedDefault = m_unlocked;
	m_playedDefault = m_played;
	m_newDefault = m_new;
}

// appends one node to a world tour chapter record
void WTChapterInfo::PopulateNode(Column* column, int numEvents, WTEventInfo* events)
{
	if (column == 0 || events == 0)
	{
		return;
	}
	m_nodes[m_numNodes].m_nameHash = column->m_nameHash;
	m_nodes[m_numNodes].m_gridX = column->GetInt("GridX", 0);
	m_nodes[m_numNodes].m_gridY = column->GetInt("GridY", 0);
	m_nodes[m_numNodes].m_islandType = column->GetInt("IslandType", 0);
	m_nodes[m_numNodes].m_content = column->GetInt("Content", 0);
	m_nodes[m_numNodes].m_stars = 0;
	m_nodes[m_numNodes].m_unlocked = column->GetInt("Unlocked", 0) != 0;
	m_nodes[m_numNodes].m_played = column->GetInt("Played", 0) != 0;
	m_nodes[m_numNodes].m_new = column->GetInt("New", 0) != 0;
	m_nodes[m_numNodes].m_island = column->GetInt("Island", 0);
	m_nodes[m_numNodes].m_gateCriteria = column->GetInt("GateCriteria", 0);
	m_nodes[m_numNodes].m_unlockOnSuccess[0] = column->GetInt("UnlockOnSuccess1", 0);
	m_nodes[m_numNodes].m_unlockOnSuccess[1] = column->GetInt("UnlockOnSuccess2", 0);
	m_nodes[m_numNodes].m_unlockOnSuccess[2] = column->GetInt("UnlockOnSuccess3", 0);
	m_nodes[m_numNodes].m_unlockOnSuccess[3] = column->GetInt("UnlockOnSuccess4", 0);
	m_nodes[m_numNodes].m_unlockOnSuccess[4] = column->GetInt("UnlockOnSuccess5", 0);
	m_nodes[m_numNodes].m_unlockExtra[0] = column->GetInt("UnlockExtra1", 0);
	m_nodes[m_numNodes].m_unlockExtra[1] = column->GetInt("UnlockExtra2", 0);
	m_nodes[m_numNodes].m_unlockExtra[2] = column->GetInt("UnlockExtra3", 0);
	m_nodes[m_numNodes].m_unlockExtra[3] = column->GetInt("UnlockExtra4", 0);
	m_nodes[m_numNodes].m_unlockExtra[4] = column->GetInt("UnlockExtra5", 0);
	m_nodes[m_numNodes].m_intCriteria[0] = column->GetInt("IntCriteria1", 0);
	m_nodes[m_numNodes].m_intCriteria[1] = column->GetInt("IntCriteria1", 0);
	m_nodes[m_numNodes].m_intCriteria[2] = column->GetInt("IntCriteria1", 0);
	m_nodes[m_numNodes].m_intCriteria[3] = column->GetInt("IntCriteria1", 0);
	m_nodes[m_numNodes].m_intCriteria[4] = column->GetInt("IntCriteria1", 0);
	m_nodes[m_numNodes].m_index = 999;
	m_nodes[m_numNodes].m_connectors[0] = 0;
	m_nodes[m_numNodes].m_connectors[1] = 0;
	m_nodes[m_numNodes].m_connectors[2] = 0;
	m_nodes[m_numNodes].m_connectors[3] = 0;
	m_nodes[m_numNodes].m_startNode = column->GetInt("StartNode", 0) != 0;
	m_nodes[m_numNodes].m_startWarp = column->GetInt("StartWarp", 0) != 0;
	m_nodes[m_numNodes].m_endNode = column->GetInt("EndNode", 0) != 0;

	// an "Event" node points at its event's record
	if (m_nodes[m_numNodes].m_islandType == Hash("Event"))
	{
		for (; numEvents != 0; --numEvents)
		{
			if (events->m_nameHash == m_nodes[m_numNodes].m_content)
			{
				m_nodes[m_numNodes].m_pEvent = events;
				++m_numEvents;
			}
			++events;
		}
	}
	else
	{
		m_nodes[m_numNodes].m_pEvent = 0;
	}

	m_nodes[m_numNodes].m_initialUnlocked = m_nodes[m_numNodes].m_unlocked;
	m_nodes[m_numNodes].m_initialPlayed = m_nodes[m_numNodes].m_played;
	m_nodes[m_numNodes].m_initialNew = m_nodes[m_numNodes].m_new;
	m_nodes[m_numNodes].m_initialStars = m_nodes[m_numNodes].m_stars;
	++m_numNodes;
}

void WTChapterInfo::PopulateLinks(Column* column, unsigned int node)
{
	if (column == 0)
	{
		return;
	}
	const char* names[8];
	names[0] = "UpLink";
	names[1] = "DownLink";
	names[2] = "LeftLink";
	names[3] = "RightLink";
	names[4] = "UpLinkType";
	names[5] = "DownLinkType";
	names[6] = "LeftLinkType";
	names[7] = "RightLinkType";
	char text[32];
	for (unsigned int link = 0; link < 8; ++link)
	{
		sprintf_s(text, 0x1E, "%s", names[link]);
		const WTBaseNodeInfo* otherNode = m_nodes;
		for (unsigned int other = 0; other < m_numNodes; ++other)
		{
			unsigned int& target = m_nodes[node].m_links[link];
			if (link < 4)
			{
				if (column->GetInt(text, 0) != GameDatabase::kHash_Empty && otherNode->m_content == column->GetInt(text, 0))
				{
					target = other;
				}
			}
			else
			{
				target = column->GetInt(text, 0);
			}
			++otherNode;
		}
	}
}

void WeaponAudioInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	for (int type = 0; type < 0x2F; ++type)
	{
		if (column->m_nameHash == Hash(g_WeaponAudioTypeNames[type]))
		{
			m_type = type;
		}
	}
	for (int i = 0; i < 20; ++i)
	{
		m_events[i] = column->GetString(g_AllStarWeaponAudioEvents[i], "");
	}
}

void AllStarWeaponAudioInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_displayName = column->GetString("DisplayName", "");
	m_allStarId = column->GetInt("AllStarID", 0);
	m_soundBank = column->GetString("AllStarWeaponBank", "");
	for (int i = 0; i < 20; ++i)
	{
		m_events[i] = column->GetString(g_AllStarWeaponAudioEvents[i], "(unknown)");
	}
}

void RumbleInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	const char* const settings[2] = { "kRUMBLE_SETTINGS_1", "kRUMBLE_SETTINGS_2" };
	const char* const events[21] = {
		"kPlay_Pulse_Heavy_Loop",       "kStop_Pulse_Heavy_Loop",       "kPlay_Pulse_Medium_Loop",      "kStop_Pulse_Medium_Loop",
		"kPlay_Pulse_Light_Loop",       "kStop_Pulse_Light_Loop",       "kPlay_Rumble_Level_1",         "kStop_Rumble_Level_1",
		"kPlay_Rumble_Level_1_FallOff", "kStop_Rumble_Level_1_FallOff", "kPlay_Rumble_Level_2",         "kStop_Rumble_Level_2",
		"kPlay_Rumble_Level_2_FallOff", "kStop_Rumble_Level_2_FallOff", "kPlay_Rumble_Level_3",         "kStop_Rumble_Level_3",
		"kPlay_Rumble_Level_3_FallOff", "kStop_Rumble_Level_3_FallOff", "kPlay_Rumble_Short_Sml",       "kPlay_Rumble_Short_Med",
		"kPlay_Rumble_Short_Lrg" };

	// the record's id is the index of the settings row it came from
	for (int i = 0; i < 2; ++i)
	{
		if (column->m_nameHash == Hash(settings[i]))
		{
			m_id = i;
		}
	}
	for (int i = 0; i < 21; ++i)
	{
		m_events[i] = column->GetString(events[i], "");
	}
}

void CharacterVOInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;

	// 27 reaction slots, of which the first eight have a spreadsheet row
	const char* names[27];
	names[0] = "kWinReaction";
	names[1] = "kLoseReaction";
	names[2] = "kPositiveReactionBig";
	names[3] = "kPositiveReactionSmall";
	names[4] = "kNegativeReaction";
	names[5] = "kTauntReaction";
	names[6] = "kOvertakeReaction";
	names[7] = "kNoReaction";
	names[8] = 0;
	memset(&names[9], 0, 0x48);
	for (int i = 0; i < 27; ++i)
	{
		m_reactions[i] = 0;
	}
	for (int i = 0; i < 27; ++i)
	{
		if (names[i] != 0)
		{
			m_reactions[i] = column->GetString(names[i], "");
		}
	}
	m_soundBank = column->GetString("VOSoundBank", "");
	m_dialogueEvent = column->GetString("DialogueEvent", "");
}

// The racer XML blocks serialised by SetupRacerData: per character camera values, per vehicle physics
// overrides and the stat curves (Racer_Stat-Multiple: a multiplier by stat level). The class names are
// descriptive guesses.

void RacerCameraDelta::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessF32(parent, "BaseElevationDelta", &m_baseElevationDelta, flags, -0.5f, 0.5f, 0.01f);
	SlXML::AccessF32(parent, "DistanceOffsetDelta", &m_distanceOffsetDelta, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "TargetYDelta", &m_targetYDelta, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "VelocityBlendDelta", &m_velocityBlendDelta, flags, -1.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "RollMul", &m_rollMul, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "AccelDistDelta", &m_accelDistDelta, flags, -2.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "AccelSpeedMul", &m_accelSpeedMul, flags, -2.0f, 2.0f, 0.01f);
}

void RacerCameraSetup::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessF32(parent, "BaseElevation", &m_baseElevation, flags, 0.0f, 1.5f, 0.01f);
	SlXML::AccessF32(parent, "DistanceOffset", &m_distanceOffset, flags, -30.0f, -0.5f, 0.05f);
	SlXML::AccessF32(parent, "TargetY", &m_targetY, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "FovDegs", &m_fovDegs, flags, 20.0f, 90.0f, 1.0f);
	SlXML::AccessF32(parent, "RollMul", &m_rollMul, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "VelocityBlend", &m_velocityBlend, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "SpeedShakeMul", &m_speedShakeMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "BoostMul", &m_boostMul, flags, 0.0f, 1.0f, 0.01f);
}

void RacerCameraZoomDelta::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessF32(parent, "FovDegs", &m_fovDegs, flags, 20.0f, 90.0f, 1.0f);
	SlXML::AccessF32(parent, "DistanceOffsetDelta", &m_distanceOffsetDelta, flags, -10.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "VelocityBlendDelta", &m_velocityBlendDelta, flags, -1.0f, 1.0f, 0.01f);
}

void RacerCarPhysicsOverride::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "PhysicsOverride", flags);
	SlXML::AccessVector(parent, "CollisionMin", &m_collisionMin, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessVector(parent, "CollisionMax", &m_collisionMax, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "GfxRadiusFront", &m_gfxRadiusFront, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "GfxRadiusRear", &m_gfxRadiusRear, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "GfxSkidmarkWidthFront", &m_gfxSkidmarkWidthFront, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "GfxSkidmarkWidthRear", &m_gfxSkidmarkWidthRear, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "GfxExtraMoveInYFront", &m_gfxExtraMoveInYFront, flags, -0.5f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "GfxExtraMoveInYRear", &m_gfxExtraMoveInYRear, flags, -0.5f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "m_fGfxMaxSuspExtDeltaFront", &m_gfxMaxSuspExtDeltaFront, flags, -0.5f, 0.5f, 0.01f);
	SlXML::AccessF32(parent, "m_fGfxMaxSuspExtDeltaRear", &m_gfxMaxSuspExtDeltaRear, flags, -0.5f, 0.5f, 0.01f);
	SlXML::AccessF32(parent, "GfxCamberFront", &m_gfxCamberFront, flags, -1.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "GfxCamberRear", &m_gfxCamberRear, flags, -1.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "SuspHeightOffset", &m_suspHeightOffset, flags, -1.0f, 1.0f, 0.01f);
}

void RacerBoatPhysicsOverride::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "PhysicsOverride", flags);
	SlXML::AccessVector(parent, "CollisionMin", &m_collisionMin, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessVector(parent, "CollisionMax", &m_collisionMax, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "BuoyancyOffset", &m_buoyancyOffset, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessF32(parent, "AntiRollDelta", &m_antiRollDelta, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "AntiPitchDelta", &m_antiPitchDelta, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "SmallWaveMul", &m_smallWaveMul, flags, 0.0f, 1.0f, 0.01f);
}

void RacerPlanePhysicsOverride::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessGap(parent, "PhysicsOverride", flags);
	SlXML::AccessBool(parent, "UseOverrides", &m_useOverrides, flags);
	SlXML::AccessVector(parent, "CollisionBodyMin", &m_collisionBodyMin, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessVector(parent, "CollisionBodyMax", &m_collisionBodyMax, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessVector(parent, "CollisionWingMin", &m_collisionWingMin, flags, -5.0f, 5.0f, 0.01f);
	SlXML::AccessVector(parent, "CollisionWingMax", &m_collisionWingMax, flags, -5.0f, 5.0f, 0.01f);
}

// every curve starts flat at 1.0 over the stat range 1..6
RacerCarStatCurves::RacerCarStatCurves()
{
	const float flat[6] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	m_speedMul.Initialise(6, flat);
	m_speedMul.SetXLimits(1.0f, 6.0f);
	m_fwdFrictionMul.Initialise(6, flat);
	m_fwdFrictionMul.SetXLimits(1.0f, 6.0f);
	m_torqueMul.Initialise(6, flat);
	m_torqueMul.SetXLimits(1.0f, 6.0f);
	m_aerodynamicAccelMul.Initialise(6, flat);
	m_aerodynamicAccelMul.SetXLimits(1.0f, 6.0f);
	m_slowdown.Initialise(6, flat);
	m_slowdown.SetXLimits(1.0f, 6.0f);
	m_sideFrictionMul.Initialise(6, flat);
	m_sideFrictionMul.SetXLimits(1.0f, 6.0f);
	m_aftertouchMul.Initialise(6, flat);
	m_aftertouchMul.SetXLimits(1.0f, 6.0f);
	m_restoreSpeed.Initialise(6, flat);
	m_restoreSpeed.SetXLimits(1.0f, 6.0f);
	m_steerSpeed.Initialise(6, flat);
	m_steerSpeed.SetXLimits(1.0f, 6.0f);
	m_driftMul.Initialise(6, flat);
	m_driftMul.SetXLimits(1.0f, 6.0f);
	m_stickSpeedMul.Initialise(6, flat);
	m_stickSpeedMul.SetXLimits(1.0f, 6.0f);
	m_enterTimeMul.Initialise(6, flat);
	m_enterTimeMul.SetXLimits(1.0f, 6.0f);
	m_boostMul.Initialise(6, flat);
	m_boostMul.SetXLimits(1.0f, 6.0f);
}

void RacerCarStatCurves::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Speed", flags, 0);
	SlXML::AccessCurve(group, "SpeedMul-Racer_Stat-Multiple", &m_speedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group2 = SlXML::AccessAttribute(parent, "Accel", flags, 0);
	SlXML::AccessCurve(group2, "TorqueMul-Racer_Stat-Multiple", &m_torqueMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group2, "FwdFrictionMul-Racer_Stat-Multiple", &m_fwdFrictionMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group2, "AerodynamicAccelMul-Racer_Stat-Multiple", &m_aerodynamicAccelMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group2, "Slowdown-Racer_Stat-Multiple", &m_slowdown, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group3 = SlXML::AccessAttribute(parent, "Handling", flags, 0);
	SlXML::AccessCurve(group3, "SideFrictionMul-Racer_Stat-Multiple", &m_sideFrictionMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "AftertouchMul-Racer_Stat-Multiple", &m_aftertouchMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "RestoreSpeed-Racer_Stat-Multiple", &m_restoreSpeed, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "SteerSpeed-Racer_Stat-Multiple", &m_steerSpeed, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group4 = SlXML::AccessAttribute(parent, "Drift", flags, 0);
	SlXML::AccessCurve(group4, "DriftMul-Racer_Stat-Multiple", &m_driftMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group4, "EnterTimeMul-Racer_Stat-Multiple", &m_enterTimeMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group4, "StickSpeedMul-Racer_Stat-Multiple", &m_stickSpeedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group5 = SlXML::AccessAttribute(parent, "Boost", flags, 0);
	SlXML::AccessCurve(group5, "m_BoostMul-Racer_Stat-Multiple", &m_boostMul, flags, 0.0f, 2.0f, 0.01f);
}

// every curve starts flat at 1.0 over the stat range 1..6
RacerBoatStatCurves::RacerBoatStatCurves()
{
	const float flat[6] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	m_speedMul.Initialise(6, flat);
	m_speedMul.SetXLimits(1.0f, 6.0f);
	m_dragPowerMul.Initialise(6, flat);
	m_dragPowerMul.SetXLimits(1.0f, 6.0f);
	m_slowdown.Initialise(6, flat);
	m_slowdown.SetXLimits(1.0f, 6.0f);
	m_steerSpeedMul.Initialise(6, flat);
	m_steerSpeedMul.SetXLimits(1.0f, 6.0f);
	m_turnAngleMul.Initialise(6, flat);
	m_turnAngleMul.SetXLimits(1.0f, 6.0f);
	m_yawAngAccelRateMul.Initialise(6, flat);
	m_yawAngAccelRateMul.SetXLimits(1.0f, 6.0f);
	m_yawMaxAngVelMul.Initialise(6, flat);
	m_yawMaxAngVelMul.SetXLimits(1.0f, 6.0f);
	m_downForceMul.Initialise(6, flat);
	m_downForceMul.SetXLimits(1.0f, 6.0f);
	m_driftMul.Initialise(6, flat);
	m_driftMul.SetXLimits(1.0f, 6.0f);
	m_stickSpeedMul.Initialise(6, flat);
	m_stickSpeedMul.SetXLimits(1.0f, 6.0f);
	m_enterTimeMul.Initialise(6, flat);
	m_enterTimeMul.SetXLimits(1.0f, 6.0f);
	m_boostMul.Initialise(6, flat);
	m_boostMul.SetXLimits(1.0f, 6.0f);
}

void RacerBoatStatCurves::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Speed", flags, 0);
	SlXML::AccessCurve(group, "SpeedMul-Racer_Stat-Multiple", &m_speedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group2 = SlXML::AccessAttribute(parent, "Accel", flags, 0);
	SlXML::AccessCurve(group2, "DragPowerMul-Racer_Stat-Multiple", &m_dragPowerMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group2, "Slowdown-Racer_Stat-Multiple", &m_slowdown, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group3 = SlXML::AccessAttribute(parent, "Handling", flags, 0);
	SlXML::AccessCurve(group3, "TurnAngleMul-Racer_Stat-Multiple", &m_turnAngleMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "SteerSpeedMul-Racer_Stat-Multiple", &m_steerSpeedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "YawAngAccelRateMul-Racer_Stat-Multiple", &m_yawAngAccelRateMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "YawMaxAngVelMul-Racer_Stat-Multiple", &m_yawMaxAngVelMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "DownForceMul-Racer_Stat-Multiple", &m_downForceMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group4 = SlXML::AccessAttribute(parent, "Drift", flags, 0);
	SlXML::AccessCurve(group4, "DriftMul-Racer_Stat-Multiple", &m_driftMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group4, "EnterTimeMul-Racer_Stat-Multiple", &m_enterTimeMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group4, "StickSpeedMul-Racer_Stat-Multiple", &m_stickSpeedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group5 = SlXML::AccessAttribute(parent, "Boost", flags, 0);
	SlXML::AccessCurve(group5, "m_BoostMul-Racer_Stat-Multiple", &m_boostMul, flags, 0.0f, 2.0f, 0.01f);
}

// every curve starts flat at 1.0 over the stat range 1..6
RacerPlaneStatCurves::RacerPlaneStatCurves()
{
	const float flat[6] = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
	m_speedMul.Initialise(6, flat);
	m_speedMul.SetXLimits(1.0f, 6.0f);
	m_thrustMul.Initialise(6, flat);
	m_thrustMul.SetXLimits(1.0f, 6.0f);
	m_gravityMul.Initialise(6, flat);
	m_gravityMul.SetXLimits(1.0f, 6.0f);
	m_slowdown.Initialise(6, flat);
	m_slowdown.SetXLimits(1.0f, 6.0f);
	m_rudderSpeedMul.Initialise(6, flat);
	m_rudderSpeedMul.SetXLimits(1.0f, 6.0f);
	m_elevatorSpeedMul.Initialise(6, flat);
	m_elevatorSpeedMul.SetXLimits(1.0f, 6.0f);
	m_pitchRateMul.Initialise(6, flat);
	m_pitchRateMul.SetXLimits(1.0f, 6.0f);
	m_yawRateMul.Initialise(6, flat);
	m_yawRateMul.SetXLimits(1.0f, 6.0f);
	m_driftMul.Initialise(6, flat);
	m_driftMul.SetXLimits(1.0f, 6.0f);
	m_stickSpeedMul.Initialise(6, flat);
	m_stickSpeedMul.SetXLimits(1.0f, 6.0f);
	m_enterTimeMul.Initialise(6, flat);
	m_enterTimeMul.SetXLimits(1.0f, 6.0f);
	m_boostMul.Initialise(6, flat);
	m_boostMul.SetXLimits(1.0f, 6.0f);
}

void RacerPlaneStatCurves::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXMLAttribute* const group = SlXML::AccessAttribute(parent, "Speed", flags, 0);
	SlXML::AccessCurve(group, "SpeedMul-Racer_Stat-Multiple", &m_speedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group2 = SlXML::AccessAttribute(parent, "Accel", flags, 0);
	SlXML::AccessCurve(group2, "ThrustMul-Racer_Stat-Multiple", &m_thrustMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group2, "GravityMul-Racer_Stat-Multiple", &m_gravityMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group2, "Slowdown-Racer_Stat-Multiple", &m_slowdown, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group3 = SlXML::AccessAttribute(parent, "Handling", flags, 0);
	SlXML::AccessCurve(group3, "RudderSpeedMul-Racer_Stat-Multiple", &m_rudderSpeedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "ElevatorSpeedMul-Racer_Stat-Multiple", &m_elevatorSpeedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "YawRateMul-Racer_Stat-Multiple", &m_yawRateMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group3, "PitchRateMul-Racer_Stat-Multiple", &m_pitchRateMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group4 = SlXML::AccessAttribute(parent, "Drift", flags, 0);
	SlXML::AccessCurve(group4, "DriftMul-Racer_Stat-Multiple", &m_driftMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group4, "EnterTimeMul-Racer_Stat-Multiple", &m_enterTimeMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessCurve(group4, "StickSpeedMul-Racer_Stat-Multiple", &m_stickSpeedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXMLAttribute* const group5 = SlXML::AccessAttribute(parent, "Boost", flags, 0);
	SlXML::AccessCurve(group5, "m_BoostMul-Racer_Stat-Multiple", &m_boostMul, flags, 0.0f, 2.0f, 0.01f);
}

void PlaneHandlingMultipliers::Serialise(SlXMLAttribute* parent, unsigned int flags, unsigned int normalPlane)
{
	SlXML::AccessGap(parent, "Common", flags);
	SlXML::AccessF32(parent, "SpeedMul", &m_speedMul, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "AccelMul", &m_accelMul, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "GravityMul", &m_gravityMul, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "DriftMul", &m_driftMul, flags, 0.0f, 5.0f, 0.01f);
	if (normalPlane == 0)
	{
		SlXML::AccessGap(parent, "TurnRates", flags);
		SlXML::AccessF32(parent, "fYawMul", &m_yawMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fRollMul", &m_rollMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fPitchMul", &m_pitchMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessGap(parent, "Controls", flags);
		SlXML::AccessF32(parent, "fRudderSpeedMul", &m_rudderSpeedMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fElevatorSpeedMul", &m_elevatorSpeedMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fRudderRestoreSpeedMul", &m_rudderRestoreSpeedMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fElevatorRestoreSpeedMul", &m_elevatorRestoreSpeedMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fRudderPowerMul", &m_rudderPowerMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fElevatorPowerMul", &m_elevatorPowerMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessGap(parent, "VisualLimits", flags);
		SlXML::AccessF32(parent, "fRollLimitDegsMul", &m_rollLimitDegsMul, flags, 0.0f, 5.0f, 0.01f);
		SlXML::AccessF32(parent, "fDriftRollLimitDegsMul", &m_driftRollLimitDegsMul, flags, 0.0f, 5.0f, 0.01f);
	}
}

int IsValidXmlName(const char* name)
{
	int valid = 1;   // int, not bool (0x006D8478 mov eax, 1)
	const unsigned int length = static_cast<unsigned int>(strlen(name));
	for (unsigned int i = 0; i < length; ++i)
	{
		if (!valid)
		{
			return 0;
		}
		const char c = name[i];
		valid = (c >= 'A' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
	}
	return valid;
}

EventInfo* GameDatabase::GetEvent(const SlStringT<char>& name)
{
	const unsigned int hash = Hash(name.AsChar());
	for (unsigned int i = 0; i < m_uNumEvents; ++i)
	{
		if (m_pEventData[i].m_nameHash == hash)
		{
			return &GameDatabase::m_pEventData[i];
		}
	}
	return 0;
}

void GameDatabase::SetupStickerData()
{
	Worksheet* const sheet = m_StickersExcelData.GetWorksheet("Sheet1");
	if (sheet == 0)
	{
		return;
	}
	m_uNumStickers = sheet->m_columnCount;
	m_pStickerInfo = new StickerInfo[m_uNumStickers];
	for (unsigned int i = 0; i < m_uNumStickers; ++i)
	{
		m_pStickerInfo[i].Populate(sheet->GetColumnByIndex(i));
	}
}

void GameDatabase::SetupPositionXPData()
{
	Worksheet* sheet = m_PositionXPExcelData.GetWorksheet("PositionXP");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		m_uNumPositionXPs = count;
		m_pPositionXPInfo = new PositionXPInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			Column* const column = sheet->GetColumnByIndex(i);
			PositionXPInfo* const record = &GameDatabase::m_pPositionXPInfo[i];
			if (column != 0)
			{
				record->m_nameHash = column->m_nameHash;
				record->m_positionBonus = column->GetInt("PositionBonus", 0);
			}
		}
	}
	sheet = m_PositionXPExcelData.GetWorksheet("BonusXP");
	if (sheet != 0)
	{
		m_pBonusXPInfo = new BonusXPInfo;
		m_pBonusXPInfo->Populate(sheet->GetColumnByIndex(0));
	}
	sheet = m_PositionXPExcelData.GetWorksheet("CharacterXp");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		m_uNumCharacterXPs = count;
		m_pCharacterXPInfo = new CharacterXPInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			Column* const column = sheet->GetColumnByIndex(i);
			CharacterXPInfo* const record = &GameDatabase::m_pCharacterXPInfo[i];
			if (column != 0)
			{
				record->m_nameHash = column->m_nameHash;
				record->m_xp = column->GetInt("XP", 0);
			}
		}
	}
}

void GameDatabase::SetupGameCompleteData()
{
	Worksheet* const sheet = m_GameCompleteExcelData.GetWorksheet("GameComplete");
	if (sheet == 0)
	{
		return;
	}
	m_pGameCompleteInfo = new GameCompleteInfo;
	m_pGameCompleteInfo->Populate(sheet->GetColumnByIndex(0));
}

// no check for a missing sheet
void GameDatabase::SetupPPData()
{
	Worksheet* const sheet = m_PPEventsExcelData.GetWorksheet("PPEvents");
	const unsigned int count = sheet->m_columnCount;
	m_uNumPPEvents = count;
	m_pPPEventsInfo = new PPEventInfo[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pPPEventsInfo[i].Populate(sheet->GetColumnByIndex(i));
	}
}

void GameDatabase::SetupFruitMachineAwardsData()
{
	Worksheet* sheet = m_FruitMachineAwardsExcelData.GetWorksheet("FruitMachineAwards");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		m_uNumFruitMachineAwards = count;
		m_pFruitMachineAwardsInfo = new FruitMachineAwardInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			m_pFruitMachineAwardsInfo[i].Populate(sheet->GetColumnByIndex(i));
		}
	}
	sheet = m_FruitMachineAwardsExcelData.GetWorksheet("FruitMachineChallenges");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		m_uNumFruitMachineChallenges = count;
		m_pFruitMachineChallengesInfo = new FruitMachineChallengeInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			m_pFruitMachineChallengesInfo[i].Populate(sheet->GetColumnByIndex(i));
		}
	}
}

// The online play events: races (counting the single races that are not mirrored), arena events and lucky
// dips (counting those not mirrored). No check for missing sheets.
void GameDatabase::SetupOPData()
{
	Worksheet* sheet = m_OPEventsExcelData.GetWorksheet("OPEvents_Race");
	unsigned int count = sheet->m_columnCount;
	m_uNumOPSingleRaceEventsNonMirrored = 0;
	m_uNumOPLuckySingleRaceNonMirrored = 0;
	m_uNumOPRaceEvents = count;
	m_pOPRaceEventsInfo = new PPEventInfo[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pOPRaceEventsInfo[i].Populate(sheet->GetColumnByIndex(i));
		const PPEventInfo* const event = &GameDatabase::m_pOPRaceEventsInfo[i];
		if (event->m_eventType == Hash("SingleRace") && !event->m_mirrored)
		{
			++m_uNumOPSingleRaceEventsNonMirrored;
		}
	}
	sheet = m_OPEventsExcelData.GetWorksheet("OPEvents_Arena");
	count = sheet->m_columnCount;
	m_uNumOPArenaEvents = count;
	m_pOPArenaEventsInfo = new PPEventInfo[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pOPArenaEventsInfo[i].Populate(sheet->GetColumnByIndex(i));
	}
	sheet = m_OPEventsExcelData.GetWorksheet("OPEvents_LuckyDip");
	count = sheet->m_columnCount;
	m_uNumOPLuckyEvents = count;
	m_pOPLuckyEventsInfo = new PPEventInfo[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pOPLuckyEventsInfo[i].Populate(sheet->GetColumnByIndex(i));
		if (!m_pOPLuckyEventsInfo[i].m_mirrored)
		{
			++m_uNumOPLuckySingleRaceNonMirrored;
		}
	}
}

void GameDatabase::SetupGPData()
{
	for (unsigned int i = 0; i < m_uNumGPS; ++i)
	{
		Worksheet* const sheet = m_GPExcelData[i].GetWorksheet("GPInfo");
		GPInfo* const info = new GPInfo;
		if (info != 0)
		{
			memset(info, 0, sizeof(GPInfo));
		}
		m_pGPInfo[i] = info;
		m_pGPInfo[i]->Populate(sheet->GetColumnByIndex(0));
	}
	for (unsigned int i = 0; i < m_uNumGPS; ++i)
	{
		Worksheet* const sheet = m_GPExcelData[i].GetWorksheet("GPEvents");
		const unsigned int count = sheet->m_columnCount;
		m_pGPInfo[i]->m_numEvents = count;
		for (unsigned int event = 0; event < count; ++event)
		{
			m_pGPInfo[i]->PopulateEvent(sheet->GetColumnByIndex(event), static_cast<int>(event));
		}
	}
}

// no check for a missing sheet
void GameDatabase::SetupRacerModsData()
{
	Worksheet* const sheet = m_RacerModsExcelData.GetWorksheet("RacerMods");
	const unsigned int count = sheet->m_columnCount;
	m_uNumRacerMods = count;
	m_pRacerModsInfo = new RacerModsInfo[count];
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pRacerModsInfo[i].Populate(sheet->GetColumnByIndex(i));
	}
}

RacerSetupOverrides::RacerSetupOverrides()
{
	m_car.m_gfxRadiusFront = 0.3f;
	m_car.m_gfxRadiusRear = 0.3f;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -1.09f, 0.26f, -0.61f)).Store(m_car.m_collisionMin);
	m_car.m_gfxSkidmarkWidthFront = 0.12f;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.13f, 1.11f, 0.61f)).Store(m_car.m_collisionMax);
	m_car.m_gfxSkidmarkWidthRear = 0.2f;
	m_car.m_gfxCamberFront = 0;
	m_car.m_gfxCamberRear = 0;
	m_car.m_gfxExtraMoveInYFront = 0;
	m_car.m_gfxExtraMoveInYRear = 0;
	m_car.m_gfxMaxSuspExtDeltaFront = 0;
	m_car.m_gfxMaxSuspExtDeltaRear = 0;
	m_car.m_suspHeightOffset = 0;
	m_boat.m_buoyancyOffset = 0;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -1.35f, 0.05f, -0.72f)).Store(m_boat.m_collisionMin);
	m_boat.m_antiRollDelta = 0;
	m_boat.m_antiPitchDelta = 0;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.11f, 1.08f, 0.72f)).Store(m_boat.m_collisionMax);
	m_boat.m_smallWaveMul = 1.0f;
	m_plane.m_useOverrides = 1;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -1.25f, 0.25f, -1.3f)).Store(m_plane.m_collisionBodyMin);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.55f, 1.2f, 1.3f)).Store(m_plane.m_collisionBodyMax);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -1.45f, -0.3f, -1.2f)).Store(m_plane.m_collisionWingMin);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -0.4f, 1.2f, 1.2f)).Store(m_plane.m_collisionWingMax);
	m_allStarPlane.m_useOverrides = 1;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -1.25f, 0.25f, -1.3f)).Store(m_allStarPlane.m_collisionBodyMin);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.55f, 1.2f, 1.3f)).Store(m_allStarPlane.m_collisionBodyMax);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -1.45f, -0.3f, -1.2f)).Store(m_allStarPlane.m_collisionWingMin);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, -0.4f, 1.2f, 1.2f)).Store(m_allStarPlane.m_collisionWingMax);
	m_carCameraDelta.m_baseElevationDelta = 0.0f;
	m_carCameraDelta.m_distanceOffsetDelta = 0.0f;
	m_carCameraDelta.m_targetYDelta = 0.0f;
	m_carCameraDelta.m_velocityBlendDelta = 0.0f;
	m_carCameraDelta.m_accelDistDelta = 0.0f;
	m_carCameraDelta.m_accelSpeedMul = 1.0f;
	m_carCameraDelta.m_rollMul = 1.0f;
	m_boatCameraDelta.m_baseElevationDelta = 0.0f;
	m_boatCameraDelta.m_distanceOffsetDelta = 0.0f;
	m_boatCameraDelta.m_targetYDelta = 0.0f;
	m_boatCameraDelta.m_velocityBlendDelta = 0.0f;
	m_boatCameraDelta.m_accelDistDelta = 0.0f;
	m_boatCameraDelta.m_accelSpeedMul = 1.0f;
	m_boatCameraDelta.m_rollMul = 1.0f;
	m_planeCameraDelta.m_baseElevationDelta = 0.0f;
	m_planeCameraDelta.m_distanceOffsetDelta = 0.0f;
	m_planeCameraDelta.m_targetYDelta = 0.0f;
	m_planeCameraDelta.m_velocityBlendDelta = 0.0f;
	m_planeCameraDelta.m_accelDistDelta = 0.0f;
	m_planeCameraDelta.m_accelSpeedMul = 1.0f;
	m_planeCameraDelta.m_rollMul = 1.0f;
	m_allStarCameraDelta.m_baseElevationDelta = 0.0f;
	m_allStarCameraDelta.m_distanceOffsetDelta = 0.0f;
	m_allStarCameraDelta.m_targetYDelta = 0.0f;
	m_allStarCameraDelta.m_velocityBlendDelta = 0.0f;
	m_allStarCameraDelta.m_accelDistDelta = 0.0f;
	m_allStarCameraDelta.m_accelSpeedMul = 1.0f;
	m_allStarCameraDelta.m_rollMul = 1.0f;
	m_weightClass = 1;
}

RacerCarStatCurves::~RacerCarStatCurves()
{
}

RacerBoatStatCurves::~RacerBoatStatCurves()
{
}

// The XML setup callbacks SetupDatabases hands SetupXMLData: the boost setup is parsed and then
// validated (its post callback only validates); the HUD setup is parsed when it exists.
void GameDatabase_ParseBoostSetup(SlXMLAttribute* attr, unsigned int flags)
{
	g_pBoostSystemSetup->Serialise(attr, flags);
	g_pBoostSystemSetup->ValidateSetup();
}

void GameDatabase_PostBoostSetup(void*)
{
	g_pBoostSystemSetup->ValidateSetup();
}

void GameDatabase_ParseHUDSetup(SlXMLAttribute* attr, unsigned int flags)
{
	if (GameDatabase::m_HUDSetup != 0)
	{
		GameDatabase::m_HUDSetup->Serialise(attr, flags);
	}
}

void GameDatabase::SetupEventData()
{
	Worksheet* const sheet = m_ModesExcelData.GetWorksheet("Events");
	if (sheet != 0)
	{
		m_uNumEvents = sheet->m_columnCount;
		m_pEventData = new EventInfo[m_uNumEvents];
		for (unsigned int i = 0; i < m_uNumEvents; ++i)
		{
			Column* const column = sheet->GetColumnByIndex(i);
			m_pEventData[i].Populate(column);
		}
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupEventData Failed : Missing Worksheet \"Events\"");
	}
}

void GameDatabase::SetupVersusData()
{
	int number = 0;
	VersusCharacterInfo** record = m_pVersusCharacters;
	do
	{
		++number;
		char name[0x40];
		sprintf_s(name, 0x40, "Versus_%d_Tuning", number);
		Worksheet* const sheet = m_VersusExcelData.GetWorksheet(name);
		if (sheet != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			VersusCharacterInfo* const data = static_cast<VersusCharacterInfo*>(g_pGlobalAllocator->Alloc(sizeof(VersusCharacterInfo), 4, 0, 0));
			*record = data;
			const unsigned int count = sheet->m_columnCount;
			strcpy_s(data->m_sheetName, sizeof(data->m_sheetName), name);
			for (unsigned int i = 0; i < count; ++i)
			{
				data->Populate(sheet->GetColumnByIndex(i), i);
			}
		}
		else
		{
			SlDebugPrintf(SlDebugLevel_Error, "SetupVersusData Failed : Missing Worksheet");
		}
		++record;
	} while (record < m_pVersusCharacters + 6);
	m_VersusGameModeResources.UnloadResources();
}

TrackInfo* GameDatabase::FindTrackByDirectoryName(const char* directory)
{
	if (directory != 0)
	{
		for (unsigned int i = 0; i < m_uNumTracks; ++i)
		{
			if (_stricmp(m_pTrackData[i].m_pTrackDirectory, directory) == 0)
			{
				return &GameDatabase::m_pTrackData[i];
			}
		}
	}
	return 0;
}

PositionXPInfo* GameDatabase::GetPositionXPInfo(unsigned int position)
{
	for (unsigned int i = 0; i < m_uNumPositionXPs; ++i)
	{
		if (m_pPositionXPInfo[i].m_nameHash == position)
		{
			return &m_pPositionXPInfo[i];
		}
	}
	return 0;
}

GameCompleteInfo* GameDatabase::GetGameCompleteInfo()
{
	return m_pGameCompleteInfo;
}

BonusXPInfo* GameDatabase::GetBonusXPInfo()
{
	return m_pBonusXPInfo;
}

CharacterXPInfo* GameDatabase::GetCharacterXPInfoByIndex(unsigned int index)
{
	return (&GameDatabase::m_pCharacterXPInfo[index]);
}

RacerModsInfo* GameDatabase::GetRacerModsInfo(unsigned int hash)
{
	for (unsigned int i = 0; i < m_uNumRacerMods; ++i)
	{
		if (m_pRacerModsInfo[i].m_nameHash == hash)
		{
			return &m_pRacerModsInfo[i];
		}
	}
	return 0;
}

TrackInfo* GameDatabase::GetTrackFromIndex(unsigned int index)
{
	if (index >= m_uNumTracks)
	{
		return 0;
	}
	return &GameDatabase::m_pTrackData[index];
}

// More lookups.
unsigned int GameDatabase::GetTrackIndex(const char* directory)
{
	if (directory != 0)
	{
		for (unsigned int i = 0; i < m_uNumTracks; ++i)
		{
			if (_stricmp(m_pTrackData[i].m_pTrackDirectory, directory) == 0)
			{
				return i;
			}
		}
	}
	return 0;
}

unsigned int GameDatabase::GetRacerIndex(const RacerInfo* racer)
{
	const RacerInfo* entry = m_pRacerInfo;
	for (unsigned int i = 0; i < m_uNumRacers; ++i, ++entry)
	{
		if (racer == entry)
		{
			return i;
		}
	}
	return 0;
}

EventInfo* GameDatabase::GetEvent(unsigned int hash)
{
	for (unsigned int i = 0; i < m_uNumEvents; ++i)
	{
		if (m_pEventData[i].m_nameHash == hash)
		{
			return &m_pEventData[i];
		}
	}
	return 0;
}

GameInfo* GameDatabase::GetGame(unsigned int hash)
{
	for (unsigned int i = 0; i < m_uNumGames; ++i)
	{
		if (m_pGameData[i].m_nameHash == hash)
		{
			return &m_pGameData[i];
		}
	}
	return 0;
}

TrackInfo* GameDatabase::GetTrack(unsigned int hash)
{
	for (unsigned int i = 0; i < m_uNumTracks; ++i)
	{
		if (m_pTrackData[i].m_nameHash == hash)
		{
			return &m_pTrackData[i];
		}
	}
	return 0;
}

RacerInfo* GameDatabase::GetRacer(unsigned int hash)
{
	for (unsigned int i = 0; i < m_uNumRacers; ++i)
	{
		if (m_pRacerInfo[i].m_hash == hash)
		{
			return &m_pRacerInfo[i];
		}
	}
	return 0;
}

GameInfo* GameDatabase::GetGameByIndex(unsigned int index)
{
	return &GameDatabase::m_pGameData[index];
}

GPInfo* GameDatabase::GetGP(unsigned int hash)
{
	for (unsigned int i = 0; i < m_uNumGPS; ++i)
	{
		if (m_pGPInfo[i]->m_nameHash == hash)
		{
			return m_pGPInfo[i];
		}
	}
	return 0;
}

RacerInfo* GameDatabase::GetRacerFromIndex(unsigned int index)
{
	if (index > m_uNumRacers)
	{
		return 0;
	}
	return &GameDatabase::m_pRacerInfo[index];
}

RacerInfo* GameDatabase::GetRacerFromNetworkID(int networkId)
{
	for (unsigned int i = 0; i < m_uNumRacers; ++i)
	{
		if (m_pRacerInfo[i].m_networkId == networkId)
		{
			return &GameDatabase::m_pRacerInfo[i];
		}
	}
	return 0;
}

TrackInfo* GameDatabase::GetTrackFromNetworkID(int id)
{
	for (unsigned int i = 0; i < m_uNumTracks; ++i)
	{
		if (m_pTrackData[i].m_networkId == id)
		{
			return &GameDatabase::m_pTrackData[i];
		}
	}
	return 0;
}

StickerInfo* GameDatabase::GetStickerFromName(const char* name)
{
	for (unsigned int i = 0; i < m_uNumStickers; ++i)
	{
		if (strcmp(name, m_pStickerInfo[i].m_pName) == 0)
		{
			return &GameDatabase::m_pStickerInfo[i];
		}
	}
	return 0;
}

StickerInfo* GameDatabase::GetStickerFromOrderIndex(unsigned int order)
{
	for (unsigned int i = 0; i < m_uNumStickers; ++i)
	{
		if (static_cast<unsigned int>(m_pStickerInfo[i].m_order) == order)
		{
			return &GameDatabase::m_pStickerInfo[i];
		}
	}
	return 0;
}

void GameInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	const char* const displayName = column->GetString("DisplayName", "");
	m_pName = column->m_name;
	m_pDisplayName = displayName;
	m_syncNetwork = column->GetInt("SyncNetwork", 0);
	m_showTrackIntro = column->GetInt("ShowTrackIntro", 0);
	m_showInstructions = column->GetInt("ShowInstructions", 0);
	m_showGrid = column->GetInt("ShowGrid", 0);
	m_showResults = column->GetInt("ShowResults", 0);
	m_numLaps = column->GetInt("NumLaps", 0);
	m_countdownLength = column->GetInt("PreRaceCountdownTime", 0);
	m_postRaceCountdownTime = column->GetInt("PostRaceCountdownTime", 0);
	m_timeLimit = column->GetInt("TimeLimit", 0);
	m_scoreLimit = column->GetInt("ScoreLimit", 0);
	m_coopInventory = column->GetInt("CoopInventory", 0);
	m_allowBoostStart = column->GetInt("AllowBoostStart", 0);
	m_allowAutoBoostStart = column->GetInt("AllowAutoBoostStart", 1);
	m_allowRollingStart = column->GetInt("AllowRollingStart", 1);
	m_mode = column->GetInt("GameType", 0);
	m_subMode = column->GetInt("NodeHash", 0);
	m_pDefaultTrack = column->GetString("DefaultTrack", "");
	m_availableInFrontEnd = column->GetInt("AvailableInFrontEnd", 0) != 0;
	m_availableInCustomGame = column->GetInt("AvailableInCustomGame", 0) != 0;
	m_unlocked = column->GetInt("Unlocked", 0) != 0;
	m_flags = 0;
	if (column->GetInt("HUDElement_Position", 0) != 0)
	{
		m_flags |= 0x1;
	}
	if (column->GetInt("HUDElement_MiniMap", 0) != 0)
	{
		m_flags |= 0x2;
	}
	if (column->GetInt("HUDElement_PowerUp", 0) != 0)
	{
		m_flags |= 0x4;
	}
	if (column->GetInt("HUDElement_StarBar", 0) != 0)
	{
		m_flags |= 0x8;
	}
	if (column->GetInt("HUDElement_HomingReticule", 0) != 0)
	{
		m_flags |= 0x80;
	}
	if (column->GetInt("HUDElement_SmallAirReticule", 0) != 0)
	{
		m_flags |= 0x200;
	}
	if (column->GetInt("HUDElement_WarningIndicator", 0) != 0)
	{
		m_flags |= 0x400;
	}
	if (column->GetInt("HUDElement_NameTags", 0) != 0)
	{
		m_flags |= 0x800;
	}
	if (column->GetInt("HUDElement_NavTags", 0) != 0)
	{
		m_flags |= 0x1000;
	}
	if (column->GetInt("HUDElement_PlaceholderText", 0) != 0)
	{
		m_flags |= 0x2000;
	}
	// the points for each finishing place
	for (int place = 1; place <= 10; ++place)
	{
		char name[32];
		sprintf_s(name, sizeof(name), "Place_%d", place);
		m_placePoints[place - 1] = static_cast<unsigned char>(column->GetInt(name, 0));
	}
}

// the mini map icon of the character for a drive mode (plane, boat, otherwise car)
unsigned int RacerInfo::GetMiniMapIcon(int mode)
{
	switch (mode)
	{
	case ::eDriveMode_Plane:
		return static_cast<unsigned int>(m_miniMapIconPlane);
	case ::eDriveMode_Boat:
		return static_cast<unsigned int>(m_miniMapIconBoat);
	default:
		return static_cast<unsigned int>(m_miniMapIconCar);
	}
}

void VehicleAudioInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	// each name is "<vehicle><suffix>", one cell per vehicle
	const char* const vehicles[3] = { "Car", "Plane", "Boat" };
	const char* const rtpcs[14] = {
		"_Rpm", "_Velocity", "_Throttle", "_AirDive", "_DriftAmount", "_SkidAmount", "_SurfaceContactVol",
		"_X_RotationSpeed", "_Y_RotationSpeed", "_Z_RotationSpeed", "_SuperChargerRPM", "_TurboChargerRPM",
		"_TransmissionPercent", "_BOVStrength" };
	const char* const events[26] = {
		"_EngineSwitchOn", "_EngineSwitchOff", "_EngineStutter", "_EngineStall", "_PlayEngine", "_StopEngine",
		"_PlayEngine_AI", "_StopEngine_AI", "_Transform", "_Boost", "_Beep", "_EngineBOVStart", "_EngineBOVStop",
		"_EngineGearDown", "_EngineGearUp", "_EngineExhBlat", "_DriftStart", "_DriftStop", "_SurfaceContactStart",
		"_SurfaceContactStop", "_SkidStart", "_SkidStop", "_PlayCollision", "_StopCollision", "_ImpactFromHeight",
		"_ScrapeImpact" };
	char name[256];
	const char** rtpcNames = m_pRtpcNames;
	for (int i = 0; i < 14; ++i)
	{
		const char* const suffix = rtpcs[i];
		for (int vehicle = 0; vehicle < 3; ++vehicle)
		{
			sprintf(name, "%s%s", vehicles[vehicle], suffix);
			*rtpcNames++ = column->GetString(name, "");
		}
	}
	const char** eventNames = m_pEventNames;
	for (int i = 0; i < 26; ++i)
	{
		const char* const suffix = events[i];
		for (int vehicle = 0; vehicle < 3; ++vehicle)
		{
			sprintf(name, "%s%s", vehicles[vehicle], suffix);
			*eventNames++ = column->GetString(name, "");
		}
	}
	m_pEngineConfig = column->GetString("EngineConfig", "");
	m_pCarSoundBank = column->GetString("CarSoundBank", "");
	m_pCarSoundBankAI = column->GetString("CarSoundBank_AI", "");
	m_pPlaneSoundBank = column->GetString("PlaneSoundBank", "");
	m_pPlaneSoundBankAI = column->GetString("PlaneSoundBank_AI", "");
	m_pBoatSoundBank = column->GetString("BoatSoundBank", "");
	m_pBoatSoundBankAI = column->GetString("BoatSoundBank_AI", "");
	m_pTransformBank = column->GetString("TransformBank", "");
	const char* const music = column->GetString("AllStarMusic", "");
	m_pMusic = music;
	m_musicId = SlAudio_Wwise::GetIDFromString(music);
}

PlaneHandlingMultipliersPair::PlaneHandlingMultipliersPair()
{
	// the normal plane drifts less than the default
	m_normalPlane.m_driftMul = 1.1f;
}

RacerHoverSetup::RacerHoverSetup()
{
	m_pitchBlend.m_assistMin = 0.1f;
	m_pitchBlend.m_assistMax = 0.3f;
	m_pitchBlend.m_inputMin = 0.05f;
	m_pitchBlend.m_inputMax = 0.15f;
	m_pitchBlend.m_bandWidth = 0.5f;
	m_pitchBlend.m_bandBias = 0.75f;
	m_pitchBlend.m_holdTime = 0.5f;
	m_steerBlend.m_assistMin = 0.1f;
	m_steerBlend.m_assistMax = 0.3f;
	m_steerBlend.m_inputMin = 0.05f;
	m_steerBlend.m_inputMax = 0.15f;
	m_steerBlend.m_bandWidth = 0.5f;
	m_steerBlend.m_bandBias = 0.75f;
	m_steerBlend.m_holdTime = 0.5f;
	m_controlSchemes[4].m_tiltSteerRange = 25.0f;
	m_crosshairEnabled = 1;
	m_unknownC = 0;
	m_controlSchemes[4].m_tiltSteerDeadZone = 2.0f;
	m_unknown8 = 1;
	m_controlSchemes[4].m_tiltPitchRange = 16.0f;
	m_controlSchemes[4].m_tiltPitchDeadZone = 3.0f;
	m_controlSchemes[4].m_tiltCameraRoll = -1.0f;
	m_controlSchemes[2].m_tiltSteerRange = 25.0f;
	m_controlSchemes[2].m_tiltSteerDeadZone = 2.0f;
	m_controlSchemes[2].m_tiltPitchRange = 20.0f;
	m_controlSchemes[2].m_tiltPitchDeadZone = 3.0f;
	m_controlSchemes[2].m_tiltCameraRoll = -1.0f;
	m_controlSchemes[3].m_tiltPitchRange = 24.0f;
	m_controlSchemes[3].m_tiltPitchDeadZone = 4.0f;
	m_controlSchemes[1].m_tiltSteerRange = 55.0f;
	m_controlSchemes[1].m_tiltSteerDeadZone = 3.0f;
	m_controlSchemes[1].m_tiltPitchRange = 30.0f;
	m_controlSchemes[1].m_tiltPitchDeadZone = 3.0f;
	m_controlSchemes[5].m_tiltSteerRange = 22.0f;
	m_controlSchemes[5].m_tiltSteerDeadZone = 1.0f;
	m_controlSchemes[5].m_tiltPitchDeadZone = 1.0f;
	m_controlSchemes[5].m_steerAssist = 1.0f;
	m_controlSchemes[5].m_pilotAidAssist = 1.0f;
	m_controlSchemes[5].m_tiltPitchRange = 25.0f;
	m_controlSchemes[5].m_tiltCameraRoll = -1.0f;
	m_controlSchemes[5].m_planeTiltElevatorPower = 1.15f;
	m_controlSchemes[5].m_planeTiltRudderPower = 1.15f;
	m_controlSchemes[5].m_boatTiltControlPower = 1.15f;
	m_controlSchemes[5].m_carTiltControlPower = 1.15f;
	m_controlSchemes[6].m_tiltCameraRoll = 0;
	m_controlSchemes[6].m_planeTiltRudderPower = 1.6f;
	m_controlSchemes[6].m_planeTiltElevatorPower = 1.6f;
	m_controlSchemes[6].m_boatTiltControlPower = 1.4f;
	m_controlSchemes[6].m_carTiltControlPower = 1.4f;
	m_controlSchemes[6].m_steerAssist = 1.0f;
	m_controlSchemes[6].m_pilotAidAssist = 1.0f;
	m_controlSchemes[7].m_tiltSteerRange = 20.0f;
	m_controlSchemes[7].m_tiltSteerDeadZone = 2.0f;
	m_controlSchemes[7].m_tiltPitchRange = 10.0f;
	m_controlSchemes[7].m_tiltPitchDeadZone = 3.0f;
	m_controlSchemes[7].m_tiltCameraRoll = -1.0f;
	m_crosshairDistance = 40.0f;
	m_pitchBlend.m_bandWidth = 0.75f;
	m_pitchBlend.m_assistMax = 0.25f;
}

// the character animation spreadsheet: empty
CharacterAnimationData::CharacterAnimationData()
{
}

// 0x006DA740: the character animation spreadsheet loads from
// the first resource of the animation resource list.
void GameDatabase_LoadCharacterAnimationData()
{
	if (GameDatabase::m_pCharacterAnimationData != 0)
	{
		const ResourceData* const resource = GameDatabase::m_AnimationDatabaseResources.GetResource(0u);
		if (resource != 0)
		{
			GameDatabase::m_pCharacterAnimationData->m_sheet.Load(resource->m_data);
		}
	}
}

// the scoring system setup (no racer) and the statics of the scoring system
void GameDatabase::SetupScoringSystemData()
{
	m_scoringSystemData = new ScoringSystemSetup(0);
	SlXMLFileLoader loader(static_cast<const unsigned char*>(m_pScoringSystemFile), m_scoringSystemFileSize);
	if (loader.m_roots.m_count != 0)
	{
		SlXMLAttribute* const scoring = SlXML::AccessAttribute(loader.m_roots[0], "ScoringSystem", 1, 0);
		ScoringMoveSetup::SerialiseStatics(scoring, 1);
	}
}

// SetupFrontEndData: the front end's exposed globals (a function-local static) read their statics
// from the "FrontEnd" element of the front end XML.
void GameDatabase::SetupFrontEndData()
{
	m_frontendSystemData = ::stFrontEndExposedGlobals::GetInstance();
	SlXMLFileLoader loader(static_cast<const unsigned char*>(m_pFrontendDataFile), m_frontEndXMLFileSize);
	if (loader.m_roots.m_count != 0)
	{
		SlXMLAttribute* const frontEnd = SlXML::AccessAttribute(loader.m_roots[0], "FrontEnd", 1, 0);
		m_frontendSystemData->SerialiseStatics(frontEnd, 1);
	}
}

// the "Games" sheet: one GameInfo per game mode
void GameDatabase::SetupGameData()
{
	Worksheet* const sheet = m_ModesExcelData.GetWorksheet("Games");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		m_uNumGames = count;
		m_pGameData = new GameInfo[count];
		if (m_pGameData != 0)
		{
			// the records' default construction
			for (unsigned int i = 0; i < count; ++i)
			{
				GameInfo* const game = &GameDatabase::m_pGameData[i];
				game->m_topSpeedManagementEnabled = 0;
				game->m_minDistance = 200.0f;
				game->m_maxDistance = 1000.0f;
				game->m_leadHumanTopSpeedMul = 1.0f;
				game->m_lastHumanTopSpeedMul = 1.0f;
			}
		}
		for (unsigned int i = 0; i < m_uNumGames; ++i)
		{
			Column* const column = sheet->GetColumnByIndex(i);
			m_pGameData[i].Populate(column);
		}
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupGameData Failed : Missing Worksheet \"Games\"");
	}
}

// by name hash first, then by directory name
TrackInfo* GameDatabase::GetTrack(const char* name)
{
	TrackInfo* const track = GetTrack(Hash(name));
	if (track != 0)
	{
		return track;
	}
	return FindTrackByDirectoryName(name);
}

WeaponAudioInfo* GameDatabase::GetWeaponAudio(int hash)
{
	for (unsigned int i = 0; i < m_WeaponAudioData.size(); ++i)
	{
		if (m_WeaponAudioData[i].m_type == hash)
		{
			return &m_WeaponAudioData[i];
		}
	}
	return 0;
}

RumbleInfo* GameDatabase::GetRumbleInfo(int id)
{
	for (unsigned int i = 0; i < m_RumbleData.size(); ++i)
	{
		if (m_RumbleData[i].m_id == id)
		{
			return &m_RumbleData[i];
		}
	}
	return 0;
}

VehicleAudioInfo* GameDatabase::GetVehicleAudio(unsigned int hash)
{
	for (unsigned int i = 0; i < m_VehicleAudioData.size(); ++i)
	{
		if (m_VehicleAudioData[i].m_nameHash == hash)
		{
			return &m_VehicleAudioData[i];
		}
	}
	return 0;
}

// A character's reaction animations from its database column: a comma separated list of up to ten
// animation names under each reaction's name, kept as hashes. "(unknown)" (the default) is none.

DatabaseGroup* GameDatabase_GetGroupData(int hash)
{
	for (unsigned int i = 0; i < GameDatabase::m_GroupData.size(); ++i)
	{
		if (GameDatabase::m_GroupData[i].m_nameHash == static_cast<unsigned int>(hash))
		{
			return &GameDatabase::m_GroupData[i];
		}
	}
	return 0;
}

CharacterVOInfo* GameDatabase::GetCharacterVO(unsigned int hash)
{
	for (unsigned int i = 0; i < m_CharacterVOData.size(); ++i)
	{
		if (m_CharacterVOData[i].m_nameHash == hash)
		{
			return &m_CharacterVOData[i];
		}
	}
	return 0;
}

int GameDatabase_GetNumAllStarWeaponAudio()
{
	return static_cast<int>(GameDatabase::m_AllStarWeaponAudio.size());
}

AllStarWeaponAudioInfo* GameDatabase_GetAllStarWeaponAudio(int index)
{
	if (index < static_cast<int>(GameDatabase::m_AllStarWeaponAudio.size()))
	{
		return &GameDatabase::m_AllStarWeaponAudio[index];
	}
	return 0;
}

AllStarWeaponAudioInfo* GameDatabase::GetAllStarWeaponAudio(unsigned int hash)
{
	for (unsigned int i = 0; i < m_AllStarWeaponAudio.size(); ++i)
	{
		if (m_AllStarWeaponAudio[i].m_nameHash == hash)
		{
			return &m_AllStarWeaponAudio[i];
		}
	}
	return 0;
}

AnnouncerShout* GameDatabase_GetAnnouncerEntry(int hash)
{
	for (unsigned int i = 0; i < GameDatabase::m_AnnouncerDatabase.size(); ++i)
	{
		if (GameDatabase::m_AnnouncerDatabase[i].m_shout == static_cast<unsigned int>(hash))
		{
			return &GameDatabase::m_AnnouncerDatabase[i];
		}
	}
	return 0;
}

CharacterReactionAnims* GameDatabase::GetCharacterReactAnims(unsigned int hash)
{
	for (unsigned int i = 0; i < m_CharacterReactAnims.size(); ++i)
	{
		if (m_CharacterReactAnims[i].m_nameHash == hash)
		{
			return &m_CharacterReactAnims[i];
		}
	}
	return 0;
}

AudioEngCfgInfo* GameDatabase::GetEngineConfig(unsigned int hash)
{
	for (unsigned int i = 0; i < m_AudioEngCfgData.size(); ++i)
	{
		if (m_AudioEngCfgData[i].m_nameHash == hash)
		{
			return &m_AudioEngCfgData[i];
		}
	}
	return 0;
}

RacerInfo* GameDatabase::GetRacer(const char* name)
{
	RacerInfo* const racer = GetRacer(Hash(name));
	if (racer != 0)
	{
		return racer;
	}
	return FindRacerByDirectoryName(name);
}

void RacerInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_hash = column->m_nameHash;
	m_pDisplayName = column->GetString("DisplayName", "");
	m_pName = column->GetString("CharacterName", "");
	m_pCharacterMayaFile = column->GetString("CharacterMayaFile", "");
	m_pCharacterEntity = column->GetString("CharacterEntity", "");
	m_pCharacter2Name = column->GetString("Character2Name", "");
	m_pCharacter2Entity = column->GetString("Character2Entity", "");
	m_pCharacter3Name = column->GetString("Character3Name", "");
	m_pCharacter3Entity = column->GetString("Character3Entity", "");
	// a missing second / third model falls back to the first one
	if (_stricmp(m_pCharacter2Name, "(none)") == 0)
	{
		m_pCharacter2Name = m_pCharacterMayaFile;
	}
	if (_stricmp(m_pCharacter3Name, "(none)") == 0)
	{
		m_pCharacter3Name = m_pCharacterMayaFile;
	}
	if (_stricmp(m_pCharacter2Entity, "(none)") == 0)
	{
		m_pCharacter2Entity = m_pCharacterEntity;
	}
	if (_stricmp(m_pCharacter3Entity, "(none)") == 0)
	{
		m_pCharacter3Entity = m_pCharacterEntity;
	}
	m_pAttachPlayerToCar = column->GetString("AttachPlayerToCar", "");
	m_pAttachPlayerToBoat = column->GetString("AttachPlayerToBoat", "");
	m_pAttachPlayerToPlane = column->GetString("AttachPlayerToPlane", "");
	m_pAttachPlayerToTransformer = column->GetString("AttachPlayerToTransformer", "");
	m_pAttachVehicleToPlayer = column->GetString("AttachVehicleToPlayer", "");
	m_useMagicalTransform = column->GetInt("UseMagicalTransform", 0) != 0;
	m_vitaUseMagicalTransform = column->GetInt("VitaUseMagicalTransform", 0) != 0;
	m_switchVehicleDelay = column->GetFloat("SwitchVehicleDelay", 0.0f);
	m_pBrakeLightMaterial = column->GetString("BrakeLightMaterial", "");
	m_pTankTrackMaterial = column->GetString("TankTrackMaterial", "");
	m_brakeColourMultiplier = column->GetFloat("BrakeColourMultiplier", 0.0f);
	m_brakeColourRed = column->GetFloat("BrakeColourRed", 0.0f);
	m_brakeColourGreen = column->GetFloat("BrakeColourGreen", 0.0f);
	m_brakeColourBlue = column->GetFloat("BrakeColourBlue", 0.0f);
	m_networkId = column->GetInt("NetworkId", 0);
	m_globalScale = column->GetFloat("GlobalScale", 0.0f);
	m_pCarAnimationFilePrefix = column->GetString("CarAnimationFilePrefix", "");
	m_pBoatAnimationFilePrefix = column->GetString("BoatAnimationFilePrefix", "");
	m_pPlaneAnimationFilePrefix = column->GetString("PlaneAnimationFilePrefix", "");
	m_pTransformAnimationFilePrefix = column->GetString("TransformAnimationFilePrefix", "");
	m_pRealAnimationFilePrefix = column->GetString("RealAnimationFilePrefix", "");
	m_defaultCharacter = column->GetInt("DefaultCharacter", 0);
	m_defaultAICharacter = column->GetInt("DefaultAICharacter", 0);
	m_preOrderCharacter = column->GetInt("PreOrderCharacter", 0);
	m_e3DemoPlayableCharacter = column->GetInt("E3DemoPlayableCharacter", 0);
	m_e3DemoAICharacter = column->GetInt("E3DemoAICharacter", 0);
	m_dlcPack = column->GetInt("DLCPack", 0);
	m_readyForApproval = column->GetInt("ReadyForApproval", 0);
	m_shieldCarScale = column->GetFloat("ShieldCarScale", 0.0f);
	m_shieldBoatScale = column->GetFloat("ShieldBoatScale", 0.0f);
	m_shieldPlaneScale = column->GetFloat("ShieldPlaneScale", 0.0f);
	m_shieldCarOffsetY = column->GetFloat("ShieldCarOffsetY", 0.0f);
	m_shieldBoatOffsetY = column->GetFloat("ShieldBoatOffsetY", 0.0f);
	m_shieldPlaneOffsetY = column->GetFloat("ShieldPlaneOffsetY", 0.0f);
	m_shieldCarOffsetZ = column->GetFloat("ShieldCarOffsetZ", 0.0f);
	m_shieldBoatOffsetZ = column->GetFloat("ShieldBoatOffsetZ", 0.0f);
	m_shieldPlaneOffsetZ = column->GetFloat("ShieldPlaneOffsetZ", 0.0f);
	m_markerTextureAircraft = column->GetInt("MarkerTextureAircraft", 0);
	m_pStruts[0] = column->GetString("StrutFrontLeft", "");
	m_pStruts[1] = column->GetString("StrutFrontRight", "");
	m_pStruts[2] = column->GetString("StrutRearLeft", "");
	m_pStruts[3] = column->GetString("StrutRearRight", "");
	m_pStruts[4] = column->GetString("StrutFrontMiddle", "");
	m_pStruts[5] = column->GetString("StrutRearMiddle", "");
	m_pStruts[6] = column->GetString("StrutMiddleLeft", "");
	m_pStruts[7] = column->GetString("StrutMiddleRight", "");
	m_pStruts[8] = column->GetString("StrutMiddleLeft1", "");
	m_pStruts[9] = column->GetString("StrutMiddleRight1", "");
	m_pWheels[0] = column->GetString("WheelFrontLeft", "");
	m_pWheels[1] = column->GetString("WheelFrontRight", "");
	m_pWheels[2] = column->GetString("WheelRearLeft", "");
	m_pWheels[3] = column->GetString("WheelRearRight", "");
	m_pWheels[4] = column->GetString("WheelFrontMiddle", "");
	m_pWheels[5] = column->GetString("WheelRearMiddle", "");
	m_pWheels[6] = column->GetString("WheelMiddleLeft", "");
	m_pWheels[7] = column->GetString("WheelMiddleRight", "");
	m_pWheels[8] = column->GetString("WheelMiddleLeft1", "");
	m_pWheels[9] = column->GetString("WheelMiddleRight1", "");
	m_pSuspensions[0] = column->GetString("SuspensionFrontLeft", "");
	m_pSuspensions[1] = column->GetString("SuspensionFrontRight", "");
	m_pSuspensions[2] = column->GetString("SuspensionRearLeft", "");
	m_pSuspensions[3] = column->GetString("SuspensionRearRight", "");
	m_pSuspensions[4] = column->GetString("SuspensionFrontMiddle", "");
	m_pSuspensions[5] = column->GetString("SuspensionRearMiddle", "");
	m_pSuspensions[6] = column->GetString("SuspensionMiddleLeft", "");
	m_pSuspensions[7] = column->GetString("SuspensionMiddleRight", "");
	m_pSuspensions[8] = column->GetString("SuspensionMiddleLeft1", "");
	m_pSuspensions[9] = column->GetString("SuspensionMiddleRight1", "");
	m_pSuspensions2[0] = column->GetString("SuspensionFrontLeft", "");
	m_pSuspensions2[1] = column->GetString("SuspensionFrontRight", "");
	m_pSuspensions2[2] = column->GetString("SuspensionRearLeft", "");
	m_pSuspensions2[3] = column->GetString("SuspensionRearRight", "");
	m_pSuspensions2[4] = column->GetString("SuspensionFrontMiddle", "");
	m_pSuspensions2[5] = column->GetString("SuspensionRearMiddle", "");
	m_pSuspensions2[6] = column->GetString("SuspensionMiddleLeft", "");
	m_pSuspensions2[7] = column->GetString("SuspensionMiddleRight", "");
	m_pSuspensions2[8] = column->GetString("SuspensionMiddleLeft1", "");
	m_pSuspensions2[9] = column->GetString("SuspensionMiddleRight1", "");
	m_suspensionTypes[0] = FnvHashString(column->GetString("SuspensionTypeFrontLeft", ""));
	m_suspensionTypes[1] = FnvHashString(column->GetString("SuspensionTypeFrontRight", ""));
	m_suspensionTypes[2] = FnvHashString(column->GetString("SuspensionTypeRearLeft", ""));
	m_suspensionTypes[3] = FnvHashString(column->GetString("SuspensionTypeRearRight", ""));
	m_suspensionTypes[4] = FnvHashString(column->GetString("SuspensionTypeFrontMiddle", ""));
	m_suspensionTypes[5] = FnvHashString(column->GetString("SuspensionTypeRearMiddle", ""));
	m_suspensionTypes[6] = FnvHashString(column->GetString("SuspensionTypeMiddleLeft", ""));
	m_suspensionTypes[7] = FnvHashString(column->GetString("SuspensionTypeMiddleRight", ""));
	m_suspensionTypes[8] = FnvHashString(column->GetString("SuspensionTypeMiddleLeft1", ""));
	m_suspensionTypes[9] = FnvHashString(column->GetString("SuspensionTypeMiddleRight1", ""));
	m_carPropIdleVelocity = column->GetFloat("CarPropIdleVelocity", 0.0f);
	m_carPropMaxVelocity = column->GetFloat("CarPropMaxVelocity", 0.0f);
	m_boatPropIdleVelocity = column->GetFloat("BoatPropIdleVelocity", 0.0f);
	m_boatPropMaxVelocity = column->GetFloat("BoatPropMaxVelocity", 0.0f);
	m_planePropIdleVelocity = column->GetFloat("PlanePropIdleVelocity", 0.0f);
	m_planePropMaxVelocity = column->GetFloat("PlanePropMaxVelocity", 0.0f);
	m_rudderMaxAngle = static_cast<float>(column->GetFloat("RudderMaxAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_rudderVelocity = column->GetFloat("RudderVelocity", 0.0f);
	m_planeRudderMaxAngle = static_cast<float>(column->GetFloat("PlaneRudder_MaxAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_planeRudderSpeed = column->GetFloat("PlaneRudder_Speed", 0.0f);
	m_wingFlapMaxAngle[0] = static_cast<float>(column->GetFloat("WingFlap1_MaxAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_wingFlapMaxAngle[1] = static_cast<float>(column->GetFloat("WingFlap2_MaxAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_wingFlapMaxAngle[2] = static_cast<float>(column->GetFloat("WingFlap3_MaxAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_wingFlapMaxAngle[3] = static_cast<float>(column->GetFloat("WingFlap4_MaxAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_wingFlapsSpeed = column->GetFloat("WingFlaps_Speed", 0.0f);
	m_thrusterBrakeAngle = static_cast<float>(column->GetFloat("Thruster_BrakeAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_thrusterRestAngle = static_cast<float>(column->GetFloat("Thruster_RestAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_thrusterAccellAngle = static_cast<float>(column->GetFloat("Thruster_AccellAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_thrusterBoostAngle = static_cast<float>(column->GetFloat("Thruster_BoostAngle", 0.0f) * static_cast<double>(kPi) / 180.0);
	m_thrusterSpeed = column->GetFloat("Thruster_Speed", 0.0f);
	m_pTransformEffect = column->GetString("TransformEffectFile", "");
	m_pTransformMeshEffectObject = column->GetString("TransformMeshEffectObject", "");
	m_pTransformParticleEffectObjects[0] = column->GetString("TransformParticleEffectObject", "");
	m_pTransformParticleEffectObjects[1] = column->GetString("TransformParticleEffectObject1", "");
	m_pTransformParticleEffectObjects[2] = column->GetString("TransformParticleEffectObject2", "");
	m_pTransformEffectLocator = column->GetString("TransformEffectLocator", "");
	m_pCarToPlaneEffect = column->GetString("CarToPlaneEffect", "");
	m_pPlaneToBoatEffect = column->GetString("PlaneToBoatEffect", "");
	m_pBoatToCarEffect = column->GetString("BoatToCarEffect", "");
	m_pCarToBoatEffect = column->GetString("CarToBoatEffect", "");
	m_pBoatToPlaneEffect = column->GetString("BoatToPlaneEffect", "");
	m_pPlaneToCarEffect = column->GetString("PlaneToCarEffect", "");
	m_availableInFrontEnd = column->GetInt("AvailableInFrontEnd", 0) != 0;
	m_availableOnPc = column->GetInt("AvailableOnPc", 0) != 0;
	m_availableOnPs3 = column->GetInt("AvailableOnPs3", 0) != 0;
	m_availableOnVita = column->GetInt("AvailableOnVita", 0) != 0;
	m_availableOn360 = column->GetInt("AvailableOn360", 0) != 0;
	m_availableOnWiiU = column->GetInt("AvailableOnWiiU", 0) != 0;
	m_unlockedMods = 1;
	m_charSelectIconHash = column->GetInt("CharSelectIconHash", 0);
	m_charSelectIconGlowHash = column->GetInt("CharSelectIconGlowHash", 0);
	m_charSelectBigIconHash = column->GetInt("CharSelectBigIconHash", 0);
	m_gridOrder = column->GetInt("GridOrder", 0);
	m_unlockText = column->GetInt("CharUnlockHash", 0);
	m_charUnlockAudioHash = column->GetInt("CharUnlockAudioHash", 0);
	m_wTCharIsland = column->GetInt("WTCharIsland", 0);
	m_wTCharIslandLocked = column->GetInt("WTCharIslandLocked", 0);
	m_imageUnlockHash = column->GetInt("ImageUnlockHash", 0);
	m_imageListHash = column->GetInt("ImageListHash", 0);
	m_pRootFEEntity = column->GetString("RootFEEntity", "");
	m_defaultMod = column->GetInt("DefaultMod", 0);
	m_challengeMod = column->GetInt("ChallengeMod", 0);
	m_superMod = column->GetInt("ConsoleMod", 0);
	m_levelUpMods[0] = column->GetInt("LevelUp1Mod", 0);
	m_levelUpMods[1] = column->GetInt("LevelUp2Mod", 0);
	m_levelUpMods[2] = column->GetInt("LevelUp3Mod", 0);
	m_levelUpMods[3] = column->GetInt("LevelUp4Mod", 0);
	m_acceleration = column->GetInt("Acceleration", 0);
	m_accelerationBonus = 0;
	m_speed = column->GetInt("Speed", 0);
	m_speedBonus = 0;
	m_boost = column->GetInt("Boost", 0);
	m_boostBonus = 0;
	m_allStar = column->GetInt("AllStar", 0);
	m_allStarBonus = 0;
	m_handling = column->GetInt("Handling", 0);
	m_handlingBonus = 0;
	m_unlocked = column->GetInt("Unlocked", 0) != 0;
	m_played = column->GetInt("Played", 0) != 0;
	m_new = column->GetInt("New", 0) != 0;
	m_progressValue = 0;
	m_timedDLCYear = column->GetInt("TimedDLCYear", 0);
	m_timedDLCMonth = column->GetInt("TimedDLCMonth", 0);
	m_timedDLCDay = column->GetInt("TimedDLCDay", 0);
	m_hotrodAir = column->GetInt("HotrodAir", 0);
	m_hotrodCar = column->GetInt("HotrodCar", 0);
	m_hotrodBoat = column->GetInt("HotrodBoat", 0);
	const int red = column->GetInt("CharacterColourR", 0);
	const int green = column->GetInt("CharacterColourG", 0);
	const int blue = column->GetInt("CharacterColourB", 0);
	m_colour.m_v[0] = static_cast<unsigned char>(red);
	m_colour.m_v[1] = static_cast<unsigned char>(green);
	m_colour.m_v[2] = static_cast<unsigned char>(blue);
	m_colour.m_v[3] = 0xFF;
	m_pSetupOverrides = 0;
	// the boat and plane icons default to the car's; "(unknown)" also means the car's
	const int carIcon = column->GetInt("MiniMapIcon_Car", 0);
	m_miniMapIconCar = carIcon;
	m_miniMapIconBoat = column->GetInt("MiniMapIcon_Boat", carIcon);
	m_miniMapIconPlane = column->GetInt("MiniMapIcon_Plane", m_miniMapIconCar);
	static const unsigned int s_unknownHash = Hash("(unknown)");
	if (static_cast<unsigned int>(m_miniMapIconBoat) == s_unknownHash)
	{
		m_miniMapIconBoat = m_miniMapIconCar;
	}
	if (static_cast<unsigned int>(m_miniMapIconPlane) == s_unknownHash)
	{
		m_miniMapIconPlane = m_miniMapIconCar;
	}
	m_finishScreenIcon = column->GetInt("FinishScreenIcon", 0);
	m_allStarEffectColourMulR = column->GetFloat("AllStarEffectColourMulR", 0.0f);
	m_allStarEffectColourMulG = column->GetFloat("AllStarEffectColourMulG", 0.0f);
	m_allStarEffectColourMulB = column->GetFloat("AllStarEffectColourMulB", 0.0f);
	m_allStarEffectColourMulA = 1.0f;
	m_allStarEffectColourAddR = column->GetFloat("AllStarEffectColourAddR", 0.0f);
	m_allStarEffectColourAddG = column->GetFloat("AllStarEffectColourAddG", 0.0f);
	m_allStarEffectColourAddB = column->GetFloat("AllStarEffectColourAddB", 0.0f);
	m_allStarEffectColourAddA = 0;
	m_weaponFxDefs[WeaponFx::FxDefinitionType_RCVehicle] = column->GetString("WeaponFxDef_RCVehicle", "");
	m_weaponFxDefs[WeaponFx::FxDefinitionType_AllStar] = column->GetString("WeaponFxDef_AllStar", "");
	m_weaponFxDefs[WeaponFx::FxDefinitionType_Warp] = column->GetString("WeaponFxDef_Warp", "");
	m_weaponFxDefs[WeaponFx::FxDefinitionType_Pursuit] = column->GetString("WeaponFxDef_Pursuit", "");
	switch (static_cast<unsigned int>(column->GetInt("AllStarBaseWeaponType", 0)))
	{
	case HASH_HomingMissile:
		m_allStarBaseWeaponType = kWPN_ROCKET_ALLSTAR;
		break;
	case HASH_Blast:
		m_allStarBaseWeaponType = kWPN_BLAST_ALLSTAR;
		break;
	case kAllStarWeapon_66B96BA3:
	case HASH_Mine:
		m_allStarBaseWeaponType = kWPN_MINE_ALLSTAR;
		break;
	default:
		m_allStarBaseWeaponType = -1;
		break;
	}
	m_pAllStar = 0;
	m_allStarCameraHash = column->GetInt("AllStarCameraHash", 0);
	m_allStarCameraAnimHash = column->GetInt("AllStarCameraAnimHash", 0);
	m_allStarAttackAnimHash = column->GetInt("AllStarAttackAnimHash", 0);
	m_pAudienceChant = column->GetString("AudienceChant", "");
	// the saved copies of the values the progress code changes
	m_savedUnlockedMods = static_cast<int>(m_unlockedMods);
	m_savedUnlocked = m_unlocked;
	m_savedPlayed = m_played;
	m_savedNew = m_new;
	m_savedProgressValue = m_progressValue;
}

// The grid cell of node n: five codes (up, down, left, right links and the button) such as "B-3":
// an optional 'B' first (bit 0), then a signed number (bits 1..7); 999 when the cell is empty.
void WTChapterInfo::PopulateGrid(Column* column, unsigned int node)
{
	if (column == 0)
	{
		return;
	}
	const char* names[5];
	names[0] = "UpLink";
	names[1] = "DownLink";
	names[2] = "LeftLink";
	names[3] = "RightLink";
	names[4] = "Button";
	char text[30];
	unsigned int* code = m_nodes[node].m_gridCodes;
	for (unsigned int i = 0; i < 5; ++i)
	{
		sprintf_s(text, 0x1E, "%s", names[i]);
		*code = 999;
		const char* const cell = column->GetString(text, "");
		if (cell != 0)
		{
			unsigned int button = 0;
			if (*cell == 'B')
			{
				button = 1;
			}
			const char* digit = cell + 1;
			bool negative = false;
			if (*digit == '-')
			{
				negative = true;
				++digit;
			}
			else if (*digit == '+')
			{
				++digit;
			}
			unsigned int value = 0;
			while (*digit != 0 && static_cast<unsigned char>(*digit - '0') <= 0x9)
			{
				value = *digit - '0' + value * 10;
				++digit;
			}
			if (negative)
			{
				value = 0u - value;
			}
			*code = (value & 0x7F) * 2 | button;
		}
		++code;
	}
}

void AudioEngCfgInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	SlStringT<char> name(column->m_name);
	m_nameHash = name.GetHash();
	const unsigned int numGears = static_cast<unsigned int>(column->GetInt("NumGears", 0));
	m_config.m_numGears = numGears;
	if (numGears != 0)
	{
		char text[28];
		::iSEngAuSimConfig::Gear* gear = m_config.m_gears;
		unsigned int i = 1;
		bool more;
		do
		{
			sprintf(text, "Gear%i_SpeedMin", i);
			gear->m_speedMin = column->GetFloat(text, 0.0f);
			sprintf(text, "Gear%i_SpeedMax", i);
			gear->m_speedMax = column->GetFloat(text, 0.0f);
			sprintf(text, "Gear%i_Offset", i);
			gear->m_offset = column->GetFloat(text, 0.0f);
			sprintf(text, "Gear%i_Slope", i);
			gear->m_slope = column->GetFloat(text, 0.0f);
			++gear;
			more = i < m_config.m_numGears;
			++i;
		} while (more);
	}
	m_config.m_rPMMin = column->GetFloat("RPMMin", 0.0f);
	m_config.m_rPMMax = column->GetFloat("RPMMax", 0.0f);
	m_config.m_gameAccelRate = column->GetFloat("GameAccelRate", 0.0f);
	m_config.m_gameSpeedScale = column->GetFloat("GameSpeedScale", 0.0f);
	m_config.m_rPMLerpUp = column->GetFloat("RPMLerpUp", 0.0f);
	m_config.m_rPMLerpDown = column->GetFloat("RPMLerpDown", 0.0f);
	m_config.m_throttleLerpUp = column->GetFloat("ThrottleLerpUp", 0.0f);
	m_config.m_throttleLerpDown = column->GetFloat("ThrottleLerpDown", 0.0f);
	m_config.m_blatDelayTime = static_cast<unsigned int>(column->GetFloat("BlatDelayTime", 0.0f));
	m_config.m_gearUpChangeTime = static_cast<unsigned int>(column->GetFloat("GearUpChangeTime", 0.0f));
	m_config.m_gearUpPauseTime = static_cast<unsigned int>(column->GetFloat("GearUpPauseTime", 0.0f));
	m_config.m_gearDownChangeTime = static_cast<unsigned int>(column->GetFloat("GearDownChangeTime", 0.0f));
	m_config.m_gearDownPauseTime = static_cast<unsigned int>(column->GetFloat("GearDownPauseTime", 0.0f));
	m_config.m_gearSyncTime = static_cast<unsigned int>(column->GetFloat("GearSyncTime", 0.0f));
	m_config.m_gearUpRPMOverthrow = column->GetFloat("GearUpRPMOverthrow", 0.0f);
	m_config.m_gearDownInitialRPMDrop = column->GetFloat("GearDownInitialRPMDrop", 0.0f);
	m_config.m_gearDownRPMOverthrow = column->GetFloat("GearDownRPMOverthrow", 0.0f);
	m_config.m_superChargerMaxRPM = column->GetFloat("SuperChargerMaxRPM", 0.0f);
	m_config.m_turboChargerMaxRPM = column->GetFloat("TurboChargerMaxRPM", 0.0f);
	m_config.m_turboChargerLerpUpPerMs = column->GetFloat("TurboChargerLerpUpPerMs", 0.0f);
	m_config.m_turboChargerLerpDownPerMs = column->GetFloat("TurboChargerLerpDownPerMs", 0.0f);
	m_config.m_blatDecayPerMs = column->GetFloat("BlatDecayPerMs", 0.0f);
	m_config.m_blatLerpDown = column->GetFloat("BlatLerpDown", 0.0f);
	m_config.m_blatLerpUp = column->GetFloat("BlatLerpUp", 0.0f);
	m_config.m_blatMaxPercent = column->GetFloat("BlatMaxPercent", 0.0f);
}
// SetupGameSpreadSheets: the raw data of each loaded file and the workbook made from it
void GameDatabase::SetupGameSpreadSheets()
{
	ResourceData* resource = m_GameDatabaseResources.GetResource(SlStringT<char>("GameData\\Racers.zat"));
	if (resource != 0)
	{
		m_pRacerDatFile = resource->m_data;
		Decrypt(static_cast<unsigned char*>(resource->m_data), resource->m_size);
	}
	m_pRacerModsDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\RacerMods.dat"));
	m_pPositionXPDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\PositionXP.dat"));
	m_pGameCompleteDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\GameComplete.dat"));

	// the world tour chapters and grand prix that exist, numbered from 1
	unsigned int numChapters = 0;
	unsigned int numGPs = 0;
	for (unsigned int i = 1; i < kMaxNumberedFiles; ++i)
	{
		char name[50];
		sprintf_s(name, 0x32, "GameData\\WTChapter%d.dat", i);
		if (ResourceManager::FileExists(SlStringT<char>(name)))
		{
			m_pWTChapterDatFile[numChapters++] = m_GameDatabaseResources.GetResourceData(SlStringT<char>(name));
		}
		sprintf_s(name, 0x32, "GameData\\GP_%d.dat", i);
		if (ResourceManager::FileExists(SlStringT<char>(name)))
		{
			m_pGPDatFile[numGPs++] = m_GameDatabaseResources.GetResourceData(SlStringT<char>(name));
		}
	}
	m_uNumWTChapters = numChapters;
	m_uNumGPS = numGPs;

	m_pWTEventsDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\WTEvents.dat"));
	m_pPPEventsDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\PPEvents.dat"));
	m_pOPEventsDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\OPEvents.dat"));
	m_pFruitMachineAwardsDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\FruitMachineAwards.dat"));
	m_VersusGameModeSetupFile = m_VersusGameModeResources.GetResourceData(SlStringT<char>("GameData\\Versus_Tuning.dat"));
	m_pStickersDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\Stickers.dat"));
	m_pTutorialDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\Tutorial.dat"));
	m_pAudioDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\AudioDat.dat"));
	m_pAnnouncerDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\AnnouncerDataBase.dat"));
	m_pTrackDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\Tracks.dat"));
	m_pModesDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\GameModes.dat"));
	m_pGoldenAxeDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\GoldenAxe_Tuning.dat"));
	m_pAnimParamsDataFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\AnimationDatabase.dat"));
	m_pAIProfileDatFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\AIProfiles.dat"));
	resource = m_GameDatabaseResources.GetResource(SlStringT<char>("GameData\\WeaponPodAllocation.zat"));
	if (resource != 0)
	{
		m_pPodAllocFile = resource->m_data;
		Decrypt(static_cast<unsigned char*>(resource->m_data), resource->m_size);
	}
	m_pFrontendDataFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\FrontEnd.zml"));
	m_pWeaponXMLFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\WeaponManager.zml"));
	m_pWeaponEffectXMLFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\WeaponEffects.zml"));
	m_pEffectXmlFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\VisualEffects.zml"));
	m_pScoringSystemFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\scoringSystem.zml"));
	m_boostSetupFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\boostSetup.zml"));
	m_GameModesSetupFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\RaceGameModes.zml"));
	m_HUDSetupFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\HUDSetup.zml"));
	m_WeaponPodSetupFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\WeaponPod.zml"));
	m_WeaponPodManagerSetupFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\WeaponPodManager.zml"));
	m_RacerSlowdownSetupFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\RacerSlowdown.zml"));
	m_VehicleScalingSetupFile = m_GameDatabaseResources.GetResourceData(SlStringT<char>("GameData\\VehicleScaling.zml"));

	m_RacerExcelData.Load(m_pRacerDatFile);
	m_RacerModsExcelData.Load(m_pRacerModsDatFile);
	m_PositionXPExcelData.Load(m_pPositionXPDatFile);
	m_GameCompleteExcelData.Load(m_pGameCompleteDatFile);
	for (unsigned int i = 0; i < m_uNumWTChapters; ++i)
	{
		m_WTChapterExcelData[i].Load(m_pWTChapterDatFile[i]);
	}
	for (unsigned int i = 0; i < m_uNumGPS; ++i)
	{
		m_GPExcelData[i].Load(m_pGPDatFile[i]);
	}
	m_VersusExcelData.Load(m_VersusGameModeSetupFile);
	m_WTEventsExcelData.Load(m_pWTEventsDatFile);
	m_PPEventsExcelData.Load(m_pPPEventsDatFile);
	m_OPEventsExcelData.Load(m_pOPEventsDatFile);
	m_FruitMachineAwardsExcelData.Load(m_pFruitMachineAwardsDatFile);
	m_StickersExcelData.Load(m_pStickersDatFile);
	GameManager::ms_pSE_RTTI_SINGLETON->StatsInit();
	m_TutorialExcelData.Load(m_pTutorialDatFile);
	GameManager::ms_pSE_RTTI_SINGLETON->TutorialInit();
	m_AudioDatExcelData.Load(m_pAudioDatFile);
	m_AnnouncerExcelData.Load(m_pAnnouncerDatFile);
	m_TrackExcelData.Load(m_pTrackDatFile);
	m_ModesExcelData.Load(m_pModesDatFile);
	m_GoldenAxeExcelData.Load(m_pGoldenAxeDatFile);
	m_AnimParamsExcelData.Load(m_pAnimParamsDataFile);
	m_AIProfileExcelData.Load(m_pAIProfileDatFile);
	m_PodAllocationExcelData.Load(m_pPodAllocFile);
	AIProfileManager::Init();
	m_weaponFxDatabase->SetupSpreadsheets(m_GameDatabaseResources);
}
// The character animation data is made, and its spreadsheet queued if the file is there.
void GameDatabase::LoadAnimationSpreadsheets()
{
	m_pCharacterAnimationData = new CharacterAnimationData;
	const SlStringT<char> root(ResourceManager::m_szDataDirectory);
	char path[512];
	sprintf(path, "%sGameData\\CharacterAnims.dat", root.AsChar());
	SlFileDevice device = SlFileDevice_Disk;
	const bool found = SlFile::DoesFileExist(SlStringT<char>(path), device) != 0;
	if (found)
	{
		m_AnimationDatabaseResources.AddResource(SlStringT<char>("GameData\\CharacterAnims.dat"));
	}
	m_AnimationDatabaseResources.StartLoadResources();
}

// no checks for missing sheets
void GameDatabase::SetupWorldTourChapterData()
{
	char text[50];
	Worksheet* sheet = m_WTEventsExcelData.GetWorksheet("WTEvents");
	m_uNumWTEvents = sheet->m_columnCount;
	m_pWTEventsInfo = new WTEventInfo[m_uNumWTEvents];
	for (unsigned int i = 0; i < m_uNumWTEvents; ++i)
	{
		m_pWTEventsInfo[i].Populate(sheet->GetColumnByIndex(i));
	}
	for (unsigned int chapter = 0; chapter < m_uNumWTChapters; ++chapter)
	{
		sprintf_s(text, 0x32, "Chapter%dInfo", chapter + 1);
		Worksheet* const info = m_WTChapterExcelData[chapter].GetWorksheet(text);
		WTChapterInfo* const record = new WTChapterInfo;
		if (record != 0)
		{
			memset(record, 0, sizeof(WTChapterInfo));
		}
		m_pWTChapterInfo[chapter] = record;
		m_pWTChapterInfo[chapter]->Populate(info->GetColumnByIndex(0));
	}
	for (unsigned int chapter = 0; chapter < m_uNumWTChapters; ++chapter)
	{
		sprintf_s(text, 0x32, "Chapter%d", chapter + 1);
		sheet = m_WTChapterExcelData[chapter].GetWorksheet(text);
		const unsigned int count = sheet->m_columnCount;
		for (unsigned int node = 0; node < count; ++node)
		{
			m_pWTChapterInfo[chapter]->PopulateNode(sheet->GetColumnByIndex(node), static_cast<int>(m_uNumWTEvents), m_pWTEventsInfo);
		}
	}
	for (unsigned int chapter = 0; chapter < m_uNumWTChapters; ++chapter)
	{
		sprintf_s(text, 0x32, "Chapter%dGrid", chapter + 1);
		sheet = m_WTChapterExcelData[chapter].GetWorksheet(text);
		const unsigned int count = sheet->m_columnCount;
		for (unsigned int node = 0; node < count; ++node)
		{
			m_pWTChapterInfo[chapter]->PopulateGrid(sheet->GetColumnByIndex(node), node);
		}
	}
	for (unsigned int chapter = 0; chapter < m_uNumWTChapters; ++chapter)
	{
		sprintf_s(text, 0x32, "Chapter%d", chapter + 1);
		sheet = m_WTChapterExcelData[chapter].GetWorksheet(text);
		const unsigned int count = sheet->m_columnCount;
		for (unsigned int node = 0; node < count; ++node)
		{
			m_pWTChapterInfo[chapter]->PopulateLinks(sheet->GetColumnByIndex(node), node);
		}
	}
}

// four chase cameras (car, boat, aircraft, weapon) of 0x410 bytes: the SlCameraChaseParams and the game's
// GameCameraChaseDef; the trackside camera; the arena camera setups for car, boat and plane and the
// all-star zoom.
RacerCameraSetups::RacerCameraSetups()
{
	m_allStarZoom.m_fovDegs = 90.0f;
	m_allStarZoom.m_distanceOffsetDelta = -1.5f;
	m_allStarZoom.m_velocityBlendDelta = 0.0f;
}

RacerVehicleSetups::RacerVehicleSetups()
{
}

// SetupXMLData parses a loaded XML setup: when the file has a root, the root's child of the given
// name is handed to the parser (with 1); otherwise, or without that child, a "Failed to load \"%s\"
// setup" message is made (and dropped: the PC build prints nothing). The last callback is unused.
void GameDatabase::SetupXMLData(void* data, unsigned int size, const char* name, void (*parse)(SlXMLAttribute*, unsigned int), void (*)(void*))
{
	SlXMLFileLoader loader(static_cast<const unsigned char*>(data), size);
	if (loader.m_roots.m_count != 0)
	{
		SlXMLAttribute* child;
		{
			const SlStringT<char> childName(name);
			child = loader.m_roots[0]->FindChild(childName);
		}
		if (child != 0)
		{
			parse(child, 1);
			return;
		}
	}
	SlStringT<char> message;
	message.Sprintf("Failed to load \"%s\" setup", name);
}

RacerInfo* GameDatabase::FindRacerByDirectoryName(const char* directory)
{
	if (directory == 0)
	{
		return 0;
	}
	for (unsigned int i = 0; i < m_uNumRacers; ++i)
	{
		SlStringT<char> path("Characters\\");
		path += m_pRacerInfo[i].m_pName;
		if (_stricmp(path.AsChar(), directory) == 0)
		{
			return &GameDatabase::m_pRacerInfo[i];
		}
	}
	return 0;
}

void GameDatabase::SetupRacerData()
{
	m_pCameraSetups = new (0x10) RacerCameraSetups;
	m_pVehicleSetups = new (0x10) RacerVehicleSetups;

	Worksheet* const sheet = m_RacerExcelData.GetWorksheet("Racers");
	m_uNumRacers = sheet->m_columnCount;
	m_pRacerInfo = new RacerInfo[m_uNumRacers];
	for (unsigned int i = 0; i < m_uNumRacers; ++i)
	{
		m_pRacerInfo[i].Populate(sheet->GetColumnByIndex(i));
		m_pRacerInfo[i].m_pSetupOverrides = new (0x10) RacerSetupOverrides;
		m_pRacerInfo[i].m_pSetupOverrides->m_pVehicleSetups = m_pVehicleSetups;
		m_pRacerInfo[i].m_pSetupOverrides->m_pCameraSetups = m_pCameraSetups;
		if (m_pCharacterAnimationData != 0)
		{
			AnimationManager::CreateCharacterAnimations(&m_pRacerInfo[i], &GameDatabase::m_pCharacterAnimationData->m_sheet);
		}
	}

	m_pRacerParams = new RacerParams;
	ResourceData* resource = m_GameDatabaseResources.GetResource(SlStringT<char>(g_GameDatabase_racerParamsFile));
	if (resource != 0)
	{
		Decrypt(static_cast<unsigned char*>(resource->m_data), resource->m_size);
		const unsigned char* const data = static_cast<const unsigned char*>(resource->m_data);
		if (data != 0)
		{
			SlXMLFileLoader loader;
			loader.LoadFile(data, resource->m_size);
			m_pRacerParams->Serialise(loader.FindAttribute("RacerParams", 1), 1);
		}
	}

	// cars, boats, planes, HoverPlane and cameras
	SlXMLFileLoader loaders[5];
	for (unsigned int i = 0; i < 5; ++i)
	{
		resource = m_GameDatabaseResources.GetResource(SlStringT<char>(g_GameDatabase_racerXmlFiles[i]));
		if (resource != 0)
		{
			Decrypt(static_cast<unsigned char*>(resource->m_data), resource->m_size);
			loaders[i].LoadFile(static_cast<const unsigned char*>(resource->m_data), resource->m_size);
		}
	}
	for (unsigned int i = 0; i < 5; ++i)
	{
		m_GameDatabaseResources.UnloadResource(g_GameDatabase_racerXmlFiles[i]);
	}

	m_pVehicleSetups->m_carSetup.SerialiseSetup(loaders[0].FindAttribute("default", 1), 1);
	SlXMLAttribute* characters = loaders[0].FindAttribute("characters", 1);
	for (unsigned int i = 0; i < m_uNumRacers && characters != 0; ++i)
	{
		SlXMLAttribute* const racer = characters->FindChildRecurse(SlStringT<char>(GameDatabase::m_pRacerInfo[i].m_pName));
		m_pRacerInfo[i].m_pSetupOverrides->m_car.Serialise(racer, 1);
	}
	m_pVehicleSetups->m_carRacingCurves.Serialise(loaders[0].FindAttribute("racing", 1), 1);
	m_pVehicleSetups->m_carArenaCurves.Serialise(loaders[0].FindAttribute("arenas", 1), 1);

	m_pVehicleSetups->m_boatSetup.SerialiseSetup(loaders[1].FindAttribute("default", 1), 1);
	characters = loaders[1].FindAttribute("characters", 1);
	for (unsigned int i = 0; i < m_uNumRacers && characters != 0; ++i)
	{
		SlXMLAttribute* const racer = characters->FindChildRecurse(SlStringT<char>(GameDatabase::m_pRacerInfo[i].m_pName));
		m_pRacerInfo[i].m_pSetupOverrides->m_boat.Serialise(racer, 1);
	}
	m_pVehicleSetups->m_boatRacingCurves.Serialise(loaders[1].FindAttribute("racing", 1), 1);
	m_pVehicleSetups->m_boatArenaCurves.Serialise(loaders[1].FindAttribute("arenas", 1), 1);

	m_pVehicleSetups->m_planeSetup.SerialiseSetup(loaders[2].FindAttribute("default", 1), 1);
	characters = loaders[2].FindAttribute("characters", 1);
	for (unsigned int i = 0; i < m_uNumRacers && characters != 0; ++i)
	{
		SlXMLAttribute* const racer = characters->FindChildRecurse(SlStringT<char>(GameDatabase::m_pRacerInfo[i].m_pName));
		m_pRacerInfo[i].m_pSetupOverrides->m_plane.Serialise(racer, 1);
	}
	m_pVehicleSetups->m_planeRacingCurves.Serialise(loaders[2].FindAttribute("racing", 1), 1);
	m_pVehicleSetups->m_planeArenaCurves.Serialise(loaders[2].FindAttribute("arenas", 1), 1);

	SlXMLAttribute* const hoverDefaults = loaders[3].FindAttribute("default", 1);
	m_pVehicleSetups->m_planeMultipliers.m_hoverPlane.Serialise(SlXML::AccessAttribute(hoverDefaults, "HoverPlane", 1, 0), 1, 0);
	m_pVehicleSetups->m_planeMultipliers.m_normalPlane.Serialise(SlXML::AccessAttribute(hoverDefaults, "NormalPlane", 1, 0), 1, 1);
	characters = loaders[3].FindAttribute("characters", 1);
	for (unsigned int i = 0; i < m_uNumRacers && characters != 0; ++i)
	{
		SlXMLAttribute* const racer = characters->FindChildRecurse(SlStringT<char>(GameDatabase::m_pRacerInfo[i].m_pName));
		m_pRacerInfo[i].m_pSetupOverrides->m_allStarPlane.Serialise(racer, 1);
	}

	RacerCameraSetups* const cameras = m_pCameraSetups;
	SlXMLAttribute* const cameraDefaults = loaders[4].FindAttribute("default", 1);
	if (cameraDefaults != 0)
	{
		SlXMLAttribute* attribute = cameraDefaults->FindChildRecurse(SlStringT<char>("Camera_Chase"));
		cameras->m_carChase.m_bUseRubberNeckDef = 0;
		cameras->m_carChase.m_bUseTargetSlideDef = 0;
		cameras->m_carChase.Serialise(attribute, 1);
		cameras->m_carChaseDef.Serialise(attribute, 1);
		attribute = cameraDefaults->FindChildRecurse(SlStringT<char>("Camera_Boat"));
		cameras->m_boatChase.m_bUseRubberNeckDef = 0;
		cameras->m_boatChase.m_bUseTargetSlideDef = 0;
		cameras->m_boatChase.Serialise(attribute, 1);
		cameras->m_boatChaseDef.Serialise(attribute, 1);
		attribute = cameraDefaults->FindChildRecurse(SlStringT<char>("Camera_Aircraft_Chase"));
		cameras->m_planeChase.m_bUseRubberNeckDef = 0;
		cameras->m_planeChase.m_bUseTargetSlideDef = 0;
		cameras->m_planeChase.Serialise(attribute, 1);
		cameras->m_planeChaseDef.Serialise(attribute, 1);
		attribute = cameraDefaults->FindChildRecurse(SlStringT<char>("Camera_Weapon_Chase"));
		cameras->m_weaponChase.m_bUseRubberNeckDef = 0;
		cameras->m_weaponChase.m_bUseTargetSlideDef = 0;
		cameras->m_weaponChase.Serialise(attribute, 1);
		cameras->m_weaponChaseDef.Serialise(attribute, 1);
		cameras->m_trackside.Serialise(cameraDefaults->FindChild(SlStringT<char>("Trackside")), 1);
		GameState_ShowCountdown::Serialise(cameraDefaults->FindChildRecurse(SlStringT<char>("Camera_Countdown")), 1);
	}
	characters = loaders[4].FindAttribute("characters", 1);
	for (unsigned int i = 0; i < m_uNumRacers && characters != 0; ++i)
	{
		SlXMLAttribute* const racer = characters->FindChildRecurse(SlStringT<char>(GameDatabase::m_pRacerInfo[i].m_pName));
		if (racer != 0)
		{
			SlXMLAttribute* const plane = racer->FindChild(SlStringT<char>("plane"));
			SlXMLAttribute* const car = racer->FindChild(SlStringT<char>("car"));
			SlXMLAttribute* const boat = racer->FindChild(SlStringT<char>("boat"));
			SlXMLAttribute* const allStar = racer->FindChild(SlStringT<char>("allStar"));
			GameDatabase::m_pRacerInfo[i].m_pSetupOverrides->m_planeCameraDelta.Serialise(plane, 1);
			GameDatabase::m_pRacerInfo[i].m_pSetupOverrides->m_carCameraDelta.Serialise(car, 1);
			GameDatabase::m_pRacerInfo[i].m_pSetupOverrides->m_boatCameraDelta.Serialise(boat, 1);
			GameDatabase::m_pRacerInfo[i].m_pSetupOverrides->m_allStarCameraDelta.Serialise(allStar, 1);
		}
	}
	SlXMLAttribute* const arenas = loaders[4].FindAttribute("arenas", 1);
	if (arenas != 0)
	{
		SlXMLAttribute* const plane = arenas->FindChild(SlStringT<char>("plane"));
		SlXMLAttribute* const car = arenas->FindChild(SlStringT<char>("car"));
		SlXMLAttribute* const boat = arenas->FindChild(SlStringT<char>("boat"));
		cameras->m_planeArena.Serialise(plane, 1);
		cameras->m_carArena.Serialise(car, 1);
		cameras->m_boatArena.Serialise(boat, 1);
	}
	SlXMLAttribute* const allStar = loaders[4].FindAttribute("allstar", 1);
	if (allStar != 0)
	{
		cameras->m_allStarZoom.Serialise(allStar, 1);
	}
}

void CharacterReactionAnims::Populate(Column* column)
{
	const int kMaxAnimsPerReaction = 10;
	memset(m_animHashes, 0, sizeof(m_animHashes));
	if (column == 0)
	{
		return;
	}
	const char* const reactionNames[27] =
	{
		"kReact_FailedStunt",
		"kReact_SuccessfulStunt_Lvl_2",
		"kReact_SuccessfulStunt_Lvl_3",
		"kReact_HitByWeapon",
		"kReact_Respot",
		"kReact_CleanLap",
		"kReact_NewLapAndLast",
		"kReact_Finished1st",
		"kReact_FinishLast",
		"kReact_Finish2ndOr3rd",
		"kReact_FinishLower",
		"kReact_Jump_Lvl_3",
		"kReact_Collision",
		"kReact_TechnicalBlock",
		"kReact_WeaponCaught",
		"kReact_TechnicalEvade",
		"kReact_Gain1stPlace",
		"kReact_AggressiveRevenge",
		"kReact_Aggressive5InaRow",
		"kReact_WeaponHitAnotherPlayer",
		"kReact_WeaponHitMe",
		"kReact_OwnWeaponHitMe",
		"kReact_GenericScoringMove",
		"kReact_GetReadyCheer",
		0,
		0,
		0,
	};
	m_nameHash = column->m_nameHash;
	const unsigned int unknownHash = Hash("(unknown)");
	for (int reaction = 0; reaction < 27; ++reaction)
	{
		if (reactionNames[reaction] == 0)
		{
			continue;
		}
		const SlStringT<char> value(column->GetString(reactionNames[reaction], "(unknown)"));
		if (Hash(value.AsChar()) == unknownHash)
		{
			continue;
		}
		std::vector<SlStringT<char> > tokens;
		{
			const SlStringT<char> delimiters(",");
			value.Tokenize(tokens, delimiters, 1);
		}
		for (int i = 0; i < static_cast<int>(tokens.end() - tokens.begin()) && i < kMaxAnimsPerReaction; ++i)
		{
			m_animHashes[reaction][i] = Hash(tokens[i].AsChar());
		}
	}
}

void AnnouncerShout::Populate(Column* column)
{
	m_shout = column->m_nameHash;
	m_arguments = column->GetString("Arguments", "(none)");
	const SlStringT<char> arguments(m_arguments);
	std::vector<SlStringT<char> > tokens;
	{
		const SlStringT<char> delimiters("\\");
		arguments.Tokenize(tokens, delimiters, 1);
	}
	for (int i = 0; i < tokens.end() - tokens.begin() && i < 4; ++i)
	{
		m_ids[i] = SlAudio_Wwise::GetIDFromString(tokens[i].AsChar());
		++m_idCount;
	}
}

void GameDatabase::SetupAudioEngCfgData()
{
	Worksheet* const sheet = m_AudioDatExcelData.GetWorksheet("EngConfig");
	if (sheet == 0)
	{
		return;
	}
	const unsigned int count = sheet->m_columnCount;
	AudioEngCfgInfo* const records = new AudioEngCfgInfo[count];
	if (records == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		records[i].Populate(sheet->GetColumnByIndex(i));
		m_AudioEngCfgData.push_back(records[i]);
	}
	delete[] records;
}

RacerHoverSetup::ControlSchemeSetup::ControlSchemeSetup()
{
	m_tiltSteerRange = 35.0f;
	m_flickWindowFrames = 4;
	m_tiltSteerDeadZone = 2.0f;
	m_tiltPitchRange = 40.0f;
	m_tiltPitchDeadZone = 4.0f;
	m_planeTiltRudderPower = 1.2f;
	m_planeTiltElevatorPower = 1.4f;
	m_boatTiltControlPower = 1.3f;
	m_carTiltControlPower = 1.2f;
	m_sideFlickThreshold = 0.85f;
	m_verticalFlickThreshold = 1.1f;
	m_flickCrossFraction = 0.5f;
	m_flickRearmFraction = 0.15f;
	m_steerWindowMax = 5.0f;
	m_steerRecordTime = 1.0f;
	m_tiltCameraRoll = -0.1f;
	m_tiltCameraRollMaxSpeed = 270.0f;
	m_tiltCameraRollStiffness = 15.0f;
	m_tiltCameraRollDamping = 1.0f;
	m_steerAssist = 0.0f;
	m_pilotAidAssist = 0.0f;
}

void GameDatabase::SetupVehicleAudioData()
{
	Worksheet* const sheet = m_AudioDatExcelData.GetWorksheet("VehicleAudio");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		VehicleAudioInfo* const records = new VehicleAudioInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			records[i].Populate(sheet->GetColumnByIndex(i));
			m_VehicleAudioData.push_back(records[i]);
		}
		delete[] records;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupVehicleAudioData Failed : Missing Worksheet \"VehicleAudio\"");
	}
}

void GameDatabase::SetupWeaponAudioData()
{
	Worksheet* const sheet = m_AudioDatExcelData.GetWorksheet("WeaponAudio");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		WeaponAudioInfo* const records = new WeaponAudioInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			records[i].Populate(sheet->GetColumnByIndex(i));
			m_WeaponAudioData.push_back(records[i]);
		}
		delete[] records;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupWeaponAudioData Failed : Missing Worksheet \"WeaponAudio\"");
	}
}

void GameDatabase::SetUpAllStarWeaponAudio()
{
	Worksheet* const sheet = m_AudioDatExcelData.GetWorksheet("AllStarWeaponAudio");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		AllStarWeaponAudioInfo* const records = new AllStarWeaponAudioInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			records[i].Populate(sheet->GetColumnByIndex(i));
			m_AllStarWeaponAudio.push_back(records[i]);
		}
		delete[] records;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetUpAllStarWeaponAudio Failed : Missing Worksheet \"AllStarWeaponAudio\"");
	}
}

void GameDatabase::SetupRumbleData()
{
	Worksheet* const sheet = m_AudioDatExcelData.GetWorksheet("Rumble");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		RumbleInfo* const records = new RumbleInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			records[i].Populate(sheet->GetColumnByIndex(i));
			m_RumbleData.push_back(records[i]);
		}
		delete[] records;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupRumbleData Failed : Missing Worksheet \"Rumble\"");
	}
}

void GameDatabase::SetupCharacterVoData()
{
	Worksheet* const sheet = m_AudioDatExcelData.GetWorksheet("RacerVO");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		CharacterVOInfo* const records = new CharacterVOInfo[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			records[i].Populate(sheet->GetColumnByIndex(i));
			m_CharacterVOData.push_back(records[i]);
		}
		delete[] records;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupCharacterVoData Failed : Missing Worksheet \"RacerVO\"");
	}
}

// from the racers workbook; the failure text names "RacerVO"
void GameDatabase::SetUpCharacterReactionAnims()
{
	Worksheet* const sheet = m_RacerExcelData.GetWorksheet("ReactionAnims");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		CharacterReactionAnims* const records = new CharacterReactionAnims[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			records[i].Populate(sheet->GetColumnByIndex(i));
			m_CharacterReactAnims.push_back(records[i]);
		}
		delete[] records;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "Setup CharacterReact Failed : Missing Worksheet \"RacerVO\"");
	}
}

void GameDatabase::SetupRacerGroups()
{
	Worksheet* const sheet = m_RacerExcelData.GetWorksheet("Groups");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		DatabaseGroup* const groups = new DatabaseGroup[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			groups[i].Populate(sheet->GetColumnByIndex(i), "Racer");
			m_GroupData.push_back(groups[i]);
		}
		delete[] groups;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupRacerGroups Failed : Missing Worksheet \"Groups\"");
	}
}

void GameDatabase::SetupTrackGroups()
{
	Worksheet* const sheet = m_TrackExcelData.GetWorksheet("Groups");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		DatabaseGroup* const groups = new DatabaseGroup[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			groups[i].Populate(sheet->GetColumnByIndex(i), "Track");
			m_GroupData.push_back(groups[i]);
		}
		delete[] groups;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupTrackGroups Failed : Missing Worksheet \"Groups\"");
	}
}

void TrackInfo::PopulateMusicValues(Column* column)
{
	m_musicKind = column->GetInt("MusicType", kMusicType_DriveMode);
	m_numLapStates = 0;
	for (int i = 0; i < 10; ++i)
	{
		m_lapStates[i] = 0;
	}
	SlStringT<char> changes(column->GetString("WarpMusicChanges", ""));
	if (changes == "none")
	{
		return;
	}
	std::vector<SlStringT<char> > tokens;
	{
		const SlStringT<char> delimiters(",");
		changes.Tokenize(tokens, delimiters, 1);
	}
	m_numLapStates = static_cast<int>(tokens.end() - tokens.begin());
	for (int i = 0; i < m_numLapStates && i < 10; ++i)
	{
		if (tokens[i] == "c")
		{
			m_lapStates[i] = AudioState_Car;
		}
		else if (tokens[i] == "b")
		{
			m_lapStates[i] = AudioState_Boat;
		}
		else if (tokens[i] == "p")
		{
			m_lapStates[i] = AudioState_Plane;
		}
	}
}

void GameDatabase::SetUpAnnouncerDatabase()
{
	Worksheet* const sheet = m_AnnouncerExcelData.GetWorksheet("AnnouncerVO");
	if (sheet != 0)
	{
		const unsigned int count = sheet->m_columnCount;
		AnnouncerShout* const shouts = new AnnouncerShout[count];
		for (unsigned int i = 0; i < count; ++i)
		{
			shouts[i].Populate(sheet->GetColumnByIndex(i));
			m_AnnouncerDatabase.push_back(shouts[i]);
		}
		delete[] shouts;
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetUpAnnouncerDatabase Failed : Missing Worksheet \"AnnouncerVO\"");
	}
}

void TrackInfo::Populate(Column* column)
{
	if (column == 0)
	{
		return;
	}
	m_nameHash = column->m_nameHash;
	m_pDisplayName = column->GetString("DisplayName", "");
	m_networkId = column->GetInt("NetworkId", 0);
	m_pTrackEntity = column->GetString("TrackEntity", "");
	m_pTrackDirectory = column->GetString("TrackDirectory", "");
	m_pSoundBank = column->GetString("SoundBank", "");
	m_pMusic = column->GetString("MusicPlay", "");
	m_pMusicStop = column->GetString("MusicStop", "");
	m_pAmbienceEvent = column->GetString("PlayAmbience", "");
	m_pAmbience = column->GetString("StopAmbience", "");
	m_pLiquid = column->GetString("LiquidBank", "");
	m_pStartVehicle = column->GetString("StartVehicle", "");
	m_pTimeAttackStartVehicle = column->GetString("TimeAttackStartVehicle", "");
	m_defaultTrack = column->GetInt("DefaultTrack", 0);
	m_preOrderTrack = column->GetInt("PreOrderTrack", 0);
	m_e3DemoTrack = column->GetInt("E3DemoTrack", 0);
	m_dlcPack = column->GetInt("DLCPack", 0);
	m_arena = column->GetInt("IsArena", 0);
	m_availableInFrontEnd = column->GetInt("AvailableInFrontEnd", 0) != 0;
	m_unlocked = column->GetInt("Unlocked", 0) != 0;
	m_played = column->GetInt("Played", 0) != 0;
	m_new = column->GetInt("New", 0) != 0;
	m_mirrorUnlocked = column->GetInt("MirrorUnlocked", 0) != 0;
	m_mirrorPlayed = column->GetInt("MirrorPlayed", 0) != 0;
	m_mirrorNew = column->GetInt("MirrorNew", 0) != 0;
	m_pSumoToolRefString = column->GetString("SumoToolRefString", "");
	m_pWT2DIslandString = column->GetString("WT2DIslandString", "");
	m_announcerNameHash = column->GetInt("AnnouncerNameHash", 0);
	m_announcerNameMirrorHash = column->GetInt("AnnouncerNameMirrorHash", 0);
	m_additionalCameraRoll = column->GetFloat("AdditionalCameraRoll", 0.0f);
	m_invertHorizon = column->GetInt("InvertHorizon", 0);
	m_autoStartGridOffset = column->GetFloat("AutoStartGridOffset", 0.0f);
	m_outOfBoundsOffset = column->GetFloat("OutOfBoundsOffset", 20.0f);
	m_pTrackIntroIP = column->GetString("TrackIntroIP", "");
	m_trackIntroLogo = column->GetInt("TrackIntroLogo", 0);
	m_trackImageHash = column->GetInt("TrackImageHash", 0);
	m_dLCTrackImageMirrorHash = column->GetInt("DLCTrackImageMirrorHash", 0);
	m_trackLobbyImageHash = column->GetInt("TrackLobbyImageHash", 0);
	m_wTEventSelectLogoHash = column->GetInt("WTEventSelectLogoHash", 0);
	m_trackLogoImageHash = column->GetInt("TrackLogoImageHash", 0);
	m_pLoadingScreen = column->GetString("LoadingScreenFile", "");
	m_fruitBackground = column->GetInt("LoadingScreenTexture", 0);
	m_loadingScreenScene = column->GetInt("LoadingScreenScene", 0);
	m_partyPlayModeImageHash = column->GetInt("PartyPlayModeImageHash", 0);
	m_pIslandModel = column->GetString("IslandModel", "");
	m_pIslandCamera = column->GetString("IslandCamera", "");
	for (int i = 0; i < 3; ++i)
	{
		char name[64];
		sprintf_s(name, sizeof(name), "IslandAudio_%d", i);
		m_pIslandAudio[i] = column->GetString(name, "");
	}
	m_staffGhostTimes[0] = column->GetFloat("StaffGhostC", 0.0f);
	m_staffGhostTimes[1] = column->GetFloat("StaffGhostB", 0.0f);
	m_staffGhostTimes[2] = column->GetFloat("StaffGhostA", 0.0f);
	m_staffGhostTimes[3] = column->GetFloat("StaffGhostAS", 0.0f);
	m_staffChars[0] = column->GetInt("StaffCChar", 0);
	m_staffChars[1] = column->GetInt("StaffBChar", 0);
	m_staffChars[2] = column->GetInt("StaffAChar", 0);
	m_staffChars[3] = column->GetInt("StaffASChar", 0);
	m_staffGhostTimesMirrored[0] = column->GetFloat("StaffGhostCMirrored", 0.0f);
	m_staffGhostTimesMirrored[1] = column->GetFloat("StaffGhostBMirrored", 0.0f);
	m_staffGhostTimesMirrored[2] = column->GetFloat("StaffGhostAMirrored", 0.0f);
	m_staffGhostTimesMirrored[3] = column->GetFloat("StaffGhostASMirrored", 0.0f);
	m_staffCharsMirrored[0] = column->GetInt("StaffCCharMirrored", 0);
	m_staffCharsMirrored[1] = column->GetInt("StaffBCharMirrored", 0);
	m_staffCharsMirrored[2] = column->GetInt("StaffACharMirrored", 0);
	m_staffCharsMirrored[3] = column->GetInt("StaffASCharMirrored", 0);
	m_staffGhostLevel = 0;
	m_staffGhostLevelMirrored = 0;
	m_staffGhostsBeaten = false;
	m_staffGhostsBeatenMirrored = false;
	m_defaultClassCProfile = column->GetInt("DefaultClassCProfile", 0);
	m_defaultClassBProfile = column->GetInt("DefaultClassBProfile", 0);
	m_defaultClassAProfile = column->GetInt("DefaultClassAProfile", 0);
	m_defaultClassASProfile = column->GetInt("DefaultClassASProfile", 0);
	m_defaultMirrorClassCProfile = column->GetInt("DefaultMirrorClassCProfile", m_defaultClassCProfile);
	m_defaultMirrorClassBProfile = column->GetInt("DefaultMirrorClassBProfile", m_defaultClassBProfile);
	m_defaultMirrorClassAProfile = column->GetInt("DefaultMirrorClassAProfile", m_defaultClassAProfile);
	m_defaultMirrorClassASProfile = column->GetInt("DefaultMirrorClassASProfile", m_defaultClassASProfile);
	m_allowRollingStart = column->GetInt("AllowRollingStart", 1);
	m_useViewportRenderSinglePlayer = column->GetInt("UseViewportRenderSinglePlayer", 0);
	m_trackJumpTestLimit = column->GetFloat("TrackJumpTestLimit", 500.0f);
	PopulateMusicValues(column);
	m_miniMapZoom = 0.0f;
	m_miniMapRoll = 0.0f;
	m_miniMapTilt = 0.0f;
	// the saved copies of the values the progress code changes
	m_availableInFrontEndDefault = m_availableInFrontEnd;
	m_unlockedDefault = m_unlocked;
	m_newDefault = m_new;
	m_playedDefault = m_played;
	m_mirrorUnlockedDefault = m_mirrorUnlocked;
	m_mirrorNewDefault = m_mirrorNew;
	m_staffGhostLevelDefault = m_staffGhostLevel;
	m_mirrorPlayedDefault = m_mirrorPlayed;
	m_staffGhostLevelMirroredDefault = m_staffGhostLevelMirrored;
	m_staffGhostsBeatenDefault = m_staffGhostsBeaten;
	m_staffGhostsBeatenMirroredDefault = m_staffGhostsBeatenMirrored;
}

void GameDatabase::SetupTrackData()
{
	Worksheet* const sheet = m_TrackExcelData.GetWorksheet("Tracks");
	if (sheet != 0)
	{
		m_uNumTracks = sheet->m_columnCount;
		m_pTrackData = new TrackInfo[m_uNumTracks];
		for (unsigned int i = 0; i < m_uNumTracks; ++i)
		{
			Column* const column = sheet->GetColumnByIndex(i);
			m_pTrackData[i].Populate(column);
		}
	}
	else
	{
		SlDebugPrintf(SlDebugLevel_Error, "SetupTrackData Failed : Missing Worksheet \"Tracks\"");
	}
}

// every database, once the files are loaded
void GameDatabase::SetupDatabases()
{
	SetupRacerData();
	SetupRacerModsData();
	SetupStickerData();
	SetupPositionXPData();
	SetupGameCompleteData();
	SetupAudioEngCfgData();
	SetupTrackData();
	SetupEventData();
	SetupGameData();
	SetupScoringSystemData();
	SetupGameModeData();
	SetupVersusData();
	SetupRacerGroups();
	SetupTrackGroups();
	SetupVehicleAudioData();
	SetupWeaponAudioData();
	SetupCharacterVoData();
	SetUpAllStarWeaponAudio();
	SetupPPData();
	SetupOPData();
	SetupGPData();
	SetupFruitMachineAwardsData();
	SetupWorldTourChapterData();
	SetupRumbleData();
	SetUpCharacterReactionAnims();
	SetUpAnnouncerDatabase();
	SetupFrontEndData();
	SetupXMLData(m_boostSetupFile, m_boostSetupFileSize, "Boost", &GameDatabase_ParseBoostSetup, &GameDatabase_PostBoostSetup);
	SetupXMLData(m_HUDSetupFile, m_HUDSetupFileSize, "HUD", &GameDatabase_ParseHUDSetup, 0);
	SetupXMLData(m_WeaponPodSetupFile, m_WeaponPodSetupFileSize, "PickupMagnets", &::PickupMagnet::SerialiseSetup, 0);
	SetupXMLData(m_RacerSlowdownSetupFile, m_RacerSlowdownSetupFileSize, "RacerSlowdown", &RacerSlowdownService::SerialiseSetup, 0);
	SetupXMLData(m_VehicleScalingSetupFile, m_VehicleScalingSetupFileSize, "VehicleScaling", &VehicleScalingSetup::Serialise, 0);
	SetupXMLData(m_WeaponPodManagerSetupFile, m_WeaponPodManagerSetupFileSize, "WeaponPodManager", &WeaponPodManager::SerialiseSetup, 0);
	m_weaponFxDatabase->SetupDatabase();
	WeaponManager::CreateSetupManager();
	WeaponManager::Serialise();
}

// LoadGameDatabases: allocates the HUD setup (0x340 bytes), the boost system setup (0x294) and the
// weapon effect database (0x30) when missing, queues every game data file on the game data
// resource list (the spreadsheets, the world tour chapters 1..29 and grand prix files that exist,
// the XML setups, the racer parameters and the five vehicle setups, the weapon effects' own
// resource) and the versus tuning on the versus list, and starts both loading.
void GameDatabase::LoadGameDatabases()
{
	if (m_HUDSetup == 0)
	{
		m_HUDSetup = new HUDSetup();
	}
	if (g_pBoostSystemSetup == 0)
	{
		g_pBoostSystemSetup = new BoostSystemSetup();
	}
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\Racers.zat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\RacerMods.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\PositionXP.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\GameComplete.dat"));
	char path[0x32];
	for (unsigned int i = 1; i < 30; ++i)
	{
		sprintf_s(path, 0x32, "GameData\\WTChapter%d.dat", i);
		if (ResourceManager::FileExists(SlStringT<char>(path)))
		{
			m_GameDatabaseResources.AddResource(SlStringT<char>(path));
		}
		sprintf_s(path, 0x32, "GameData\\GP_%d.dat", i);
		if (ResourceManager::FileExists(SlStringT<char>(path)))
		{
			m_GameDatabaseResources.AddResource(SlStringT<char>(path));
		}
	}
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\WTEvents.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\PPEvents.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\OPEvents.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\FruitMachineAwards.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\AudioDat.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\AnnouncerDataBase.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\Tracks.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\GameModes.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\Stickers.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\Tutorial.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\GoldenAxe_Tuning.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\AnimationDatabase.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\AIProfiles.dat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\WeaponPodAllocation.zat"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\WeaponManager.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\WeaponEffects.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\VisualEffects.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\scoringSystem.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\FrontEnd.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\boostSetup.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\HUDSetup.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\RaceGameModes.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\WeaponPod.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\WeaponPodManager.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\RacerSlowdown.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>("GameData\\VehicleScaling.zml"));
	m_GameDatabaseResources.AddResource(SlStringT<char>(g_GameDatabase_racerParamsFile));
	for (unsigned int i = 0; i < 5; ++i)
	{
		m_GameDatabaseResources.AddResource(SlStringT<char>(g_GameDatabase_racerXmlFiles[i]));
	}
	if (m_weaponFxDatabase == 0)
	{
		m_weaponFxDatabase = new WeaponFx::WeaponFxDatabase();
	}
	WeaponFx_AddResources(&GameDatabase::m_GameDatabaseResources);
	m_VersusGameModeResources.AddResource(SlStringT<char>("GameData\\Versus_Tuning.dat"));
	m_GameDatabaseResources.StartLoadResources();
	m_VersusGameModeResources.StartLoadResources();
}

// Guessed: LoadEncryptedResource (UpdateLoading loads its twelve .zml files with it; the original's name is
// unknown): the resource's size is kept and its data decrypted in place.
static inline void LoadEncryptedResource(const char* name, unsigned int& size)
{
	ResourceData* const resource = GameDatabase::m_GameDatabaseResources.GetResource(SlStringT<char>(name));
	if (resource != 0)
	{
		size = resource->m_size;
		Decrypt(static_cast<unsigned char*>(resource->m_data), resource->m_size);
	}
}

// UpdateLoading: the game data loading steps: 1 queues the files; 2 waits for the game data and versus
// lists, sets up the spreadsheets and animation spreadsheets and decrypts the XML setups in place, keeping
// their sizes (the visual effects size overwrites the weapon effects one); 3 waits for the animation list,
// loads the character animation data and the databases and lets the three lists release their file handles.
// True once loaded (step 4); nothing happens while that flag is set.
bool GameDatabase::UpdateLoading()
{
	if (g_bExitGameRequestReceived != 0)
	{
		return false;
	}
	switch (m_CurrentState)
	{
	case kLoadState_Start:
		LoadGameDatabases();
		m_CurrentState = kLoadState_Data;
		break;
	case kLoadState_Data:
		if (m_GameDatabaseResources.IsLoaded() && m_VersusGameModeResources.IsLoaded())
		{
			SetupGameSpreadSheets();
			LoadAnimationSpreadsheets();
			m_CurrentState = kLoadState_Animations;
			LoadEncryptedResource("GameData\\WeaponManager.zml", m_weaponXMLFileSize);
			LoadEncryptedResource("GameData\\FrontEnd.zml", m_frontEndXMLFileSize);
			LoadEncryptedResource("GameData\\WeaponEffects.zml", m_weaponEffectXMLFileSize);
			LoadEncryptedResource("GameData\\scoringSystem.zml", m_scoringSystemFileSize);
			LoadEncryptedResource("GameData\\boostSetup.zml", m_boostSetupFileSize);
			LoadEncryptedResource("GameData\\VisualEffects.zml", m_weaponEffectXMLFileSize);
			LoadEncryptedResource("GameData\\HUDSetup.zml", m_HUDSetupFileSize);
			LoadEncryptedResource("GameData\\RaceGameModes.zml", m_GameModesSetupFileSize);
			LoadEncryptedResource("GameData\\WeaponPod.zml", m_WeaponPodSetupFileSize);
			LoadEncryptedResource("GameData\\WeaponPodManager.zml", m_WeaponPodManagerSetupFileSize);
			LoadEncryptedResource("GameData\\RacerSlowdown.zml", m_RacerSlowdownSetupFileSize);
			LoadEncryptedResource("GameData\\VehicleScaling.zml", m_VehicleScalingSetupFileSize);
			m_CurrentState = kLoadState_Animations;
		}
		break;
	case kLoadState_Animations:
		if (m_AnimationDatabaseResources.IsLoaded())
		{
			GameDatabase_LoadCharacterAnimationData();
			SetupDatabases();
			m_AnimationDatabaseResources.ReleaseFileHandles();
			m_GameDatabaseResources.ReleaseFileHandles();
			m_VersusGameModeResources.ReleaseFileHandles();
			m_CurrentState = kLoadState_Loaded;
		}
		break;
	}
	return m_CurrentState == kLoadState_Loaded;
}

// CleanUp: the weapon effect and animation resources are unloaded, loading starts over and the AI
// profiles shut down; the vehicle collision response and the HUD setup are freed as they are (no
// destructor), the boost setup, the character animation spreadsheet and the weapon effect
// database are destroyed and freed, so are the versus records; the tables read from the
// spreadsheets are emptied and the weapon setup manager goes.
void GameDatabase::CleanUp()
{
	m_GameDatabaseResources.UnloadResources();
	m_AnimationDatabaseResources.UnloadResources();
	m_CurrentState = kLoadState_Idle;
	AIProfileManager::Shutdown();
	delete m_scoringSystemData;
	m_scoringSystemData = 0;
	m_frontendSystemData = 0;
	delete m_HUDSetup;
	m_HUDSetup = 0;
	delete g_pBoostSystemSetup;
	g_pBoostSystemSetup = 0;
	delete m_pCharacterAnimationData;
	m_pCharacterAnimationData = 0;
	delete m_weaponFxDatabase;
	m_weaponFxDatabase = 0;
	for (unsigned int i = 0; i < 5; ++i)
	{
		delete m_pVersusCharacters[i];
	}
	m_GroupData.clear();
	m_VehicleAudioData.clear();
	m_WeaponAudioData.clear();
	m_AllStarWeaponAudio.clear();
	m_AudioEngCfgData.clear();
	m_CharacterVOData.clear();
	m_CharacterReactAnims.clear();
	m_AnnouncerDatabase.clear();
	WeaponManager::DestroySetupManager();
}

// the game modes' tuning
void GameDatabase::SetupGameModeData()
{
	const SlXMLFileLoader loader(static_cast<const unsigned char*>(m_GameModesSetupFile), m_GameModesSetupFileSize);
	if (loader.m_roots.m_count != 0)
	{
		Race_GameTypeBase::SerialiseXmlData(loader.m_roots[0], 1);
	}
}
