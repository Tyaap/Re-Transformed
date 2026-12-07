#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "JumboMapHUD.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SePtrBase.h"

#include "SlInput/Common/SlGamepad.h"
#include "GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/RacingGame/RacePosition.h"
#include "ToolSceneManager.h"
#include "TextHashes.h"
#include "SecondaryScreenManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/WeaponCamera.h"
#include "Libraries/Race/Source/RacingGame/WiiURearViewCamera.h"

#include "JumboMapTables.h"
#include "SeCore/Common/SePtr.h"
#include "Inventory.h"
#include "ServiceList.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextureObject.h"
#include "GameConfig.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeCore/Common/SeClockManager.h"
#include <math.h>
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "Finisher.h"
#include "SeCore/Common/SeApp.h"
#include "World.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Mine.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_RCHomingMissile.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_Rocket.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeRender/Common/SeWindow.h"

#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SlPhysics/Common/Camera/SlCameraPerlinNoise.h"
#include "SeRender/Common/SeCamera.h"
#include "Libraries/Water/Common/WaterSceneTaskHD.h"
#include "SeRender/Common/SePrimManager.h"
#include "SeRender/Common/SeMaterial.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlIndexStream.h"
#include "ATG/SumoLibraries/Sdk/SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "GameDatabase.h"

#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeTextureManager.h"
#include "SlRender/Common/SlTexture.h"

#include "SeRender/Common/SeTexture.h"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "SlCore/Common/SlColourf.h"
#include "SlMemory/Common/SlMemory.h"
#include "WeaponEffect_IceCannon.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "StateMachine.h"
#include "BehaviourRespot.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeSceneGraph/Common/SeInstanceNode.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

// The two picture-in-picture windows of the pad screen: the camera window and the rear
// view window, each 0 when on, 1 when off and 3 while closing. Closing one plays the
// close animation of its SumoTool object; stopping the teleport plays the teleport object's
// end animation and sets the teleport state to 2. The scene, object and animation
// arguments are name hashes.
namespace
{
	// Guessed: the names.
	enum
	{
		kWindow_On = 0,
		kWindow_Off = 1,
		kWindow_Opening = 2,
		kWindow_Closing = 3
	};

	// m_teleport: the teleport screen open, closed, or playing its close (StopTeleport). Guessed: Open, Closed.
	enum
	{
		kTeleport_Open = 0,
		kTeleport_Closed = 1,
		kTeleport_Stopped = 2
	};
	const unsigned int kScene_PadScreen = 0x836C7713;
	const unsigned int kScene_Windows = 0x87F0FC20;
	const unsigned int kScene_RearView = 0xF0092EA8;

	const unsigned int kObject_PlayerHiLight = 0x9EA9E259;
}

JumboMapPlacingEntry g_JumboMapHUD_PlacingEntries[10] = {
	{ 0x81838153u, HASH_JUMBOMAP_ICON_0, 0x4A2B76D1, HASH_JUMBOMAP_WEAPON_0, 0xD223FB3Cu, 0, -1, 0, 0, 0, 0 },
	{ 0xF75DBBA0u, HASH_JUMBOMAP_ICON_1, 0xA51A6167u, HASH_JUMBOMAP_WEAPON_1, 0x6CF57C20, 0, -1, 0, 0, 0, 0 },
	{ 0x395E6C04, HASH_JUMBOMAP_ICON_2, 0xB5DD6568u, HASH_JUMBOMAP_WEAPON_2, 0x6B03149E, 0, -1, 0, 0, 0, 0 },
	{ 0x5681AC7, HASH_JUMBOMAP_ICON_3, 0x364021CC, HASH_JUMBOMAP_WEAPON_3, 0x5008C46A, 0, -1, 0, 0, 0, 0 },
	{ 0x43FF1D8D, HASH_JUMBOMAP_ICON_4, 0x23AD9F2A, HASH_JUMBOMAP_WEAPON_4, 0xE2E74D91u, 0, -1, 0, 0, 0, 0 },
	{ 0x28685DFD, HASH_JUMBOMAP_ICON_5, 0x5EFA105E, HASH_JUMBOMAP_WEAPON_5, 0x339F8DF5, 0, -1, 0, 0, 0, 0 },
	{ 0x41D58AE8, HASH_JUMBOMAP_ICON_6, 0xBFD7B24, HASH_JUMBOMAP_WEAPON_6, 0x3D18CDD9, 0, -1, 0, 0, 0, 0 },
	{ 0x71BD23C6, HASH_JUMBOMAP_ICON_7, 0xA5473F82u, HASH_JUMBOMAP_WEAPON_7, 0x71E2305A, 0, -1, 0, 0, 0, 0 },
	{ 0x5E536998, HASH_JUMBOMAP_ICON_8, 0x3EEBB8A6, HASH_JUMBOMAP_WEAPON_8, 0xA1C4C3B3u, 0, -1, 0, 0, 0, 0 },
	{ 0x1E1120B4, HASH_JUMBOMAP_ICON_9, 0x3505CCD9, HASH_JUMBOMAP_WEAPON_9, 0x4EB54A5B, 0, -1, 0, 0, 0, 0 }
};             // 0x00B67518

unsigned int g_JumboMapHUD_IconObjects[22] = { 0x5E62E921, 0xB0F06FF5, 0x6B906C4E, 0x5C796068, 0x3E0CBDBC, 0xA277C67A, 0x84704CAD, 0xA08462BE,
	0xAEC8FEA2, 0x741907E5, 0x64690D5D, 0x00CBB151, 0x1E2A2F76, 0xEBC3D564, 0x9C00DD5C, 0x0F9498A9,
	0x6597F692, 0xBFC54A88, 0x5470EBF8, 0x9B2DF9B7, 0xE6AA7011, 0x4C486D6A };   // 0x00B674A0

JumboMapWeaponMarker g_JumboMapHUD_WeaponMarkers[12];               // 0x00BC8FA0

unsigned int g_JumboMapHUD_RacerObjects[12] = { HASH_JUMBOMAP_PLAYER_HEAD_0, HASH_JUMBOMAP_PLAYER_HEAD_1, HASH_JUMBOMAP_PLAYER_HEAD_2, HASH_JUMBOMAP_PLAYER_HEAD_3, HASH_JUMBOMAP_PLAYER_HEAD_4, HASH_JUMBOMAP_PLAYER_HEAD_5,
	HASH_JUMBOMAP_PLAYER_HEAD_6, HASH_JUMBOMAP_PLAYER_HEAD_7, HASH_JUMBOMAP_PLAYER_HEAD_8, HASH_JUMBOMAP_PLAYER_HEAD_9, HASH_JUMBOMAP_PLAYER_HEAD_10, HASH_JUMBOMAP_PLAYER_HEAD_11 };    // 0x00B67470

// The run-time class information accessors of the node classes above: GetManager returns the manager the class' SE_RTTI block points
// at, when set, GetManagerListVisible and Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns the block
// itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.

SE_RTTI* JumboMapHUD::GetSE_RTTI() const
{
	return &JumboMapHUD::m_SE_RTTI;
}

SE_RTTI* JumboMapHUD::GetSE_RTTIPtr() const
{
	return &JumboMapHUD::m_SE_RTTI;
}

SeManagerBase* JumboMapHUD::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int JumboMapHUD::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int JumboMapHUD::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void JumboMapHUD::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

// The placing display's ten entries: each object is hidden, then one entry per racer shown (the
// game type's count, or every active racer) is shown for the racer in that place with its big
// icon, and the rest are hidden; the display is then made.

void JumboMapPlacingEntry::UpdateIcons()
{
	CObjectEntry* const bigIcon = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(m_bigIconObject);
	CObjectEntry* const weaponIcon = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(m_weaponIconObject);
	CObjectEntry* const highlight = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(m_highlightObject);
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(m_object, true);
	if (highlight != 0)
	{
		highlight->HideObject();
	}
	if (bigIcon != 0)
	{
		static_cast<CTextureObject*>(bigIcon)->SetNewTexture(static_cast<unsigned int>(m_bigIcon));
	}
	if (weaponIcon != 0)
	{
		if (m_weaponIcon != 0)
		{
			static_cast<CTextureObject*>(weaponIcon)->SetNewTexture(static_cast<unsigned int>(m_weaponIcon));
			weaponIcon->ShowObject();
		}
		else
		{
			weaponIcon->HideObject();
		}
	}
}

void JumboMapHUD::InitPlacingDisplay()
{
	for (int i = 0; i < 10; ++i)
	{
		CObjectEntry* const object = ToolSceneManager()->GetSumoObject(g_JumboMapHUD_PlacingEntries[i].m_object);
		if (object != 0)
		{
			object->HideObject();
		}
	}
	unsigned int racers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	if (RaceHandler::m_pGameType != 0)
	{
		racers = static_cast<unsigned int>(RaceHandler::m_pGameType->GetJumboMapNumRacers());
	}
	if (racers == 0)
	{
		return;
	}
	unsigned int place = 0;
	for (; place < 10 && place < racers; ++place)
	{
		JumboMapPlacingEntry& entry = g_JumboMapHUD_PlacingEntries[place];
		ToolSceneManager()->ShowObject(entry.m_object, true);
		entry.m_swapping = 0;
		const int index = RaceHandler::m_pRacePositions[place].m_racer;
		entry.m_racer = index;
		Racer* const racer = RaceHandler::m_ppCar != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[index] : 0;
		entry.m_bigIcon = racer->GetBigIconHash();
		entry.UpdateIcons();
	}
	for (; place < 10; ++place)
	{
		ToolSceneManager()->HideObject(g_JumboMapHUD_PlacingEntries[place].m_object, true);
	}
	m_placingsMade = 1;
}

// The placing display follows the race's order one swap at a time. Each place notes how far its racer
// is from it; two neighbours that want to pass each other play their animations, and when both have
// finished the two places swap what they show.

void JumboMapHUD::UpdatePlacingOrder()
{
	const unsigned int kUpperAnimGroup = 0xCC2445A5;
	const unsigned int kLowerAnimGroup = 0x75CABB5B;
	unsigned int racers = RaceHandler::m_iNumActiveRacers;
	if (RaceHandler::m_pGameType != 0)
	{
		racers = RaceHandler::m_pGameType->GetJumboMapNumRacers();
	}
	if (racers == 0)
	{
		return;
	}
	for (unsigned int place = 0; place < racers; ++place)
	{
		JumboMapPlacingEntry& entry = g_JumboMapHUD_PlacingEntries[place];
		const int index = entry.m_racer;
		Racer* const racer = RaceHandler::m_ppCar != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[index] : 0;
		unsigned int position = 0;
		if (racer->m_pRacerStats->GetIsMyRaceComplete() == 0)
		{
			position = racer->m_pRacerStats->m_position;
		}
		else
		{
			for (unsigned int finisher = 0; finisher < racers; ++finisher)
			{
				if (RaceHandler::m_FinalPositions[finisher].m_racer == entry.m_racer)
				{
					position = finisher;
				}
			}
		}
		entry.m_placesToMove = position - place;
	}
	if (racers == 1)
	{
		return;
	}
	for (unsigned int place = 0; place < racers - 1; ++place)
	{
		JumboMapPlacingEntry& upper = g_JumboMapHUD_PlacingEntries[place];
		JumboMapPlacingEntry& lower = g_JumboMapHUD_PlacingEntries[place + 1];
		if (upper.m_swapping == 0)
		{
			CObjectEntry* const upperObject = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(upper.m_object);
			CObjectEntry* const lowerObject = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(lower.m_object);
			if (upperObject != 0 && lowerObject != 0 && upper.m_placesToMove > 0 && lower.m_placesToMove < 0)
			{
				upper.m_swapping = 1;
				lower.m_swapping = 1;
				upperObject->PlayAnimByHash(kUpperAnimGroup, kUpperAnimGroup, 0xF0F37ED3, PLAYBACK_LINEAR, 1, true);
				lowerObject->PlayAnimByHash(kLowerAnimGroup, kLowerAnimGroup, 0xF195964B, PLAYBACK_LINEAR, 1, true);
				++place;
			}
		}
	}
	for (unsigned int place = 0; place < racers - 1; ++place)
	{
		JumboMapPlacingEntry& upper = g_JumboMapHUD_PlacingEntries[place];
		JumboMapPlacingEntry& lower = g_JumboMapHUD_PlacingEntries[place + 1];
		if (upper.m_swapping != 0)
		{
			CObjectEntry* const upperObject = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(upper.m_object);
			CObjectEntry* const lowerObject = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(lower.m_object);
			if (upperObject != 0 && lowerObject != 0 && upperObject->IsAnimFinished() && lowerObject->IsAnimFinished())
			{
				upper.m_swapping = 0;
				lower.m_swapping = 0;
				upperObject->SetObjectKeyframeByHash(kUpperAnimGroup, kUpperAnimGroup, 1.0f, true);
				lowerObject->SetObjectKeyframeByHash(kLowerAnimGroup, kLowerAnimGroup, 1.0f, true);
				const int racer = upper.m_racer;
				const int bigIcon = upper.m_bigIcon;
				const int weaponIcon = upper.m_weaponIcon;
				const int placesToMove = upper.m_placesToMove;
				upper.m_racer = lower.m_racer;
				upper.m_bigIcon = lower.m_bigIcon;
				upper.m_weaponIcon = lower.m_weaponIcon;
				upper.m_placesToMove = lower.m_placesToMove;
				lower.m_racer = racer;
				lower.m_bigIcon = bigIcon;
				lower.m_weaponIcon = weaponIcon;
				lower.m_placesToMove = placesToMove;
				upper.UpdateIcons();
				lower.UpdateIcons();
				++place;
			}
		}
	}
}

void JumboMapHUD::UpdatePlayerHiLight()
{
	int racers = RaceHandler::m_iNumActiveRacers;
	if (RaceHandler::m_pGameType != 0)
	{
		racers = RaceHandler::m_pGameType->GetJumboMapNumRacers();
	}
	if (racers == 0)
	{
		ToolSceneManager()->HideObject(0x84FD92FB, true);
		return;
	}
	if (m_pRacer == 0)
	{
		return;
	}
	const unsigned int place = static_cast<unsigned int>(m_pRacer->m_pRacerStats->m_position);
	if (place <= 9)
	{
		unsigned int frames[10];
		frames[0] = HUDHash_POS_1;
		frames[1] = HUDHash_POS_2;
		frames[2] = HUDHash_POS_3;
		frames[3] = HUDHash_POS_4;
		frames[4] = HUDHash_POS_5;
		frames[5] = HUDHash_POS_6;
		frames[6] = HUDHash_POS_7;
		frames[7] = HUDHash_POS_8;
		frames[8] = HUDHash_POS_9;
		frames[9] = HUDHash_POS_10;
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetToKeyframe(0x84FD92FB, frames[place], true);
	}
}

// The weapon icon texture of each weapon type on the map (0 for the types with none).

int JumboMapHUD::GetWeaponTextureHash(int weapon)
{
	switch (weapon)
	{
	case ::kWPN_ROCKET:
	case ::kWPN_ROCKET_ALT:
	case ::kWPN_ARENA_ROCKET:
	case ::kWPN_TORPEDO:
	case ::kWPN_TORPEDO_ALT:
	case ::kWPN_ARENA_TORPEDO:
	case KWPN_RC_HOMING_MISSILE:
		return 0x088932C7;
	case ::kWPN_1ST_PLACE_ATTACK_PROJECTILE:
		return 0x3B0051C1;
	case ::kWPN_NON_HOMING_ROCKET:
	case ::kWPN_NON_HOMING_ROCKET_ALT:
	case ::kWPN_ARENA_NON_HOMING_ROCKET:
	case ::kWPN_WATER_ICE_CANNON:
	case ::kWPN_AIR_ICE_CANNON:
		return static_cast<int>(0xB3FD4EB0);
	case ::kWPN_ROCKET_ALLSTAR:
	case ::kWPN_ALLSTAR:
	case ::kWPN_MINE_ALLSTAR:
	case ::kWPN_BLAST_ALLSTAR:
		return static_cast<int>(0x94070E16);
	case ::kWPN_FLIPPY:
	case ::kWPN_FLIPPY_ALT:
		return 0x5FCAD096;
	case ::kWPN_BOOST:
		return static_cast<int>(0xFD069F09);
	case ::kWPN_SHIELD:
		return static_cast<int>(0x82D094B2);
	case ::kWPN_MINE:
		return static_cast<int>(0xACFE538E);
	case ::kWPN_FIREWORK:
		return static_cast<int>(0xAA1AE7C2);
	case ::kWPN_BLAST:
		return 0x63C30914;
	case ::kWPN_WARP:
		return static_cast<int>(0xD7868C81);
	case ::kWPN_TIME:
		return 0x7DFC2858;
	case ::kWPN_SUPER_GLOVE:
		return 0x04AC14A4;
	default:
		return 0;
	}
}

JumboMapHUD::JumboMapHUD()
{
	m_viewSize = 2e+02f;
	m_placingsMade = 0;
	m_mapX = 0.0f;
	m_pRacer = 0;
	m_mapY = 0.0f;
	m_shown = 0;
	m_mapWidth = 0.0f;
	m_wholeMap = 1;
	m_mapHeight = 0.0f;
}

JumboMapHUD::~JumboMapHUD()
{
}

// UpdateWeaponMarkers: outside the tools (the settings' tool mode), the active weapons (up to 22) that have an icon
// and are not of the kinds left off the map (0x16, 0x17, 0x26 and 0x28 on) are collected with their
// positions and icon textures. When the pad screen is not acting as the primary display each one's
// position is taken through the inverse of the map camera and shown as its SumoTool object
// (32 pixels square, centred, scale 0.5, mirrored across with the track); every object left over is
// hidden.

void JumboMapHUD::UpdateWeaponMarkers()
{
	using namespace SlSimdMath;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		return;
	}
	unsigned int index;
	WeaponObject* weapon = RaceHandler::m_pWorld->m_pWeaponManager->GetFirstActiveWeapon(index);
	m_numWeaponIcons = 0;
	unsigned int i = 0;
	for (; m_numWeaponIcons < 22 && weapon != 0; weapon = RaceHandler::m_pWorld->m_pWeaponManager->GetNextActiveWeapon(index))
	{
		const int type = weapon->m_type;
		const int texture = GetWeaponTextureHash(type);
		if (texture != 0 && type < 0x28 && (type < 0x16 || (type > 0x17 && type != ::kWPN_SUPER_GLOVE)))
		{
			m_weaponIcons[m_numWeaponIcons].m_position = weapon->m_position;
			m_weaponIcons[m_numWeaponIcons].m_texture = texture;
			++m_numWeaponIcons;
		}
	}
	if (SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary == 0)
	{
		const SlMat toMap = SlSimdMath::Inverse(SlMat(m_mapCamera));
		const float aspect = m_height / m_width;
		const float iconWidth = 32.0f / m_width;
		const float iconHeight = 32.0f / m_height;
		for (; i < m_numWeaponIcons; ++i)
		{
			const unsigned int objectHash = g_JumboMapHUD_IconObjects[i];
			CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(objectHash);
			if (object != 0)
			{
				SlVector4 local;
				Transform(SlVec(m_weaponIcons[i].m_position), toMap).Store(local);
				const float mirror = g_GameConfig.m_mirrored != 0 ? -1.0f : 1.0f;
				const float scaleX = 1.0f / m_viewSize;
				const float mapX = -scaleX * local.X() * mirror;
				const float x = (mapX + 1.0f) * 0.5f;
				const float scaleY = 1.0f / (m_viewSize * aspect);
				const float mapY = -scaleY * local.Z();
				const float y = (mapY + 1.0f) * 0.5f;
				object->ShowObject();
				CurrentKeyFrameState* const state = object->GetKeyFrameState();
				state->m_alpha = 0xFF;
				state->m_x = x - iconWidth * 0.5f;
				state->m_y = y - iconHeight * 0.5f;
				state->m_scaleX = 0.5f;
				state->m_scaleY = 0.5f;
				object->SetLayer(0x70);
				object->SetOverrideType(OverrideType_Position);
				object->SetOverrideType(OverrideType_Scale);
				static_cast<CTextureObject*>(object)->SetNewTexture(m_weaponIcons[i].m_texture);
			}
		}
		if (i >= 22)
		{
			return;
		}
	}
	for (; i < 22; ++i)
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(g_JumboMapHUD_IconObjects[i], true);
	}
}

// A racer hit by a status effect: its marker on the map keeps the state it had and for two seconds it
// spins, green and slowly for 0x48000, blue and shaking at a fixed angle for 0x400. Then the state is
// put back.

void JumboMapHUD::UpdateMarkerEffect(int index, Racer* racer, CurrentKeyFrameState* state)
{
	JumboMapWeaponMarker& marker = g_JumboMapHUD_WeaponMarkers[index];
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	const unsigned int status = racer->m_statusController.m_activeStatusMask & 0x73BC86;
	if (status != 0 && marker.m_active == 0)
	{
		marker.m_saved = *state;
		marker.m_time = 0.0f;
		marker.m_active = 1;
		marker.m_status = status;
	}
	if (marker.m_active == 0)
	{
		return;
	}
	const float time = marker.m_time + dt;
	marker.m_time = time;
	if (time > 2.0f)
	{
		marker.m_active = 0;
		state->m_rotation = marker.m_saved.m_rotation;
		state->m_scaleX = marker.m_saved.m_scaleX;
		state->m_scaleY = marker.m_saved.m_scaleY;
		state->m_red = marker.m_saved.m_red;
		state->m_green = marker.m_saved.m_green;
		state->m_blue = marker.m_saved.m_blue;
		return;
	}
	const double kTurn = 6.2831855f;
	float rate = 2.0f;
	if ((marker.m_status & 0x48000) != 0)
	{
		state->m_red = 0;
		state->m_green = 0xFF;
		state->m_blue = 0;
		rate = 0.5f;
	}
	else if ((marker.m_status & 0x400) != 0)
	{
		state->m_red = 0;
		state->m_green = 0;
		state->m_blue = 0xFF;
		rate = 0.0f;
		const float angle = static_cast<float>(marker.m_time * 6.0f * kTurn);
		state->m_scaleX = static_cast<float>(sin(angle) * 0.2f + marker.m_saved.m_scaleX);
	}
	const float angle = static_cast<float>(marker.m_time * rate * kTurn);
	state->m_rotation = static_cast<float>(fmod(static_cast<double>(angle), kTurn));
}

// one touch object of the table per racer on the jumbo map (the game type's count, else the
// active racers), reporting to the HUD
void JumboMapHUD::AddTouchObjects()
{
	const unsigned int count = RaceHandler::m_pGameType != 0 ? RaceHandler::m_pGameType->GetJumboMapNumRacers() : RaceHandler::m_iNumActiveRacers;
	for (unsigned int i = 0; i < count; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->AddTouchObject(g_JumboMapHUD_PlacingEntries[i].m_touchObject,
			static_cast<SecondaryScreenManager::TouchCallback*>(this));
	}
}

bool JumboMapHUD::CameraWindowIsOn()
{
	return m_cameraWindow == kWindow_On;
}

bool JumboMapHUD::CameraWindowIsOff()
{
	return m_cameraWindow == kWindow_Off;
}

int JumboMapHUD::RearViewWindowIsOn()
{
	return m_rearViewWindow == kWindow_On;
}

int JumboMapHUD::RearViewWindowIsOff()
{
	return m_rearViewWindow == kWindow_Off;
}

void JumboMapHUD::StartTeleport()
{
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->ShowSumoToolScene(HASH_TELEPORT, 1);
	SceneManager* const playScenes = ToolSceneManager();
	playScenes->PlayObjectAnimByHash(kScene_PadScreen, HUDHash_ANIM_START, HUDHash_KEYFRAME_0, HUDHash_KEYFRAME_1, PLAYBACK_LINEAR, -1, true);
	m_teleport = kTeleport_Open;
}

void JumboMapHUD::StopTeleport()
{
	ToolSceneManager()->PlayObjectAnimByHash(kScene_PadScreen, HUDHash_KEYFRAME_1, HUDHash_ANIM_END, PLAYBACK_LINEAR, true);
	m_teleport = kTeleport_Stopped;
}

void JumboMapHUD::OnUpdate()
{
	// the window panels finish opening (2 -> 0) or closing (3 -> 1)
	const bool cameraFinished = static_cast<char>(ToolSceneManager()->IsObjectAnimFinished(0x87F0FC20)) != 0;
	if (m_cameraWindow == kWindow_Opening)
	{
		if (cameraFinished)
		{
			m_cameraWindow = kWindow_On;
		}
	}
	else if (m_cameraWindow == kWindow_Closing && cameraFinished)
	{
		m_cameraWindow = kWindow_Off;
	}
	const bool rearViewFinished = static_cast<char>(ToolSceneManager()->IsObjectAnimFinished(0xF0092EA8)) != 0;
	if (m_rearViewWindow == kWindow_Opening)
	{
		if (rearViewFinished)
		{
			m_rearViewWindow = kWindow_On;
		}
	}
	else if (m_rearViewWindow == kWindow_Closing && rearViewFinished)
	{
		m_rearViewWindow = kWindow_Off;
	}
	const bool finished = static_cast<char>(ToolSceneManager()->IsObjectAnimFinished(kScene_PadScreen)) != 0;
	if (m_teleport == kTeleport_Stopped && finished)
	{
		m_teleport = kTeleport_Closed;
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->ShowSumoToolScene(HASH_TELEPORT, 0);
	}
}

void JumboMapHUD::OnTouch(unsigned int object, float, float, int touchEvent)
{
	enum
	{
		kTouch_Down = 1
	};
	if (m_weaponCamera.Get() == 0)
	{
		return;
	}
	for (unsigned int index = 0; index < 10; ++index)
	{
		if (g_JumboMapHUD_PlacingEntries[index].m_touchObject == object)
		{
			if (touchEvent == kTouch_Down)
			{
				SlDebugPrintfNoLevel("TOUCHED A RACER ON DRC - %d\n", index);
				Racer* const current = m_weaponCamera->m_followingRacer ? m_weaponCamera->m_pRacer : 0;
				m_weaponCamera->TrackRacer(0);
				const int racer = g_JumboMapHUD_PlacingEntries[index].m_racer;
				Racer* const touched = RaceHandler::m_ppCar != 0 && racer >= 0 && racer < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[racer] : 0;
				if (current != touched)
				{
					m_weaponCamera->TrackRacer(touched);
				}
			}
			return;
		}
	}
}

// Each racer shown on the jumbo map (the game type's count, slot 61, or every active racer) shows
// the weapon in its inventory's current slot (the inventory service of the racer): the placing
// entry changes its icon when the weapon's texture changes.

void JumboMapHUD::UpdatePlacingWeapons()
{
	int racers = RaceHandler::m_iNumActiveRacers;
	if (RaceHandler::m_pGameType != 0)
	{
		racers = RaceHandler::m_pGameType->GetJumboMapNumRacers();
	}
	for (int i = 0; i < racers; ++i)
	{
		JumboMapPlacingEntry& entry = g_JumboMapHUD_PlacingEntries[i];
		const int index = entry.m_racer;
		Racer* const racer = RaceHandler::m_ppCar != 0 && index >= 0 && index < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[index] : 0;
		Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
		if (inventory == 0)
		{
			continue;
		}
		const int slot = inventory->m_selectedSlot[inventory->m_context];
		const int weapon = inventory->GetWeaponInSlot(slot);
		const int texture = weapon >= 0 ? GetWeaponTextureHash(weapon) : 0;
		if (texture != entry.m_weaponIcon)
		{
			entry.m_weaponIcon = texture;
			entry.UpdateIcons();
		}
	}
}

void JumboMapHUD::UpdateRacerMarkers()
{
	using namespace SlSimdMath;
	if (SeApp::ms_pSingleton->m_settings.m_toolMode != 0)
	{
		return;
	}
	int i = 0;
	if (SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary == 0 && m_pRacer != 0)
	{
		const SlMat toMap = SlSimdMath::Inverse(SlMat(m_mapCamera));
		unsigned int visible = 0xFFFFFFFF;
		if (RaceHandler::m_pGameType != 0)
		{
			visible = RaceHandler::m_pGameType->GetJumboMapVisibleRacers();
		}
		const float aspect = m_height / m_width;
		const float iconWidth = 64.0f / m_width;
		const float iconHeight = 64.0f / m_height;
		for (; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			CObjectEntry* const object = ToolSceneManager()->GetSumoObject(g_JumboMapHUD_RacerObjects[i]);
			if (object == 0)
			{
				continue;
			}
			Racer* const racer = RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[i] : 0;
			if (racer == 0 || racer->GetEntity(::eVehicleType_Current) == 0 || (visible & (1 << i)) == 0)
			{
				ToolSceneManager()->HideObject(g_JumboMapHUD_RacerObjects[i], true);
				continue;
			}
			const int human = racer->IsHumanControlled();
			SlVector4 local;
			Transform(SlVec(racer->GetPhysPosition()), toMap).Store(local);
			const float mirror = g_GameConfig.m_mirrored != 0 ? -1.0f : 1.0f;
			const float scaleX = 1.0f / m_viewSize;
			const float mapX = -scaleX * local.X() * mirror;
			float x = (mapX + 1.0f) * 0.5f;
			const float scaleY = 1.0f / (aspect * m_viewSize);
			const float mapY = -scaleY * local.Z();
			float y = (mapY + 1.0f) * 0.5f;
			object->ShowObject();
			if (m_wholeMap == 0)
			{
				if (x < 0.0f || x > 1.0f || y < 0.0f || y > 1.0f)
				{
					object->HideObject();
				}
				x = m_mapX / 850.0f + (m_mapWidth / 850.0f) * x;
				y = m_mapY / 480.0f + (m_mapHeight / 480.0f) * y;
			}
			CurrentKeyFrameState* const state = object->GetKeyFrameState();
			float scale = human != 0 ? 1.2f : 1.0f;
			if (m_wholeMap == 0)
			{
				scale = 1.0f;
			}
			state->m_alpha = human != 0 ? 0xFF : 0xB4;
			state->m_x = x - iconWidth * 0.5f;
			state->m_y = y - iconHeight * 0.5f;
			state->m_scaleX = scale;
			state->m_scaleY = scale;
			state->m_z = human != 0 ? 0.1f : 0.2f;
			UpdateMarkerEffect(i, racer, state);
			object->SetOverrideType(OverrideType_Position);
			object->SetOverrideType(OverrideType_Scale);
			object->SetOverrideType(OverrideType_Rotation);
			object->SetOverrideType(OverrideType_Colour);
			object->SetOverrideType(OverrideType_Depth);
			static_cast<CTextureObject*>(object)->SetNewTexture(racer->GetBigIconHash());
		}
		if (i >= 12)
		{
			return;
		}
	}
	for (; i < 12; ++i)
	{
		ToolSceneManager()->HideObject(g_JumboMapHUD_RacerObjects[i], true);
	}
}

// CameraWindowOn / RearViewWindowOn: the first update after the window was asked for (off) opens
// it: the state becomes opening and the window object's open animation plays.
void JumboMapHUD::CameraWindowOn()
{
	if (m_cameraWindow != kWindow_Off)
	{
		return;
	}
	m_cameraWindow = kWindow_Opening;
	ToolSceneManager()->PlayObjectAnimByHash(kScene_Windows, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
}

void JumboMapHUD::CameraWindowOff()
{
	if (m_cameraWindow != kWindow_On)
	{
		return;
	}
	m_cameraWindow = kWindow_Closing;
	ToolSceneManager()->PlayObjectAnimByHash(kScene_Windows, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
}

void JumboMapHUD::RearViewWindowOn()
{
	if (m_rearViewWindow != kWindow_Off)
	{
		return;
	}
	m_rearViewWindow = kWindow_Opening;
	ToolSceneManager()->PlayObjectAnimByHash(kScene_RearView, HUDHash_ANIM_ON_START, HUDHash_ANIM_ON_END, PLAYBACK_LINEAR, true);
}

void JumboMapHUD::RearViewWindowOff()
{
	if (m_rearViewWindow != kWindow_On)
	{
		return;
	}
	m_rearViewWindow = kWindow_Closing;
	ToolSceneManager()->PlayObjectAnimByHash(kScene_RearView, HUDHash_ANIM_OFF_START, HUDHash_ANIM_OFF_END, PLAYBACK_LINEAR, true);
}

void JumboMapHUD::UpdateHUD(bool showPlacings)
{
	if (static_cast<int>(SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->m_actAsPrimary) != 0)
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideScene(HASH_JUMBOMAP);
		CameraWindowOff();
		RearViewWindowOff();
		return;
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowScene(HASH_JUMBOMAP);
	if (RaceHandler::m_iNumActiveRacers == 0)
	{
		return;
	}
	UpdateRacerMarkers();
	if (showPlacings)
	{
		UpdateWeaponMarkers();
		if (m_placingsMade == 0)
		{
			InitPlacingDisplay();
		}
		UpdatePlacingOrder();
		UpdatePlacingWeapons();
		UpdatePlayerHiLight();
		return;
	}
	for (int i = 0; i < 22; ++i)
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(g_JumboMapHUD_IconObjects[i], true);
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(kObject_PlayerHiLight, true);
}

// Scheduled for deletion: both cameras let go; the HUD may go once it is no longer shown.
int JumboMapHUD::OnScheduledForDeletion()
{
	m_weaponCamera = 0;
	m_rearViewCamera = 0;
	return m_shown == 0;
}

// Creating the HUD: the twelve weapon marker slots are cleared, along with the placing display and
// the selected marker (-1). With no second-screen clone player, no forced four-way split and a
// single party player, the first racer whose pad is active gets the weapon camera and the rear
// view camera, each created and started. The node's flag 0x2000 is then
// cleared (notified, with the edit copy in edit mode) and the node base finishes (always 1).
int JumboMapHUD::OnCreate()
{
	for (unsigned int i = 0; i < 12; ++i)
	{
		g_JumboMapHUD_WeaponMarkers[i].m_unknown4 = 0.0f;
		g_JumboMapHUD_WeaponMarkers[i].m_active = 0;
	}
	m_placingsMade = 0;
	m_selectedMarker = -1;
	if (g_GameConfig.m_secondaryScreenUser < 0 && g_GameConfig.m_splitScreenRender == 0 && g_GameConfig.m_numLocal == 1)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[i] : 0;
			if (racer == 0 || racer->GetGamepad() == 0)
			{
				continue;
			}
			if (racer->GetGamepad()->IsViewport() == 0)
			{
				continue;
			}
			m_weaponCamera = SeCreateNode<WeaponCamera>();
			m_weaponCamera->OnCreate();
			m_rearViewCamera = SeCreateNode<WiiURearViewCamera>();
			m_rearViewCamera->OnCreate();
			break;
		}
	}
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return SeInstanceNode::OnCreate();
}

// The SumoTool scene manager keeps its render callbacks in a tree. Adding a callback first takes
// out one with the same key and inserts it (its links cleared); removing takes out the one with its
// key.
void SceneManager::AddToolCallback(CSumoToolCallbackClass* callback)
{
	RemoveToolCallback(callback);
	m_callbacks.Insert(callback);
}

// The jumbo map is shown once. Its weapon camera (render callback named
// "RENDERWINDOW") and rear view camera (callback named "REARVIEW") have their callbacks added to
// the scene manager and are given the map; the touch objects are added and the two tool scenes
// (0x2C5A6264 looping, 0x0497BFE1) start; the redraw flags are set.
void JumboMapHUD::OnAddedToGraph()
{
	if (m_shown != 0)
	{
		return;
	}
	if (m_weaponCamera != 0)
	{
		WeaponCamSTCB* const callback = m_weaponCamera->m_pCallback;
		if (callback != 0)
		{
			callback->m_key = Hash("RENDERWINDOW");
			ToolSceneManager()->AddToolCallback(callback);
		}
		m_weaponCamera->SetJumboMapHUD(SePtr<JumboMapHUD >(this));
	}
	if (m_rearViewCamera != 0)
	{
		RearViewCamSTCB* const callback = m_rearViewCamera->m_pRenderCallback;
		if (callback != 0)
		{
			callback->m_key = Hash("REARVIEW");
			ToolSceneManager()->AddToolCallback(callback);
		}
		m_rearViewCamera->SetJumboMapHUD(SePtr<JumboMapHUD >(this));
	}
	AddTouchObjects();
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StartSumoToolScene(HASH_JUMBOMAP, 1, 0);
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StartSumoToolScene(HASH_TELEPORT, 0, 0);
	m_cameraWindow = kWindow_Off;
	m_rearViewWindow = kWindow_Off;
	m_teleport = kTeleport_Closed;
	m_shown = 1;
}

// Hiding the jumbo map undoes OnAddedToGraph (the cameras out of the graph, the callbacks removed, the cameras given no map and disabled, the
// scenes stopped and the placings' touch objects removed).
void JumboMapHUD::TimeToDie()
{
	if (m_shown == 0)
	{
		return;
	}
	m_shown = 0;
	if (m_weaponCamera != 0)
	{
		m_weaponCamera->RemoveFromGraph(1);
		WeaponCamSTCB* const callback = m_weaponCamera->m_pCallback;
		if (callback != 0)
		{
			ToolSceneManager()->RemoveToolCallback(callback);
		}
		m_weaponCamera->SetJumboMapHUD(SePtr<JumboMapHUD >());
		m_weaponCamera->Disable();
	}
	if (m_rearViewCamera != 0)
	{
		m_rearViewCamera->RemoveFromGraph(1);
		RearViewCamSTCB* const callback = m_rearViewCamera->m_pRenderCallback;
		if (callback != 0)
		{
			ToolSceneManager()->RemoveToolCallback(callback);
		}
		m_rearViewCamera->SetJumboMapHUD(SePtr<JumboMapHUD >());
		m_rearViewCamera->Disable();
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StopSumoToolScene(HASH_TELEPORT);
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->StopSumoToolScene(HASH_JUMBOMAP);
	for (unsigned int i = 0; i < 10; ++i)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->RemoveTouchObjects(g_JumboMapHUD_PlacingEntries[i].m_touchObject);
	}
}

// 0x006A5CD0: forwards to JumboMapHUD::TimeToDie (0x006A5BA0)
void JumboMapHUD::OnRemovedFromGraph()
{
	this->::JumboMapHUD::TimeToDie();
}

void JumboMapHUD::OnDelete()
{
}

void JumboMapHUD::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x00685830 folded into WeaponCamera::OnCreatedObjectFromFile on PC (identical code)
int JumboMapHUD::OnCreatedObjectFromFile()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_NoUpdateCallback);
	return 1;
}
