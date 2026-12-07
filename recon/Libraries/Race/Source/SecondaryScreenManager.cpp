#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/GameManager.h"
#include "PartyManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeApp.h"
#include "SecondaryScreenManager.h"
#include "SlRender/Common/SlDisplay.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/Race/Source/Frontend/SumoToolRenderNode.h"
#include "GenHashTable_HUDHashes.h"
#include "SeCore/Common/SePerformanceTimerTick.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeSceneGraphCache.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SuMTRand.h"
#include "TextHashes.h"
#include "ToolSceneManager.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/FnvHashLiteral.h"
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeNodeBase.h"
#include <stdlib.h>
#include "SeCore/Common/SeClockManager.h"
#include <math.h>
#include "PauseHandler.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlSingleTouchTracker.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"

#include "SeRender/Common/SeWindow.h"
#include "SeSceneGraph/Common/SeScene.h"
#include "SlInput/Common/SlTouchPad.h"
#include "SeRender/Common/SeWindowNodeCreationParams.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "ResourceManager.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeRttiTemplates.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeMenu;

// The run-time class information accessors of the node classes above: GetManager returns the manager
// the class' SE_RTTI block points at (when set), GetManagerListVisible and
// Get/SetMetaFileSerialise read or write words of the block and GetSE_RTTI returns
// the block itself. The blocks are statics; each is declared extern below.
// The g_<Class>_RTTI names are descriptive.

unsigned int g_SecondaryScreen_Viewport = SlStringIdHash<16>::Calc("SecondaryScreen", kFnvOffsetBasis);                             // 0x00BC8F30  the pad screen's viewport

namespace
{
	const unsigned int kSwipeLeftScene = 0x323E344E;
	const unsigned int kSwipeLeftObject = 0x0F33C3CC;
	const unsigned int kSwipeRightScene = 0xD90E3FD7;
	const unsigned int kSwipeRightObject = 0xF733B4AE;
}

SecondaryScreenManager* SecondaryScreenManager::ms_pSE_RTTI_SINGLETON;    // 0x00E9A40C

void SecondaryScreenManager::OnClose()
{
	SeManagerBase::OnClose();
}

// pausing and resuming ask the menu for a state change (5 paused, 4 running)
void SecondaryScreenManager::SetPaused(unsigned int paused)
{
	if (paused == 0)
	{
		if (m_paused != 0)
		{
			m_paused = 0;
			if (m_mode == kMode_Race)
			{
				m_request = kRequest_Race;
			}
			return;
		}
	}
	else if (m_paused == 0)
	{
		m_paused = paused;
		if (m_mode == kMode_Race)
		{
			m_request = kRequest_RacePaused;
		}
		return;
	}
	m_paused = paused;
}

// creates a scene on the pad screen (in its viewport unless 'anyViewport')
void SecondaryScreenManager::StartSumoToolScene(unsigned int scene, unsigned int active, unsigned int anyViewport)
{
	if (scene == HASH_PRI_DRCMSG_FE)
	{
		m_pauseScene = 1;
		m_pauseTime = 0.0f;
		m_pauseFrame = 0;
	}
	if (!ToolSceneManager()->IsSceneCreated(scene))
	{
		const unsigned int viewport = anyViewport != 0 ? 0 : g_SecondaryScreen_Viewport;
		ToolSceneManager()->CreateScene(scene, active != 0, viewport);
	}
}

// a SumoTool scene is killed if it was made (the rear view scene also resets the rear view state)
void SecondaryScreenManager::StopSumoToolScene(unsigned int scene)
{
	if (scene == HASH_PRI_DRCMSG_FE)
	{
		m_pauseTime = 0.0f;
		m_pauseScene = 0;
		m_pauseFrame = 0;
	}
	if (ToolSceneManager()->IsSceneCreated(scene))
	{
		ToolSceneManager()->KillScene(scene);
	}
}

void SecondaryScreenManager::ShowSumoToolScene(unsigned int scene, unsigned int show)
{
	ToolSceneManager()->SetSceneActive(scene, show != 0);
}

// the pad screen is only used by one local player (and not in the attract mode)
int SecondaryScreenManager::GetAllowedToUse()
{
	if (PartyManager::IsInitialised() && PartyManager::CountMemberNum() > 1)
	{
		return 0;
	}
	return GameManager::ms_pSE_RTTI_SINGLETON->m_configuredDemo == 0;
}

void SecondaryScreenManager::OnDeleteObjects()
{
	SeManagerBase::OnDeleteObjects();
}

void SecondaryScreenManager::OnRegisterAttributes(SeAttribute*, SeMenu*)
{
}

// 0x0050CA90 folded on PC with CameoObjectManager::OnDelete
void SecondaryScreenManager::OnDelete()
{
	this->::SeNodeBase::OnDelete();
}

// 0x0068A050 folded on PC with ModelViewer_FrontEndManager::OnCreate
int SecondaryScreenManager::OnCreate()
{
	ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug);
	return 1;
}

// OnCreateObjects only defers to the base's "return 1" body, shared with the other overrides that do the same.
int SecondaryScreenManager::OnCreateObjects()
{
	return SeManagerBase::OnCreateObjects();
}

int SecondaryScreenManager::OnOpen()
{
	SeApp::ms_pSingleton->AddCallback(this, 1);
	return SeManagerBase::OnOpen();
}

// Both answers of the "play on DRC" dialogs: the clone list comes back and, when the dialog paused a
// running single player race, the pause ends.
void SecondaryScreenManager_OnPlayOnDrcDialogDone(SecondaryScreenManager* manager)
{
	if (manager->m_dialogOpen != 0)
	{
		manager->m_dialogOpen = 0;
		manager->m_pCloneNode->m_list = 0;
	}
	if (manager->m_mode == SecondaryScreenManager::kMode_Race && RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing && !Network_IsNetworkGame())
	{
		GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.EndLittlePause(0);
	}
}

// the render list the clone node shows (it keeps its own while the pad acts as the primary display)
void SecondaryScreenManager::SetCloneRenderList(unsigned int list, unsigned int cloneList)
{
	m_cloneRenderList = list;
	SumoToolRenderNode* const node = m_pCloneNode;
	if (node == 0)
	{
		return;
	}
	if (list == 0 || m_actAsPrimary == 0)
	{
		node->m_list = list;
	}
	if (cloneList != 0xFFFFFFFF)
	{
		node->SetCloneRenderList(cloneList);
	}
}

void SecondaryScreenManager::SetMode(int mode)
{
	m_mode = mode;
	switch (mode)
	{
	case kMode_FrontEnd:
	{
		m_request = kRequest_FrontEnd;
		break;
	}
	case kMode_Race:
	{
		m_request = kRequest_Race;
		break;
	}
	}
}

// the "swipe to the TV" prompt: the right one (1, in the pad's viewport unless the display is
// cloned) or the left one
void SecondaryScreenManager::SetSwipeScene(int side)
{
	if (ToolSceneManager()->IsSceneCreated(kSwipeLeftScene))
	{
		ToolSceneManager()->KillScene(kSwipeLeftScene);
	}
	if (ToolSceneManager()->IsSceneCreated(kSwipeRightScene))
	{
		ToolSceneManager()->KillScene(kSwipeRightScene);
	}
	if (side == 1)
	{
		bool cloned = false;
		if (SlDisplay::IsDisplayCloned() != 0)
		{
			cloned = true;
		}
		if (!static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(kSwipeRightScene))
		{
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(kSwipeRightScene, false, cloned ? 0 : g_SecondaryScreen_Viewport);
		}
		m_swipeScene = kSwipeRightScene;
		m_swipeObject = kSwipeRightObject;
		return;
	}
	if (!static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(kSwipeLeftScene))
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(kSwipeLeftScene, false, 0);
	}
	m_swipeScene = kSwipeLeftScene;
	m_swipeObject = kSwipeLeftObject;
}

// shows the swipe prompt at a position
void SecondaryScreenManager::ShowSwipeScene(unsigned int show, float x, float y)
{
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetSceneActive(m_swipeScene, show != 0);
	CObjectEntry* const object = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(m_swipeObject);
	if (object != 0)
	{
		CurrentKeyFrameState* const state = object->GetKeyFrameState();
		state->m_x = x;
		state->m_y = y;
		object->SetOverrideType(OverrideType_Position);
	}
}

// The pad screen as a clone or as the main display. The clone wish, acting as the primary display
// (the two displays' devices swapped), the clone render node (its render flag takes the
// primary state while not primary), the rear view kind (0 the scene HASH_PRI_DRCMSG_FE made / killed
// here, 1 the rear view camera), and the rear view state and timer.

void SecondaryScreenManager::CloneP(unsigned int clone)
{
	if (clone != 0)
	{
		SlDisplay::SetCloneDisplay(0);
	}
	else
	{
		// the primary display shows on device 0 or 1 and the other display on the other device
		SlDisplay::SetCloneDisplayOff();
		if (m_actAsPrimary == 0)
		{
			SlDisplay::SetDisplayMap(1, 1);
			SlDisplay::SetDisplayMap(0, 0);
		}
		else
		{
			SlDisplay::SetDisplayMap(0, 1);
			SlDisplay::SetDisplayMap(1, 0);
		}
	}
	if (m_actAsPrimary == 0)
	{
		SetSwipeScene(1);
	}
	else
	{
		SetSwipeScene(0);
	}
}

// the displays follow the primary flag: as the pad screen, the clone wish applies again and the
// rear view goes; as the main display, the displays are swapped and the rear view comes up
void SecondaryScreenManager::OnFlipDisplay()
{
	if (m_actAsPrimary != 0)
	{
		SlDisplay::SetCloneDisplayOff();
		if (m_actAsPrimary == 0)
		{
			SlDisplay::SetDisplayMap(1, 1);
			SlDisplay::SetDisplayMap(0, 0);
		}
		else
		{
			SlDisplay::SetDisplayMap(0, 1);
			SlDisplay::SetDisplayMap(1, 0);
		}
		if (m_actAsPrimary != 0)
		{
			SetSwipeScene(0);
		}
		else
		{
			SetSwipeScene(1);
		}
		SumoToolRenderNode* const node = m_pCloneNode;
		if (node != 0)
		{
			node->m_list = 0;
		}
		if (m_mode == kMode_FrontEnd)
		{
			m_pauseScene = 1;
			m_pauseTime = 0.0f;
			m_pauseFrame = 0;
			if (!ToolSceneManager()->IsSceneCreated(HASH_PRI_DRCMSG_FE))
			{
				ToolSceneManager()->CreateScene(HASH_PRI_DRCMSG_FE, true, g_SecondaryScreen_Viewport);
			}
		}
		else if (m_mode == kMode_Race)
		{
			m_pauseScene = 1;
			m_pauseTime = 0.0f;
			m_pauseFrame = 0;
			if (!ToolSceneManager()->IsSceneCreated(HASH_PRI_DRCMSG_FE))
			{
				ToolSceneManager()->CreateScene(HASH_PRI_DRCMSG_FE, true, g_SecondaryScreen_Viewport);
			}
		}
		SetSwipeScene(0);
	}
	else
	{
		CloneP(m_clone);
		SumoToolRenderNode* const node = m_pCloneNode;
		if (node != 0)
		{
			node->m_list = m_cloneRenderList;
		}
		if (m_mode == kMode_FrontEnd)
		{
			m_pauseScene = 0;
			m_pauseTime = 0.0f;
			m_pauseFrame = 0;
			if (ToolSceneManager()->IsSceneCreated(HASH_PRI_DRCMSG_FE))
			{
				ToolSceneManager()->KillScene(HASH_PRI_DRCMSG_FE);
			}
		}
		else if (m_mode == kMode_Race)
		{
			StopSumoToolScene(HASH_PRI_DRCMSG_FE);
		}
		SetSwipeScene(1);
	}
}

void SecondaryScreenManager::SetActAsPrimaryDisplay(unsigned int primary)
{
	if (primary == 0)
	{
		if (m_actAsPrimary != 0)
		{
			m_actAsPrimary = 0;
			SlDisplay::SetDisplayMap(1, 1);
			SlDisplay::SetDisplayMap(0, 0);
			OnFlipDisplay();
		}
	}
	else if (m_actAsPrimary == 0)
	{
		m_actAsPrimary = 1;
		SlDisplay::SetDisplayMap(0, 1);
		SlDisplay::SetDisplayMap(1, 0);
		OnFlipDisplay();
	}
}

void SecondaryScreenManager::SetClone(unsigned int clone)
{
	m_clone = clone;
	if (m_actAsPrimary != 0 && clone != 0)
	{
		return;
	}
	CloneP(clone);
}

// The number of input devices: the size of the device list, 0 before it exists.
unsigned int SlInput::GetNumInputDevices()
{
	if (g_pInputDevices != 0)
	{
		return static_cast<int>(g_pInputDevices->size());
	}
	return 0;
}

// Touches. The touch position is kept (where it went down, the latest) and every registered touch object
// (a list of {next, prev, object hash,
// TouchCallback}) whose SumoTool object contains the point hears of it (its callback gets object,
// x, y and event 0 down / 1 off). Going down also restarts the touch timer (cleared; a counter and its
// frequency, read once while the timer is negative, which then counts down from 10; the last step); lifting off hides the swipe
// scene and moves its object to the point with key frame state 2.
void SecondaryScreenManager::TouchDown(float x, float y)
{
	m_latestX = x;
	m_downX = x;
	m_latestY = y;
	m_downY = y;
	m_time = 0.0f;
	m_touchTimer.Tick();
	for (std::list<SecondaryScreenManager::sTouchRegister>::const_iterator it = m_touchObjects.begin();
		it != m_touchObjects.end(); ++it)
	{
		CObjectEntry* const entry = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(it->m_object);
		if (entry != 0 && it->m_pCallback != 0 && entry->IsPointInsideObject(x, y) != 0)
		{
			it->m_pCallback->OnTouch(it->m_object, x, y, 0);
		}
	}
}

void SecondaryScreenManager::TouchOff(float x, float y)
{
	m_latestX = x;
	m_latestY = y;
	for (std::list<SecondaryScreenManager::sTouchRegister>::const_iterator it = m_touchObjects.begin();
		it != m_touchObjects.end(); ++it)
	{
		CObjectEntry* const entry = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(it->m_object);
		if (entry != 0 && it->m_pCallback != 0 && entry->IsPointInsideObject(x, y) != 0)
		{
			it->m_pCallback->OnTouch(it->m_object, x, y, 1);
		}
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetSceneActive(m_swipeScene, false);
	CObjectEntry* const swipe = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->GetSumoObject(m_swipeObject);
	if (swipe != 0)
	{
		CurrentKeyFrameState* const state = swipe->GetKeyFrameState();
		state->m_x = x;
		state->m_y = y;
		swipe->SetOverrideType(OverrideType_Position);
	}
}

// every touch object registered for this object leaves the list
void SecondaryScreenManager::RemoveTouchObjects(unsigned int object)
{
	for (std::list<sTouchRegister>::iterator it = m_touchObjects.begin(); it != m_touchObjects.end();)
	{
		if (it->m_object == object)
		{
			it = m_touchObjects.erase(it);
		}
		else
		{
			++it;
		}
	}
}

// CheckTouch: the swipe filter runs; a long, level swipe (no demo, at most one party member) moves the
// game between the screens - right onto the pad (when not there yet: the displays swap, the pad acts
// as the primary screen) asks whether to play on it, left back onto the TV asks to stop (the clone
// list is shown while the dialog is open) - and a running single race pauses for the dialog. Then
// the pad's touch: the front end's touch helper sees the pad only while the second screen shows the
// game, the tracker follows it, and a touch going down, moving or lifting is passed on; a touch held
// for a third of a second shows the swipe scene where it went down.
void SecondaryScreenManager::CheckTouch()
{
	if (m_pGamepad == 0)
	{
		return;
	}
	SlTouchPad* const pad = 0 < m_pGamepad->m_touchConnected ? m_pGamepad->m_pTouchPads[0] : 0;
	::cGestureBase& gesture = m_swipeFilter;
	gesture.Update();
	if (m_swipeFilter.m_swipeDetected != 0 && m_returnToFrontEnd != 0
		&& (!PartyManager::IsInitialised() || PartyManager::CountMemberNum() <= 1)
		&& GameManager::ms_pSE_RTTI_SINGLETON->m_configuredDemo == 0)
	{
		float dx;
		float dy;
		float distance;
		m_swipeFilter.GetSwipe(&dx, &dy, &distance);
		if (distance >= 250.0 && fabsf(dy) < 40.0f)
		{
			void (* const onDone)(void*, int) = reinterpret_cast<void (*)(void*, int)>(&SecondaryScreenManager_OnPlayOnDrcDialogDone);
			void (* const onCancel)(void*) = reinterpret_cast<void (*)(void*)>(&SecondaryScreenManager_OnPlayOnDrcDialogDone);
			if (dx > 230.0)
			{
				SlDebugPrintfNoLevel("SWIPE UP \n");
				if (m_actAsPrimary != 0)
				{
					SecondaryScreenManager* const manager = ms_pSE_RTTI_SINGLETON;
					if (manager->m_actAsPrimary != 0)
					{
						manager->m_actAsPrimary = 0;
						SlDisplay::SetDisplayMap(1, 1);
						SlDisplay::SetDisplayMap(0, 0);
						manager->OnFlipDisplay();
					}
					ShowSwipeScene(0, 0.5f, 0.5f);
					if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
					{
						GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartLittlePause(0);
					}
					unsigned int list = 0;
					if (m_clone == 0)
					{
						if (m_cloneRenderList != 0 && m_pCloneNode.Get() != 0)
						{
							list = m_pCloneNode->m_cloneRenderListId;
						}
						else
						{
							list = 0;
							if (m_pCloneNode.Get() != 0)
							{
								m_dialogOpen = 1;
								m_pCloneNode->m_list = 1;
								m_pCloneNode->SetCloneRenderList(0);
							}
						}
					}
					PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_PLAYONDRC_OFF"), onDone, this, 0, 0, onCancel, list, 0);
				}
			}
			else if (dx < -230.0)
			{
				SlDebugPrintfNoLevel("SWIPE DOWN \n");
				if (m_actAsPrimary == 0)
				{
					SecondaryScreenManager* const manager = ms_pSE_RTTI_SINGLETON;
					if (manager->m_actAsPrimary == 0)
					{
						manager->m_actAsPrimary = 1;
						SlDisplay::SetDisplayMap(0, 1);
						SlDisplay::SetDisplayMap(1, 0);
						manager->OnFlipDisplay();
					}
					ShowSwipeScene(0, 0.5f, 0.5f);
					if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
					{
						GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler.StartLittlePause(0);
					}
					PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_PLAYONDRC_ON"), onDone, this, 0, 0, onCancel, -1, 0);
				}
			}
		}
	}
	if (pad == 0)
	{
		return;
	}
	if (m_actAsPrimary == 0 && m_clone == 0 && m_cloneRenderList == 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pPad = 0;
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pPad = pad;
	}
	m_tracker.Update(pad);
	const float x = m_tracker.m_x * 0.001f;
	const float y = m_tracker.m_y * 0.001f;
	if (m_touching == 0)
	{
		if (m_tracker.m_state >= 4)
		{
			m_time = 0.0f;
			m_touching = 1;
			TouchDown(x, y);
		}
		return;
	}
	m_touching = m_tracker.m_state >= 4;
	if (m_touching == 0)
	{
		TouchOff(m_latestX, m_latestY);
		return;
	}
	m_latestX = x;
	m_latestY = y;
	m_time += m_touchTimer.Tick();
	if (m_returnToFrontEnd != 0 && GetAllowedToUse() && m_time > 0.333f)
	{
		ShowSwipeScene(1, m_downX, m_downY);
	}
}

// A tool render node without a name or definition, as the node create helpers build them.

// SecondaryScreenManager: the tablet GamePad's screen (a cloned display). Members: the clone render node, its render list,
// the pad screen acts as the primary display, paused, the pause scene state, the mode (0 the race, 1 the menu), the
// requested state, the swipe scene and its object.
SecondaryScreenManager::SecondaryScreenManager()
{
	m_pauseTime = 0.0f;
	m_returnToFrontEnd = 1;
	m_clone = 1;
	m_wasSolo = 1;
	m_actAsPrimary = 0;
	m_mode = kMode_FrontEnd;
	m_request = kRequest_Check;
	m_touching = 0;
	m_pGamepad = 0;
	m_pad = 0xFF;
	m_paused = 0;
	m_pauseScene = 0;
	m_pauseFrame = 0;
	m_cloneRenderList = 0;
	m_dialogOpen = 0;
}

// The members' own destructors do all the work.
SecondaryScreenManager::~SecondaryScreenManager()
{
}

SE_RTTI* SecondaryScreenManager::GetSE_RTTI() const
{
	return &SecondaryScreenManager::m_SE_RTTI;
}

SE_RTTI* SecondaryScreenManager::GetSE_RTTIPtr() const
{
	return &SecondaryScreenManager::m_SE_RTTI;
}

SeManagerBase* SecondaryScreenManager::GetManager() const
{
	SeManagerBase** const handle = m_SE_RTTI.m_ppManager;
	if (handle != 0 && *handle != 0)
	{
		return *handle;
	}
	return 0;
}

int SecondaryScreenManager::GetManagerListVisible()
{
	return m_SE_RTTI.m_managerListVisible;
}

unsigned int SecondaryScreenManager::GetMetaFileSerialise() const
{
	return m_SE_RTTI.m_metaFileSerialise;
}

void SecondaryScreenManager::SetMetaFileSerialise(unsigned int serialise)
{
	m_SE_RTTI.m_metaFileSerialise = serialise;
}

void SecondaryScreenManager::AddTouchObject(unsigned int object, TouchCallback* callback)
{
	sTouchRegister value;
	value.m_object = object;
	value.m_pCallback = callback;
	m_touchObjects.push_back(value);
}

void SecondaryScreenManager::UpdateCommon()
{
	if ((!PartyManager::IsInitialised() || static_cast<unsigned char>(PartyManager::CountMemberNum()) < 2) && GameManager::ms_pSE_RTTI_SINGLETON->m_configuredDemo == 0)
	{
		m_wasSolo = 1;
	}
	else
	{
		if (m_actAsPrimary != 0)
		{
			m_actAsPrimary = 0;
			SlDisplay::SetDisplayMap(1, 1);
			SlDisplay::SetDisplayMap(0, 0);
			OnFlipDisplay();
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->SetSceneActive(m_swipeScene, false);
		const unsigned int pointer = m_swipeObject;
		CObjectEntry* const entry = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetSumoObject(pointer);
		if (entry != 0)
		{
			CurrentKeyFrameState* const state = entry->GetKeyFrameState();
			state->m_x = 0.5f;
			state->m_y = 0.5f;
			entry->SetOverrideType(OverrideType_Position);
		}
		if (m_wasSolo != 0 && (m_actAsPrimary == 0 || m_clone == 0))
		{
			CloneP(m_clone);
		}
		m_wasSolo = 0;
	}
	if (m_pauseScene != 0)
	{
		const float time = SeClockManager::ms_pSE_RTTI_SINGLETON->m_measuredFrameTime + m_pauseTime;
		m_pauseTime = time;
		if (m_pauseFrame != 0)
		{
			if (time > 4.0f)
			{
				m_pauseTime = 0.0f;
				CObjectEntry* const sparkle = EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->GetSumoObject(0xA0F5E2F0);
				if (sparkle != 0)
				{
					const unsigned char colours[8][3] = {
						{ 0x14, 0x14, 0xC8 },{ 0x14, 0xC8, 0x14 },{ 0xC8, 0x14, 0x14 },{ 0xC8, 0xC8, 0x14 },
						{ 0x14, 0xC8, 0xC8 },{ 0xC8, 0x14, 0xC8 },{ 0xC8, 0xC8, 0xC8 },{ 0xC8, 0x64, 0x14 } };
					CurrentKeyFrameState* const state = sparkle->GetKeyFrameState();
					float x;
					float y;
					do
					{
						do
						{
							x = ((static_cast<float>(rand() % 10) / 10.0f) * 0.3f - 0.15f) + 0.5f;
							y = (static_cast<float>(rand() % 10) / 10.0f) * 0.8f + 0.1f;
						} while (!(fabsf(x - state->m_x) > 0.1f));
					} while (!(fabsf(y - state->m_y) > 0.1f));
					unsigned int r = RandGame.genrand_u32();
					state->m_x = x;
					const unsigned int pick = r & 7;
					state->m_y = y;
					state->m_red = colours[pick][0];
					state->m_blue = colours[pick][2];
					state->m_green = colours[pick][1];
					state->m_alpha = 0xFF;
					sparkle->SetOverrideType(OverrideType_Position);
					sparkle->SetOverrideType(OverrideType_Colour);
				}
			}
		}
		else if (time > 4.0f)
		{
			m_pauseTime = 0.0f;
			m_pauseFrame = 1;
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(0x013C51CE, HUDHash_KEYFRAME_0, HUDHash_KEYFRAME_2, PLAYBACK_SMOOTH, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(0xD579B0EA, HUDHash_KEYFRAME_0, HUDHash_KEYFRAME_1, PLAYBACK_SMOOTH, true);
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->PlayObjectAnimByHash(0xA0F5E2F0, HUDHash_KEYFRAME_0, HUDHash_KEYFRAME_1, PLAYBACK_SMOOTH, true);
		}
	}
	CheckTouch();
}

// CheckForSecondaryScreen: until one is found, the first pad that is a viewport and present is the
// second screen. Its touch pad (if any) spans 1000 x 1000 and drives the swipe filter (start speed
// 25, distance 230). The manager switches on (flags 1 to 8), waits for the screen's resources, and
// makes the clone node (on the pad's viewport), a scene holding it and a full-screen window showing
// the scene, put at the head of the active windows.

void SecondaryScreenManager::CheckForSecondaryScreen()
{
	if (m_pGamepad != 0)
	{
		return;
	}
	for (unsigned int i = 0; i <SlInput::GetNumInputDevices(); ++i)
	{
		const unsigned int count = static_cast<unsigned int>(g_pInputDevices->size());
		if (count == 0 || i >= count)
		{
			continue;
		}
		SlGamepad* const device = static_cast<SlGamepad*>((*g_pInputDevices)[i]);
		if (device != 0 && device->IsViewport() != 0 && device->m_present != 0)
		{
			m_pGamepad = device;
			m_pad = i;
			break;
		}
	}
	if (m_pGamepad == 0)
	{
		return;
	}
	if (0 < m_pGamepad->m_touchConnected && m_pGamepad->m_pTouchPads[0] != 0)
	{
		SlTouchPad* const pad = 0 < m_pGamepad->m_touchConnected ? m_pGamepad->m_pTouchPads[0] : 0;
		pad->SetTransform(0.0f, 0.0f, 1000.0f, 1000.0f, 0);
		m_swipeFilter.m_pTouchPad = 0 < m_pGamepad->m_touchConnected ? m_pGamepad->m_pTouchPads[0] : 0;
		m_swipeFilter.m_startSpeed = 25.0f;
		m_swipeFilter.m_minDistance = 230.0f;
	}
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableRender | SeNodeBaseFlag_EnableUpdate | SeNodeBaseFlag_EnableRenderDebug, 0);
	m_request = kRequest_Load;
	g_pResourceManager->LoadResource(SlStringT<char>("ui\\frontend\\secondaryscreen\\secondaryscreen"), ::eResourceType_SumoTool, false);

	m_pCloneNode = SeCreateNode<SumoToolRenderNode>();
	m_pCloneNode->SetRenderList(g_SecondaryScreen_Viewport);
	m_pScene = SeCreateNode<SeInstanceSceneNode>();
	m_pScene.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_DontShow, 0);
	m_pScene.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_DontSave, 0);
	m_pScene.Get()->ModifyNodeBaseFlags(SeNodeBaseFlag_System, 0);
	m_pScene->SetUidName("SecondaryFrontendScreen", 1);
	m_pScene->AddChildTail(SePtr<SeGraphNode >(m_pCloneNode.Get()));

	SeWindowNodeCreationParams window;
	window.m_rect.m_left = 0.0f;
	window.m_rect.m_top = 0.0f;
	window.m_rect.m_width = 1000.0f;
	window.m_rect.m_height = 1000.0f;
	window.m_backgroundColour = SlColourStatic<SlColourfRGBA>::BLUE;
	window.m_pName = "SecondaryScreenWindow";
	window.m_addRootScene = 0;
	window.m_unknown5C = 1;
	window.m_enableRenderDebug = 0;
	window.m_useRectAspect = 1;
	window.m_unknown6C = 1;
	window.m_clearAll = 1;
	window.m_deferred = 0;
	window.m_useToneMapping = 0;
	window.m_renderMask = 0x100;
	window.m_extraRenderMask = 0x100000;
	window.m_platform0C = 1;
	window.m_userTasks = 1;
	m_window = SeWindowNode::Create(window);
	m_window->AddScene(m_pScene);
	SeWindowManager::AddActiveWindowHead(m_window);
}

// The state steps: 0 looks for the secondary screen, 1 waits for its scene to load, 2 swipes it in
// (mode 0) and 3 to 5 run the common update.
void SecondaryScreenManager::OnUpdate()
{
	switch (m_request)
	{
	case kRequest_Check:
		CheckForSecondaryScreen();
		break;
	case kRequest_Load:
		if (!g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\secondaryscreen\\secondaryscreen")))
		{
			m_request = kRequest_Loaded;
		}
		break;
	case kRequest_Loaded:
		m_request = kRequest_FrontEnd;
		m_mode = kMode_FrontEnd;
		SetSwipeScene(1);
		break;
	case kRequest_FrontEnd:
	case kRequest_Race:
	case kRequest_RacePaused:
		UpdateCommon();
		break;
	}
}

// OnPostManagersInitialised: the manager switches on (flags 1 and 4) and looks for the second
// screen.
void SecondaryScreenManager::OnPostManagersInitialised()
{
	ModifyNodeBaseFlags(SeNodeBaseFlag_Enabled | SeNodeBaseFlag_EnableUpdate, 0);
	CheckForSecondaryScreen();
	SeManagerBase::OnPostManagersInitialised();
}
