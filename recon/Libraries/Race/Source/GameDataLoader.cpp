// Builds and loads the resource lists of a race: the track (finallevels\ or Levels\, its split
// screen "_ss" variant, the navigation file, the game mode data and assets), the racers' audio
// banks and transform effects, the fixed game / weapon / audio lists (tables of 0x28-byte
// entries ending with a zero type) and the dynamic lists filled while racing.
//
// Guessed: the names of the unnamed statics (lists and
// file names below), ResourceName, the k* constants.

#include "GameConfig.h"
#include "GameDataLoader.h"
#include "GameDatabase.h"
#include "GameInfo.h"
#include "Libraries/Navigation/Common/Source/NavUtils.h"

#include "ResourceList.h"
#include "ResourceManager.h"
#include "SeCore/Common/SeApp.h"
#include "SlFile/Common/SlFile.h"

#include "VehicleAudioInfo.h"
#include "GameEventTypeHashes.h"
#include "sGameFile.h"
#include <string.h>
#include "ResourceName.h"
#include <list>
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include <new>
#include <stdlib.h>
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the race user interface scenes every race loads
sGameFile g_GameDataLoader_GameResourceTable[6] =
{
	{ ::eResourceType_SumoTool, "ui\\frontend\\PostRaceStrings\\PostRaceStrings" },
	{ ::eResourceType_SumoTool, "ui\\frontend\\countdown_screen\\countdown_screen" },
	{ ::eResourceType_SumoTool, "ui\\frontend\\reset\\reset" },
	{ ::eResourceType_SumoTool, "ui\\frontend\\hud_elements\\hud_elements" },
	{ ::eResourceType_SumoTool, "ui\\frontend\\ScoringMovesText\\ScoringMovesText" },
	{ ::eResourceType_None, "" },
};    // 0x00B78EC0
// the audio banks every race loads
sGameFile g_GameDataLoader_AudioResourceTable[5] =
{
	{ ::eResourceType_SoundBank, "ASN_Track_Common.bnk" },
	{ ::eResourceType_SoundBank, "ASN_Weapons.bnk" },
	{ ::eResourceType_SoundBank, "ASN_Global_Vehicles.bnk" },
	{ ::eResourceType_SoundBank, "AS_Global.bnk" },
	{ ::eResourceType_None, "" },
};    // 0x00B78FB0
// the weapon assets (when their folders exist)
sGameFile g_GameDataLoader_WeaponResourceTable[3] =
{
	{ ::eResourceType_SumoEngine, "weapons\\weapons" },
	{ ::eResourceType_SumoEngine, "genericfx\\genericfx" },
	{ ::eResourceType_None, "" },
};    // 0x00B79078
ResourceList GameDataLoader::s_GameResources;            // 0x00BD6DF8
ResourceList GameDataLoader::s_CarResources;             // 0x00BD6DFC
ResourceList GameDataLoader::s_TrackResources;           // 0x00BD6E00
ResourceList GameDataLoader::s_CharacterIconResources;   // 0x00BD6E04
ResourceList GameDataLoader::s_AudioResources;           // 0x00BD6E08
ResourceList GameDataLoader::s_NavResources;             // 0x00BD6E0C
// the loaders that gather their resources once the level's own are in (DynamicGameLoader.inl)
std::list<DynamicGameLoader*> GameDataLoader::m_GatherDynamicResourceList;           // 0x00BD6E10
ResourceList GameDataLoader::s_DynamicResources;         // 0x00BD6E1C
ResourceList GameDataLoader::s_DynamicUIResources;       // 0x00BD6E20
SlStringT<char> GameDataLoader::m_TrackPath;             // 0x00BD6E24
SlStringT<char> GameDataLoader::m_GameModePath;              // 0x00BD6E44
SlStringT<char> GameDataLoader::m_NavData;               // 0x00BD6E64
ResourceName GameDataLoader::m_carPath[100][4];     // 0x00BD6E88
int GameDataLoader::m_bLoadingDynamicResources;                                       // 0x00BD6DB0
int GameDataLoader::m_bUsingFinalLevels;                                          // 0x00BD6DB4

ResourceName GameDataLoader::m_animPath[100][4];    // 0x00BDA088

ResourceName GameDataLoader::m_DriverPath[100];         // 0x00BDD288

ResourceName GameDataLoader::m_transformEffectPath[100];       // 0x00BDDF08

namespace
{
	const unsigned int kMode_Swag = 0x08F27C02;
}

void GameDataLoader::StartLoadDynamicUIResources()
{
	s_DynamicUIResources.StartLoadResources();
}

bool GameDataLoader::IsLoadedDynamicUIResources()
{
	return s_DynamicUIResources.IsLoaded();
}

bool GameDataLoader::IsLoadingDynamicUIResources()
{
	return s_DynamicUIResources.IsLoading();
}

void GameDataLoader::RemoveDynamicUIResources()
{
	s_DynamicUIResources.UnloadResources();
}

void GameDataLoader::LoadTransformEffect(RacerInfo* racer, int index)
{
	const char* const effect = racer->m_pTransformEffect;
	if (strcmp(effect, "(none)") != 0)
	{
		SlStringT<char>& name = m_transformEffectPath[index].name;
		name = "GenericFx\\";
		name += racer->m_pTransformEffect;
		s_CarResources.AddResource(name, ::eResourceType_SumoEngine, false);
	}
}

void GameDataLoader::Reset()
{
	s_GameResources.ClearResourceList();
	s_CarResources.ClearResourceList();
	s_TrackResources.ClearResourceList();
	s_CharacterIconResources.ClearResourceList();
	s_AudioResources.ClearResourceList();
	m_TrackPath.Clear();
	m_NavData.Clear();
	for (int racer = 0; racer < 100; ++racer)
	{
		m_DriverPath[racer].name.Clear();
		m_transformEffectPath[racer].name.Clear();
		for (int i = 0; i < 4; ++i)
		{
			m_carPath[racer][i].name.Clear();
			m_animPath[racer][i].name.Clear();
		}
	}
}

void GameDataLoader::UnloadGameResources()
{
	s_DynamicResources.UnloadResources();
	s_DynamicUIResources.UnloadResources();
	s_CharacterIconResources.UnloadResources();
	s_AudioResources.UnloadResources();
	s_GameResources.UnloadResources();
	s_CarResources.UnloadResources();
	s_TrackResources.UnloadResources();
	Reset();
}

void GameDataLoader::AddDynamicResource(const char* name, ::eResourceType type)
{
	s_DynamicResources.AddResource(SlStringT<char>(name), type, false);
}

void GameDataLoader::AddDynamicUIResource(const char* name, ::eResourceType type)
{
	s_DynamicUIResources.AddResource(SlStringT<char>(name), type, false);
}

void GameDataLoader::CreateVehicleAudioSet(RacerInfo*, int, const char* bank)
{
	if (SlStringT<char>("(unknown)") == bank)
	{
		return;
	}
	SlStringT<char> file(bank);
	file += ".bnk";
	s_AudioResources.AddResource(file, ::eResourceType_SoundBank, false);
}

// a local racer gets the full engine set, a remote / computer one the light one
void GameDataLoader::LoadVehicleAudio(RacerInfo* racer, int index)
{
	const CharacterVOInfo* const voice = GameDatabase::GetCharacterVO(racer->m_hash);
	const VehicleAudioInfo* const audio = GameDatabase::GetVehicleAudio(racer->m_hash);
	int local = 1;
	if (g_GameConfig.m_driverTypes[index] == EControlType_AI || g_GameConfig.m_driverTypes[index] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[index] == EControlType_Remote)
	{
		local = 0;
	}
	if (voice != 0)
	{
		CreateVehicleAudioSet(racer, index, voice->m_soundBank);
	}
	if (audio == 0)
	{
		return;
	}
	if (local != 0)
	{
		CreateVehicleAudioSet(racer, index, audio->m_pTransformBank);
	}
	CreateVehicleAudioSet(racer, index, local != 0 ? audio->m_pCarSoundBank : audio->m_pCarSoundBankAI);
	CreateVehicleAudioSet(racer, index, local != 0 ? audio->m_pBoatSoundBank : audio->m_pBoatSoundBankAI);
	CreateVehicleAudioSet(racer, index, local != 0 ? audio->m_pPlaneSoundBank : audio->m_pPlaneSoundBankAI);
}

void GameDataLoader::LoadTrack(TrackInfo* track)
{
	int splitScreen = 1;
	if (g_GameConfig.m_numLocal <= 1 && SeApp::ms_pSingleton->m_settings.m_splitScreen == 0)
	{
		splitScreen = 0;
	}
	splitScreen |= g_GameConfig.m_forceSplitScreenFiles;

	// finallevels\<folder>\<file>, or Levels\ when the final version is not there
	SlStringT<char> folder("finallevels\\");
	m_TrackPath.Clear();
	m_TrackPath += folder;
	m_TrackPath += track->m_pTrackDirectory;
	m_TrackPath += "\\";
	m_TrackPath += track->m_pTrackEntity;
	SlStringT<char> trackFile(m_TrackPath);
	trackFile += ".cpu";
	trackFile += ".Spc";
	SlStringT<char> unused("");
	if (!ResourceManager::FileExists(trackFile))
	{
		folder = "Levels\\";
		m_TrackPath.Clear();
		m_TrackPath += folder;
		m_TrackPath += track->m_pTrackDirectory;
		m_TrackPath += "\\";
		m_TrackPath += track->m_pTrackEntity;
	}
	else
	{
		m_bUsingFinalLevels = 1;
	}
	if (splitScreen != 0)
	{
		SlStringT<char> splitFile(m_TrackPath);
		splitFile += "_ss";
		splitFile += ".cpu";
		splitFile += ".Spc";
		splitFile.SetToLower();
		if (ResourceManager::FileExists(splitFile))
		{
			m_TrackPath += "_ss";
		}
	}

	// <folder>\<folder>[_rr].<platform nav extension>
	m_NavData.Clear();
	m_NavData += folder;
	m_NavData += track->m_pTrackDirectory;
	m_NavData += "\\";
	m_NavData += track->m_pTrackDirectory;
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_RingRace)
	{
		m_NavData += "_rr";
	}
	m_NavData += ".";
	m_NavData += NavUtils::GetPlatformNavExtension();
	if (ResourceManager::FileExists(m_NavData))
	{
		s_NavResources.AddResource(m_NavData);
	}
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		s_TrackResources.AddResource(m_TrackPath, ::eResourceType_SumoEngine, false);
	}

	SlStringT<char> trackBank(track->m_pSoundBank);
	trackBank += ".bnk";
	s_AudioResources.AddResource(trackBank);
	SlStringT<char> ambientBank(track->m_pLiquid);
	ambientBank += ".bnk";
	s_AudioResources.AddResource(ambientBank);

	// Gamemodes\GameModeData\<mode>\<track>_Data\<track>_Data
	SlStringT<char> trackName(track->m_pTrackDirectory);
	SlStringT<char> modeName(g_GameConfig.m_pEvent->m_pName);
	modeName.Replace("Network", "");
	m_GameModePath.Clear();
	if (track->m_arena == 0)
	{
		if (RaceHandler::m_pCurrentGame->m_subMode == kMode_Swag)
		{
			modeName = "Swag";
		}
		if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
		{
			modeName = "HotLap";
		}
		m_GameModePath += "Gamemodes\\GameModeData\\";
	}
	else
	{
		// an arena shares the data of its base name (up to the last '_')
		if (RaceHandler::m_pCurrentGame->m_subMode == kMode_Swag)
		{
			modeName = "Swag";
		}
		m_GameModePath += "Gamemodes\\GameModeData\\";
		trackName.SetChopAfterLast('_', 1);
	}
	m_GameModePath += modeName;
	m_GameModePath += "\\";
	m_GameModePath += trackName;
	m_GameModePath += "_Data\\";
	m_GameModePath += trackName;
	m_GameModePath += "_Data";
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		SlStringT<char> modeFile(m_GameModePath);
		if (splitScreen != 0)
		{
			SlStringT<char> splitFile(modeFile);
			splitFile += "_ss";
			splitFile += ".cpu";
			splitFile += ".Spc";
			splitFile.SetToLower();
			if (ResourceManager::FileExists(splitFile))
			{
				modeFile += "_ss";
			}
		}
		modeFile += ".cpu";
		modeFile += ".Spc";
		if (ResourceManager::FileExists(modeFile))
		{
			s_TrackResources.AddResource(m_GameModePath, ::eResourceType_SumoEngine, false);
		}
	}

	// Gamemodes\GameModeAssets\<mode>_Assets\<mode>_Assets
	const unsigned int mode = RaceHandler::m_pCurrentGame->m_mode;
	if (mode == HASH_Overtake)
	{
		modeName = "OvertakeDestruction";
	}
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLap ||
		RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
	{
		modeName = "TimeAttack";
	}
	if (RaceHandler::m_pCurrentGame->m_mode == HASH_BattleRace)
	{
		modeName = "BattleArena";
	}
	m_GameModePath.Clear();
	m_GameModePath += "Gamemodes\\GameModeAssets\\";
	m_GameModePath += modeName;
	m_GameModePath += "_Assets\\";
	m_GameModePath += modeName;
	m_GameModePath += "_Assets";
	if (SeApp::ms_pSingleton->m_settings.m_toolMode == 0)
	{
		SlStringT<char> assetsFile(m_GameModePath);
		assetsFile += ".cpu";
		assetsFile += ".Spc";
		if (ResourceManager::FileExists(assetsFile))
		{
			s_TrackResources.AddResource(m_GameModePath, ::eResourceType_SumoEngine, false);
		}
	}
}

void GameDataLoader::LoadCharacterFromOneFile(int index, RacerInfo* racer, bool checkAvatar)
{
	bool tryLocal = g_GameConfig.m_replayMode == EReplayMode_Playing || g_GameConfig.IsAllAI() != 0;
	SlStringT<char> folder("Racers\\");
	if (g_GameConfig.m_numLocal == 1)
	{
		const int kind = g_GameConfig.m_driverTypes[index];
		if (kind != EControlType_AI && kind != EControlType_RemoteAI && kind != EControlType_Remote)
		{
			tryLocal = true;
			SlStringT<char>::IntAssign(folder, "LocalRacers\\", SlStringT<char>::IntGetLength("LocalRacers\\"));
		}
	}
	if (checkAvatar && racer->m_hash == Hash("avatar"))
	{
		tryLocal = false;
	}
	SlStringT<char>& file = m_carPath[index][0].name;
	if (!MakeCharacterFilename(folder, racer, file)
		&& (!tryLocal || (!MakeCharacterFilename(SlStringT<char>("localcharacters\\"), racer, file)
			&& !MakeCharacterFilename(SlStringT<char>("Racers\\"), racer, file))))
	{
		MakeCharacterFilename(SlStringT<char>("characters\\"), racer, file);
	}
	m_DriverPath[index].name = file;
	s_CarResources.AddResource(file, ::eResourceType_SumoEngine, false);
	LoadVehicleAudio(racer, index);
	LoadTransformEffect(racer, index);
}

// once everything else is in, the pending objects are told and the dynamic list starts loading; finished
// when that list is loaded too
int GameDataLoader::IsLoadingFinished()
{
	int loaded;
	if (!s_GameResources.IsLoaded() || !s_CarResources.IsLoaded() ||
		!s_TrackResources.IsLoaded() || !s_AudioResources.IsLoaded() ||
		(s_NavResources.GetSize() != 0 && s_NavResources.IsLoaded() == 0))
	{
		loaded = 0;
	}
	else
	{
		loaded = 1;
		if (m_bLoadingDynamicResources == 0)
		{
			for (std::list<DynamicGameLoader*>::iterator it = m_GatherDynamicResourceList.begin(); it != m_GatherDynamicResourceList.end(); ++it)
			{
				(*it)->GatherResources();
			}
			s_DynamicResources.StartLoadResources();
			m_bLoadingDynamicResources = 1;
		}
	}
	const int dynamicLoaded = s_DynamicResources.IsLoaded();
	return loaded != 0 && dynamicLoaded != 0;
}

// adds every entry of a resource table until a zero type (to the game resources when no list is given)
void GameDataLoader::AddGameResources(::sGameFile* table, ResourceList* list)
{
	if (list == 0)
	{
		list = &s_GameResources;
	}
	for (unsigned int i = 0; table[i].m_type != ::eResourceType_None; ++i)
	{
		list->AddResource(table[i].m_name.m_text, table[i].m_type, false);
	}
}

// RemovePending takes a loader out of the pending list (std::list::remove); AddPending puts a new one
// at its end
void GameDataLoader_RemovePending(DynamicGameLoader* loader)
{
	GameDataLoader::m_GatherDynamicResourceList.remove(loader);
}

void GameDataLoader::LoadGameResources()
{
	m_bUsingFinalLevels = 0;
	LoadTrack(g_GameConfig.m_pTrack);

	// avatars: the character file depends on whether both local and other avatars race
	bool remoteAvatar = false;
	bool localAvatar = false;
	for (int i = 0; i < g_GameConfig.m_numCars; ++i)
	{
		if (g_GameConfig.m_pRacerInfo[i]->m_hash == Hash("avatar"))
		{
			if (!(g_GameConfig.m_driverTypes[i] == EControlType_AI || g_GameConfig.m_driverTypes[i] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[i] == EControlType_Remote))
			{
				localAvatar = true;
			}
			else if (g_GameConfig.m_driverTypes[i] == EControlType_Remote || g_GameConfig.m_driverTypes[i] == EControlType_RemoteAI || g_GameConfig.m_driverTypes[i] == EControlType_AI)
			{
				remoteAvatar = true;
			}
		}
	}
	for (int i = 0; i < g_GameConfig.m_numCars; ++i)
	{
		LoadCharacterFromOneFile(i, g_GameConfig.m_pRacerInfo[i], remoteAvatar && localAvatar);
	}
	AddGameResources(g_GameDataLoader_GameResourceTable, &s_GameResources);

	// the weapon effects only when both data folders exist (the development layout)
	if (m_bUsingFinalLevels == 0)
	{
		if (SlFile::DoesDirectoryExist(SlStringT<char>("data\\weapons")) &&
			SlFile::DoesDirectoryExist(SlStringT<char>("data\\genericfx")))
		{
			AddGameResources(g_GameDataLoader_WeaponResourceTable, &s_GameResources);
		}
	}
	AddGameResources(g_GameDataLoader_AudioResourceTable, &s_AudioResources);
	m_bLoadingDynamicResources = 0;
	s_NavResources.StartLoadResources();
	s_TrackResources.StartLoadResources();
	s_CarResources.StartLoadResources();
	s_GameResources.StartLoadResources();
	s_AudioResources.StartLoadResources();
}

void GameDataLoader_AddPending(DynamicGameLoader* loader)
{
	GameDataLoader::m_GatherDynamicResourceList.push_back(loader);
}
