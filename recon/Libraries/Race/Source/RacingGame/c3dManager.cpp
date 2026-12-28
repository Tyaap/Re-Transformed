#include "Libraries/Race/Source/MayaCamera.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "c3dManager.h"
#include "SeCore/Common/SeNodeRelease.h"
#include "SeSceneGraph/Common/SeSceneGraphCache.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeRender/Common/SeWindow.h"
#include "cFrontEndManager.h"
#include "SeCore/Common/SePtr.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "Libraries/Race/Source/ResourceManager.h"
#include "SlCore/Common/SlStringT.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "SeRender/Common/SeCamera.h"
#include "Libraries/Race/Source/Frontend/cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/Frontend/cWorldTourChapterSelect.h"
#include "Libraries/Race/Source/Frontend/cWorldTourSelectEvent.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "SeAudio_Wwise/Common/SeAudio_Wwise_Event_Node.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "SeCore/Common/SeCreateNode.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Movie/Source/MoviePlayer2.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlModel/Common/SlModel.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlSampler.h"
#include "SlRender/Common/SlTexture.h"
#include "SeCore/Common/SeTArray.h"
#include "SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeRender/Common/SeEntity.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlResourceDatabase/Common/SlResourceDatabase.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include <math.h>
#include <float.h>

// The front end's 3D world: the islands (an asset table of 0x3E entries: entity name, animator name, display name and location
// hash; their root nodes and audio objects), the island camera and the navigation animation.
// Members: the camera, the playing camera animation stream, whether the island camera is on, the island shown and the next, the
// navigation animation stream, its state and direction, the asset in view, and the audio state (1 stop, 2 reset, 4 restart).

struct c3dManagerAssetEntry
{
	const char* m_entity;
	const char* m_animator;
	const char* m_displayName;
	unsigned int m_location;
};

// The materials the front end can change. A row names the material and the trophy model it is on (no model:
// any model) and is given its slot in that model by OnMapMaterialSlots; no slot until then.
struct c3dManagerMaterialRow
{
	unsigned int m_materialHash;
	unsigned int m_modelHash;
	unsigned int m_slot;
};

// SetAssetMaterial's render task: the model's material slot takes the material,
// if the model has that slot. The record is the task's copy (12 bytes); the material reference it
// names is the caller's, which keeps it while queueing.

struct c3dManagerSetMaterialTaskData
{
	SlModel* m_pModel;
	SlMaterial2* m_pMaterial;
	unsigned int m_slot;
};

// SetAssetTexture's render task: the material's sampler with the name takes the texture. The record is
// the task's copy (12 bytes).

struct c3dManagerSetTextureTaskData
{
	SlMaterial2* m_pMaterial;
	unsigned int m_samplerName;
	SlTexture* m_pTexture;
};

// Not in the original: the zoom (PlayNavigationZoomAnimation) last started, the tick it started at and whether it was
// playing at the last update (c3dManager::Update)
static const SeInstanceAnimationStreamNode* g_c3dManager_zoomStream = 0;
static unsigned int g_c3dManager_zoomTick = 0;
static bool g_c3dManager_zoomPlayed = false;

// an asset's island audio: its event instance, the fade towards silence (0 for the island nearest
// the listener) and the obstruction last given to the sound engine
struct c3dManagerAssetAudio
{
	c3dManagerAssetAudio()  // 0x00741B20
	{
		m_pInstance = 0;
		m_fade = 0.0f;
		m_volume = 0.0f;
	}

	SePtr<SeAudio_Wwise_Event_InstanceNode> m_pInstance; // +0x0
	float m_fade; // +0x8
	float m_volume; // +0xC
};

namespace
{
	c3dManagerAssetEntry gAssetInfo[c3dManager::kNumAssets] =
	{
		{ "se_entity_afterburner_arena", 0, "Arena Afterburner", Hash("arena_afterburner_ld") },
		{ "se_entity_hotd_arena", 0, "Arena House Of The Dead", Hash("arena_houseofthedead_ld") },
		{ "se_entity_jsr_arena", 0, "Arena Jet Set Radio", Hash("arena_jetsetradio_ld") },
		{ "se_entity_monkeyball_arena", 0, "Arena Monkey Ball", Hash("arena_monkeyball_ld") },
		{ "se_entity_starlightcarnival_arena", 0, "Arena Starlight Carnival", Hash("arena_starlightcarnival_ld") },
		{ "se_entity_afterburner", 0, "AfterBurner", Hash("afterburner") },
		{ "se_entity_allstarfinale", 0, "All Star Finale", Hash("asnfinale") },
		{ "se_entity_billyhatcher", 0, "Billy Hatcher", Hash("billyhatcher") },
		{ "se_entity_burning_rangers", 0, "Burning Rangers", Hash("burningrangers") },
		{ "se_entity_classic_a", 0, "Classic A - Casino Park Easy", Hash("classic_a") },
		{ "se_entity_classic_b", 0, "Classic B - Jet Set Radio Easy", Hash("classic_b") },
		{ "se_entity_classic_c", 0, "Classic C - Death Egg (DLC)", Hash("classic_c") },
		{ "se_entity_classic_d", 0, "Classic D - Samba Easy", Hash("classic_d") },
		{ "se_entity_goldenaxe", 0, "Golden Axe", Hash("goldenaxe") },
		{ "se_entity_houseofthedead", 0, "House Of The Dead", Hash("houseofthedead") },
		{ "se_entity_jetsetradio", 0, "Jet Set Radio", Hash("jetsetradio") },
		{ "se_entity_monkeyball", 0, "Monkey Ball", Hash("monkeyball") },
		{ "se_entity_nights", 0, "Nights", Hash("nights") },
		{ "se_entity_outrun", 0, "OutRun", 0 },
		{ "se_entity_panzerdragoon", 0, "Panzer Dragoon", Hash("panzerdragoon") },
		{ "se_entity_samba", 0, "Samba Di Amigo", Hash("samba") },
		{ "se_entity_seasidehill", 0, "Seaside Hill (New)", Hash("seasidehill2") },
		{ "se_entity_shinobi", 0, "Shinobi", Hash("shinobi") },
		{ "se_entity_skiesofarcadia", 0, "Skies Of Arcadia", Hash("skiesofarcadia") },
		{ "se_entity_skysanctuary", 0, "Sky Sanctuary", Hash("skysanctuary") },
		{ "se_entity_starlightcarnival", 0, "Starlight Carnival", Hash("starlightcarnival") },
		{ "se_entity_suntrophy", 0, 0, 0 },
		{ "se_entity_blizzardtrophy", 0, 0, 0 },
		{ "se_entity_lavatrophy", 0, 0, 0 },
		{ "se_entity_geartrophy", 0, 0, 0 },
		{ "se_entity_moontrophy", 0, 0, 0 },
		{ "se_entity_galaxytrophy", 0, 0, 0 },
		{ "se_entity_gptrophy01", 0, 0, 0 },
		{ "se_entity_gptrophy02", 0, 0, 0 },
		{ "se_entity_gptrophy03", 0, 0, 0 },
		{ "se_entity_gptrophy04", 0, 0, 0 },
		{ "se_entity_gptrophy05", 0, 0, 0 },
		{ "se_entity_amigo", "se_animator_amigo", "Amigo", 0 },
		{ "se_entity_avatar", "se_animator_avatar", "Avatar", 0 },
		{ "se_entity_danicapatrick", "se_animator_danicapatrick", "Danica Patrick", 0 },
		{ "se_entity_eggman", "se_animator_eggman", "Dr. Eggman", 0 },
		{ "se_entity_gilius", "se_animator_gilius", "Gilius", 0 },
		{ "se_entity_gum", "se_animator_gum", "Gum", 0 },
		{ "se_entity_joemusashi", "se_animator_joemusashi", "Joe Musashi", 0 },
		{ "se_entity_realnights", "se_animator_realnights", "NiGHTS", 0 },
		{ "se_entity_pudding", "se_animator_pudding", "Pudding", 0 },
		{ "se_entity_realreala", "se_animator_realreala", "Reala", 0 },
		{ "se_entity_segasam", "se_animator_segasam", "AGES", 0 },
		{ "se_entity_shadow", "se_animator_shadow", "Shadow", 0 },
		{ "se_entity_vyse", "se_animator_vyse", "Vyse", 0 },
		{ "se_entity_mii", "se_animator_mii", "MeeMee", 0 },
		{ "se_entity_fruitmachine", 0, 0, 0 },
		{ "se_entity_unlock_padlock", "se_animator_unlock_padlock", 0, 0 },
		{ "se_entity_character_unlock_island", "se_animator_character_unlock_island", 0, 0 },
		{ "se_entity_mod_unlock_island", 0, 0, 0 },
		{ "BlueSky", 0, 0, 0 },
		{ "SnowSky", 0, 0, 0 },
		{ "VolcanoSky", 0, 0, 0 },
		{ "IndustrialSunsetSky", 0, 0, 0 },
		{ "CityLightsSky", 0, 0, 0 },
		{ "SpaceSky", 0, 0, 0 },
		{ "PodiumSky", 0, 0, 0 }
	};  // 0x00B7B398

	const char kTrophySun[] = "assets/default/frontend/trophies/scenes/suntrophy.mb:se_entity_suntrophy|se_animator_suntrophy|se_locator_effects|se_entity_suntrophy.model";
	const char kTrophyBlizzard[] = "assets/default/frontend/trophies/scenes/blizzardtrophy.mb:se_entity_blizzardtrophy|se_animator_blizzardtrophy|se_locator_effects|se_entity_blizzardtrophy.model";
	const char kTrophyLava[] = "assets/default/frontend/trophies/scenes/lavatrophy.mb:se_entity_lavatrophy|se_animator_lavatrophy|se_locator_effects|se_entity_lavatrophy.model";
	const char kTrophyGear[] = "assets/default/frontend/trophies/scenes/geartrophy.mb:se_entity_geartrophy|se_animator_geartrophy|se_locator_effects|se_entity_geartrophy.model";
	const char kTrophyMoon[] = "assets/default/frontend/trophies/scenes/moontrophy.mb:se_entity_moontrophy|se_animator_moontrophy|se_locator_effects|se_entity_moontrophy.model";
	const char kTrophyGalaxy[] = "assets/default/frontend/trophies/scenes/galaxytrophy.mb:se_entity_galaxytrophy|se_animator_galaxytrophy|se_locator_effects|se_entity_galaxytrophy.model";
	const char kTrophyGrandPrix1[] = "assets/default/frontend/trophies/scenes/gptrophy_1.mb:se_entity_gptrophy01|se_animator_gptrophy01|se_locator_effects|se_entity_gptrophy01.model";
	const char kTrophyGrandPrix2[] = "assets/default/frontend/trophies/scenes/gptrophy_2.mb:se_entity_gptrophy02|se_animator_gptrophy02|se_locator_effects|se_entity_gptrophy02.model";
	const char kTrophyGrandPrix3[] = "assets/default/frontend/trophies/scenes/gptrophy_3.mb:se_entity_gptrophy03|se_animator_gptrophy03|se_locator_effects|se_entity_gptrophy03.model";
	const char kTrophyGrandPrix4[] = "assets/default/frontend/trophies/scenes/gptrophy_4.mb:se_entity_gptrophy04|se_animator_gptrophy04|se_locator_effects|se_entity_gptrophy04.model";
	const char kTrophyGrandPrix5[] = "assets/default/frontend/trophies/scenes/gptrophy_5.mb:se_entity_gptrophy05|se_animator_gptrophy05|se_locator_effects|se_entity_gptrophy05.model";

	SePtr<SeGraphNode> gAssetNodes[c3dManager::kNumAssets];  // 0x00BDF870  (anonymous namespace gAssetNodes; constructed at start-up)
	c3dManagerAssetAudio gAudioNodes[c3dManager::kNumAssets];  // 0x00BDFA60  (constructed at start-up)
	const char* gFe3dFileName = "frontend\\fe3d\\fe3d";   // 0x00B7B350  "frontend\fe3d\fe3d"
	const char* gFlyThruCameraEntityNode = "se_entity_island_mainscreen_cam_%01d"; // 0x00B7B354
	const char* gFlyThruCameraAnimatorNode = "se_animator_island_mainscreen_cam_%01d"; // 0x00B7B358
	const char* gFlyThruCameraCameraNode = "se_camera_island_mainscreen_%01d_cam"; // 0x00B7B35C

	const char* gNavigationLocator1 = "se_locator_position_01";   // 0x00B7B360
	const char* gNavigationLocator2 = "se_locator_position_02";     // 0x00B7B364
	const char* gLightingNode = "Lighting";                  // 0x00B7B368  "Lighting"

	const unsigned int kLocatorsPerSet = 9;

	const int kNumRecolourableAssets = 55;

	c3dManagerMaterialRow gMaterials[156] =
	{
		{ FnvHashString("materials/trophies/trophy_coin_hologram.dae:trophy_coin_hologram.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram_02.dae:trophy_coin_hologram_02.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram.dae:trophy_coin_hologram.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram_02.dae:trophy_coin_hologram_02.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram.dae:trophy_coin_hologram.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram_02.dae:trophy_coin_hologram_02.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram.dae:trophy_coin_hologram.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram_02.dae:trophy_coin_hologram_02.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram.dae:trophy_coin_hologram.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram_02.dae:trophy_coin_hologram_02.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram.dae:trophy_coin_hologram.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_hologram_02.dae:trophy_coin_hologram_02.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass.dae:trophy_coin_glass.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_glass_02.dae:trophy_coin_glass_02.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal.dae:trophy_coin_metal.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_metal_02.dae:trophy_coin_metal_02.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar.dae:trophy_coin_allstar.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/trophy_coin_allstar_02.dae:trophy_coin_allstar_02.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/suntrophy_base.dae:suntrophy_base.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/suntrophy_ringmat.dae:suntrophy_ringmat.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/suntrophy_base_hologram.dae:suntrophy_base_hologram.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/suntrophy_ringmat_hologram.dae:suntrophy_ringmat_hologram.material"), FnvHashString(kTrophySun), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/blizzardtrophy_base.dae:blizzardtrophy_base.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/blizzardtrophy_base_hologram.dae:blizzardtrophy_base_hologram.material"), FnvHashString(kTrophyBlizzard), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/lavatrophy_base.dae:lavatrophy_base.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/lavatrophy_lava.dae:lavatrophy_lava.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/lavatrophy_base_hologram.dae:lavatrophy_base_hologram.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/lavatrophy_lava_hologram.dae:lavatrophy_lava_hologram.material"), FnvHashString(kTrophyLava), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/geartrophy_base.dae:geartrophy_base.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/geartrophy_base_hologram.dae:geartrophy_base_hologram.material"), FnvHashString(kTrophyGear), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/moontrophy_base.dae:moontrophy_base.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/moontrophy_base_hologram.dae:moontrophy_base_hologram.material"), FnvHashString(kTrophyMoon), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/galaxytrophy_base.dae:galaxytrophy_base.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/galaxytrophy_base_hologram.dae:galaxytrophy_base_hologram.material"), FnvHashString(kTrophyGalaxy), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_base_mirror.dae:gptrophy01_base_mirror.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_top_mirror.dae:gptrophy01_top_mirror.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_base_hologram.dae:gptrophy01_base_hologram.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_top_hologram.dae:gptrophy01_top_hologram.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_base_bronze.dae:gptrophy01_base_bronze.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_top_bronze.dae:gptrophy01_top_bronze.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_base_silver.dae:gptrophy01_base_silver.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_top_silver.dae:gptrophy01_top_silver.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_base_gold.dae:gptrophy01_base_gold.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_top_gold.dae:gptrophy01_top_gold.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_base_iridium.dae:gptrophy01_base_iridium.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy01_top_iridium.dae:gptrophy01_top_iridium.material"), FnvHashString(kTrophyGrandPrix1), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_base_mirror.dae:gptrophy02_base_mirror.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_top_mirror.dae:gptrophy02_top_mirror.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_base_hologram.dae:gptrophy02_base_hologram.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_top_hologram.dae:gptrophy02_top_hologram.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_base_bronze.dae:gptrophy02_base_bronze.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_top_bronze.dae:gptrophy02_top_bronze.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_base_silver.dae:gptrophy02_base_silver.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_top_silver.dae:gptrophy02_top_silver.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_base_gold.dae:gptrophy02_base_gold.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_top_gold.dae:gptrophy02_top_gold.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_base_iridium.dae:gptrophy02_base_iridium.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy02_top_iridium.dae:gptrophy02_top_iridium.material"), FnvHashString(kTrophyGrandPrix2), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_base_mirror.dae:gptrophy03_base_mirror.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_top_mirror.dae:gptrophy03_top_mirror.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_base_hologram.dae:gptrophy03_base_hologram.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_top_hologram.dae:gptrophy03_top_hologram.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_base_bronze.dae:gptrophy03_base_bronze.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_top_bronze.dae:gptrophy03_top_bronze.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_base_silver.dae:gptrophy03_base_silver.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_top_silver.dae:gptrophy03_top_silver.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_base_gold.dae:gptrophy03_base_gold.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_top_emerald.dae:gptrophy03_top_emerald.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_base_iridium.dae:gptrophy03_base_iridium.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy03_top_iridium.dae:gptrophy03_top_iridium.material"), FnvHashString(kTrophyGrandPrix3), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_base_mirror.dae:gptrophy04_base_mirror.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_top_mirror.dae:gptrophy04_top_mirror.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_base_hologram.dae:gptrophy04_base_hologram.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_top_hologram.dae:gptrophy04_top_hologram.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_base_bronze.dae:gptrophy04_base_bronze.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_top_bronze.dae:gptrophy04_top_bronze.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_base_silver.dae:gptrophy04_base_silver.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_top_silver.dae:gptrophy04_top_silver.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_base_gold.dae:gptrophy04_base_gold.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_top_gold.dae:gptrophy04_top_gold.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_base_iridium.dae:gptrophy04_base_iridium.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy04_top_iridium.dae:gptrophy04_top_iridium.material"), FnvHashString(kTrophyGrandPrix4), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_base_mirror.dae:gptrophy05_base_mirror.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_top_mirror.dae:gptrophy05_top_mirror.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_base_hologram.dae:gptrophy05_base_hologram.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_top_hologram.dae:gptrophy05_top_hologram.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_base_bronze.dae:gptrophy05_base_bronze.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_top_bronze.dae:gptrophy05_top_bronze.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_base_silver.dae:gptrophy05_base_silver.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_top_silver.dae:gptrophy05_top_silver.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_base_gold.dae:gptrophy05_base_gold.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_top_gold.dae:gptrophy05_top_gold.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_base_iridium.dae:gptrophy05_base_iridium.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/trophies/gptrophy05_top_iridium.dae:gptrophy05_top_iridium.material"), FnvHashString(kTrophyGrandPrix5), 0xFFFFFFFFu },
		{ FnvHashString("materials/unlock/cc_characterunlock.dae:cc_characterunlock.material"), 0, 0xFFFFFFFFu },
		{ FnvHashString("materials/islands/unlockislands/cc_modscreen.dae:cc_modscreen.material"), 0, 0xFFFFFFFFu },
	};  // 0x00B7B778

	// the sampler names the trophy coin materials are given textures through (c3dManager::SetAssetTexture),
	// and the textures: the coins (glass, bronze, silver, gold, all-star; then glass and each metal's three
	// grades), the unlock pictures and the console mods
	unsigned int gSamplers[6] =
	{
		FnvHashString("gAlbedoTexture"),
		FnvHashString("gNormalTexture"),
		FnvHashString("gLitSphere"),
		FnvHashString("gOverlay"),
		FnvHashString("gDiffuseTexture"),
		FnvHashString("gDesaturate")
	};  // 0x00BDFEA4

	unsigned int gTextures[38] =
	{
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_glass_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_bronze_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_silver_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_gold_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_allstar_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_glass_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_bronze01_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_bronze02_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_bronze03_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_silver01_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_silver02_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_silver03_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_gold01_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_gold02_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_gold03_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_allstar01_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_allstar02_diff.tga.texture"),
		FnvHashString("assets/default/frontend/trophies/sourceimages/coin_allstar03_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_amigo_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_avatar_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_danica_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_eggman_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_gilius_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_gum_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_joemusashi_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_nights_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_pudding_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_reala_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_segabot_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_shadow_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_vyse_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/unlock_wii_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/mod_genesis_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/mod_dreamcast_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/mod_saturn_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/mod_allstar_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/mod_arcade_diff.tga.texture"),
		FnvHashString("assets/default/frontend/unlock_islands/sourceimages/mod_ages_diff.tga.texture")
	};  // 0x00BDFEC0

	enum
	{
		kAudio_Stop = 1,
		kAudio_Reset = 2,
		kAudio_Restart = 4
	};

	const float kFadeStep = 0.15f;

	enum
	{
		kAudio_Waiting = 3,
		kAudio_Fading = 5
	};

// The loaded scene's nodes are looked up by name: each asset (its models' materials are mapped to the
// table's slots, and it stays out of the graph until it is wanted), the two navigators and the locators
// of the three islands.

	const char* gFlyThruLocators[3] =
	{
		"se_locator_mainscreen_01_position_%02d",
		"se_locator_mainscreen_02_position_%02d",
		"se_locator_mainscreen_03_position_%02d",
	};  // 0x00B7B36C
}

// The title screen islands are shown or hidden by the front end manager's lights.
void c3dManager::ShowTitleScreenIslands(bool show)
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->SetLights(show);
}

// the asset whose display name is 'name' (0 when none)
unsigned int c3dManager::GetAssetByDisplayName(const char* name)
{
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		const char* const displayName = gAssetInfo[asset].m_displayName;
		if (displayName != 0 && strcmp(displayName, name) == 0)
		{
			return asset;
		}
	}
	return 0;
}

// the asset at the location (a track's location hash; 0 when none)
unsigned int c3dManager::GetAssetByLocation(unsigned int location)
{
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		if (gAssetInfo[asset].m_location == location)
		{
			return asset;
		}
	}
	return 0;
}

// The asset table

c3dManagerAssetInfo c3dManager::GetAssetInfo(unsigned int asset)
{
	c3dManagerAssetInfo info;
	if (static_cast<int>(asset) < static_cast<int>(kNumAssets))
	{
		const c3dManagerAssetEntry* const entry = &gAssetInfo[asset];
		info.m_entity = entry->m_entity;
		info.m_animator = entry->m_animator;
		info.m_displayName = entry->m_displayName;
		info.m_location = entry->m_location;
		return info;
	}
	info.m_entity = 0;
	info.m_animator = 0;
	info.m_displayName = 0;
	info.m_location = 0;
	return info;
}

unsigned int c3dManager::GetMaterialSlot(unsigned int material)
{
	return gMaterials[material].m_slot;
}

void c3dManager::ResetAudio()
{
	m_audioState = kAudio_Reset;
}

void c3dManager::StopAllAudioAndDontRestart()
{
	m_audioState = kAudio_Stop;
}

void c3dManager::RestartAllAudioFromStopDontRestart()
{
	m_audioState = kAudio_Restart;
}

SeInstanceAnimationStreamNode* c3dManager::FindAnimation(SePtr<SeInstanceAnimatorNode>& animator, const char* name)
{
	if (animator.Get() == 0)
	{
		return 0;
	}
	for (SeGraphNode* child = animator->m_pFirstChild.Get(); child != 0; child = child->m_pNextSibling.Get())
	{
		if (!(child->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0))
		{
			continue;
		}
		const char* childName = child->GetName();
		if (strstr(childName, name) != 0)
		{
			return static_cast<SeInstanceAnimationStreamNode*>(child);
		}
	}
	return 0;
}

bool c3dManager::IsCameraAnimating()
{
	const SeInstanceAnimationStreamNode* const stream = m_pCameraStream;
	if (stream != 0)
	{
		return stream->m_playing != 0;
	}
	return 0;
}

bool c3dManager::IsNavigating()
{
	const SeInstanceAnimationStreamNode* const stream = m_navigationAnimation.m_pStream;
	if (stream != 0)
	{
		return stream->m_playing != 0;
	}
	return 0;
}

// takes the asset's root node out of the scene
void c3dManager::DetachAsset(unsigned int asset)
{
	if (asset != kNumAssets && gAssetNodes[asset].Get() != 0)
	{
		gAssetNodes[asset]->RemoveFromGraph(0);
	}
}

SeGraphNode* c3dManager::GetAssetRootNode(unsigned int asset)
{
	if (static_cast<int>(asset) < static_cast<int>(kNumAssets))
	{
		return gAssetNodes[asset].Get();
	}
	return 0;
}

// silences every attached asset's audio
void c3dManager::StopAllAudio()
{
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		if (gAssetNodes[asset].Get() != 0)
		{
			const SeAudio_Wwise_Event_InstanceNode* const audio = gAudioNodes[asset].m_pInstance.Get();
			if (audio != 0 && audio->m_registered != 0)
			{
				SlAudio_Wwise::StopAll(audio->m_gameObject);
			}
		}
	}
}

// every active island audio: full volume, its range and its track's three ambience events
void c3dManager::RestartIslandAudio(bool)
{
	if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->IsInFrontEnd() || MoviePlayer2::IsMovieRunning())
	{
		return;
	}
	const unsigned int unknown = Hash("(unknown)");
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		SeAudio_Wwise_Event_InstanceNode* const audio = gAudioNodes[asset].m_pInstance.Get();
		if (gAssetNodes[asset].Get() == 0 || gAssetInfo[asset].m_displayName == 0 || audio == 0 || audio->m_registered == 0)
		{
			continue;
		}
		gAudioNodes[asset].m_fade = 0.0f;
		gAudioNodes[asset].m_volume = 1.0f;
		for (unsigned int track = 0; track < GameDatabase::m_uNumTracks; ++track)
		{
			const TrackInfo* const info = GameDatabase::GetTrackFromIndex(track);
			const char* const name = info->m_pDisplayName;
			if (name == 0 || strcmp(name, gAssetInfo[asset].m_displayName) != 0 ||
				!(gAssetNodes[asset].Get()->DerivesFrom(SeInstanceNode::m_SE_RTTI) != 0))
			{
				continue;
			}
			SeAudio_Wwise_Event_InstanceNode* const instance = audio;
			instance->m_attenuationOverride = 6000.0f;
			for (unsigned int event = 0; event < 3; ++event)
			{
				const char* const eventName = info->m_pIslandAudio[event];
				if (Hash(eventName) != unknown)
				{
					instance->PostEvent(eventName, 1);
				}
			}
		}
	}
}

void c3dManager::SetupAnimation(ObjectAnimation& held, SePtr<SeInstanceAnimatorNode>& animator, const char* name, bool loop,
	bool once, bool play)
{
	SeInstanceAnimationStreamNode* const stream = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->FindAnimation(animator, name);
	if (held.m_pStream != 0)
	{
		held.m_pStream->Stop();
		held.m_pStream->m_weight = 0.0f;
	}
	if (!play)
	{
		if (stream != 0)
		{
			stream->Stop();
			stream->m_weight = 0.0f;
		}
		return;
	}
	if (stream == 0)
	{
		return;
	}
	stream->Stop();
	stream->m_weight = 1.0f;
	stream->m_speed = 1.0f;
	stream->m_playLooped = once;
	stream->Play(loop ? SeInstanceAnimationStreamNode::PlayType_Forward : SeInstanceAnimationStreamNode::PlayType_Reverse);
	stream->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, SeNodeBaseFlag_Paused);
	stream->OnUpdate();
	held.m_pStream = stream;
}

// an animation of the animator node of that name in the scene
void c3dManager::PlayObjectAnimationOnNode(ObjectAnimation& held, const char* animatorName, const char* name, bool loop, bool once)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	if (root.Get() == 0)
	{
		return;
	}
	SePtr<SeInstanceAnimatorNode> animator(static_cast<SeInstanceAnimatorNode*>(root->FindNodeByName(animatorName).Get()));
	if (animator.Get() != 0)
	{
		SetupAnimation(held, animator, name, loop, once, true);
	}
}

// an animation of the animator node of that name under the given node
void c3dManager::PlayObjectAnimationOnNode(ObjectAnimation& held, const SeGraphNode* node, const char* animatorName, const char* name,
	bool loop, bool once)
{
	if (node == 0)
	{
		return;
	}
	SePtr<SeInstanceAnimatorNode> animator(
		static_cast<SeInstanceAnimatorNode*>(const_cast<SeGraphNode*>(node)->FindNodeByName(animatorName).Get()));
	if (animator.Get() != 0)
	{
		SetupAnimation(held, animator, name, loop, once, true);
	}
}

// every asset but the last ones leaves the scene graph and stops being active
void c3dManager::ResetAssets()
{
	for (unsigned int asset = 0; asset < 55; ++asset)
	{
		if (gAssetNodes[asset].Get() != 0)
		{
			gAssetNodes[asset]->RemoveFromGraph(0);
			gAssetNodes[asset]->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
		}
	}
}

float SeInstanceAnimationStreamNode::GetFraction() const
{
	if ((m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0)
	{
		const SeDefinitionAnimationStreamNode* const animation = static_cast<const SeDefinitionAnimationStreamNode*>(m_pDefinition.Get());
		if (animation != 0)
		{
			const SlAnimation* const data = animation->m_animation.Get();
			if (data != 0)
			{
				const SlAnimDataSumo* const clip = data->m_pHeader;
				if (clip != 0 && clip->m_length != 0.0f)
				{
					return m_time / clip->m_length;
				}
			}
		}
	}
	return 0.0f;
}

void c3dManager::LoadFrontendAssets(ResourceList* list)
{
	if (list == 0)
	{
		const SlStringT<char> package(gFe3dFileName);
		g_pResourceManager->LoadResource(package, eResourceType_SumoEngine, false);
	}
	else
	{
		const SlStringT<char> package(gFe3dFileName);
		list->AddResource(package, eResourceType_SumoEngine, false);
	}
	if (m_pAudioDefinition.Get() == 0)
	{
		m_pAudioDefinition = SeCreateNode<SeAudio_Wwise_Event_DefinitionNode>();
		m_pAudioDefinition->m_simultaneousPlay = 1;
	}
}

// everything LoadFrontendAssets made: the assets and their audio, the navigators and the
// island locators out of the graph, the navigation stopped, the base camera dropped and the
// package unloaded
void c3dManager::UnloadFrontendAssets()
{
	ResetAssets();
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		gAssetNodes[asset] = static_cast<SeGraphNode*>(0);
		gAudioNodes[asset].m_pInstance = static_cast<SeAudio_Wwise_Event_InstanceNode*>(0);
	}
	m_pAudioDefinition = static_cast<SeAudio_Wwise_Event_DefinitionNode*>(0);
	if (m_pNavigatorFrom.Get() != 0)
	{
		SeInstanceEntityNode::FollowJointAtFrameTime(m_pNavigatorFrom.Get(), false);  // not in the original
		m_pNavigatorFrom->RemoveFromGraph(1);
	}
	m_pNavigatorFrom = static_cast<SeGraphNode*>(0);
	if (m_pNavigatorTo.Get() != 0)
	{
		SeInstanceEntityNode::FollowJointAtFrameTime(m_pNavigatorTo.Get(), false);
		m_pNavigatorTo->RemoveFromGraph(1);
	}
	m_pNavigatorTo = static_cast<SeGraphNode*>(0);
	for (int island = 0; island < 3; ++island)
	{
		for (int locator = 0; locator < 9; ++locator)
		{
			SePtr<SeGraphNode>& node = m_islandLocators[island][locator];
			if (node.Get() != 0)
			{
				node->RemoveFromGraph(1);
			}
			node = static_cast<SeGraphNode*>(0);
		}
	}
	if (m_navigationAnimation.m_pStream != 0)
	{
		m_navigationAnimation.m_pStream->Stop();
		m_navigationAnimation.m_pStream = 0;
	}
	// not in the original, which kept the camera's animation: it goes with the package, and Update and the next camera
	// animation would use it after. A custom game's lobby starts its race with one still held.
	if (m_pCameraStream != 0)
	{
		m_pCameraStream->Stop();
		m_pCameraStream = 0;
	}
	g_c3dManager_zoomStream = 0;
	cWorldTourChapterSelect_ForgetAnimations();  // not in the original
	cWorldTourSelectEvent_ForgetAnimations();
	m_pCamera->SetBaseCamera(0);
	m_pCamera->m_pTarget = 0;
	m_pCamera->m_unknown10 = 0;
	m_pCamera->m_flags = 0;
	{
		const SlStringT<char> package(gFe3dFileName);
		g_pResourceManager->UnloadResource(package);
	}
	m_frontEndAssetsLoaded = 0;
}

// the shuffled tracks' islands under the current camera set's locators (up to nine)
void c3dManager::AttachIslands()
{
	unsigned int slot = 0;
	ResetAssets();
	for (std::vector<TrackInfo*>::const_iterator it = m_islands.begin(); it != m_islands.end(); ++it)
	{
		const char* const trackName = (*it)->m_pDisplayName;
		if (trackName == 0)
		{
			continue;
		}
		for (unsigned int asset = 0; asset < kNumAssets; ++asset)
		{
			const char* const displayName = gAssetInfo[asset].m_displayName;
			if (displayName == 0 || gAssetNodes[asset].Get() == 0 || strcmp(trackName, displayName) != 0)
			{
				continue;
			}
			if (m_islandLocators[m_nextIsland][slot].Get() != 0)
			{
				m_islandLocators[m_nextIsland][slot].Get()->AddChildTail(gAssetNodes[asset]);
				gAssetNodes[asset].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
			}
			++slot;
			if (slot == kLocatorsPerSet)
			{
				m_audioState = kAudio_Reset;
				return;
			}
			if (m_islandLocators[m_nextIsland][slot].Get() == 0)
			{
				break;
			}
		}
		if (slot == kLocatorsPerSet || m_islandLocators[m_nextIsland][slot].Get() == 0)
		{
			break;
		}
	}
	m_audioState = kAudio_Reset;
}

// the island camera off (and the islands' assets back to the default when asked)
void c3dManager::DisableIslandCamera(bool resetAssets)
{
	m_islandCameraOn = 0;
	SeInstanceAnimationStreamNode* const stream = m_pCameraStream;
	if (stream != 0)
	{
		stream->Stop();
		m_pCameraStream->m_weight = 0.0f;
		m_pCameraStream = 0;
	}
	if (resetAssets)
	{
		ResetAssets();
	}
}

namespace
{
	// Not in the original: the navigator's animation has stopped, and its reset waits for the next update
	// (UpdateNavigationAnimation)
	bool g_c3dManager_navigationEnding = false;
}

void c3dManager::UpdateNavigationAnimation()
{
	if (m_navigation.m_done != 0)
	{
		return;
	}
	SeInstanceAnimationStreamNode* const stream = m_navigationAnimation.m_pStream;
	if (stream == 0)
	{
		return;
	}
	if (stream->m_playing == 0)
	{
		// not in the original: the reset waits a tick, so the display frames (a tick behind) draw the animation's
		// last tick first; then the islands at the tick's places again before it (FollowNavigation)
		if (!g_c3dManager_navigationEnding)
		{
			g_c3dManager_navigationEnding = true;
			return;
		}
		g_c3dManager_navigationEnding = false;
		FollowNavigation(false);
		stream->OnReset();
		if (m_navigation.m_forward != 0)
		{
			const unsigned int from = m_navigationFrom;
			if (static_cast<int>(from) < static_cast<int>(kNoAsset) && gAssetNodes[from].Get() != 0)
			{
				gAssetNodes[from].Get()->RemoveFromGraph(0);
			}
			const unsigned int to = m_navigationTo;
			if (static_cast<int>(to) < static_cast<int>(kNoAsset) && gAssetNodes[to].Get() != 0)
			{
				// (not in the original: the island stays where it is, so its blends go on)
				++SeTickRate::g_keepHistory;
				gAssetNodes[to].Get()->RemoveFromGraph(0);
				m_pNavigatorFrom->AddChildTail(gAssetNodes[m_navigationTo]);
				--SeTickRate::g_keepHistory;
			}
		}
		m_navigation.m_done = 1;
		return;
	}
	float t = stream->GetFraction();
	if (m_navigation.m_forward == 0)
	{
		t = 1.0f - stream->GetFraction();
	}
	if (t > 0.5f)
	{
		t = (t - 0.5f) * 2.0f;
		t = 1.0f - t * t;
		t = static_cast<float>(sqrt(t));
		stream->m_speed = 0.5f - (t - 1.0f) * -0.5f;
		return;
	}
	stream->m_speed = 1.0f;
}

// The islands' ambience: after a reset the audio waits five frames, restarts every island's
// events, then each frame fades the island nearest the listener in (the others out) through
// their obstruction.
void c3dManager::UpdateIslandAudio()
{
	switch (m_audioState)
	{
	case kAudio_Stop:
		StopAllAudio();
		return;
	case kAudio_Reset:
		StopAllAudio();
		m_audioState = kAudio_Waiting;
		m_audioFrames = 0;
		return;
	case kAudio_Waiting:
		m_audioFrames += 1;
		// (five 60 Hz ticks: the front end updates at every tick)
		if (static_cast<unsigned int>(m_audioFrames) > 5 * SeTickRate::TicksPerBaseTick())
		{
			m_audioState = kAudio_Restart;
		}
		return;
	case kAudio_Restart:
		RestartIslandAudio(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_listenerOnCamera != 0);
		m_audioState = kAudio_Fading;
		return;
	case kAudio_Fading:
		break;
	default:
		return;
	}
	{
		const SePtr<SeNodeBase> listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0);
		if (listener.Get() == 0)
		{
			return;
		}
	}
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVec::Splat(0.0f).Store(position);
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_listenerOnCamera != 0)
	{
		const SePtr<SeNodeBase> listener = SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->GetListener(0);
		position = static_cast<const SeInstanceTransformNode*>(listener.Get())->m_world.row[3];
	}
	// the nearest visible entity asset
	unsigned int nearest = 0;
	float best = FLT_MAX;
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		SeGraphNode* const node = gAssetNodes[asset].Get();
		if (node == 0 || (node->m_nodeFlags & SeNodeBaseFlag_Enabled) == 0 || !(node->DerivesFrom(SeInstanceEntityNode::m_SE_RTTI) != 0))
		{
			continue;
		}
		const SlSimdMath::SlVector4& at = static_cast<SeInstanceTransformNode*>(node)->m_world.row[3];
		const float distance = SlSimdMath::LengthSq3(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(at)).X();
		if (distance < best)
		{
			nearest = asset;
			best = distance;
		}
	}
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		const SeAudio_Wwise_Event_InstanceNode* const audio = gAudioNodes[asset].m_pInstance.Get();
		if (audio == 0 || audio->m_registered == 0)
		{
			continue;
		}
		float& fade = gAudioNodes[asset].m_fade;
		// (a 60 Hz tick's step, for the tick's share of it: the front end updates at every tick)
		const float step = SeTickRate::PerTick(kFadeStep, SeTickRate::NForDt(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime));
		fade = asset == nearest ? fade - step : fade + step;
		fade = 0.0f > fade ? 0.0f : (fade > 1.0f ? 1.0f : fade);
		float& applied = gAudioNodes[asset].m_volume;
		if (applied != fade)
		{
			applied = fade;
			SlAudio_Wwise::SetObjectObstructionAndOcclusion(audio->m_gameObject, 0, fade, 0.0f);
		}
	}
}

// each instance-node asset without audio yet gets its "Audio_<node name>" event instance
void c3dManager::AttachIslandAudio()
{
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		if (gAssetNodes[asset].Get() == 0 || gAssetInfo[asset].m_displayName == 0 || gAudioNodes[asset].m_pInstance.Get() != 0)
		{
			continue;
		}
		if (gAssetNodes[asset].Get()->DerivesFrom(SeInstanceNode::m_SE_RTTI) == 0)
		{
			continue;
		}
		SlStringT<char> name("Audio_");
		const char* nodeName = gAssetNodes[asset].Get()->GetName();
		name += nodeName;
		// the definition's new instance, named, under the node
		SeInstanceNode* const instance = m_pAudioDefinition->Instance(name.AsChar(), static_cast<SeInstanceNode*>(gAssetNodes[asset].Get()), 1).Get();
		instance->OnUpdate();
		gAudioNodes[asset].m_pInstance = static_cast<SeAudio_Wwise_Event_InstanceNode*>(instance);
		gAudioNodes[asset].m_fade = 0.0f;
		gAudioNodes[asset].m_volume = 1.0f;
	}
	m_audioState = kAudio_Reset;
}

// the camera goes back to its base (static) camera, which the main window shows
void c3dManager::SetStaticCamera()
{
	if (m_pCamera == 0)
	{
		return;
	}
	m_pCamera->SetBaseCamera(m_pBaseCamera.Get());
	m_pCamera->m_pTarget = 0;
	m_pCamera->m_unknown10 = 0;
	m_pCamera->m_flags = 0;
	SePtr<SeWindowNode> window(SeWindowManager::GetDefaultWindow().Get());
	if (m_pCamera != 0)
	{
		const SePtr<SeInstanceCameraNode> base(m_pBaseCamera);
		window.Get()->m_pCamera = base;
	}
}

// an island join's particles: green when unlocked, red when not
void c3dManager::UnlockJoin(unsigned int island, bool unlocked)
{
	char name[64];
	if (unlocked)
	{
		sprintf_s(name, sizeof(name), "SeDefinitionParticleSystemNode_island%02d_Green", island);
	}
	else
	{
		sprintf_s(name, sizeof(name), "SeDefinitionParticleSystemNode_island%02d_Red", island);
	}
	const SePtr<SeGraphNode> particles(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->FindNodeByName(name).Get());
	if (particles.Get() != 0)
	{
		particles->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
	}
}

// the joins between the islands shown (bit 0 of their entity's flags) or hidden
void c3dManager::ShowIslandJoins(bool show)
{
	const SePtr<SeGraphNode > joins(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get())->FindNodeByName("se_entity_islandjoin").Get());
	if (joins.Get() != 0)
	{
		if (show)
		{
			joins->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled, 0);
		}
		else
		{
			joins->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

// the scene node of that name (a raw pointer: the reference is released before returning)
SeGraphNode* c3dManager::FindSceneNode(const char* name)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	if (root.Get() == 0)
	{
		return 0;
	}
	const SePtr<SeGraphNode> found(root->FindNodeByName(name).Get());
	return found.Get();
}

// the two islands under the navigator's locators; the navigation starts over
void c3dManager::AttachAssetsForNavigation(unsigned int from, unsigned int to)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	if (from != kNoAsset && gAssetNodes[from].Get() != 0)
	{
		m_pNavigatorFrom->AddChildTail(gAssetNodes[from]);
		gAssetNodes[from].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	}
	if (to != kNoAsset && gAssetNodes[to].Get() != 0)
	{
		m_pNavigatorTo->AddChildTail(gAssetNodes[to]);
		gAssetNodes[to].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	}
	m_navigationTo = to;
	m_navigationFrom = from;
	m_navigationState = 0;
	if (m_navigationAnimation.m_pStream != 0)
	{
		m_navigationAnimation.m_pStream->OnReset();
		m_navigationAnimation.m_pStream->m_speed = 1.0f;
	}
}

// an asset under another asset (or under the node of that name in it), shown
void c3dManager::AttachAsset(unsigned int parent, unsigned int child, const char* nodeName)
{
	if (static_cast<int>(parent) >= static_cast<int>(kNoAsset) || static_cast<int>(child) >= static_cast<int>(kNoAsset) || gAssetNodes[parent].Get() == 0 ||
		gAssetNodes[child].Get() == 0)
	{
		return;
	}
	if (nodeName == 0)
	{
		gAssetNodes[parent].Get()->AddChildTail(gAssetNodes[child]);
		gAssetNodes[child].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
		return;
	}
	const SePtr<SeGraphNode> node(gAssetNodes[parent].Get()->FindNodeByName(nodeName).Get());
	if (node.Get() != 0)
	{
		node.Get()->AddChildTail(gAssetNodes[child]);
		gAssetNodes[child].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	}
}

// an asset taken from where it was and put under the scene's node of that name, shown
void c3dManager::AttachAsset(const char* locator, unsigned int asset)
{
	if (static_cast<int>(asset) >= static_cast<int>(kNoAsset) || gAssetNodes[asset].Get() == 0 || locator == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	const SePtr<SeGraphNode> node(root->FindNodeByName(locator).Get());
	if (node.Get() != 0)
	{
		gAssetNodes[asset].Get()->RemoveFromGraph(0);
		node.Get()->AddChildTail(gAssetNodes[asset]);
		gAssetNodes[asset].Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	}
}

// Not in the original: while the navigator's animation plays, the islands under its locators are drawn where it
// has them at each display frame's time (they move too far in a tick to be blended); off, they are at the tick's
// places again.
void c3dManager::FollowNavigation(bool follow)
{
	SeInstanceEntityNode::FollowJointAtFrameTime(m_pNavigatorFrom.Get(), follow);
	SeInstanceEntityNode::FollowJointAtFrameTime(m_pNavigatorTo.Get(), follow);
}

// the navigator's "trigger" animation, forwards or backwards
void c3dManager::PlayNavigationAnimation(bool forward)
{
	m_navigation.m_done = 0;
	m_navigation.m_forward = forward;
	g_c3dManager_navigationEnding = false;
	FollowNavigation(false);  // not in the original (a restart's first tick is not sampled)
	PlayObjectAnimationOnNode(m_navigationAnimation, "se_animator_frontend_navigator", "trigger", forward,
		false);
	FollowNavigation(true);
	SeInstanceAnimationStreamNode* const stream = m_navigationAnimation.m_pStream;
	if (stream != 0)
	{
		stream->m_speed = 1.0f;
	}
}

// SetNodeRotation / RotateNode: a scene node found by name under the root (its references held
// while it is changed) is set to, or turned by, the rotation about up by the angle (the
// rotation matrix of the quaternion about (0, 1, 0)); setting also puts the node at the origin.
// The transform is marked dirty and copied to the edit frame in edit mode.
void c3dManager::SetNodeRotation(const char* name, float angle)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	if (root.Get() == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> found(root->FindNodeByName(name).Get());
	SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(found.Get());
	if (node == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	const SlVector4 rotation = QuaternionAxisAngle(SlVec(cYAxis), angle * 0.5f);
	QuaternionStoreRows(rotation, node->m_local);
	SlVec(cWAxis).Store(node->m_local.row[3]);
	node->LocalMatrixChanged();
}

void c3dManager::RotateNode(const char* name, float angle)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	if (root.Get() == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> found(root->FindNodeByName(name).Get());
	SeInstanceTransformNode* const node = static_cast<SeInstanceTransformNode*>(found.Get());
	if (node == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	const SlVector4 rotation = QuaternionAxisAngle(SlVec(cYAxis), angle * 0.5f);
	SlVec row0, row1, row2;
	QuaternionRows(rotation, row0, row1, row2);
	Multiply(SlMat(row0, row1, row2, SlVec(cWAxis)), node->m_local).Store(node->m_local);
	node->LocalMatrixChanged();
}

// the lighting node moves from the asset lit before to the new one (made visible)
void c3dManager::SetLighting(unsigned int asset)
{
	const unsigned int lit = m_assetInView;
	if (asset == lit)
	{
		return;
	}
	if (lit != kNoAsset && gAssetNodes[lit].Get() != 0)
	{
		gAssetNodes[lit].Get()->RemoveFromGraph(0);
	}
	SeGraphNode* const lighting = FindSceneNode(gLightingNode);
	if (lighting != 0 && asset != kNoAsset && gAssetNodes[asset].Get() != 0 &&
		(gAssetNodes[asset]->m_nodeFlags & SeNodeBaseFlag_InGraph) == 0)
	{
		lighting->AddChildTail(gAssetNodes[asset]);
		gAssetNodes[asset]->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, 0);
	}
	m_assetInView = asset;
}

// back to the front end's lighting; with 1 the asset in view is cleared as well
void c3dManager::ResetLighting(unsigned int clearAsset)
{
	if (clearAsset == 1)
	{
		m_assetInView = kNumAssets;
	}
	SetLighting(55);
}

int c3dManager::IsDOFEnabled() const
{
	return SeWindowManager::GetDefaultWindow().Get()->m_dofTask.Get() != 0;
}

void c3dManager::EnableDOF()
{
	SeWindowManager::GetDefaultWindow().Get()->AddDOFTask();
}

void c3dManager::DisableDOF()
{
	SeWindowManager::GetDefaultWindow().Get()->RemoveDOFTask();
}

// Every resource and node loaded for the front end let go. (The tree holds the resource names as
// its keys; nothing adds to it here, so its value type is not known.)
void c3dManager::UnloadAllResources()
{
	const std::map<const char*, unsigned int>::const_iterator end = m_loadedResources.end();
	for (std::map<const char*, unsigned int>::const_iterator entry = m_loadedResources.begin(); entry != end; ++entry)
	{
		const SlStringT<char> name(entry->first);
		g_pResourceManager->UnloadResource(name);
	}
	m_loadedResources.clear();
	UnloadFrontendAssets();
	for (int i = 0; i < 100; ++i)
	{
		m_loadedNodes[i] = static_cast<SeNodeBase*>(0);
	}
	m_loadedNodeCount = 0;
}

void c3dManager::PlayObjectAnimationOnDerivedNode(ObjectAnimation& held, const char* nodeName, const char* name,
	bool loop, bool once)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	if (root.Get() == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> node(root->FindNodeByName(nodeName).Get());
	if (node.Get() == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> animators;
	SeGraphNodeFindVisitor visitor;
	visitor.m_pArray = &animators;
	root->VisitDecendantsThatDeriveFrom(SeInstanceAnimatorNode::m_SE_RTTI, visitor, node->m_pFirstChild.Get());
	for (unsigned int i = 0; i < animators.GetSize(); ++i)
	{
		SePtr<SeInstanceAnimatorNode> animator(static_cast<SeInstanceAnimatorNode*>(animators[i]));
		SetupAnimation(held, animator, name, loop, once, true);
	}
}

// A render task: each material of the model takes its place in the table of materials that can be
// changed. A table row names the material and the model (or no model: any), and gets the slot.
void c3dManager::OnMapMaterialSlots(SlRenderContext& context, void* data)
{
	const c3dManagerSetMaterialTaskData task = *static_cast<const c3dManagerSetMaterialTaskData*>(data);
	const SlModel* const model = task.m_pModel;
	for (unsigned int slot = 0; slot < model->m_materialCount; ++slot)
	{
		for (unsigned int row = 0; row < 156; ++row)
		{
			c3dManagerMaterialRow& entry = gMaterials[row];
			if (entry.m_modelHash != 0 && entry.m_modelHash != model->m_nameHash)
			{
				continue;
			}
			if (model->GetMaterial(context, slot)->m_nameHash == entry.m_materialHash)
			{
				entry.m_slot = slot;
				break;
			}
		}
	}
}

// the close-up of the front end's shot camera
void c3dManager::PlayNavigationZoomAnimation(bool reverse)
{
	// not in the original: backwards, from the animation's end (it began at time 0, which showed the wide shot for a tick
	// before the first step back wrapped it to the end)
	PlayCameraAnimation("se_entity_frontend_shotcam", "se_animator_frontend_shotcam", "se_camera_frontend_shotcam", "closeup", reverse, !reverse);
	g_c3dManager_zoomStream = m_pCameraStream;
	g_c3dManager_zoomTick = SeTickRate::g_simTick;
	g_c3dManager_zoomPlayed = true;
}

void c3dManager::OnSetMaterial(SlRenderContext& context, void* data)
{
	const c3dManagerSetMaterialTaskData* const task = static_cast<const c3dManagerSetMaterialTaskData*>(data);
	SlModel* const model = task->m_pModel;
	const unsigned int slot = task->m_slot;
	if (slot < model->m_materialCount)
	{
		model->SetMaterial(context, slot, SlResPtr<SlMaterial2>(task->m_pMaterial));
	}
}

void c3dManager::OnSetTexture(SlRenderContext& context, void* data)
{
	const c3dManagerSetTextureTaskData* const task = static_cast<const c3dManagerSetTextureTaskData*>(data);
	SlMaterial2* const material = task->m_pMaterial;
	const unsigned int name = task->m_samplerName;
	SlTexture* const texture = task->m_pTexture;
	for (unsigned int i = 0; i < material->m_samplerCount; ++i)
	{
		const SlResPtr<SlSampler> sampler = material->GetSampler(context, i);
		if (sampler.Get() != 0 && sampler->m_nameHash == name)
		{
			sampler->SetTexture(context, SlResPtr<SlTexture>(texture));
			break;
		}
	}
}

void c3dManager::PlayCameraAnimationLooped(const char* entity, const char* animator, const char* camera, const char* animation)
{
	PlayCameraAnimation(entity, animator, camera, animation, true, true);
}

// the unlocked tracks (but the arenas) in a random order, then their islands and audio
void c3dManager::GetUnlockIslands()
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	std::vector<TrackInfo*> tracks = FeGameDatabaseHelpers::GetUnlockedNoneArenaTracks(false, true);
	m_islands.clear();
	unsigned int remaining = static_cast<unsigned int>(tracks.size());
	for (unsigned int i = 0; i < tracks.size(); ++i)
	{
		const unsigned int pick = RandGame.genrand_u32() % remaining;
		m_islands.push_back(tracks[pick]);
		tracks[pick] = tracks[remaining - 1];
		--remaining;
	}
	AttachIslands();
	AttachIslandAudio();
}

// the island camera on: from the first island (unlocking the new ones) or on the islands shown
void c3dManager::EnableIslandCamera(bool unlock)
{
	char entity[64];
	char animator[64];
	char camera[64];
	m_islandCameraOn = 1;
	if (unlock)
	{
		m_island = 0;
		m_nextIsland = 0;
		GetUnlockIslands();
	}
	else
	{
		AttachIslands();
	}
	sprintf_s(entity, sizeof(entity), gFlyThruCameraEntityNode, m_island + 1);
	sprintf_s(animator, sizeof(animator), gFlyThruCameraAnimatorNode, m_island + 1);
	sprintf_s(camera, sizeof(camera), gFlyThruCameraCameraNode, m_island + 1);
	PlayCameraAnimation(entity, animator, camera, "camerapowerup", true, false);
}

// the island camera's next shot once the last has finished: the islands to unlock, then the next of
// the three cameras with its "camerapowerup"
void c3dManager::UpdateIslandCamera()
{
	if (static_cast<char>(m_frontEndAssetsLoaded) == 0 || static_cast<char>(m_islandCameraOn) == 0)
	{
		return;
	}
	const SeInstanceAnimationStreamNode* const stream = m_pCameraStream;
	if (stream != 0 && stream->m_playing != 0)
	{
		return;
	}
	m_nextIsland = m_nextIsland < 2 ? ++m_nextIsland : 0;
	GetUnlockIslands();
	m_island = m_island < 2 ? ++m_island : 0;
	char entity[64];
	char animator[64];
	char camera[64];
	sprintf_s(entity, sizeof(entity), gFlyThruCameraEntityNode, m_island + 1);
	sprintf_s(animator, sizeof(animator), gFlyThruCameraAnimatorNode, m_island + 1);
	sprintf_s(camera, sizeof(camera), gFlyThruCameraCameraNode, m_island + 1);
	PlayCameraAnimation(entity, animator, camera, "camerapowerup", true, false);
}

void c3dManager::AttachFrontendAssets()
{
	const unsigned int kIslands = 3;

	const SePtr<SeGraphNode> root = SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode();
	for (unsigned int asset = 0; asset < kNumAssets; ++asset)
	{
		const SePtr<SeGraphNode> node(root->FindNodeByName(gAssetInfo[asset].m_entity).Get());
		gAssetNodes[asset] = node;
		if (node.Get() == 0)
		{
			continue;
		}
		Se_TPointerArray<SeGraphNode> entities;
		SeGraphNodeFindVisitor visitor = { &entities };
		node->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
		for (unsigned int i = 0; i < entities.GetSize(); ++i)
		{
			SeGraphNode* const entity = entities[i];
			const SeDefinitionEntityNode* const definition = entity != 0 && (entity->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0
				? static_cast<const SeDefinitionEntityNode*>(static_cast<SeInstanceEntityNode*>(entity)->m_pDefinition.Get()) : 0;
			SlModel* const model = definition != 0 ? definition->m_model.Get() : 0;
			if (model != 0)
			{
				const c3dManagerSetMaterialTaskData task = { model, 0, 0 };
				SlRenderer::AddRenderTask(this, &c3dManager::OnMapMaterialSlots, &task, sizeof(task));
			}
		}
		node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate);
		node->RemoveFromGraph(0);
	}
	m_pNavigatorFrom = SePtr<SeGraphNode>(root->FindNodeByName(gNavigationLocator1).Get());
	m_pNavigatorTo = SePtr<SeGraphNode>(root->FindNodeByName(gNavigationLocator2).Get());
	for (unsigned int island = 0; island < kIslands; ++island)
	{
		for (unsigned int locator = 0; locator < kLocatorsPerSet; ++locator)
		{
			char name[128];
			sprintf_s(name, sizeof(name), gFlyThruLocators[island], locator + 1);
			m_islandLocators[island][locator] = SePtr<SeGraphNode>(root->FindNodeByName(name).Get());
		}
	}
}

void c3dManager::SetAssetMaterial(int asset, unsigned int material, unsigned int slot)
{
	const unsigned int kNoSlot = 0xFFFFFFFFu;

	if (slot == kNoSlot || asset >= kNumRecolourableAssets || gAssetNodes[asset].Get() == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> entities;
	SeGraphNodeFindVisitor visitor = { &entities };
	gAssetNodes[asset]->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < entities.GetSize(); ++i)
	{
		SeGraphNode* const entity = entities[i];
		const SeDefinitionEntityNode* const definition = (entity->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0
			? static_cast<const SeDefinitionEntityNode*>(static_cast<SeInstanceEntityNode*>(entity)->m_pDefinition.Get()) : 0;
		SlModel* const model = definition != 0 ? definition->m_model.Get() : 0;
		if (model == 0)
		{
			continue;
		}
		const c3dManagerMaterialRow& row = gMaterials[material];
		if (row.m_modelHash == 0 || row.m_modelHash == model->m_nameHash)
		{
			const SlResPtr<SlMaterial2> resource = SlResourceDatabase::FindResourceByHash<SlMaterial2>(row.m_materialHash,
				SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
			if (resource.Get() != 0)
			{
				const c3dManagerSetMaterialTaskData task = { model, resource.Get(), slot };
				SlRenderer::AddRenderTask(this, &c3dManager::OnSetMaterial, &task, sizeof(task));
			}
		}
	}
}

void c3dManager::SetAssetTexture(int asset, unsigned int material, unsigned int sampler, unsigned int texture)
{
	if (asset >= kNumRecolourableAssets || gAssetNodes[asset].Get() == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> entities;
	SeGraphNodeFindVisitor visitor = { &entities };
	gAssetNodes[asset]->VisitDecendantsThatDeriveFrom(SeInstanceEntityNode::m_SE_RTTI, visitor, 0);
	for (unsigned int i = 0; i < entities.GetSize(); ++i)
	{
		SeGraphNode* const entity = entities[i];
		const SeDefinitionEntityNode* const definition = (entity->m_nodeFlags & SeNodeBaseFlag_DefinitionUnresolved) == 0
			? static_cast<const SeDefinitionEntityNode*>(static_cast<SeInstanceEntityNode*>(entity)->m_pDefinition.Get()) : 0;
		SlModel* const model = definition != 0 ? definition->m_model.Get() : 0;
		if (model == 0)
		{
			continue;
		}
		const SlResPtr<SlMaterial2> materialResource = SlResourceDatabase::FindResourceByHash<SlMaterial2>(gMaterials[material].m_materialHash, SlStringIdHash<12>::Calc("SlMaterial2", kFnvOffsetBasis) >> 4, 1);
		if (materialResource.Get() != 0)
		{
			const SlResPtr<SlTexture> textureResource = SlResourceDatabase::FindResourceByHash<SlTexture>(gTextures[texture],
				SlStringIdHash<10>::Calc("SlTexture", kFnvOffsetBasis) >> 4, 1);
			if (textureResource.Get() != 0)
			{
				const c3dManagerSetTextureTaskData task = { materialResource.Get(), gSamplers[sampler], textureResource.Get() };
				SlRenderer::AddRenderTask(this, &c3dManager::OnSetTexture, &task, sizeof(task));
			}
		}
	}
}

// The members release themselves; the Maya camera is owned by pointer.
c3dManager::~c3dManager()
{
	m_loadedNodeCount = 0;
	if (m_pCamera != 0)
	{
		delete m_pCamera;
	}
	m_pBaseCamera = static_cast<SeInstanceCameraNode*>(0);
}

// PlayCameraAnimation: the first camera under the animator whose name holds the camera text becomes the base camera
// (and the main window's camera). With an animation name, the held camera stream is stopped and the animator's stream
// of that name played (looped or once, from its end when asked) and shown. The camera and entity nodes are flagged for update.
void c3dManager::PlayCameraAnimation(const char* entity, const char* animator, const char* camera, const char* animation, bool loop,
	bool fromEnd)
{
	const SePtr<SeGraphNode> root(static_cast<SeGraphNode*>(SeSceneManager::ms_pSE_RTTI_SINGLETON->GetRootNode().Get()));
	if (root.Get() == 0)
	{
		return;
	}
	const SePtr<SeNodeBase> entityNode(root->FindNodeByName(entity).Get());
	SePtr<SeInstanceAnimatorNode> animatorNode(static_cast<SeInstanceAnimatorNode*>(root->FindNodeByName(animator).Get()));
	if (animatorNode.Get() == 0)
	{
		return;
	}
	Se_TPointerArray<SeGraphNode> cameras;
	SeGraphNodeFindVisitor visitor = { &cameras };
	animatorNode->VisitDecendantsThatDeriveFrom(SeInstanceCameraNode::m_SE_RTTI, visitor, 0);
	SePtr<SeInstanceCameraNode> cameraNode;
	for (unsigned int i = 0; i < cameras.GetSize(); ++i)
	{
		if (strstr(cameras[i]->GetName(), camera) != 0)
		{
			cameraNode = static_cast<SeInstanceCameraNode*>(cameras[i]);
			break;
		}
	}
	if (cameraNode.Get() == 0)
	{
		return;
	}
	if (animation != 0)
	{
		SeInstanceAnimationStreamNode* const stream = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->FindAnimation(animatorNode, animation);
		if (m_pCameraStream != 0)
		{
			m_pCameraStream->Stop();
			m_pCameraStream->m_weight = 0.0f;
		}
		if (stream != 0)
		{
			stream->Stop();
			stream->m_weight = 1.0f;
			stream->m_playLooped = 0;
			if (fromEnd)
			{
				stream->m_time = stream->GetLength();
			}
			stream->Play(loop ? SeInstanceAnimationStreamNode::PlayType_Forward : SeInstanceAnimationStreamNode::PlayType_Reverse);
			stream->ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate, SeNodeBaseFlag_Paused);
			m_pCameraStream = stream;
		}
	}
	if (m_pCamera != 0)
	{
		m_pCamera->SetBaseCamera(cameraNode.Get());
		m_pCamera->m_pTarget = 0;
		m_pCamera->m_unknown10 = 0;
		m_pCamera->m_flags = 0;
	}
	cameraNode->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
	if (entityNode.Get() != 0)
	{
		entityNode->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
	}
	const SePtr<SeWindowNode> window(SeWindowManager::GetDefaultWindow().Get());
	if (m_pCamera != 0)
	{
		window->m_pCamera = SePtr<SeInstanceCameraNode>(cameraNode);
	}
}

void c3dManager::Update()
{
	m_pCamera->Update(0.0f);
	// not in the original: the zoom moves the camera over 10 m in a tick, which the display frames' blend would take for a
	// cut and step at the ticks. Its first tick can be a cut to its start; its last is a tick after it stopped playing.
	if (g_c3dManager_zoomStream != 0 && g_c3dManager_zoomStream != m_pCameraStream)
	{
		g_c3dManager_zoomStream = 0;  // another camera animation
	}
	if (g_c3dManager_zoomStream != 0 && SeTickRate::g_simTick != g_c3dManager_zoomTick)
	{
		const bool playing = m_pCameraStream->m_playing != 0;
		if (playing || g_c3dManager_zoomPlayed)
		{
			SeWindowManager_CameraMoves(SeWindowManager::GetDefaultWindow()->m_pCamera.Get());
		}
		g_c3dManager_zoomPlayed = playing;
	}
	UpdateIslandCamera();
	UpdateIslandAudio();
}

void c3dManager::PlayCameraAnimation(const char* a, const char* b, const char* c, const char* d, bool loop)
{
	PlayCameraAnimation(a, b, c, d, loop, false);
}

// a fixed camera (the entity's camera without an animation)
void c3dManager::SetActiveCamera(const char* entity, const char* animator, const char* camera)
{
	SeInstanceAnimationStreamNode* const stream = m_pCameraStream;
	if (stream != 0)
	{
		stream->Stop();
		m_pCameraStream->m_weight = 0.0f;
		m_pCameraStream = 0;
	}
	PlayCameraAnimation(entity, animator, camera, 0, false, false);
}

// still loading the front end's 3D package; once loaded the assets attach and the main lighting goes on
bool c3dManager::AreFrontendAssetsLoading()
{
	m_frontEndAssetsLoaded = 0;
	if (g_pResourceManager->IsLoading(SlStringT<char>(gFe3dFileName)) != 0)
	{
		return true;
	}
	m_frontEndAssetsLoaded = 1;
	AttachFrontendAssets();
	m_assetInView = kNoAsset;
	SetLighting(55);
	return false;
}

// the front end's shot camera, from its start
void c3dManager::PlayFrontEndShotCamera()
{
	SeInstanceAnimationStreamNode* const stream = m_pCameraStream;
	if (stream != 0)
	{
		stream->Stop();
		m_pCameraStream->m_weight = 0.0f;
		m_pCameraStream = 0;
	}
	PlayCameraAnimation("se_entity_frontend_shotcam", "se_animator_frontend_shotcam", "se_camera_frontend_shotcam", 0, false, false);
}

// Nothing loaded, no island, the asset in view 62; the Maya camera made and a base camera node
// with a 35 degree view at the origin.

c3dManager::c3dManager()
	: m_pCamera(0),
	m_loadedNodeCount(0),
	m_pCameraStream(0),
	m_frontEndAssetsLoaded(0),
	m_islandCameraOn(0),
	m_island(0),
	m_nextIsland(0),
	m_navigationState(0),
	m_assetInView(kNoAsset),
	m_audioState(0),
	m_audioFrames(0)
{
	m_pCamera = new MayaCamera();
	m_loadedNodeCount = 0;
	m_pCameraStream = 0;
	m_pBaseCamera = SeCreateNode<SeInstanceCameraNode>();
	m_pBaseCamera->m_fov = 35.0f;
	SeInstanceCameraNode* const camera = m_pBaseCamera.Get();
	SlSimdMath::SlMat::Identity().Store(camera->m_local);
	camera->m_bLocalChanged = 1;
	camera->SignalDirty();
	if (SeNodeBase::ms_SystemIsInEditMode != 0)
	{
		SlSimdMath::CopyMatrix(m_pBaseCamera.Get()->m_initialMatrix, m_pBaseCamera.Get()->m_local);
	}
}
