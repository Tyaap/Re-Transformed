#include "Race_GameType_HotLap.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "GenHashTable_GameHashes.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "GameDatabase.h"
#include "Racer.h"
#include "CarRaceStats.h"
#include "ResourceList.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "ServiceList.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/RacingGame/SpectreService.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "TrackManager.h"
#include "User.h"
#include "UserManager.h"
#include "VehicleModel.h"
#include "WTEventInfo.h"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "World.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "HUDObject_MiniMap.h"
#include "Libraries/Race/Source/Frontend/HotLapGhostData.h"
#include "ZeitgeistFile.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlCore/Common/SlStringT.h"
#include "GenHashTable_TextHashes.h"
#include "GenHashTable_AnnouncerHashes.h"
#include "GameInfo.h"
#include "GameConfig.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Finisher.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "ResourceManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "GameManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "SlInput/Common/SlInputDevice.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "HUDManager.h"
#include "SlInput/Common/SlInput.h"
#include "SeCore/Common/SeClockManager.h"
#include "Audio_Announcer.h"
#include "Inventory.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "GenHashTable_ServiceHashes.h"
#include "Libraries/Race/Source/Frontend/cTimeAttackSelect.h"
#include "RaceNetworkManager.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <new>
#include <float.h>

class RacePosition;
class SlXMLAttribute;

namespace
{
	const unsigned int kNumStaff = 4;
	const float kNoLimit = FLT_MAX;

	const unsigned int kHL_NumTimes = 10;

	const float kMaxLapTime = 5999.999f;

	// the five lap times of a racer's m_lapRecords row
	enum eLapTime
	{
		eLapTime_Current,
		eLapTime_Previous,
		eLapTime_Best,
		eLapTime_Session,
		eLapTime_StartBest
	};
	const unsigned int kNumFriends = 10;
	const unsigned int kNumTracks = 50;

	// The qsort callback (passed by SortFinalPositions):
	// finishers by best lap (none counts as 10000 seconds), then by racer index
	int __cdecl HotLapSortFunc(const void* a, const void* b)
	{
		const int first = *static_cast<const int*>(a);
		const int second = *static_cast<const int*>(b);
		Race_GameTypeHotLap* const hotLap = static_cast<Race_GameTypeHotLap*>(RaceHandler::m_pGameType);
		float firstTime = hotLap->m_lapRecords[first][eLapTime_Best];
		float secondTime = hotLap->m_lapRecords[second][eLapTime_Best];
		if (!(firstTime > 0.0f))
		{
			firstTime = 10000.0f;
		}
		if (!(secondTime > 0.0f))
		{
			secondTime = 10000.0f;
		}
		if (firstTime > secondTime)
		{
			return 1;
		}
		if (firstTime < secondTime)
		{
			return -1;
		}
		return first - second;
	}
}

const char* defaultGhostAName = "ghost_class_c.dat";  // 0x00B8AA08
const char* defaultGhostBName = "ghost_class_b.dat";  // 0x00B8AA0C
const char* defaultGhostCName = "ghost_class_a.dat";  // 0x00B8AA10
const char* defaultGhostDName = "ghost_class_as.dat";  // 0x00B8AA14
const char* defaultGhostANameWT = "ghost_wt_class_c.dat";  // 0x00B8AA18
const char* defaultGhostBNameWT = "ghost_wt_class_b.dat";  // 0x00B8AA1C
const char* defaultGhostCNameWT = "ghost_wt_class_a.dat";  // 0x00B8AA20
const char* defaultGhostDNameWT = "ghost_wt_class_as.dat";  // 0x00B8AA24
float Race_GameTypeHotLap::m_Frequency = 5.0f;  // 0x00B8AA2C
const char* HotLapSounds = "HotLap.bnk";  // 0x00B8AA30  "HotLap.bnk"
unsigned int Race_GameTypeHotLap::m_UpdateAlways;  // 0x00C4B498

static const char* SetupSpreadsheet = "GameData\\HotLapWT_Tuning.dat";  // 0x00B8AA28  "GameData\\HotLapWT_Tuning.dat"

HotLapFriendTime g_online_friend_times[kNumFriends];  // 0x00C53138  friends faster than the player

void Race_GameTypeHotLap::SerialiseModeXmlSheet(SlXMLAttribute* parent, unsigned int flags)
{
	if (parent != 0)
	{
		SlXML::AccessF32(parent, "Frequency", &Race_GameTypeHotLap::m_Frequency, flags, 0.0f, 10.0f, 0.01f);
		SlXML::AccessBool(parent, "UpdateAlways", &Race_GameTypeHotLap::m_UpdateAlways, flags);
	}
}

void Race_GameTypeHotLap::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "HotLap";
	}
	if (flags != 0)
	{
		SlXMLAttribute* const group = SlXML::AccessAttribute(parent, sheet, flags, 1);
		SerialiseModeXmlSheet(group, flags);
	}
}

// the doppelganger character from the mode's sheet column
void Race_GameTypeHotLap::PopulateSetup(ExcelData* data, const char* sheetName, unsigned int index)
{
	if (data == 0)
	{
		return;
	}
	Worksheet* const sheet = data->GetWorksheet(sheetName);
	if (sheet == 0)
	{
		return;
	}
	Column* const column = sheet->GetColumnByIndex(index);
	if (column != 0)
	{
		const char* const character = column->GetString("Character", "");
		m_doppelgangerCharacter = Hash(character);
	}
}

void Race_GameTypeHotLap::SortFinalPositions(Finisher* finishers, int count)
{
	qsort(finishers, count, sizeof(Finisher), HotLapSortFunc);
}

// "you beat ..." with the ghost's name
void Race_GameTypeHotLap::ShowBeatenMessage(const char* name, int player)
{
	char text[256];
	const char* format = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetTextString(
		HASH_HUD_1PLAYER_P1, DESC_Text_You_Beat);
	if (format == 0)
	{
		format = "";
	}
	sprintf_s(text, sizeof(text), format, name);
	Race_GameTypeBase::ShowMessageText(text, 1.0f, player, 0, 0, 0);
}

// the racer's lap timer shows its best lap (or 999.99 without one)
void Race_GameTypeHotLap::Completed(int racer)
{
	Racer* const car = RaceHandler::GetCar(racer);
	if (car == 0)
	{
		return;
	}
	RacerStats* const stats = car->m_pRacerStats;
	if (stats == 0)
	{
		return;
	}
	float best = m_lapRecords[racer][eLapTime_Best];
	if (best <= 0.0f)
	{
		best = kNoBestTime;
	}
	stats->m_finishTime = best;
}

// a racer succeeds by beating the staff ghost's time
unsigned int Race_GameTypeHotLap::Succeeded(int racer)
{
	if (GameManager::m_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}
	if (racer == -1)
	{
		return m_allSucceeded;
	}
	Racer* const car = RaceHandler::GetCar(racer);
	if (car == 0)
	{
		return 0;
	}
	SpectreService* const service = static_cast<SpectreService*>(car->m_services.GetService(ServiceHash_SPECTRESERVICE));
	if (service != 0 && m_lapRecords[racer][eLapTime_Best] > 0.0f)
	{
		const float staff = service->GetStaffTime(m_staffLevel);
		if (m_lapRecords[racer][eLapTime_Best] <= staff)
		{
			return 1;
		}
	}
	return 0;
}

// forgets one racer's split times (or every racer's with -1)
void Race_GameTypeHotLap::ResetSplitTimes(int racer)
{
	for (int i = 0; i < 10; ++i)
	{
		if (i == racer || racer == -1)
		{
			HotLapSplits& splits = m_splits[i];
			for (int j = 0; j < 2; ++j)
			{
				splits.m_own[j] = -1.0f;
				splits.m_ghost[j] = -1.0f;
				splits.m_shown[j] = 0;
			}
		}
	}
}

SlSimdMath::SlMatrix4 Race_GameTypeHotLap::GetSpectreStaffMatrix(Racer* racer)
{
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
	SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(matrix.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(matrix.row[2]);
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(matrix.row[3]);
	if (m_staffLevel < kNumStaff)
	{
		SlSimdMath::CopyMatrix(matrix, static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_staffSpectres[m_staffLevel].m_model.m_matrix);
	}
	return matrix;
}

// the staff ghost's name (EASY / MEDIUM / HARD / EXPERT), none in the world tour once beaten
const char* Race_GameTypeHotLap::GetSpectreStaffName(Racer* racer)
{
	const unsigned int names[4] = { HASH_STAFF_GHOST_EASY, HASH_STAFF_GHOST_MEDIUM, HASH_STAFF_GHOST_HARD, HASH_STAFF_GHOST_EXPERT };
	if (m_staffLevel >= kNumStaff)
	{
		return 0;
	}
	SpectreService* const service = static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
	{
		const RacerInfo* const info = service->m_staffSpectres[m_staffLevel].m_model.m_pRacer;
		if (info != 0)
		{
			return info->m_pDisplayName;
		}
	}
	SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	return scenes->GetTextString(HASH_BUTTON_BAR, names[m_staffLevel]);
}

RacerInfo* Race_GameTypeHotLap::GetSpectreStaffRacerInfo(Racer* racer)
{
	if (m_staffLevel < kNumStaff)
	{
		return static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_staffSpectres[m_staffLevel].m_model.m_pRacer;
	}
	return 0;
}

int Race_GameTypeHotLap::GetSpectreStaffActive(Racer* racer)
{
	if (m_staffLevel < kNumStaff)
	{
		return static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_staffSpectres[m_staffLevel].m_playing;
	}
	return 0;
}

SlSimdMath::SlMatrix4 Race_GameTypeHotLap::GetSpectreMatrix(Racer* racer)
{
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
	SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(matrix.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(matrix.row[2]);
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(matrix.row[3]);
	SlSimdMath::CopyMatrix(matrix, static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_ownSpectre.m_model.m_matrix);
	return matrix;
}

const char* Race_GameTypeHotLap::GetSpectreName(Racer* racer)
{
	SceneManager* const scenes = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager();
	return scenes->GetTextString(HASH_HUD_1PLAYER_P1, HASH_PB_TIME_HEADER);
}

RacerInfo* Race_GameTypeHotLap::GetSpectreRacerInfo(Racer* racer)
{
	return static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_ownSpectre.m_model.m_pRacer;
}

int Race_GameTypeHotLap::GetSpectreActive(Racer* racer)
{
	return static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_ownSpectre.m_playing;
}

SlSimdMath::SlMatrix4 Race_GameTypeHotLap::GetSpectreLeaderboardMatrix(Racer* racer)
{
	SlSimdMath::SlMatrix4 matrix;
	SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(matrix.row[0]);
	SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(matrix.row[1]);
	SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(matrix.row[2]);
	SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(matrix.row[3]);
	const unsigned int ghost = m_leaderboardGhost;
	if (ghost == 0)
	{
		SlSimdMath::CopyMatrix(matrix, static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_leaderboardSpectres[m_leaderboardGhost].m_model.m_matrix);
	}
	return matrix;
}

const char* Race_GameTypeHotLap::GetSpectreLeaderboardName(Racer* racer)
{
	const unsigned int ghost = m_leaderboardGhost;
	if (ghost < 1)
	{
		return g_online_spectre_data[ghost].m_name;
	}
	return 0;
}

RacerInfo* Race_GameTypeHotLap::GetSpectreLeaderboardRacerInfo(Racer* racer)
{
	if (m_leaderboardGhost < 1)
	{
		return static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_leaderboardSpectres[m_leaderboardGhost].m_model.m_pRacer;
	}
	return 0;
}

int Race_GameTypeHotLap::GetSpectreLeaderboardActive(Racer* racer)
{
	if (m_leaderboardGhost < 1)
	{
		return static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_leaderboardSpectres[m_leaderboardGhost].m_playing;
	}
	return 0;
}

void Race_GameTypeHotLap::DoModeTutorial()
{
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
	{
		Race_GameTypeBase::ShowModeInitialTutorial(TUTORIAL_HOT_LAP_WT);
	}
}

// as the base, then every racer's three vehicle bodies stop colliding with the racer collision type
int Race_GameTypeHotLap::EnableGameNodes(unsigned int enable)
{
	if (!Race_GameTypeBase::EnableGameNodes(enable))
	{
		return 0;
	}
	if (enable == 0)
	{
		return 1;
	}
	const unsigned int count = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < count; ++i)
	{
		Racer* const car = RaceHandler::GetCar(static_cast<int>(i));
		if (car == 0)
		{
			continue;
		}
		// the car, boat and plane bodies stop colliding with collision type 0x10
		car->m_models[eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags =
			car->m_models[eVehicleType_Car].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags & ~CollisionTypes_Racer;
		car->m_models[eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags =
			car->m_models[eVehicleType_Boat].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags & ~CollisionTypes_Racer;
		car->m_models[eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags =
			car->m_models[eVehicleType_Plane].m_pBody->GetAsPhysicsBody()->m_pShape->m_collisionFlags & ~CollisionTypes_Racer;
	}
	return 1;
}

void Race_GameTypeHotLap::OnNetMessage_RaceModeEvent(int racer, int event, int value, int extra)
{
	if (event == eRaceModeEvent_GameWon)
	{
		Completed(racer);
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racer, event, value, extra);
}

// every racer's lap records start from the profile's best time on the track (outside the world
// tour)
void Race_GameTypeHotLap::ResetLaps()
{
	float best = -1.0f;
	if (g_ASNProfile != 0 && RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT && GameManager::m_GameConfig.m_pTrack != 0)
	{
		float time = 0.0f;
		if (g_ASNProfile->GetGhostTime(GameManager::m_GameConfig.m_pTrack->m_nameHash, time, GameManager::m_GameConfig.m_mirrored != 0))
		{
			best = time;
		}
	}
	for (unsigned int racer = 0; racer < 10; ++racer)
	{
		float* const record = m_lapRecords[racer];
		record[eLapTime_Current] = 0.0f;
		record[eLapTime_Previous] = -1.0f;
		record[eLapTime_Best] = best;
		record[eLapTime_Session] = kNoLimit;
		record[eLapTime_StartBest] = best;
		m_started[racer] = 0;
	}
}

// gives every racer's spectres the doppelganger character (with its extra data outside the
// world tour)
void Race_GameTypeHotLap::ChangeDoppelgangerCharacter()
{
	const unsigned int count = RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < count; ++i)
	{
		Racer* const car = RaceHandler::GetCar(static_cast<int>(i));
		if (car == 0)
		{
			continue;
		}
		SpectreService* const service = static_cast<SpectreService*>(car->m_services.GetService(ServiceHash_SPECTRESERVICE));
		if (service != 0)
		{
			if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
			{
				service->ChangeDoppelgangerCharacter(m_doppelgangerCharacter, 0);
			}
			else
			{
				service->ChangeDoppelgangerCharacter(m_doppelgangerCharacter, &m_doppelgangerExtra);
			}
		}
	}
}

// adds the racer's ghosts (own, staff, leaderboard) to the mini map
unsigned int Race_GameTypeHotLap::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int capacity, unsigned int racer)
{
	unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, capacity, racer);
	Racer* const car = RaceHandler::GetCar(static_cast<int>(racer));
	if (car == 0)
	{
		return count;
	}
	SpectreService* const service = static_cast<SpectreService*>(car->m_services.GetService(ServiceHash_SPECTRESERVICE));
	if (service == 0)
	{
		return count;
	}
	// the player's ghost
	{
		Spectre& record = static_cast<SpectreService*>(car->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_ownSpectre;
		if (record.m_playing != 0 && count < capacity)
		{
			Spectre& own = service->m_ownSpectre;
			const unsigned int icon = own.m_model.m_pRacer == 0 ? 0 : own.m_model.m_pRacer->GetMiniMapIcon(own.m_model.m_model);
			HUD::Minimap_Item& item = items[count];
			item.m_shown = 1;
			item.m_rotation = 0.0f;
			item.m_position = own.m_model.m_position;
			item.m_alpha = 0.66f;
			item.m_icon = icon;
			++count;
		}
	}
	// the staff ghost
	const unsigned int level = m_staffLevel;
	if (level < kNumStaff)
	{
		Spectre& record = static_cast<SpectreService*>(car->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_staffSpectres[level];
		if (record.m_playing != 0 && count < capacity)
		{
			Spectre& staff = service->m_staffSpectres[level];
			const unsigned int icon = staff.m_model.m_pRacer == 0 ? 0 : (staff.m_model.m_pRacer)->GetMiniMapIcon(staff.m_model.m_model);
			HUD::Minimap_Item& item = items[count];
			item.m_shown = 1;
			item.m_position = staff.m_model.m_position;
			item.m_rotation = 0.0f;
			item.m_icon = icon;
			item.m_alpha = 1.0f;
			++count;
		}
	}
	// the leaderboard ghost
	const unsigned int ghost = m_leaderboardGhost;
	if (ghost < 1)
	{
		Spectre& record = static_cast<SpectreService*>(car->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_leaderboardSpectres[ghost];
		if (record.m_playing != 0 && count < capacity)
		{
			Spectre& board = service->m_leaderboardSpectres[ghost];
			const unsigned int icon = board.m_model.m_pRacer == 0 ? 0 : (board.m_model.m_pRacer)->GetMiniMapIcon(board.m_model.m_model);
			HUD::Minimap_Item& item = items[count];
			item.m_shown = 1;
			item.m_position = board.m_model.m_position;
			item.m_rotation = 0.0f;
			item.m_icon = icon;
			item.m_alpha = 0.66f;
			++count;
		}
	}
	return count;
}

// the spectre's racing line tracker is moved to a safe line of its vehicle mode (car 0x10, plane 8, boat 0x20, any
// 0x38; each excluding the other kinds) near a point when its current line does not suit it or is disabled (flag
// 0x80): first as asked (a car within 2.5 m), then without the exclusions, then allowing disabled lines (a car within
// 4 m) -- keeping the old line when that is nearer its middle than the new one -- and at last any line but the hidden
// ones (0x200).
void Race_GameTypeHotLap::PickRacingLineForSpectre(unsigned int mode, const SlSimdMath::SlVector4& near)
{
	unsigned int wanted;
	unsigned int excluded = 0x280;
	switch (mode)
	{
	case eVehicleType_Car:
		wanted = 0x10;
		excluded = 0x2A8;
		break;
	case eVehicleType_Plane:
		wanted = 8;
		excluded = 0x2B0;
		break;
	case eVehicleType_Boat:
		wanted = 0x20;
		excluded = 0x298;
		break;
	default:
		wanted = 0x38;
		break;
	}
	NavRacingLineTracker* const tracker = &m_spectreTracker;
	const Siff::NavData::NavRacingLine* const line = tracker->m_location.m_pLine;
	if (line != 0 && (wanted & line->m_flags) != 0 && static_cast<signed char>(line->m_flags) >= 0)
	{
		return;
	}
	FindRacingLineParams query;
	if (mode == eVehicleType_Car)
	{
		query.m_heightBelow = 2.5f;
	}
	query.m_position = near;
	query.m_lineMaskPicked = 0xFFFFFFFFu;
	query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
	query.m_lineMask = wanted;
	query.m_lineExcludeMask = excluded;
	if (tracker->PickRandomSafeRacingLine(query) == 1)
	{
		return;
	}
	query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
	query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
	if (tracker->PickRandomSafeRacingLine(query) == 1)
	{
		return;
	}
	const NavRacingLineLocation saved = tracker->m_location;
	if (mode == eVehicleType_Car)
	{
		query.m_heightBelow = 4.0f;
	}
	query.m_lineMask |= Siff::NavData::NavRacingLine::eLineFlag_Disabled;
	query.m_lineMaskPicked |= Siff::NavData::NavRacingLine::eLineFlag_Disabled;
	query.m_lineExcludeMaskPicked = 0;
	query.m_lineExcludeMask = 0;
	const int result = tracker->PickRandomSafeRacingLine(query);
	if (result == 1)
	{
		return;
	}
	if (result == 0)
	{
		query.m_lineMaskPicked = 0xFFFFFFFFu;
		query.m_lineMask = 0xFFFFFFFFu;
		query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		tracker->PickRandomSafeRacingLine(query);
		return;
	}
	const float before = fabsf(0.5f - saved.m_across);
	if (before < fabsf(0.5f - tracker->m_location.m_across) && saved.m_pLine != 0)
	{
		tracker->m_location = saved;
	}
}

// the player ghost's vehicle mode (kept just before its record)
int Race_GameTypeHotLap::GetSpectreVehicleMode(Racer* racer)
{
	return static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE))->m_ownSpectre.m_model.m_model;
}

// the world tour criteria: a racer's best lap in milliseconds (-1 without one), or with an
// index past the racers the best of them all
int Race_GameTypeHotLap::GetWTCriteria(int racer)
{
	if (static_cast<unsigned int>(racer) <= 9)
	{
		if (m_lapRecords[racer][eLapTime_Best] <= 0.0f)
		{
			return -1;
		}
		return static_cast<int>(static_cast<unsigned int>(m_lapRecords[racer][eLapTime_Best] * 1000.0f));
	}
	float best = kNoLimit;
	for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
	{
		if (m_lapRecords[static_cast<int>(i)][eLapTime_Best] > 0.0f && !(best < m_lapRecords[static_cast<int>(i)][eLapTime_Best]))
		{
			best = m_lapRecords[static_cast<int>(i)][eLapTime_Best];
		}
	}
	return static_cast<int>(static_cast<unsigned int>(best * 1000.0f));
}

// the mode's tuning file (reloadable) and its sound bank
void Race_GameTypeHotLap::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(HotLapSounds), eResourceType_SoundBank, false);
}

// Init resets the mode, the best and split times (FLT_MAX for the best times, zero for the split times) and picks the
// staff ghost level (the world tour event's difficulty, or the profile's saved level for the track and mirror). The
// ghost files ("ghost_class_c.dat" and the B .. D ghosts; the world tour has its own set) are looked for under
// "levels\<track>\" or, when the first is missing there, "finallevels\<track>\" (a flag set); every one found is
// queued as a game mode resource (type 1). The world tour starts with three lives (else -1).
void Race_GameTypeHotLap::Init()
{
	Reset();
	for (unsigned int i = 0; i < kHL_NumTimes; ++i)
	{
		m_nearest[i] = FLT_MAX;
		m_fraction[i] = 0.0f;
	}
	for (unsigned int i = 0; i < 10; ++i)
	{
		m_laps[i] = 0;
	}
	m_staffLevel = 0;
	m_leaderboardGhost = 0;
	m_friendLevel = 0;
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
	{
		m_staffLevel = Race_GameTypeBase::GetWtEventDiff();
	}
	else if (g_ASNProfile != 0 && GameManager::m_GameConfig.m_pTrack != 0)
	{
		unsigned int level = 0;
		if (g_ASNProfile->ReadGhostStaffLevel(GameManager::m_GameConfig.m_pTrack->m_nameHash, &level, GameManager::m_GameConfig.m_mirrored != 0) != 0)
		{
			m_staffLevel = level;
		}
	}

	m_finalLevels = 0;
	char path[256];
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), "levels\\%s\\%s", GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory,
			(RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostANameWT : defaultGhostAName));
	}
	if (!ResourceManager::FileExists(SlStringT<char>(path)))
	{
		m_finalLevels = 1;
		path[0] = '\0';
		if (GameManager::m_GameConfig.m_pTrack != 0)
		{
			sprintf_s(path, sizeof(path), "finallevels\\%s\\%s", GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory,
				(RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostANameWT : defaultGhostAName));
		}
	}
	if (ResourceManager::FileExists(SlStringT<char>(path)))
	{
		Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(path), eResourceType_Binary, false);
	}
	// the three other ghosts, one block each
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), m_finalLevels == 0 ? "levels\\%s\\%s" : "finallevels\\%s\\%s",
			GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory, (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostBNameWT : defaultGhostBName));
	}
	if (ResourceManager::FileExists(SlStringT<char>(path)))
	{
		Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(path), eResourceType_Binary, false);
	}
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), m_finalLevels == 0 ? "levels\\%s\\%s" : "finallevels\\%s\\%s",
			GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory, (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostCNameWT : defaultGhostCName));
	}
	if (ResourceManager::FileExists(SlStringT<char>(path)))
	{
		Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(path), eResourceType_Binary, false);
	}
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), m_finalLevels == 0 ? "levels\\%s\\%s" : "finallevels\\%s\\%s",
			GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory, (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostDNameWT : defaultGhostDName));
	}
	if (ResourceManager::FileExists(SlStringT<char>(path)))
	{
		Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(path), eResourceType_Binary, false);
	}
	m_lives = -1;
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
	{
		m_lives = 3;
	}
}

void Race_GameTypeHotLap::ConjureGhosts()
{
	char path[256];
	const char* const nameA = RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostANameWT : defaultGhostAName;
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), m_finalLevels == 0 ? "levels\\%s\\%s" : "finallevels\\%s\\%s",
			GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory, nameA);
	}
	void* const ghostA = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(path));
	const char* const nameB = RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostBNameWT : defaultGhostBName;
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), m_finalLevels == 0 ? "levels\\%s\\%s" : "finallevels\\%s\\%s",
			GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory, nameB);
	}
	void* const ghostB = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(path));
	const char* const nameC = RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostCNameWT : defaultGhostCName;
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), m_finalLevels == 0 ? "levels\\%s\\%s" : "finallevels\\%s\\%s",
			GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory, nameC);
	}
	void* const ghostC = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(path));
	const char* const nameD = RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? defaultGhostDNameWT : defaultGhostDName;
	path[0] = '\0';
	if (GameManager::m_GameConfig.m_pTrack != 0)
	{
		sprintf_s(path, sizeof(path), m_finalLevels == 0 ? "levels\\%s\\%s" : "finallevels\\%s\\%s",
			GameManager::m_GameConfig.m_pTrack->m_pTrackDirectory, nameD);
	}
	void* const ghostD = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(path));
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		SpectreService* const spectre = static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
		if (spectre == 0)
		{
			continue;
		}
		void* const ghosts[4] = { ghostD, ghostC, ghostB, ghostA };
		int slot = 3;
		for (unsigned int g = 0; g < 4; ++g)
		{
			if (spectre->LoadStaff(ghosts[g], slot))
			{
				--slot;
			}
		}
		if (RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT)
		{
			spectre->LoadPersonalBest(RaceHandler::m_pTrack->m_pInfo->m_nameHash, GameManager::m_GameConfig.m_mirrored != 0);
			void* const leaderboard = g_online_spectre_data[0].m_pData;
			if (leaderboard == 0)
			{
				spectre->m_leaderboardSpectres[0].m_recording.m_length = g_online_spectre_data[0].m_time;
			}
			else
			{
				spectre->LoadLeaderboard(leaderboard, 0);
			}
		}
	}
}

// the character file of a racer: <folder><name>\<name>, which exists when its ".cpu.Spc" package does
int MakeCharacterFilename(SlStringT<char> folder, RacerInfo* racer, SlStringT<char>& out)
{
	if (&out != &folder)
	{
		SlStringT<char>::IntAssign(out, folder.m_pData, folder.m_uLength);
	}
	const char* const name = racer->m_pName;
	SlStringT<char>::IntConcat(out, name, SlStringT<char>::IntGetLength(name));
	SlStringT<char>::IntConcat(out, "\\", SlStringT<char>::IntGetLength("\\"));
	SlStringT<char>::IntConcat(out, name, SlStringT<char>::IntGetLength(name));
	SlStringT<char> package(out);
	SlStringT<char>::IntConcat(package, ".cpu", SlStringT<char>::IntGetLength(".cpu"));
	SlStringT<char>::IntConcat(package, ".Spc", SlStringT<char>::IntGetLength(".Spc"));
	return ResourceManager::FileExists(package);
}

// the character file of the racer with that hash, found as the game
// data loader does (GameDataLoader::LoadCharacterFromOneFile) for the first racer
// slot: "Racers\" (or "LocalRacers\" for a local player), then for local data "localcharacters\"
// and "Racers\", and last "characters\".
void GetRacerFilenameFromHash(unsigned int hash, SlStringT<char>& out)
{
	RacerInfo* const racer = GameDatabase::GetRacer(hash);
	if (racer == 0)  // not in the original: a downloaded ghost can name a character this game does not have
	{
		SlStringT<char>::IntAssign(out, "", 0);
		return;
	}
	bool tryLocal = GameManager::m_GameConfig.m_replayMode == EReplayMode_Playing || GameManager::m_GameConfig.IsAllAI() != 0;
	SlStringT<char> folder("Racers\\");
	if (GameManager::m_GameConfig.m_numLocal == 1)
	{
		const int kind = GameManager::m_GameConfig.m_driverTypes[0];
		if (kind != EControlType_AI && kind != EControlType_RemoteAI && kind != EControlType_Remote)
		{
			tryLocal = true;
			SlStringT<char>::IntAssign(folder, "LocalRacers\\", SlStringT<char>::IntGetLength("LocalRacers\\"));
		}
	}
	if (!MakeCharacterFilename(folder, racer, out)
		&& (!tryLocal || (!MakeCharacterFilename(SlStringT<char>("localcharacters\\"), racer, out)
			&& !MakeCharacterFilename(SlStringT<char>("Racers\\"), racer, out))))
	{
		MakeCharacterFilename(SlStringT<char>("characters\\"), racer, out);
	}
}

// the doppelganger character of a racer hash is added to the mode's own resources (once)
void Race_GameTypeHotLap::LoadSpectreResource(unsigned int racerHash)
{
	if (m_resourcesToLoad == 0)
	{
		return;
	}
	SlStringT<char> file;
	GetRacerFilenameFromHash(racerHash, file);
	if (file.m_uLength == 0)  // not in the original
	{
		return;
	}
	m_resources.AddResource(file, eResourceType_SumoEngine, false);
	m_resourcesLoaded = 0;
}

// the lap and split records start over
void Race_GameTypeHotLap::Reset()
{
	ResetLaps();
	m_staffGhostRacer = -1;
	m_raceMessageSent = 0;
	m_allSucceeded = 0;
	m_timing = 0;
	for (unsigned int racer = 0; racer < 10; ++racer)
	{
		m_nearest[racer] = kNoLimit;
		m_laps[racer] = 0;
		m_fraction[racer] = 0.0f;
	}
	m_doppelgangerCharacter = 0;
	m_doppelgangerExtra = 0;
	ResetSplitTimes(-1);
}

// RaceEventInterface. The start event (0x8EC0DABB) gives the racer its weapon 0x16 and starts
// the timing and the spectre's navigation object. A finished lap (0x01CCDCF9, once the
// racer has started) also gives the weapon; outside the world tour the recording ends (an empty
// one makes the lap 599.999) and tutorial 30 is shown. A photo finish under a tenth of a second
// comes off the lap, which is written out for "saveghosts", counted, and the
// race ends on the last allowed lap. The HUD shows the lap against the target (0x6D
// with the staff time, or 0x6A with the best); the lap may earn "Vyse The Legend" (under the
// sticker criteria in hundredths) and, when recorded and a new best (or the value there is set), becomes
// the player's ghost and personal best (with its announcer shout, saved when it beats the profile).
// In the world tour the lap must beat the staff time: then the racer finishes first (the others
// fifth, all completed), else "Play_LapBad" (a shout within a second) and, on the last lap, it
// finishes fourth. Elsewhere beating the staff ghost moves the level on past every staff time it
// beats (stored in the profile; "SUMO Wrestled", a shout at the last), beating the leaderboard
// ghost and the friend times (ten of 0x84 bytes: time, name) shows each, and with
// every staff ghost beaten the track is marked and "Yokozuna" given when
// every listed track (50) is. The lap then becomes the previous one, and the ghosts start over.
void Race_GameTypeHotLap::RaceEventInterface(int racerIndex, int event, int, void*)
{
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer == 0)
	{
		return;
	}
	SpectreService* const spectre = static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
	Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
	if (spectre == 0)
	{
		return;
	}
	switch (event)
	{
	case kRaceEvent_LapDone:
	{
		if (m_started[racerIndex] == 0)
		{
			return;
		}
		if (inventory != 0)
		{
			inventory->AddWeapon(kWPN_BOOST, 0, 0, 0, 1);
		}
		int recorded = 1;
		if (RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT)
		{
			spectre->StopRecording();
			recorded = spectre->EndRecord();
			if (recorded == 0)
			{
				m_lapRecords[racerIndex][eLapTime_Current] = 599.999f;
			}
			if (racer->m_pUser != 0)
			{
				racer->m_pUser->ActivateTutorial(TUTORIAL_HOT_LAP_WT_2, 6.0f, 0);
			}
		}
		if (m_fraction[racerIndex] > 0.0f && static_cast<double>(m_fraction[racerIndex]) < 0.1f)
		{
			if (recorded != 0)
			{
				m_lapRecords[racerIndex][eLapTime_Current] = m_lapRecords[racerIndex][eLapTime_Current] - m_fraction[racerIndex];
			}
			m_fraction[racerIndex] = 0.0f;
		}
		spectre->WriteDataToDisk(RaceHandler::m_pTrack->m_pInfo->m_nameHash, m_lapRecords[racerIndex][eLapTime_Current]);
		++m_laps[racerIndex];
		m_nearest[racerIndex] = kNoLimit;
		m_fraction[racerIndex] = 0.0f;
		const int laps = m_laps[racerIndex];
		const bool lastLap = 0 < m_lives && laps == m_lives;
		float& best = m_lapRecords[racerIndex][eLapTime_Best];
		const float lapTime = m_lapRecords[racerIndex][eLapTime_Current];
		float target = best;
		if (m_staffLevel < kNumStaff)
		{
			target = spectre->GetStaffTime(m_staffLevel);
		}
		if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
		{
			const HUD::MsgParam shown[3] = { HUD::MsgParam(lapTime), HUD::MsgParam(target), HUD::MsgParam(lastLap ? -1 : laps) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_WT_SET_TEXT, racer->m_view, shown, 3);
		}
		else
		{
			const HUD::MsgParam shown[3] = { HUD::MsgParam(lapTime), HUD::MsgParam(best), HUD::MsgParam(lastLap ? -1 : laps) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_SET_TEXT, racer->m_view, shown, 3);
		}
		if (m_lapRecords[racerIndex][eLapTime_Current] < m_lapRecords[racerIndex][eLapTime_Session])
		{
			m_lapRecords[racerIndex][eLapTime_Session] = m_lapRecords[racerIndex][eLapTime_Current];
		}
		if (m_stickers[racerIndex] != 0
			&& m_lapRecords[racerIndex][eLapTime_Current] < static_cast<float>(m_stickerCriteria) / 100.0f)
		{
			if (racer->m_pUser != 0)
			{
				GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Vyse The Legend", 1, 0);
			}
			m_stickers[racerIndex] = 0;
		}
		if (recorded != 0 && (m_lapRecords[racerIndex][eLapTime_Current] < best || best < 0.0f || m_UpdateAlways != 0))
		{
			best = m_lapRecords[racerIndex][eLapTime_Current];
			spectre->UpdateDoppelgangerCharacter();
			spectre->SwapBuffers();
			if (RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT)
			{
				Announcer::PlayAnnouncerShout(HASH_New_PersonalBest, 1, 0, 2000);
				if (g_ASNProfile != 0)
				{
					const bool mirrored = GameManager::m_GameConfig.m_mirrored != 0;
					const unsigned int track = RaceHandler::m_pTrack->m_pInfo->m_nameHash;
					float saved = 0.0f;
					const bool haveSaved = g_ASNProfile->GetGhostTime(track, saved, mirrored) != 0;
					const RacerInfo* const info = racer->m_pRacerInfo;
					if (info != 0 && (!haveSaved || m_lapRecords[racerIndex][eLapTime_Current] < saved))
					{
						spectre->SavePersonalBest(track, m_lapRecords[racerIndex][eLapTime_Current], info->m_hash, mirrored);
					}
				}
			}
		}
		if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
		{
			const float staff = spectre->GetStaffTime(m_staffLevel);
			if (!(m_lapRecords[racerIndex][eLapTime_Current] < staff))
			{
				if (m_lapRecords[racerIndex][eLapTime_Current] - staff < 1.0f)
				{
					Announcer::PlayAnnouncerShout(HASH_SoClose, 1, 0, 2000);
				}
				RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_LapBad"), 0, 0);
				if (lastLap)
				{
					SlDebugPrintfNoLevel("Adding Racer %u finisher. RaceEventInterface().\n", racerIndex);
					RaceHandler::AddFinisher(racerIndex, eFinishReason_Failed);
					Completed(racerIndex);
				}
			}
			else
			{
				Announcer::PlayAnnouncerShout(HASH_Beat_Target, 1, 0, 2000);
				m_allSucceeded = 1;
				SlDebugPrintfNoLevel("Adding Racer %u finisher. RaceEventInterface().\n", racerIndex);
				RaceHandler::AddFinisher(racerIndex, eFinishReason_Finished);
				Completed(racerIndex);
				for (int other = 0; other < RaceHandler::m_iNumActiveRacers; ++other)
				{
					if (other != racerIndex)
					{
						SlDebugPrintfNoLevel("Adding Racer %u finisher. RaceEventInterface().\n", racerIndex);
						RaceHandler::AddFinisher(other, eFinishReason_Beaten);
						Completed(other);
					}
				}
			}
		}
		else
		{
			if (m_staffLevel < kNumStaff && m_lapRecords[racerIndex][eLapTime_Current] < spectre->GetStaffTime(m_staffLevel))
			{
				racer->HandleScoringMessage(HASH_Score_EndingTimeattackBeatghost, 0, 1);
				ShowBeatenMessage(GetSpectreStaffName(racer), racerIndex);
				spectre->EndStaffPlayback(static_cast<int>(m_staffLevel));
				++m_staffLevel;
				if (g_ASNProfile != 0)
				{
					const TrackInfo* const trackInfo = RaceHandler::m_pTrack->m_pInfo;
					const bool mirrored = GameManager::m_GameConfig.m_mirrored != 0;
					while (m_staffLevel < kNumStaff)
					{
						const float staffTime = mirrored ? trackInfo->m_staffGhostTimesMirrored[m_staffLevel] : trackInfo->m_staffGhostTimes[m_staffLevel];
						if (staffTime < m_lapRecords[racerIndex][eLapTime_Current])
						{
							break;
						}
						ShowBeatenMessage(GetSpectreStaffName(racer), racerIndex);
						racer->HandleScoringMessage(HASH_Score_EndingTimeattackBeatghost, 0, 1);
						++m_staffLevel;
					}
					g_ASNProfile->WriteGhostStaffLevel(trackInfo->m_nameHash, m_staffLevel, mirrored);
				}
				if (racer->m_pUser != 0)
				{
					GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "SUMO Wrestled", 1, 0);
				}
				if (m_staffLevel == kNumStaff)
				{
					Announcer::PlayAnnouncerShout(HASH_Beat_Sumo, 1, 0, 20000);
				}
			}
			if (m_leaderboardGhost < 1 && m_lapRecords[racerIndex][eLapTime_Current] < spectre->GetLeaderboardTime(m_leaderboardGhost))
			{
				ShowBeatenMessage(GetSpectreLeaderboardName(racer), racerIndex);
				const int rank = static_cast<int>(g_online_spectre_data[m_leaderboardGhost].m_rank);
				if (rank == 1)
				{
					Announcer::PlayAnnouncerShout(HASH_New_WorldRecord, 1, 0, 20000);
				}
				else if (rank <= 10)
				{
					Announcer::PlayAnnouncerShout(HASH_TopTen_Score, 1, 0, 20000);
				}
				while (m_leaderboardGhost < 1 && !(m_lapRecords[racerIndex][eLapTime_Current] > spectre->GetLeaderboardTime(m_leaderboardGhost)))
				{
					++m_leaderboardGhost;
				}
			}
			if (m_friendLevel < kNumFriends && m_lapRecords[racerIndex][eLapTime_Current] < g_online_friend_times[m_friendLevel].m_time)
			{
				ShowBeatenMessage(g_online_friend_times[m_friendLevel].m_name, racerIndex);
				++m_friendLevel;
				while (m_friendLevel < kNumFriends)
				{
					if (g_online_friend_times[m_friendLevel].m_time < m_lapRecords[racerIndex][eLapTime_Current])
					{
						if (0.0f < g_online_friend_times[m_friendLevel].m_time)
						{
							break;
						}
					}
					else if (0.0f < g_online_friend_times[m_friendLevel].m_time)
					{
						ShowBeatenMessage(g_online_friend_times[m_friendLevel].m_name, racerIndex);
					}
					++m_friendLevel;
				}
				if (m_friendLevel == kNumFriends)
				{
					Announcer::PlayAnnouncerShout(HASH_Beat_Friends, 1, 0, 20000);
				}
			}
			if (m_staffLevel == kNumStaff)
			{
				TrackInfo* const trackInfo = RaceHandler::m_pTrack->m_pInfo;
				if (GameManager::m_GameConfig.m_mirrored != 0)
				{
					trackInfo->m_staffGhostsBeatenMirrored = true;
				}
				else
				{
					trackInfo->m_staffGhostsBeaten = true;
				}
				if (racer->m_pUser != 0)
				{
					bool all = true;
					for (unsigned int t = 0; t < kNumTracks; ++t)
					{
						const TrackInfo* const track = GameDatabase::GetTrackFromIndex(t);
						if (track != 0 && track->m_availableInFrontEnd && track->m_arena == 0 && track->m_dlcPack == 0)
						{
							all = all && (track->m_staffGhostsBeaten || track->m_staffGhostsBeatenMirrored);
						}
					}
					if (all)
					{
						GameManager::ms_pSE_RTTI_SINGLETON->ModifySticker(racer->m_pUser, "Yokozuna", 1, 0);
					}
				}
			}
		}
		m_lapRecords[racerIndex][eLapTime_Previous] = m_lapRecords[racerIndex][eLapTime_Current];
		m_lapRecords[racerIndex][eLapTime_Current] = 0.0f;
		if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
		{
			if (!lastLap && m_allSucceeded == 0)
			{
				spectre->StartStaffPlayback(m_staffLevel);
			}
			ResetSplitTimes(racerIndex);
		}
		else
		{
			if (m_staffLevel < kNumStaff)
			{
				spectre->StartStaffPlayback(m_staffLevel);
			}
			if (m_leaderboardGhost == 0)
			{
				spectre->StartLeaderboardPlayback(0);
			}
			spectre->StartRecord(m_Frequency);
			spectre->StartPlayback();
			ResetSplitTimes(racerIndex);
		}
		break;
	}
	case static_cast<int>(HASH_StartRace):
		if (inventory != 0)
		{
			inventory->AddWeapon(kWPN_BOOST, 0, 0, 0, 1);
		}
		m_timing = 1;
		m_spectreTracker.m_navObjectInfo.Setup(eNavObjectType_Racer, 1.5f, -20.0f, 300.0f, NavObjectInfo::kFlag_HasVelocity | NavObjectInfo::kKind_SameLine |
			NavObjectInfo::kClass_High | NavObjectInfo::kFlag_Level1, 100.0f);
		break;
	}
}

// 0x007984F0 folded on PC with Race_GameTypeCheckpointChallenge::UpdateCurrentPositions
void Race_GameTypeHotLap::UpdateCurrentPositions(RacePosition* positions)
{
	Race_GameTypeBase::UpdateCurrentPositions(positions);
}

void Race_GameTypeHotLap::StartActual(int racerIndex)
{
	m_started[racerIndex] = 1;
	Racer* const racer = RaceHandler::GetCar(racerIndex);
	ConjureGhosts();
	SpectreService* const spectre = static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
	if (spectre == 0)
	{
		return;
	}
	if (RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT)
	{
		spectre->StartRecord(m_Frequency);
	}
	if (m_staffLevel < kNumStaff)
	{
		spectre->StartStaffPlayback(m_staffLevel);
	}
	if (RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT)
	{
		spectre->StartPlayback();
		const unsigned int leaderboard = m_leaderboardGhost;
		if (leaderboard < 1)
		{
			spectre->StartLeaderboardPlayback(static_cast<int>(leaderboard));
		}
	}
}

void Race_GameTypeHotLap::UpdateSplitTimes(Racer* racer, float time)
{
	if (time < 5.0f || RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT || m_timing == 0)
	{
		return;
	}
	HotLapSplits& splits = m_splits[racer->m_index];
	const int ownOpen = splits.m_own[1] < 0.0f;
	const int ghostOpen = splits.m_ghost[1] < 0.0f;
	int crossed = 0;
	SpectreService* const spectre = static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
	if (spectre != 0)
	{
		SlSimdMath::SlVector4 position;
		position = spectre->m_staffSpectres[m_staffLevel].m_model.m_position;
		const unsigned int staffRacer = spectre->m_staffSpectres[m_staffLevel].m_model.m_model;
		if (staffRacer != m_staffGhostRacer)
		{
			PickRacingLineForSpectre(staffRacer, position);
			m_staffGhostRacer = staffRacer;
		}
		const float length = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
		if (length != m_trackLength)
		{
			m_trackLength = length;
		}
		if (ghostOpen)
		{
			NavRacingLineTracker* const tracker = &m_spectreTracker;
			tracker->UpdatePosition(position, 0);
			const float dist = tracker->GetTrackDist();
			const float fraction = dist / m_trackLength;
			for (int i = 0; i < 2; ++i)
			{
				if (splits.m_ghost[i] < 0.0f)
				{
					if (fraction > static_cast<float>(static_cast<double>(i + 1) * 0.33333334f))
					{
						splits.m_ghost[i] = time;
						crossed = 1;
					}
					break;
				}
			}
		}
	}
	if (ownOpen)
	{
		NavRacingLineTracker* const tracker = &racer->m_lineTracker;
		tracker->UpdatePosition(racer->GetPhysPosition(), 0);
		const float dist = tracker->GetTrackDist();
		const float fraction = dist / m_trackLength;
		for (int i = 0; i < 2; ++i)
		{
			if (splits.m_own[i] < 0.0f)
			{
				if (fraction > static_cast<float>(static_cast<double>(i + 1) * 0.33333334f))
				{
					splits.m_own[i] = time;
					crossed = 1;
				}
				break;
			}
		}
	}
	if (!crossed)
	{
		return;
	}
	for (int i = 1; i >= 0; --i)
	{
		if (splits.m_shown[i] == 0 && splits.m_own[i] > 0.0f && splits.m_ghost[i] > 0.0f)
		{
			if (splits.m_own[i] < splits.m_ghost[i])
			{
				RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_SplitPos"), 0, 0);
			}
			else
			{
				RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_SplitNeg"), 0, 0);
			}
			const HUD::MsgParam times[3] = { HUD::MsgParam(splits.m_own[i]), HUD::MsgParam(splits.m_ghost[i]), HUD::MsgParam(-1) };
			if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_WT_SET_TEXT, racer->m_view, times, 3);
			}
			else
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_SET_TEXT, racer->m_view, times, 3);
			}
			splits.m_shown[i] = 1;
			break;
		}
	}
}

Race_GameTypeHotLap::Race_GameTypeHotLap()
{
	m_resourcesLoaded = 0;
	m_resourcesToLoad = 1;
	Init();
}

Race_GameTypeHotLap::~Race_GameTypeHotLap()
{
	void* const data = g_online_spectre_data[0].m_pData;
	if (data != 0)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		g_pGlobalAllocator->Free(data, 1);
		g_online_spectre_data[0].m_pData = 0;
	}
	m_resources.UnloadResources();
	m_resources.ClearResourceList();
}

void Race_GameTypeHotLap::LoadedInit()
{
	Race_GameTypeBase::LoadedInit();
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
	{
		void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheet));
		if (data != 0)
		{
			ExcelData excel;
			const char* sheet = "HotLapWT_1_Tuning";
			const int event = GetWTEventId();
			if (event != -1)
			{
				sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
			}
			const unsigned int difficulty = static_cast<unsigned int>(GetWtEventDiff());
			excel.Load(data);
			PopulateSetup(&excel, sheet, difficulty);
			m_staffLevel = difficulty;
			LoadSpectreResource(m_doppelgangerCharacter);
		}
	}
	else
	{
		m_doppelgangerCharacter =
			GameManager::m_GameConfig.m_mirrored != 0 ? RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_staffCharsMirrored[0]
				: RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo->m_staffChars[0];
		LoadSpectreResource(m_doppelgangerCharacter);
	}
	m_stickerCriteria = GameManager::ms_pSE_RTTI_SINGLETON->GetStickerCriteria("Vyse The Legend");
	const TrackInfo* const track = RaceHandler::m_pWorld->m_pTrackManager->m_pTrack->m_pInfo;
	const bool vyseTrack = track != 0 && track->m_nameHash == HASH_skiesofarcadia;
	const unsigned int racers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int i = 0; i < racers; ++i)
	{
		m_stickers[i] = 0;
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer == 0)
		{
			continue;
		}
		if (RaceHandler::m_pCurrentGame->m_mode != HASH_HotLapWT)
		{
			SpectreService* const spectre = static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
			if (spectre != 0 && spectre->LoadPersonalBest(RaceHandler::m_pTrack->m_pInfo->m_nameHash, GameManager::m_GameConfig.m_mirrored != 0) && i == 0
				&& spectre->m_ownSpectre.m_recording.m_characterHash != 0)
			{
				LoadSpectreResource(spectre->m_ownSpectre.m_recording.m_characterHash);
			}
			const void* const ghost = g_online_spectre_data[0].m_pData;
			if (ghost != 0)
			{
				// the fetched ghost's racer, from its recording's header
				const unsigned int ghostRacer = static_cast<const ZeitgeistFileHeader*>(ghost)->m_characterHash;
				m_doppelgangerExtra = ghostRacer;
				LoadSpectreResource(ghostRacer);
			}
		}
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && racer->m_pUser != 0
			&& racer->m_pRacerInfo->m_hash == HASH_vyse && vyseTrack)
		{
			m_stickers[i] = 1;
		}
	}
	if (m_resourcesToLoad != 0)
	{
		m_resources.StartLoadResources();
	}
	m_resourcesToLoad = 0;
}

void Race_GameTypeHotLap::ModeUpdate(float deltaTime)
{
	if (m_resourcesLoaded == 0 && m_resources.IsLoaded())
	{
		ChangeDoppelgangerCharacter();
		m_resourcesLoaded = 1;
	}
	if (RaceHandler::m_eRaceSituation != eRaceSituation_Racing && RaceHandler::m_eRaceSituation != eRaceSituation_Countdown)
	{
		return;
	}
	bool sent = false;
	const unsigned int racers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int i = 0; i < racers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer == 0)
		{
			continue;
		}
		float* const lap = m_lapRecords[i];
		float& nearest = m_nearest[i];
		RacerStats* const stats = racer->m_pRacerStats;
		const bool started = m_started[i] != 0;
		if (!started && stats != 0 && stats->m_checkpoint == 0)
		{
			StartActual(static_cast<int>(i));
		}
		if (stats != 0)
		{
			const float behind = stats->GetCurrentTrackDistance(1) < 0.0f ? 0.0f : stats->GetDistanceFromStartFinishLineMetres();
			const float ahead = stats->GetCurrentTrackDistance(1) < 0.0f ? kNoLimit : stats->GetDistanceToStartFinishLineMetres();
			if (ahead < nearest)
			{
				nearest = ahead;
			}
			else if (nearest < 10.0f && behind < 10.0f)
			{
				const float frame = SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
				const float span = nearest + behind;
				m_fraction[i] = frame - behind / span * frame;
			}
		}
		if (m_started[i] != 0)
		{
			lap[eLapTime_Current] = deltaTime + lap[eLapTime_Current];
		}
		if (lap[eLapTime_Current] > kMaxLapTime)
		{
			lap[eLapTime_Current] = kMaxLapTime;
		}
		const float lapTime = lap[eLapTime_Current];
		const float bestLap = lap[eLapTime_Best];
		if (racer->m_view != Racer::kNoView && RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
		{
			SpectreService* const spectre = static_cast<SpectreService*>(racer->m_services.GetService(ServiceHash_SPECTRESERVICE));
			if (m_raceMessageSent == 0)
			{
				if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
				{
					const Doppelganger& staff = spectre->m_staffSpectres[m_staffLevel].m_model;
					RacerInfo* const info = staff.m_pRacer;
					const unsigned int icon = info != 0 ? info->GetMiniMapIcon(staff.m_model) : 0;
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_WT_SHOW, racer->m_view, 0, 0);
					const HUD::MsgParam icons[2] = { HUD::MsgParam(racer->GetBigIconHash()), HUD::MsgParam(static_cast<int>(icon)) };
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_WT_SET_ICONS, racer->m_view, icons, 2);
				}
				else
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_SHOW, racer->m_view, 0, 0);
				}
				sent = true;
			}
			else
			{
				const float target = RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT ? spectre->GetStaffTime(m_staffLevel) : bestLap;
				const HUD::MsgParam times[4] = { HUD::MsgParam(bestLap), HUD::MsgParam(target), HUD::MsgParam(bestLap), HUD::MsgParam(lapTime) };
				if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_WT_SET_TIMES, racer->m_view, times, 4);
				}
				else
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIME_ATTACK_SET_TIMES, racer->m_view, times, 4);
				}
			}
		}
		const int control = racer->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			UpdateSplitTimes(racer, lap[eLapTime_Current]);
		}
	}
	if (sent)
	{
		m_raceMessageSent = 1;
	}
	if (m_laps[0] <= 0 || RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
	{
		return;
	}
	::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->GetMasterPadUser();
	if (user == 0)
	{
		return;
	}
	const unsigned int devices = static_cast<unsigned int>(SlInput::m_Gamepad->size());
	const unsigned int pad = user->m_device;
	if (devices == 0 || devices <= pad)
	{
		return;
	}
	SlInputDevice* const device = (*SlInput::m_Gamepad)[pad];
	if (device == 0)
	{
		return;
	}
	if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_pressed & SlGamepadButton_Y) != 0)
	{
		user->FindMyRacer()->m_pRacerStats->m_finished = 1;   // the retry request
	}
}
