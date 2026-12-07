
#include "GameConfig.h"
#include "GameDatabase.h"

#include "SlCore/Common/SlStringT.h"
#include <stdio.h>
#include "Libraries/Race/Source/GameManager.h"

#include <new>
#include <stdlib.h>
#include <vector>
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlScenePSSMTask.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The set up of the next race: the event, the track, the number of cars, ten car slots (character, driver type where 7 / 9
// are computer drivers, team) and the replay mode.
// Members are read raw.
// AddTrack: the track is the one of that hash, else "DefaultTrack" (whose two name pointers are set to one name); the
// track keeps whether it is mirrored. CompleteGrid fills the grid with AI "avatar" cars up to the event's car count (or
// the other car count, when set), at most the event's AI count (or the other AI count when set).
// AddCar: a car joins the grid (at most 10, or 8 when the game manager's flag is set, for the named form) with its racer
// record, control type and flag; AI cars count in the AI count, local players in the local count. A racer that is not in
// the database gets a copy of the "DefaultRacer" record in the car's slot (0x360 bytes apart); the named form also builds
// the slot's character paths (0x500 bytes per car, 0x40 per path) and points the record's name at the plain name.
// The free places of the grid go to computer drivers with these names, as far as the names reach.

namespace
{
	const int kNumSlots = 10;
}

char g_GameConfig_DefaultTrackText[64];                                      // 0x00BCC4F0

RacerInfo g_GameConfig_CarRacerInfo[10];                                // 0x00BCC578
char g_GameConfig_RacerPaths[10][0x500];                            // 0x00BC92F0

void GameConfig::Reset()
{
	for (int i = 0; i < 4; ++i)
	{
		m_games[i] = 0;
	}
	m_game = 0;
	m_numLapsOverride = -1;
	m_limit = -1;
	m_missing = -1;
	m_startValue = -1;
	m_useTrackGames = 1;
	m_difficulty = 1;
	this->m_aiDifficulty = 1;
	for (int i = 0; i < kNumSlots; ++i)
	{
		this->m_driverTypes[i] = EControlType_AI;
	}
	for (int i = 0; i < kNumSlots; ++i)
	{
		m_pRacerInfo[i] = 0;
		this->m_teams[i] = -1;
	}
	m_numCars = 0;
	m_numAI = 0;
	m_numLocal = 0;
	this->m_secondaryScreenUser = -1;
	m_pEvent = 0;
	m_pTrack = 0;
	m_replayMode = EReplayMode_None;
	m_mirrored = 0;
}

int GameConfig::SetEventInfo(const SlStringT<char>& name)
{
	EventInfo* const event = GameDatabase::GetEvent(name);
	if (event == 0)
	{
		return 0;
	}
	m_pEvent = event;
	return 1;
}

int GameConfig::SetEventInfo(unsigned int id)
{
	EventInfo* const event = GameDatabase::GetEvent(id);
	if (event == 0)
	{
		return 0;
	}
	m_pEvent = event;
	return 1;
}

void GameConfig::SetReplayMode(EReplayMode mode)
{
	m_replayMode = mode;
}

int GameConfig::IsAllAI()
{
	for (int i = 0; i < m_numCars; ++i)
	{
		const int type = this->m_driverTypes[i];
		if (type != EControlType_AI && type != EControlType_RemoteAI)
		{
			return 0;
		}
	}
	return 1;
}

void GameConfig::AddTrack(unsigned int hash, bool mirrored)
{
	TrackInfo* track = GameDatabase::GetTrack(hash);
	if (track == 0)
	{
		const SlStringT<char> name("DefaultTrack");
		track = GameDatabase::GetTrack(name.AsChar());
		if (track != 0)
		{
			track->m_pTrackEntity = g_GameConfig_DefaultTrackText;
			track->m_pTrackDirectory = g_GameConfig_DefaultTrackText;
		}
	}
	m_pTrack = track;
	m_mirrored = mirrored ? 1 : 0;
}

void GameConfig::CompleteGrid()
{
	const SlStringT<char> avatar("avatar");
	const EventInfo* const event = m_pEvent;
	int missing = event->m_maxRacers;
	if (0 < m_missing)
	{
		missing = m_missing;
	}
	missing -= m_numCars;
	int limit = event->m_maxAIRacers;
	if (m_limit >= 0)
	{
		limit = m_limit;
	}
	if (0 < missing)
	{
		if (limit < missing)
		{
			missing = limit;
		}
		for (; 0 < missing; --missing)
		{
			AddCar(avatar, EControlType_AI, 0);
		}
	}
}

void GameConfig::AddCar(const SlStringT<char>& name, EControlTypes type, unsigned int flag)
{
	int maxCars = 10;
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_fewerCars != 0)
	{
		maxCars = 8;
	}
	if (m_numCars >= maxCars)
	{
		return;
	}
	RacerInfo* info = GameDatabase::GetRacer(name.AsChar());
	if (info == 0)
	{
		// the default racer's record copied into the car's slot; the name lives to the end
		const SlStringT<char> defaultName("DefaultRacer");
		info = GameDatabase::GetRacer(defaultName.AsChar());
		if (info != 0)
		{
			g_GameConfig_CarRacerInfo[m_numCars] = *info;
			info = &g_GameConfig_CarRacerInfo[m_numCars];
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x000, "Characters\\%s", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x040, "Characters\\%s\\Models", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x080, "Characters\\%s\\Animations", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x0C0, "%sCar", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x100, "%sBoat", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x140, "%sPlane", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x180, "%sTransform", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x1C0, "%s", name.AsChar());
			sprintf(g_GameConfig_RacerPaths[m_numCars] + 0x200, "%sAnims", name.AsChar());
			info->m_pName = g_GameConfig_RacerPaths[m_numCars] + 0x1C0;
		}
	}
	m_pRacerInfo[m_numCars] = info;
	m_driverTypes[m_numCars] = static_cast<int>(type);
	m_carFlags[m_numCars] = flag;
	if (type == EControlType_AI)
	{
		++m_numAI;
	}
	else
	{
		const int kind = m_driverTypes[m_numCars];
		if (kind != EControlType_AI && kind != EControlType_RemoteAI && kind != EControlType_Remote)
		{
			++m_numLocal;
		}
	}
	++m_numCars;
}

void GameConfig::AddCar(unsigned int hash, EControlTypes type, unsigned int flag)
{
	if (m_numCars >= 10)
	{
		return;
	}
	RacerInfo* info = GameDatabase::GetRacer(hash);
	if (info == 0)
	{
		const SlStringT<char> defaultName("DefaultRacer");
		info = GameDatabase::GetRacer(defaultName.AsChar());
		if (info != 0)
		{
			g_GameConfig_CarRacerInfo[m_numCars] = *info;
			info = &g_GameConfig_CarRacerInfo[m_numCars];
		}
	}
	m_pRacerInfo[m_numCars] = info;
	m_driverTypes[m_numCars] = static_cast<int>(type);
	m_carFlags[m_numCars] = flag;
	if (type == EControlType_AI)
	{
		++m_numAI;
	}
	else
	{
		const int kind = m_driverTypes[m_numCars];
		if (kind != EControlType_AI && kind != EControlType_RemoteAI && kind != EControlType_Remote)
		{
			++m_numLocal;
		}
	}
	++m_numCars;
}

// the four weapon effect definitions (m_weaponFxDefs) are destroyed as an array, last first
RacerInfo::~RacerInfo()
{
}

GameConfig::GameConfig()
{
	m_unknown104 = 1.0f;
	m_forceRaceComplete = 0;
	m_allEventsSucceed = 0;
	m_debugOneLapRace = 0;
	m_forcedPlayerPosition = 0;
	m_debugFruitMachineAward = 0;
	m_testAllStarPower = 0;
	m_forceSplitScreenFiles = 0;
	m_splitScreenRender = 0;
	m_games[0] = 0;
	m_games[1] = 0;
	m_games[2] = 0;
	m_games[3] = 0;
	m_game = 0;
	m_numLapsOverride = -1;
	m_limit = -1;
	m_missing = -1;
	m_useTrackGames = 1;
	m_difficulty = 1;
	m_aiDifficulty = 1;
	m_startValue = -1;
	Reset();
}

// The four weapon effect definitions (m_weaponFxDefs) constructed as an array, with the string
// constructor and destructor.
RacerInfo::RacerInfo()
{
}

void GameConfig::AddTrack(const SlStringT<char>& name, bool mirrored)
{
	TrackInfo* track = GameDatabase::GetTrack(name.AsChar());
	if (track == 0)
	{
		const SlStringT<char> fallback("DefaultTrack");
		track = GameDatabase::GetTrack(fallback.AsChar());
		if (track != 0)
		{
			sprintf(g_GameConfig_DefaultTrackText, "%s", name.AsChar());
			track->m_pTrackEntity = g_GameConfig_DefaultTrackText;
			track->m_pTrackDirectory = g_GameConfig_DefaultTrackText;
		}
	}
	m_pTrack = track;
	m_mirrored = mirrored ? 1 : 0;
	g_GameModeHash = track->m_nameHash;
}

void GameConfig::CompleteGrid(::std::vector<SlStringT<char> >& names)
{
	const EventInfo* const event = m_pEvent;
	int missing = event->m_maxRacers;
	if (0 < m_missing)
	{
		missing = m_missing;
	}
	missing -= m_numCars;
	int limit = event->m_maxAIRacers;
	if (-1 < m_limit)
	{
		limit = m_limit;
	}
	if (0 < missing)
	{
		if (limit < missing)
		{
			missing = limit;
		}
		const int available = static_cast<int>(names.size());
		if (available < missing)
		{
			missing = available;
		}
		for (int i = 0; i < missing; ++i)
		{
			AddCar(names[i], EControlType_AI, 0);
		}
	}
}
