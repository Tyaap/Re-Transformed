#pragma once
#include "SlCore/Common/SlStringT.h"
#include "eResourceType.h"
#include "list"

class DynamicGameLoader;
class RacerInfo;
class ResourceList;
class TrackInfo;
struct ResourceName;
struct sGameFile;

class GameDataLoader
{
public:
	static ResourceList s_AudioResources;  // 0x00BD6E08
	static ResourceList s_CarResources;  // 0x00BD6DFC
	static ResourceList s_CharacterIconResources;  // 0x00BD6E04
	static ResourceList s_DynamicResources;  // 0x00BD6E1C
	static ResourceList s_DynamicUIResources;  // 0x00BD6E20
	static ResourceList s_GameResources;  // 0x00BD6DF8
	static ResourceList s_TrackResources;  // 0x00BD6E00
	static ResourceName m_DriverPath[100];  // 0x00BDD288
	static SlStringT<char> m_GameModePath;  // 0x00BD6E44
	static std::list<DynamicGameLoader*> m_GatherDynamicResourceList;  // 0x00BD6E10
	static SlStringT<char> m_NavData;  // 0x00BD6E64
	static SlStringT<char> m_TrackPath;  // 0x00BD6E24
	static ResourceName m_animPath[100][4];  // 0x00BDA088
	static int m_bLoadingDynamicResources;  // 0x00BD6DB0
	static int m_bUsingFinalLevels;  // 0x00BD6DB4
	// not in the original: settings.xml's modellevel 2 and 3, every car from LocalRacers\ (the lone player's detailed models)
	// and the full track, split screen too
	static bool ms_bestModels;
	static ResourceName m_carPath[100][4];  // 0x00BD6E88
	static ResourceName m_transformEffectPath[100];  // 0x00BDDF08
	static ResourceList s_NavResources;  // 0x00BD6E0C
	static void AddGameResources(sGameFile* table, ResourceList* list);
	static void StartLoadDynamicUIResources();  // 0x0072BBA0
	static bool IsLoadedDynamicUIResources();  // 0x0072BBB0
	static bool IsLoadingDynamicUIResources();  // 0x0072BBC0
	static void RemoveDynamicUIResources();  // 0x0072BBD0
	static void LoadTransformEffect(RacerInfo* racer, int index);  // 0x0072BBE0
	static void Reset();  // 0x0072BC70
	static void UnloadGameResources();  // 0x0072BD10
	static void AddDynamicResource(const char* name, eResourceType type);  // 0x0072BD60
	static void AddDynamicUIResource(const char* name, eResourceType type);  // 0x0072BE10
	static void CreateVehicleAudioSet(RacerInfo*, int, const char* bank);  // 0x0072BEC0
	static void LoadVehicleAudio(RacerInfo* racer, int index);  // 0x0072BFF0
	static void LoadTrack(TrackInfo* track);  // 0x0072C0E0
	static void LoadCharacterFromOneFile(int index, RacerInfo* racer, bool checkAvatar);  // 0x0072CD20
	static int IsLoadingFinished();  // 0x0072CFB0
	static void LoadGameResources();  // 0x0072D090
};
