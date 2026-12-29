#include "GameStateViewer.h"
#include "Libraries/Race/Source/Animator.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/Driver.h"
#include "GameState_Viewer.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "Libraries/Race/Source/GenHashTable_AnimationHashes.h"
#include "Libraries/Race/Source/AnimationManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/World.h"
#include "AnimList.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/AnimSequenceManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SeCore/Common/SePtrBase.h"
#include "Track.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SeCore/Common/SePtr.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlPadChannelState.h"
#include "SlInput/Common/SlKeyboardRecord.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "CameraManager.h"
#include "GameCamera.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/GenHashTable_TextHashes.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <string.h>
#include <math.h>

// the nine menu rows of the viewer's second screen: the row's highlight object, its text object
// and the text generator made by OnEnter
struct ViewerMenuRow
{
	unsigned int m_highlight;
	unsigned int m_text;
	CStringGenerator* m_generator;
};

struct ViewerTooltipObjects
{
	unsigned int m_tip;
	unsigned int m_icon;
	unsigned int m_text;
};

struct ViewerTooltipSettings
{
	unsigned char m_shown;
	unsigned char m_pad[3];
	unsigned int m_iconTexture;
	unsigned int m_text;
};

namespace
{
	const int kNumLists = 128;

	// Guessed: the names.
	enum
	{
		kKeyChannel = 10
	};

	const float kTurn = 6.2831855f;
}

int g_iViewEndSequenceFor = -1;  // 0x00BA173C

ViewerMenuRow g_ViewerMenuRows[9] = {
	{ HASH_SCREEN_2_ANIM_BAR_1_GROUP, HASH_SCREEN_2_ANIM_TEXT_1, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_2_GROUP, HASH_SCREEN_2_ANIM_TEXT_2, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_3_GROUP, HASH_SCREEN_2_ANIM_TEXT_3, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_4_GROUP, HASH_SCREEN_2_ANIM_TEXT_4, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_5_GROUP, HASH_SCREEN_2_ANIM_TEXT_5, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_6_GROUP, HASH_SCREEN_2_ANIM_TEXT_6, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_7_GROUP, HASH_SCREEN_2_ANIM_TEXT_7, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_8_GROUP, HASH_SCREEN_2_ANIM_TEXT_8, 0 },
	{ HASH_SCREEN_2_ANIM_BAR_9_GROUP, HASH_SCREEN_2_ANIM_TEXT_9, 0 }
};  // 0x00BA1868
ViewerTooltipObjects g_ViewerTooltipObjects[6] = {
	{ HASH_SCREEN_2_TIP_1_GROUP, HASH_SCREEN_2_BUTTON_IMG_1, HASH_SCREEN_2_TIP_TEXT_1 },
	{ HASH_SCREEN_2_TIP_2_GROUP, HASH_SCREEN_2_BUTTON_IMG_2, HASH_SCREEN_2_TIP_TEXT_2 },
	{ HASH_SCREEN_2_TIP_3_GROUP, HASH_SCREEN_2_BUTTON_IMG_3, HASH_SCREEN_2_TIP_TEXT_3 },
	{ HASH_SCREEN_2_TIP_4_GROUP, HASH_SCREEN_2_BUTTON_IMG_4, HASH_SCREEN_2_TIP_TEXT_4 },
	{ HASH_SCREEN_2_TIP_5_GROUP, HASH_SCREEN_2_BUTTON_IMG_5, HASH_SCREEN_2_TIP_TEXT_5 },
	{ HASH_SCREEN_2_TIP_6_GROUP, HASH_SCREEN_2_BUTTON_IMG_6, HASH_SCREEN_2_TIP_TEXT_6 }
};  // 0x00A2E120
ViewerTooltipSettings g_ViewerTooltipSettings[6] = {
	{ 1,{ 0, 0, 0 }, HASH_Btn_360_leftright_tga, HASH_TOOLTIP_CHARACTER },
	{ 1,{ 0, 0, 0 }, HASH_Btn_360_left_bumper_tga, HASH_TOOLTIP_CHARANIMS },
	{ 1,{ 0, 0, 0 }, HASH_Btn_360Y_tga, HASH_TOOLTIP_TRANSFORM },
	{ 1,{ 0, 0, 0 }, HASH_Btn_360A_tga, HASH_TOOLTIP_PLAYANIM },
	{ 1,{ 0, 0, 0 }, HASH_Btn_360_back_tga, HASH_TOOLTIP_DRIVE },
	{ 1,{ 0, 0, 0 }, HASH_Btn_360_start_tga, HASH_TOOLTIP_HELP }
};  // 0x00A2E168

int g_AnimViewMode;  // 0x00C51900

float g_ViewerTurntableTime;  // 0x00C518F8
unsigned int g_ViewerToggle;  // 0x00C518FC
unsigned int g_ViewerTrackHidden;  // 0x00C518F4
unsigned int g_ViewerVehicleNames[4] = { HASH_VEHICLE_CAR, HASH_VEHICLE_PLANE, HASH_VEHICLE_BOAT, 0 }; // 0x00A2E1B0
// OnExit frees the animation lists, closes the viewer's second screen scene, deletes the debug
// text generators of the nine menu rows and ends the race with the normal ten racers.
void GameState_Viewer::OnExit()
{
	for (int i = 0; i < kNumLists; ++i)
	{
		AnimList& vehicle = m_vehicleLists[i];
		void* const vehicleEntries = vehicle.m_entries;
		if (vehicleEntries != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(vehicleEntries, 1);
			vehicle.m_entries = 0;
		}
		AnimList& driver = m_driverLists[i];
		void* const driverEntries = driver.m_entries;
		if (driverEntries != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(driverEntries, 1);
			driver.m_entries = 0;
		}
	}
	if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		const unsigned int screen = Hash("SCREEN_2");
		ToolSceneManager()->KillScene(screen);
	}
	for (int i = 0; i < 9; ++i)
	{
		if (g_ViewerMenuRows[i].m_generator != 0)
		{
			delete g_ViewerMenuRows[i].m_generator;
		}
		g_ViewerMenuRows[i].m_generator = 0;
	}
	RaceHandler::StopRace();
	RaceHandler::ChangeNumberOfRacers(10);
}

void GameState_Viewer::HideCars()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (i == m_selectedRacer)
		{
			continue;
		}
		if (RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Car) != 0)
		{
			RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Car)->Disable(0, 1);
		}
		if (RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Plane) != 0)
		{
			RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Plane)->Disable(0, 1);
		}
		if (RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Boat) != 0)
		{
			RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Boat)->Disable(0, 1);
		}
		if (RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Transform) != 0)
		{
			RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Transform)->Disable(0, 1);
		}
	}
}

// the other racers show the same vehicle form as the selected one
void GameState_Viewer::ShowCars()
{
	Racer* const selected = RaceHandler::GetCar(m_selectedRacer);
	const int shownType = selected != 0 ? selected->GetVehicleModelType() : 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (i == m_selectedRacer)
		{
			continue;
		}
		for (int type = 0; type < 128; ++type)
		{
			VehicleModel* const model = RaceHandler::GetCar(i)->GetVehicleModel(static_cast<eVehicleTypes>(type));
			if (type == shownType)
			{
				if (model != 0)
				{
					RaceHandler::GetCar(i)->GetVehicleModel(static_cast<eVehicleTypes>(type))->Enable(0, 1);
				}
			}
			else if (model != 0)
			{
				RaceHandler::GetCar(i)->GetVehicleModel(static_cast<eVehicleTypes>(type))->Disable(0, 1);
			}
		}
	}
}

// shows the six tool tips of the second screen (the tip, its icon and its text; settings: shown,
// icon texture, text) or rewinds the tool tip group when the tips are off.
void GameState_Viewer::SetupTooltips()
{
	if (m_tooltipsOn == 0)
	{
		const unsigned int start = Hash("ANIM_ON_START");
		const unsigned int group = Hash("SCREEN_2\\TOOL_TIPS_GROUP");
		ToolSceneManager()->MoveObjectToKeyFrame(group, start, PLAYBACK_LINEAR, true);
		return;
	}
	for (int i = 0; i < 6; ++i)
	{
		if (g_ViewerTooltipSettings[i].m_shown == 0)
		{
			ToolSceneManager()->HideObject(g_ViewerTooltipObjects[i].m_tip, true);
			continue;
		}
		const unsigned int end = Hash("ANIM_ON_END");
		const unsigned int group = Hash("SCREEN_2\\TOOL_TIPS_GROUP");
		ToolSceneManager()->MoveObjectToKeyFrame(group, end, PLAYBACK_LINEAR, true);
		ToolSceneManager()->ShowObject(g_ViewerTooltipObjects[i].m_tip, true);
		ToolSceneManager()->SetNewTexture(g_ViewerTooltipObjects[i].m_icon, g_ViewerTooltipSettings[i].m_iconTexture);
		ToolSceneManager()->ChangeTextObjectString(g_ViewerTooltipObjects[i].m_text, g_ViewerTooltipSettings[i].m_text);
	}
}

bool GameState_Viewer::AnimExists(GenHashTable_AnimationHashes hash, const char** set)
{
	if (set[0] == 0)
	{
		return 0;
	}
	const sAnimStateInfo* const defs = RaceHandler::m_pWorld->m_pAnimationManager->GetAnimDefs(set[0], set[1]);
	const AnimStateDef* const table = defs != 0 ? defs->m_pStates : 0;
	if (table == 0)
	{
		return 0;
	}
	for (int group = 0; table[group].m_hash != HASH_AnimStateUnknown; ++group)
	{
		const AnimationControllerStreamInfo* const entries = table[group].m_pStreams;
		if (entries == 0)
		{
			continue;
		}
		for (int entry = 0; entries[entry].m_nameHash != HASH_Anim_Unknown; ++entry)
		{
			if (entries[entry].m_nameHash == hash)
			{
				return 1;
			}
		}
	}
	return 0;
}

GameState_Viewer::GameState_Viewer()
	: m_tooltipsOn(1), m_vehicleMode(0), m_selectedRacer(0), m_displayedRacers(1), m_cycleMode(1), m_transforming(0), m_cursor(0),
	  m_pDriverStream(0), m_pAltDriverStream(0), m_pVehicleStream(0), m_crowdTimer(0)
{
	for (int i = 0; i < kNumLists; ++i)
	{
		if (m_vehicleLists[i].m_entries != 0)
		{
			m_vehicleLists[i].m_entries = 0;
		}
		if (m_driverLists[i].m_entries != 0)
		{
			m_driverLists[i].m_entries = 0;
		}
	}
}

void GameState_Viewer::PlayAnim(int index, bool loop, bool resetVehicle)
{
	Racer* const racer = RaceHandler::GetCar(m_selectedRacer);
	const AnimList* const list = m_pAnimList;
	if (racer == 0 || list == 0 || !(index < list->m_count || index == -1) || list->m_entries == 0)
	{
		return;
	}

	Driver* driver = racer->m_pDriver;
	Animator* const driverAnimator = driver != 0 ? driver->GetMyAnimator() : 0;
	Animator* const vehicleAnimator = racer->GetVehicleAnimator();
	if (driverAnimator != 0)
	{
		if (m_pDriverStream != 0)
		{
			driverAnimator->StopAnimation(m_pDriverStream);
			m_pDriverStream = 0;
		}
		if (index >= 0)
		{
			m_pDriverStream = driverAnimator->PlayAnimation(list->m_entries[index]->m_nameHash, 1.0f, loop);
		}
		if (m_pDriverStream == 0)
		{
			m_pDriverStream = driverAnimator->PlayAnimation(HASH_Anim_Drive, 1.0f, loop);
		}
	}
	driver = racer->m_pDriver;
	if (driver != 0 && driver->m_altModel.m_model != 0)
	{
		if (m_pAltDriverStream != 0)
		{
			driver->m_altModel.m_animator.StopAnimation(m_pAltDriverStream);
			m_pAltDriverStream = 0;
		}
		if (index >= 0)
		{
			m_pAltDriverStream = driver->m_altModel.m_animator.PlayAnimation(list->m_entries[index]->m_nameHash, 1.0f, loop);
		}
		if (m_pAltDriverStream == 0)
		{
			m_pAltDriverStream = driver->m_altModel.m_animator.PlayAnimation(HASH_Anim_Drive, 1.0f, loop);
		}
	}

	const char vehicleMode = static_cast<char>(m_vehicleMode);
	if (vehicleMode == 1 && resetVehicle)
	{
		index = -1;
	}
	else if (vehicleMode != 0)
	{
		return;
	}
	if (vehicleAnimator != 0)
	{
		if (m_pVehicleStream != 0)
		{
			vehicleAnimator->StopAnimation(m_pVehicleStream);
			m_pVehicleStream = 0;
		}
		if (index >= 0)
		{
			m_pVehicleStream = vehicleAnimator->PlayAnimation(list->m_entries[index]->m_nameHash, 1.0f, loop);
		}
		if (m_pVehicleStream == 0)
		{
			m_pVehicleStream = vehicleAnimator->PlayAnimation(HASH_Anim_Drive, 1.0f, loop);
		}
	}
}

void GameState_Viewer::CreateAnimList()
{
	for (int i = 0; i < kNumLists; ++i)
	{
		AnimList& list = m_vehicleLists[i];
		void* const listEntries = list.m_entries;
		if (listEntries != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(listEntries, 1);
			list.m_entries = 0;
		}
		list.m_count = 0;
	}
	m_pAnimList = &m_vehicleLists[0];
	m_cursor = 0;

	Racer* const racer = RaceHandler::GetCar(m_selectedRacer);
	if (racer == 0)
	{
		return;
	}
	const RacerInfo* const info = GameDatabase::GetRacer(racer->m_characterName.AsChar());
	if (info == 0)
	{
		return;
	}
	// (type, set) pairs: the racer's four vehicle animation sets, the rest empty
	const char* sets[kNumLists * 2] =
	{
		"car", info->m_pCarAnimationFilePrefix,
		"boat", info->m_pBoatAnimationFilePrefix,
		"plane", info->m_pPlaneAnimationFilePrefix,
		"transform", info->m_pTransformAnimationFilePrefix,
		0, 0,
	};

	for (int i = 0; i < kNumLists; ++i)
	{
		AnimList& list = m_vehicleLists[i];
		if (sets[i * 2] == 0)
		{
			continue;
		}
		const sAnimStateInfo* const defs = RaceHandler::m_pWorld->m_pAnimationManager->GetAnimDefs(sets[i * 2], sets[i * 2 + 1]);
		const AnimStateDef* const table = defs != 0 ? defs->m_pStates : 0;
		if (table == 0)
		{
			continue;
		}
		unsigned int count = 0;
		for (int group = 0; table[group].m_hash != HASH_AnimStateUnknown; ++group)
		{
			const AnimationControllerStreamInfo* const entries = table[group].m_pStreams;
			if (entries != 0)
			{
				for (int entry = 0; entries[entry].m_nameHash != HASH_Anim_Unknown; ++entry)
				{
					++count;
				}
			}
		}
		list.m_entries = new AnimationControllerStreamInfo * [count];
		list.m_count = 0;
		for (int group = 0; table[group].m_hash != HASH_AnimStateUnknown; ++group)
		{
			AnimationControllerStreamInfo* const entries = table[group].m_pStreams;
			if (entries != 0)
			{
				for (int entry = 0; entries[entry].m_nameHash != HASH_Anim_Unknown; ++entry)
				{
					list.m_entries[list.m_count++] = &entries[entry];
				}
			}
		}
	}

	// the driver's animations of each set that the vehicle set does not have
	for (int i = 0; i < kNumLists; ++i)
	{
		AnimList& list = m_driverLists[i];
		const char** const set = &sets[i * 2];
		if (set[0] == 0)
		{
			continue;
		}
		const ::sAnimStateInfo* const defs = RaceHandler::m_pWorld->m_pAnimationManager->GetAnimDefs("driver", set[1]);
		const AnimStateDef* const table = defs != 0 ? defs->m_pStates : 0;
		if (table == 0)
		{
			continue;
		}
		unsigned int count = 0;
		for (int group = 0; table[group].m_hash != HASH_AnimStateUnknown; ++group)
		{
			const AnimationControllerStreamInfo* const entries = table[group].m_pStreams;
			if (entries != 0)
			{
				for (int entry = 0; entries[entry].m_nameHash != HASH_Anim_Unknown; ++entry)
				{
					GenHashTable_AnimationHashes hash;
					hash = static_cast<GenHashTable_AnimationHashes>(entries[entry].m_nameHash);
					if (AnimExists(hash, set) == 0)
					{
						++count;
					}
				}
			}
		}
		list.m_entries = new AnimationControllerStreamInfo * [count];
		list.m_count = 0;
		for (int group = 0; table[group].m_hash != HASH_AnimStateUnknown; ++group)
		{
			AnimationControllerStreamInfo* const entries = table[group].m_pStreams;
			if (entries != 0)
			{
				for (int entry = 0; entries[entry].m_nameHash != HASH_Anim_Unknown; ++entry)
				{
					GenHashTable_AnimationHashes hash;
					hash = static_cast<GenHashTable_AnimationHashes>(entries[entry].m_nameHash);
					if (AnimExists(hash, set) == 0)
					{
						list.m_entries[list.m_count++] = &entries[entry];
					}
				}
			}
		}
	}
}

void GameState_Viewer::OnUpdate()
{
	const unsigned int count = static_cast<unsigned int>(g_pKeyboardDevices->size());
	SlInputDevice* const keyboard = count != 0 ? (*g_pKeyboardDevices)[0] : 0;
	if (count != 0 && keyboard != 0)
	{
		if ((keyboard->m_pKeyboardRecords[keyboard->GetCleanedFocusChannelRead(kKeyChannel)].m_down[kSlKey_LeftControl] != 0 ||
			keyboard->m_pKeyboardRecords[keyboard->GetCleanedFocusChannelRead(kKeyChannel)].m_down[kSlKey_RightControl] != 0) &&
			keyboard->m_pKeyboardRecords[keyboard->GetCleanedFocusChannelRead(kKeyChannel)].m_released[kSlKey_H] != 0)
		{
			// the HUD layer
			SePtr<SeNodeBase> hud(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->m_node);
			if ((hud->m_nodeFlags & SeNodeBaseFlag_EnableRender) == 0)
			{
				hud->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
			}
			else
			{
				hud->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
			}
		}
		if (m_crowdTimer == 0)
		{
			if ((keyboard->m_pKeyboardRecords[keyboard->GetCleanedFocusChannelRead(kKeyChannel)].m_down[kSlKey_LeftControl] != 0 ||
				keyboard->m_pKeyboardRecords[keyboard->GetCleanedFocusChannelRead(kKeyChannel)].m_down[kSlKey_RightControl] != 0) &&
				keyboard->m_pKeyboardRecords[keyboard->GetCleanedFocusChannelRead(kKeyChannel)].m_released[kSlKey_I] != 0)
			{
				if (RaceHandler::m_iNumActiveRacers <= 10)
				{
					RaceHandler::ChangeNumberOfRacers(25);
					CreateAnimList();
				}
				else
				{
					for (int i = 1; i != RaceHandler::m_iNumActiveRacers; ++i)
					{
						RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Car)->m_pEntity->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender);
						RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Boat)->m_pEntity->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender);
						RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Plane)->m_pEntity->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender);
						RaceHandler::GetCar(i)->GetVehicleModel(eVehicleType_Transform)->m_pEntity->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender);
					}
					// (not in the original: 16 60 Hz ticks' worth of the race part's ticks)
					m_crowdTimer = static_cast<int>(SeTickRate::Ticks(16, SeTickRate::PartN(SeTickRate::kPart_Race)));
					CreateAnimList();
				}
			}
		}
		else if (--m_crowdTimer == 0)
		{
			RaceHandler::ChangeNumberOfRacers(1);
		}
	}
	RaceHandler::UpdateTimers();
	RaceHandler::UpdateRacerInfos();
	RaceHandler::UpdateCurrentPositions();
	RaceHandler::UpdateRaceCompleteStatus();
}

// With the menu off the selected racer drives the track root: the root is turned to the racer's
// heading (flattened onto the ground) and placed at the racer's ground position, then slid along
// the heading by a distance that grows or shrinks with the racer's speed (by the direction it moves
// along the heading) and wraps every 50 units. With the menu on every active racer is put back on
// its grid slot (flipped round when the toggle is set) and the root is reset to the identity.
void GameState_Viewer::UpdateVehiclePositions()
{
	static float m_fTravel = 0.0f;  // 0x00C519AC
	using namespace SlSimdMath;
	Racer* const racer = RaceHandler::GetCar(m_selectedRacer);
	Track* const track = RaceHandler::m_pTrack;
	if (m_tooltipsOn == 0)
	{
		if (racer == 0 || track == 0)
		{
			return;
		}
		SlBody* const body = racer->GetPhysicsBody();
		SlVector4 heading;
		heading = body->m_worldTransform.row[2];
		heading.Y() = 0.0f;
		SlVector4 ground;
		ground = body->m_worldTransform.row[3];
		const SlVec forward = Normalise4(SlVec(heading));
		const SlVec up = SlVec(g_SlVector4_YAxis);
		const SlVec right = Normalise4(Cross3(forward, up));
		const SlVec along = Normalise4(Cross3(right, up));
		ground.Y() = 0.0f;
		const SePtr<SeInstanceTransformNode> root = track->GetRoot();
		SeInstanceTransformNode* const node = root.Get();
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		right.Store(node->m_local.row[0]);
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		SlVec(g_SlVector4_YAxis).Store(node->m_local.row[1]);
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		along.Store(node->m_local.row[2]);
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		node->m_local.row[3] = ground;
		const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		if (racer->GetPhysicsBody()->BodyPracticallyStill() == 0)
		{
			const float moving = Dot3(SlVec(racer->GetLinVelocity()), along).X();
			if (moving < 0.0f)
			{
				m_fTravel = Sqrt(LengthSq3(SlVec(racer->GetLinVelocity()))).X() * dt + m_fTravel;
			}
			else
			{
				m_fTravel = m_fTravel - Sqrt(LengthSq3(SlVec(racer->GetLinVelocity()))).X() * dt;
			}
			m_fTravel = static_cast<float>(fmod(static_cast<double>(m_fTravel), 50.0));
		}
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		const SlVec offset = TransformNormal(SlVec(0.0f, 0.0f, m_fTravel, 0.0f), node->m_local);
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		(SlVec(node->m_local.row[3]) + offset).Store(node->m_local.row[3]);
	}
	else
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			RaceHandler::InitGridPosition(RaceHandler::GetCar(i), i, RaceHandler::m_iNumActiveRacers, 1 << m_cycleMode, 0);
			if (g_ViewerToggle != 0)
			{
				const SlMatrix4& world = RaceHandler::GetCar(i)->GetPhysicsBody()->m_worldTransform;
				SlMatrix4 flipped;
				flipped.row[0] = world.row[0];
				flipped.row[1] = world.row[1];
				flipped.row[2] = world.row[2];
				flipped.row[3] = world.row[3];
				(SlVec(cMinusOne) * SlVec(flipped.row[0])).Store(flipped.row[0]);
				(SlVec(cMinusOne) * SlVec(flipped.row[1])).Store(flipped.row[1]);
				(SlVec(cMinusOne) * SlVec(flipped.row[2])).Store(flipped.row[2]);
				RaceHandler::GetCar(i)->GetPhysicsBody()->SetWorldTransform(flipped);
			}
		}
		const SePtr<SeInstanceTransformNode> root = track->GetRoot();
		root->SignalDirty();
		root->m_bLocalChanged = 1;
		StoreIdentity(root->m_local);
	}
}

void GameState_Viewer::SetTrackDisplay(int display)
{
	// the car: the track shown and the water's flag 2 cleared; the boat: the track hidden and the water's flag 2 set;
	// any other (-1 none, the plane): the track hidden and the flag cleared
	switch (display)
	{
	case -1:
	default:
		RaceHandler::m_pTrack->GetRootNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableRenderDebug);
		WaterManager::ms_pSE_RTTI_SINGLETON->ClearWaterNodeFlags(2);
		break;
	case eVehicleType_Car:
		RaceHandler::m_pTrack->GetRootNode()->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableRenderDebug, 0);
		WaterManager::ms_pSE_RTTI_SINGLETON->ClearWaterNodeFlags(2);
		break;
	case eVehicleType_Boat:
		RaceHandler::m_pTrack->GetRootNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableRenderDebug);
		WaterManager::ms_pSE_RTTI_SINGLETON->SetWaterNodeFlags(2);
		break;
	}
}

void GameState_Viewer::UpdateDebugRaceControls()
{
	static float time = 0.0f;  // 0x00C519B0
	const unsigned int padCount = static_cast<unsigned int>(g_pInputDevices->size());
	SlInputDevice* const pad = padCount != 0 ? g_pInputDevices->front() : 0;
	Racer* racer = RaceHandler::GetCar(m_selectedRacer);

	// the turntable demo
	if (g_ViewerTurntableTime > 0.0f)
	{
		g_ViewerTurntableTime = g_ViewerTurntableTime + SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		const int next = racer->GetVehicleModelType() + 1;
		if (static_cast<float>(next) * kTurn < g_ViewerTurntableTime && !(next == 1 && g_ViewerTurntableTime > 12.566371f))
		{
			const int type = next > 2 ? 0 : next;
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				if (RaceHandler::GetCar(i)->GetVehicleModelType() != type)
				{
					RaceHandler::GetCar(i)->AnimViewerSwitchVehicle(static_cast<eVehicleTypes>(type));
				}
			}
		}
		if (g_ViewerTurntableTime > 25.132742f)
		{
			g_ViewerTurntableTime = 0.0f;
			const unsigned int screen = Hash("SCREEN_2");
			ToolSceneManager()->ShowScene(screen);
		}
	}
	else
	{
		if (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_analogs[14] > 0.2f)
		{
			g_ViewerTurntableTime = 0.1f;
			const unsigned int screen = Hash("SCREEN_2");
			ToolSceneManager()->HideScene(screen);
		}
	}
	if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_pressed & SlGamepadButton_LeftThumb) != 0)
	{
		g_ViewerToggle = g_ViewerToggle == 0 ? 1u : 0u;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const other = RaceHandler::GetCar(i);
		if (other->GetTransformState() != 1 || other->GetVehicleModelType() > 2)
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("SCREEN_2\\VEHICLE_TEXT"), Hash("VEHICLE_TRANSFORM"));
			m_transforming = 1;
			return;
		}
	}
	if (m_transforming == 1)
	{
		m_transforming = 0;
	}
	racer = RaceHandler::GetCar(m_selectedRacer);
	(racer)->m_pGameCamera->Reset();

	if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_pressed & SlGamepadButton_Start) != 0)
	{
		if (g_AnimViewMode == 0)
		{
			g_iViewEndSequenceFor = 0;
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				SlDebugPrintfNoLevel("Adding Racer %u finisher. UpdateDebugRaceControls().\n", i);
				RaceHandler::AddFinisher(i, eFinishReason_Finished);
			}
			g_AnimSequence.OnEnter();
			g_AnimViewMode = 1;
		}
	}
	else if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_pressed & SlGamepadButton_Back) != 0)
	{
		if (g_AnimViewMode == 0)
		{
			g_ViewerTrackHidden = g_ViewerTrackHidden == 0 ? 1u : 0u;
			if (g_ViewerTrackHidden == 0)
			{
				RaceHandler::m_pTrack->GetRootNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableRenderDebug);
				WaterManager::ms_pSE_RTTI_SINGLETON->ClearWaterNodeFlags(2);
			}
			else
			{
				SetTrackDisplay(racer->GetVehicleModelType());
			}
		}
	}
	else
	{
		const unsigned int repeating = (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_repeating & SlGamepadButton_RightTrigger) != 0;
		AnimList* const list = m_pAnimList;
		if (m_tooltipsOn == 0 || list == 0)
		{
			const unsigned int text = Hash("SCREEN_2\\VEHICLE_TEXT");
			ToolSceneManager()->ChangeTextObjectString(text, g_ViewerVehicleNames[racer->GetVehicleModelType()]);
			return;
		}
		const int previousRacer = m_selectedRacer;
		const int previousDisplayed = m_displayedRacers;
		{
			const unsigned int fade = Hash("FADE_START");
			const unsigned int object = Hash("SCREEN_2\\SELECT_ANIMS_FADE");
			ToolSceneManager()->MoveObjectToKeyFrame(object, fade, PLAYBACK_LINEAR, false);
		}
		const bool driver = (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_repeating & SlGamepadButton_LeftTrigger) == 0x1000;
		m_vehicleMode = driver;
		if (driver)
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("SCREEN_2\\ANIM_TITLE_TEXT"), Hash("TITLE_CHARACTER_ANIMS"));
			m_pAnimList = &m_driverLists[racer->GetVehicleModelType()];
		}
		else
		{
			ToolSceneManager()->ChangeTextObjectString(Hash("SCREEN_2\\ANIM_TITLE_TEXT"), Hash("TITLE_VEHICLE_ANIMS"));
			m_pAnimList = &m_vehicleLists[racer->GetVehicleModelType()];
		}
		if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_pressed & SlGamepadButton_B) != 0)
		{
			if (repeating == 0)
			{
				const int displayed = m_displayedRacers == 1 ? RaceHandler::m_iNumActiveRacers : 1;
				m_displayedRacers = displayed;
				if (displayed != previousDisplayed)
				{
					if (displayed == 1)
					{
						HideCars();
					}
					else
					{
						ShowCars();
					}
				}
			}
			else
			{
				m_cycleMode = (m_cycleMode + 1) % 3;
			}
		}
		if (1 < m_displayedRacers)
		{
			if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_pressed & SlGamepadButton_DPadRight) != 0 &&
				++m_selectedRacer == RaceHandler::m_iNumActiveRacers)
			{
				m_selectedRacer = 0;
			}
			if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_pressed & SlGamepadButton_DPadLeft) != 0 && --m_selectedRacer < 0)
			{
				m_selectedRacer = RaceHandler::m_iNumActiveRacers - 1;
			}
		}
		if (previousRacer != m_selectedRacer)
		{
			PlayAnim(-1, true, true);
			CreateAnimList();
			racer = RaceHandler::GetCar(m_selectedRacer);
			GameCamera* const camera = (racer)->m_pGameCamera;
			camera->Reset();
			CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
			cameras->SetDefaultGameCameraForViewport(0, camera);
			RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(0);
			SetupTooltips();
		}
		if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(kKeyChannel)].m_pressed & SlGamepadButton_Y) != 0)
		{
			// every racer to the next (vehicle list) or previous (driver list) vehicle type
			const unsigned int fade = Hash("FADE_END");
			const unsigned int object = Hash("SCREEN_2\\SELECT_ANIMS_FADE");
			ToolSceneManager()->MoveObjectToKeyFrame(object, fade, PLAYBACK_LINEAR, false);
			int type = m_vehicleMode == 0 ? racer->GetVehicleModelType() + 1 : racer->GetVehicleModelType() - 1;
			if (type >= 3)
			{
				type = 0;
			}
			else if (type < 0)
			{
				type = 2;
			}
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				if (RaceHandler::GetCar(i)->GetVehicleModelType() != type)
				{
					RaceHandler::GetCar(i)->AnimViewerSwitchVehicle(static_cast<eVehicleTypes>(type));
				}
			}
			if (g_ViewerTrackHidden != 0)
			{
				SetTrackDisplay(type);
			}
			return;
		}
		if (!(time > 0.0f))
		{
			if (pad->IsChannelRepeating(kKeyChannel, 1))
			{
				--m_cursor;
				time = 0.1f;
			}
			if (pad->IsChannelRepeating(kKeyChannel, 2))
			{
				++m_cursor;
				time = 0.1f;
			}
		}
		else
		{
			time = time - SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
		if (list->m_count <= m_cursor)
		{
			m_cursor = list->m_count - 1;
		}
		if (m_cursor < 0)
		{
			m_cursor = 0;
		}
		if (g_AnimViewMode != 0)
		{
			if (pad->IsChannelPressed(kKeyChannel, 0x10))
			{
				// the next racer's end of race sequence: it swaps places with the winner
				if (RaceHandler::m_iNumActiveRacers <= ++g_iViewEndSequenceFor)
				{
					g_iViewEndSequenceFor = 0;
				}
				Racer* const first = RaceHandler::m_ppCar[0];
				RaceHandler::m_ppCar[0] = RaceHandler::m_ppCar[g_iViewEndSequenceFor];
				RaceHandler::m_ppCar[g_iViewEndSequenceFor] = first;
				for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
				{
					SlDebugPrintfNoLevel("Adding Racer %u finisher. UpdateDebugRaceControls().\n", i);
					RaceHandler::AddFinisher(i, eFinishReason_Finished);
				}
				g_AnimSequence.OnEnter();
			}
			else if (pad->IsChannelPressed(kKeyChannel, 0x20))
			{
				g_AnimSequence.OnEnter();
			}
		}
		else
		{
			if (pad->IsChannelPressed(kKeyChannel, 0x10))
			{
				PlayAnim(m_cursor, false, true);
			}
			else if (pad->IsChannelPressed(kKeyChannel, 0x20))
			{
				PlayAnim(m_cursor, true, true);
			}
		}

		Animator* animator;
		if (m_vehicleMode == 0)
		{
			animator = racer->GetVehicleAnimator();
		}
		else
		{
			Driver* const driverObject = racer->m_pDriver;
			animator = driverObject == 0 ? 0 : driverObject->GetMyAnimator();
		}
		for (int row = 0; row < 9; ++row)
		{
			const int index = row - 4 + m_cursor;
			const unsigned int highlight = g_ViewerMenuRows[row].m_highlight;
			if (index < 0 || list->m_count <= index)
			{
				ToolSceneManager()->HideObject(highlight, true);
				continue;
			}
			const char* const name = list->m_entries[index]->m_animName;
			strcpy(static_cast<CSizedStringGen*>(g_ViewerMenuRows[row].m_generator)->m_pBuffer, name);
			ToolSceneManager()->ShowObject(g_ViewerMenuRows[row].m_highlight, true);
			CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(g_ViewerMenuRows[row].m_highlight);
			if (state != 0)
			{
				const bool has = animator != 0 && animator->FindAnimation(list->m_entries[index]->m_animName) != 0;
				if (has)
				{
					state->m_colour = 0xFFC0FFC0u;
				}
				else
				{
					state->m_colour = 0xFF8080FFu;
				}
			}
			ToolSceneManager()->SetOverrideType(g_ViewerMenuRows[row].m_highlight, OverrideType_Colour);
		}
	}
	const unsigned int text = Hash("SCREEN_2\\VEHICLE_TEXT");
	ToolSceneManager()->ChangeTextObjectString(text, g_ViewerVehicleNames[racer->GetVehicleModelType()]);
}

void GameState_Viewer::OnEnter()
{
	SlAudio_Wwise::ms_DisableAudio = 1;
	RaceHandler::SetGameViewports();
	RaceHandler::Enable3DRendering();
	RaceHandler::m_pTrack->Enable();
	RaceHandler::SetAllRacersAlternateState(0);
	m_displayedRacers = RaceHandler::m_iNumActiveRacers;
	const unsigned int screen = Hash("SCREEN_2");
	ToolSceneManager()->CreateScene(screen, true, 0);
	ToolSceneManager()->ChangeTextObjectString(Hash("SCREEN_2\\TXT_360_BACK"), Hash("TOOL_TIP_17"));
	ToolSceneManager()->ChangeTextObjectString(Hash("SCREEN_2\\TXT_PS3_SELECT"), Hash("TOOL_TIP_17"));
	ToolSceneManager()->ChangeTextObjectString(Hash("SCREEN_2\\MODE_TEXT"), Hash("MODE_DRIVE"));
	ToolSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_2\\MODE_GROUP"), Hash("ANIM_ON_END"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_2\\VEHICLE_GROUP"), Hash("ANIM_ON_END"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_2\\SELECT_ANIMS_GROUP"), Hash("ANIM_ON_END"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
	if (m_tooltipsOn != 0)
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("SCREEN_2\\MODE_TEXT"), Hash("MODE_VIEW"));
		const unsigned int fade = Hash("FADE_START");
		const unsigned int object = Hash("SCREEN_2\\SELECT_ANIMS_FADE");
		ToolSceneManager()->MoveObjectToKeyFrame(object, fade, PLAYBACK_LINEAR, false);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("SCREEN_2\\SELECT_ANIMS_GROUP"), Hash("ANIM_ON_END"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
	}
	for (int row = 0; row < 9; ++row)
	{
		CStringGenerator* const text = new CSizedStringGen(128);
		const unsigned int object = g_ViewerMenuRows[row].m_text;
		g_ViewerMenuRows[row].m_generator = text;
		ToolSceneManager()->ChangeTextObjectString(object, text);
		unsigned int highlight;
		unsigned int end;
		unsigned int start;
		if (row == 4)
		{
			end = Hash("SELECTED_ON_END");
			start = Hash("SELECTED_ON_END");
			highlight = g_ViewerMenuRows[4].m_highlight;
		}
		else
		{
			end = Hash("SELECTED_ON_START");
			start = Hash("SELECTED_ON_START");
			highlight = g_ViewerMenuRows[row].m_highlight;
		}
		ToolSceneManager()->PlayObjectAnimByHash(highlight, start, end, PLAYBACK_LINEAR, true);
	}
	CreateAnimList();
	SetupTooltips();
	RaceHandler::m_pTrack->GetRootNode()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableRenderDebug);
	WaterManager::ms_pSE_RTTI_SINGLETON->ClearWaterNodeFlags(2);
}

void GameState_Viewer::OnSynchronisedUpdate()
{
	if (g_AnimViewMode == 1)
	{
		g_AnimSequence.OnUpdate();
	}
	UpdateVehiclePositions();
	UpdateDebugRaceControls();
}
