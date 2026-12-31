#include "FrontEndManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "ToolSceneManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "SlInput/Common/SlGamepad.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "sGameFile.h"
#include "GenHashTable_GameHashes.h"
#include "GameConfig.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "ResourceList.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SceneItem.h"
#include "SceneRecord.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "GameManager.h"
#include "ResourceManager.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlTouchPad.h"
#include "SeCore/Common/SeApp.h"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include <float.h>

class SeMenu;

namespace
{
	const unsigned int kOverrideType_Dragged = 0xF2;

	const float kTouchScale = 1000.0f;
	const float kSwipeEpsilon = FLT_EPSILON;
	const float kSwipeDamping = 6.3216f;  // a second (the original kept 0.9 of the speed an update)
}

// the debug front end's resources: the small loading scene (replaced by ui\test.ss when that exists)
sGameFile sFrontEndResources[2] =
{
	{ ::eResourceType_SumoTool, "ui\\frontend\\smallloading\\smallloading" },
	{ ::eResourceType_None, "" },
};  // 0x00B64D50
ResourceList FrontEndManager::m_FrontEndResources;  // 0x00BC7870
ExcelData FrontEndManager::m_FrontEndExcelData;  // 0x00BC7874

SeManagerBase* FrontEndManager::ms_pSE_RTTI_SINGLETON;  // 0x00E9A414

// a cell of a worksheet column by its hash (the cell returned as its first word)
const unsigned int* Column::FindCellByHash(unsigned int hash)
{
	const unsigned int count = m_cellCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		const ColumnCell* const cell = &m_cells[i];
		if (cell->m_hash == hash)
		{
			return &cell->m_hash;
		}
	}
	return 0;
}

// a resource table (ended by a zero type) into the game data resource list
void FrontEndManager::AddFrontEndResources(sGameFile* resources)
{
	for (int i = 0; resources[i].m_type != 0; ++i)
	{
		m_FrontEndResources.AddResource(resources[i].m_name.m_text, resources[i].m_type, false);
	}
}

// Transitions play ANIM_ON_START / ANIM_ON_END on the transition object and every item; a transition is
// finished when every animation is. The callbacks select the character / the track (showing its image and
// its header text), go to a scene (state 5) or start the game. The hashes of the cell type names are kept.
void FrontEndManager::StartSceneTransition(bool closing)
{
	SceneManager* const scenes = ToolSceneManager();
	const unsigned int anim = Hash(closing ? "ANIM_ON_END" : "ANIM_ON_START");
	SceneRecord* const scene = m_pScene;
	if (scenes == 0 || scene == 0)
	{
		return;
	}
	scenes->MoveObjectToKeyFrame(scene->m_transition, anim, PLAYBACK_LINEAR, true);
	for (unsigned int i = 0; i < m_pScene->m_numItems; ++i)
	{
		scenes->MoveObjectToKeyFrame(m_pScene->m_items[i].m_controller, anim, PLAYBACK_LINEAR, true);
	}
}

int FrontEndManager::IsSceneTransitionFinished() const
{
	SceneManager* const scenes = ToolSceneManager();
	if (scenes == 0 || m_pScene == 0)
	{
		return 1;
	}
	int finished = 1;
	finished &= scenes->IsObjectAnimFinished(m_pScene->m_transition) != 0;
	for (unsigned int i = 0; i < m_pScene->m_numItems; ++i)
	{
		finished &= scenes->IsObjectAnimFinished(m_pScene->m_items[i].m_controller) != 0;
	}
	return finished;
}

void FrontEndManager::CharSel_SelectCharacter(CollisionInfo& info)
{
	SceneManager* const scenes = ToolSceneManager();
	if (scenes == 0)
	{
		return;
	}
	m_car = info.m_params[0][2];
	scenes->SetNewTexture(Hash("CHARACTER_SELECT\\SELECTED_CHAR_IMAGE"), info.m_params[1][2]);
	scenes->ChangeTextObjectString(Hash("CHARACTER_SELECT\\STATS_TEXT_HEADER"), info.m_params[2][2]);
}

void FrontEndManager::TrackSel_SelectTrack(CollisionInfo& info)
{
	SceneManager* const scenes = ToolSceneManager();
	if (scenes == 0)
	{
		return;
	}
	m_track = info.m_params[0][2];
	scenes->SetNewTexture(Hash("EVENT_SELECT\\SELECTED_TRACK_IMAGE"), info.m_params[1][2]);
	scenes->ChangeTextObjectString(Hash("EVENT_SELECT\\STATS_TEXT_HEADER"), info.m_params[2][2]);
}

FrontEndManager::FrontEndManager()
	: m_pScene(0), m_state(kState_LoadResources), m_fadeInTime(0.0f), m_fadeTimer(0.0f), m_fadeOutTime(0.0f), m_car(0), m_track(0)
{
	m_iPriority = 0xFFFFFF;
}

SE_RTTI* FrontEndManager::GetSE_RTTI() const
{
	return &FrontEndManager::m_SE_RTTI;
}

SE_RTTI* FrontEndManager::GetSE_RTTIPtr() const
{
	return &FrontEndManager::m_SE_RTTI;
}

int FrontEndManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int FrontEndManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void FrontEndManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

SeManagerBase* FrontEndManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

// The debug front end's scene: a scene record (the scene name hash, the transition object, the item
// count, and the items: an active flag, bound to a swipe, the swipe kind, the swipe
// position and speed, the controller object, the collision object, the callback hash and four parameter
// cells, each with a value), read from the "Scenes" worksheet (the game data's excel sheets) by SetupScene.
void FrontEndManager::SetupScene(unsigned int name)
{
	if (m_pScene != 0)
	{
		if (m_pScene->m_items != 0)
		{
			delete[] m_pScene->m_items;
		}
		delete m_pScene;
		m_pScene = 0;
	}
	Worksheet* const scenes = m_FrontEndExcelData.GetWorksheet(Hash("Scenes"));
	if (scenes == 0)
	{
		return;
	}
	Column* const column = scenes->GetColumnByName(name);
	if (column == 0)
	{
		return;
	}
	m_pScene = new SceneRecord;
	m_pScene->m_scene = column->GetUint(Hash("SceneName"), 0);
	m_pScene->m_transition = column->GetUint(Hash("TransitionObject"), 0);
	Worksheet* const items = m_FrontEndExcelData.GetWorksheet(column->GetUint("SceneItems", 0));
	if (items == 0)
	{
		return;
	}
	m_pScene->m_numItems = items->m_columnCount;
	m_pScene->m_items = new CollisionInfo[m_pScene->m_numItems];
	for (unsigned int i = 0; i < items->m_columnCount; ++i)
	{
		CollisionInfo* const item = &m_pScene->m_items[i];
		Column* const entry = items->GetColumnByIndex(i);
		if (entry == 0 || item == 0)
		{
			continue;
		}
		item->m_active = 1;
		item->m_boundSwipe = entry->GetUint(Hash("BoundSwipe"), 0) != 0;
		item->m_swipeKind = static_cast<SwipeTouch>(entry->GetUint(Hash("SwipeTouch"), 0));
		item->m_controller = entry->GetUint(Hash("ControllerObject"), 0);
		item->m_collision = entry->GetUint(Hash("CollisionObject"), 0);
		item->m_callback = entry->GetUint(Hash("CallbackFunction"), 0);
		item->m_params[0] = entry->FindCellByHash(Hash("Param1"));
		item->m_params[1] = entry->FindCellByHash(Hash("Param2"));
		item->m_params[2] = entry->FindCellByHash(Hash("Param3"));
		item->m_params[3] = entry->FindCellByHash(Hash("Param4"));
	}
}

FrontEndManager::~FrontEndManager()
{
}

int FrontEndManager::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
	m_fadeOutTime = 5.0f;
	m_fadeInTime = 5.0f;
	m_fadeTimer = 0.0f;
	return 1;
}

void FrontEndManager::OnTrigger()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
}

void FrontEndManager::OnStopTrigger()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
}

// with a car and a track picked, the game config becomes a single race ("SingleRace") of that
// car (control type 7) on a completed grid at that track, the config's mode words reset to the defaults
// (the first one is 1), the transition started and the front end state set to 6, with one more word cleared.
void FrontEndManager::Start_Game(CollisionInfo&)
{
	if (m_car == 0 || m_track == 0)
	{
		return;
	}
	const SlStringT<char> event("SingleRace");
	GameManager::m_GameConfig.Reset();
	GameManager::m_GameConfig.SetEventInfo(event);
	GameManager::m_GameConfig.m_limit = 0;
	GameManager::m_GameConfig.m_numLapsOverride = 1;
	GameManager::m_GameConfig.m_missing = 0;
	for (int i = 0; i < 4; ++i)
	{
		GameManager::m_GameConfig.m_games[i] = 0;
	}
	GameManager::m_GameConfig.AddCar(m_car, EControlType_AI, 0);
	GameManager::m_GameConfig.CompleteGrid();
	GameManager::m_GameConfig.AddTrack(m_track, false);
	m_nextScene = 0;
	StartSceneTransition(false);
	m_state = kState_TransitionOut;
}

void FrontEndManager::Call(CollisionInfo& info)
{
	switch (info.m_callback)
	{
	case HASH_CharSel_SelectCharacter:
		CharSel_SelectCharacter(info);
		break;
	case HASH_Scene_Transition:
		m_nextScene = info.m_params[0][2];
		m_state = kState_StartTransitionOut;
		break;
	case HASH_TrackSel_SelectTrack:
		TrackSel_SelectTrack(info);
		break;
	case HASH_Start_Game:
		Start_Game(info);
		break;
	}
}

// The debug front end's update, by state:
// 0  the test scene file ("ui\test.ss") named in the resource table when it exists, the resources
// loaded, the audio off;
// 1  once loaded, the "VOTING" scene made (once) with its main group switched on;
// 2  once loaded, the first input device's touch pad over the whole screen (touch power on) and the
// "MainMenu" scene set up;
// 3/4  the scene made and its opening transition played, until finished (then 7);
// 5/6  the closing transition, then the scene killed and the next one set up; with none the touch
// power goes off and the game manager and this manager are triggered off;
// 7  the touch tracker drives the items: a tap on an item selects it (SELECTED) and a release calls it
// (its callback), a touch starting a swipe on a swipe item drags it (kinds 1 / 2 horizontal /
// vertical swipes, 3 the object follows the touch), and every swipe item keeps scrolling with its
// speed (wrapping, slowing by 10% a frame).
void FrontEndManager::OnUpdate()
{
	static CollisionInfo* swipeObject = 0;  // 0x00BC7824
	static CollisionInfo* collisionObject = 0;  // 0x00BC7828
	static float dragOffX = 0.0f;  // 0x00BC7820
	static float dragOffY = 0.0f;  // 0x00BC781C
	static bool votingCreated = false;  // 0x00BC782D
	static bool pressed = false;  // 0x00BC782C
	SlInputDevice* const device = SlInput::GetInputDevice(0);
	SceneManager* const scenes = ToolSceneManager();
	switch (m_state)
	{
	case kState_LoadResources:
	{
		const SlStringT<char> testScene("ui\\test.ss");
		if (ResourceManager::FileExists(testScene))
		{
			sFrontEndResources[0].m_name.m_text.Sprintf("%s", "ui\\test.ss");
		}
		AddFrontEndResources(sFrontEndResources);
		m_FrontEndResources.StartLoadResources();
		m_state = kState_Voting;
		SlAudio_Wwise::ms_DisableAudio = 1;
		break;
	}
	case kState_Voting:
		if (m_FrontEndResources.IsLoaded() && !votingCreated)
		{
			scenes->CreateScene(Hash("VOTING"), true, 0);
			scenes->SetToKeyframe(Hash("VOTING\\MAINGROUP"), Hash("ON"), true);
			scenes->PlayObjectAnimByHash(Hash("VOTING\\MAINGROUP"), Hash("SWITCH_ON_START"), Hash("SWITCH_ON_START"), Hash("SWITCH_OFF_END"),
				PLAYBACK_LINEAR, -1, true);
			votingCreated = true;
		}
		break;
	case kState_ResourcesLoaded:
		if (m_FrontEndResources.IsLoaded())
		{
			SlTouchPad* const pad = device != 0 && static_cast<SlGamepad*>(device)->m_touchConnected != 0
				? static_cast<SlTouchPad*>(static_cast<SlGamepad*>(device)->m_pTouchPads[0]) : 0;
			if (pad != 0)
			{
				// the pad's touch area is the whole screen (1000 x 1000)
				pad->SetTransform(0.0f, 0.0f, kTouchScale, kTouchScale, 0);
				SlInput::ms_uMasterPowerMask |= SlInput::kPower_Touch;
				SlInput::RefreshPower();
			}
			m_nextScene = Hash("MainMenu");
			SetupScene(m_nextScene);
			m_state = kState_CreateScene;
		}
		break;
	case kState_CreateScene:
		if (scenes != 0 && m_pScene != 0)
		{
			scenes->CreateScene(m_pScene->m_scene, true, 0);
			StartSceneTransition(true);
			m_state = kState_TransitionIn;
		}
		break;
	case kState_TransitionIn:
		if (scenes != 0 && m_pScene != 0 && IsSceneTransitionFinished() != 0)
		{
			m_state = kState_Running;
		}
		break;
	case kState_StartTransitionOut:
		if (scenes != 0 && m_pScene != 0)
		{
			StartSceneTransition(false);
			m_state = kState_TransitionOut;
		}
		break;
	case kState_TransitionOut:
		if (scenes != 0 && m_pScene != 0 && IsSceneTransitionFinished() != 0)
		{
			scenes->KillScene(m_pScene->m_scene);
			SetupScene(m_nextScene);
			m_state = kState_CreateScene;
			GameManager* const game = GameManager::ms_pSE_RTTI_SINGLETON;
			if (m_nextScene == 0 && game != 0)
			{
				SlInput::ms_uMasterPowerMask &= ~SlInput::kPower_Touch;
				SlInput::RefreshPower();
				game->OnTrigger();
				OnStopTrigger();
			}
		}
		break;
	case kState_Running:
	{
		SlTouchPad* const pad = device != 0 && static_cast<SlGamepad*>(device)->m_touchConnected != 0
			? static_cast<SlTouchPad*>(static_cast<SlGamepad*>(device)->m_pTouchPads[0]) : 0;
		if (scenes == 0 || m_pScene == 0 || pad == 0)
		{
			break;
		}
		m_tracker.Update(pad);
		// (not in the original, whose swipe speeds were a move an update: a second's)
		const float updateTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime > 0.0f ? SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime : SeTickRate::Dt();
		// (not in the original: in the units of the screens' 16:9 area)
		float x = m_tracker.m_x / kTouchScale;
		float y = m_tracker.m_y / kTouchScale;
		SiffScreenFit::PointFromScreen(&x, &y);
		x *= kTouchScale;
		y *= kTouchScale;
		if (pressed && (m_tracker.m_events & (SlSingleTouchTracker::kEvent_Tapped | SlSingleTouchTracker::kEvent_Released | SlSingleTouchTracker::kEvent_Reset)) != 0)
		{
			// released: on the selected item, it is called
			if (collisionObject != 0 && (m_tracker.m_events & SlSingleTouchTracker::kEvent_Tapped) != 0)
			{
				Call(*collisionObject);
			}
			pressed = false;
			swipeObject = 0;
		}
		else if (!pressed && (m_tracker.m_events & SlSingleTouchTracker::kEvent_Pressed) != 0)
		{
			pressed = true;
		}
		else if (collisionObject != 0)
		{
			// the selected item goes back (OFF, or else the end of its opening animation)
			if (!scenes->MoveObjectToKeyFrame(collisionObject->m_controller, Hash("OFF"), PLAYBACK_LINEAR, true))
			{
				scenes->MoveObjectToKeyFrame(collisionObject->m_controller, Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
			}
			collisionObject = 0;
		}
		if (pressed)
		{
			const bool swipeStarts = (m_tracker.m_events & SlSingleTouchTracker::kEvent_DragStarted) != 0;
			if (swipeObject == 0)
			{
				// the item under the touch: a swipe starting on a swipe item drags it, otherwise
				// the first plain item under it is selected
				bool dragging = false;
				for (unsigned int i = 0; i < m_pScene->m_numItems && !dragging; ++i)
				{
					CollisionInfo& item = m_pScene->m_items[i];
					if (item.m_active == 0)
					{
						continue;
					}
					CObjectEntry* const object = scenes->GetSumoObject(item.m_collision);
					if (object == 0 || !object->IsPointInsideObject(x / kTouchScale, y / kTouchScale))
					{
						continue;
					}
					if (swipeStarts && item.m_swipeKind != SwipeTouch_None)
					{
						if (item.m_swipeKind == SwipeTouch_Follow)
						{
							CurrentKeyFrameState* const state = object->GetKeyFrameState();
							if (state != 0)
							{
								dragOffX = state->m_x - x / kTouchScale;
								dragOffY = state->m_y - y / kTouchScale;
							}
						}
						swipeObject = &item;
						collisionObject = 0;
						dragging = true;
					}
					else if (collisionObject == 0 && item.m_swipeKind == SwipeTouch_None)
					{
						collisionObject = &item;
					}
				}
				if (!dragging && collisionObject != 0)
				{
					scenes->MoveObjectToKeyFrame(collisionObject->m_controller, Hash("SELECTED"), PLAYBACK_LINEAR, true);
				}
			}
			else
			{
				CollisionInfo* const dragged = swipeObject;
				CObjectEntry* const object = scenes->GetSumoObject(dragged->m_collision);
				if (object == 0 || (dragged->m_boundSwipe != 0 && !object->IsPointInsideObject(x / kTouchScale, y / kTouchScale)))
				{
					// a bound swipe ends when the touch leaves its object
					swipeObject = 0;
				}
				else
				{
					float rangeX = 0.0f;
					float rangeY = 0.0f;
					scenes->GetNormalisedDeltaValuesFromPosition(rangeX, rangeY, dragged->m_controller, Hash("SWIPE_START"), Hash("SWIPE_END"));
					const float deltaX = m_tracker.m_deltaX;
					const float deltaY = m_tracker.m_deltaY;
					dragged->m_swipeSpeed = 0.0f;
					if (dragged->m_swipeKind == SwipeTouch_Horizontal && (deltaX < -kSwipeEpsilon || deltaX > kSwipeEpsilon))
					{
						dragged->m_swipeSpeed = rangeX == 0.0f ? 0.0f : deltaX / (rangeX * kTouchScale * updateTime);
					}
					else if (dragged->m_swipeKind == SwipeTouch_Vertical && (deltaY < -kSwipeEpsilon || deltaY > kSwipeEpsilon))
					{
						dragged->m_swipeSpeed = rangeY == 0.0f ? 0.0f : deltaY / (rangeY * kTouchScale * updateTime);
					}
					else if (dragged->m_swipeKind == SwipeTouch_Follow)
					{
						// the object follows the touch (drawn red while dragged)
						CObjectEntry* const controller = scenes->GetSumoObject(dragged->m_controller);
						if (controller != 0)
						{
							CurrentKeyFrameState* const state = controller->GetKeyFrameState();
							state->m_colour = 0xFF0000FF;
							state->m_x = dragOffX + x / kTouchScale;
							state->m_y = y / kTouchScale + dragOffY;
							controller->SetOverrideType(static_cast<OverrideType>(kOverrideType_Dragged));
						}
					}
				}
			}
		}
		// every swipe item keeps scrolling
		for (unsigned int i = 0; i < m_pScene->m_numItems; ++i)
		{
			CollisionInfo& item = m_pScene->m_items[i];
			if (item.m_active == 0 || (item.m_swipeKind != SwipeTouch_Horizontal && item.m_swipeKind != SwipeTouch_Vertical))
			{
				continue;
			}
			item.m_swipePosition += item.m_swipeSpeed * updateTime;
			if (item.m_swipePosition < 0.0f)
			{
				item.m_swipePosition += 1.0f;
			}
			if (item.m_swipePosition > 1.0f)
			{
				item.m_swipePosition -= 1.0f;
			}
			scenes->SetObjectKeyframeByHash(item.m_controller, Hash("SWIPE_START"), Hash("SWIPE_END"), item.m_swipePosition, false);
			item.m_swipeSpeed *= SeTickRate::Kept(kSwipeDamping, updateTime);
		}
		break;
	}
	}
}

void FrontEndManager::OnClose()
{
}

void FrontEndManager::OnDeleteObjects()
{
}

void FrontEndManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void FrontEndManager::OnDelete()
{
	SeNodeBase::OnDelete();
}

// 0x005768C0 folded on PC with RaceApp_FrontEndManager::OnOpen
int FrontEndManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	// not in the original: the debug front end at every tick, as the menus (cFrontEndManager::OnOpen)
	return 1;
}
