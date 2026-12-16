// The "you unlocked ..." pop-up scene of the front end (scene FRONTEND_UNLOCKS), added on top of a
// selection screen (m_FromScreenHash) with the unlocks queued by cProgressUnlockHelpers. First the calling
// screen's own unlock animations: on the event select the grid scrolls to each newly unlocked event and
// its links open; on the grand prix select each new cup's node and link open. Then one pop-up per queued
// unlock (a character, the all-star class, a super mod with its characters, the mirror cups, the completed
// world tour), or the 3D upgrade of a trophy (a grand prix or world tour chapter) whose finish is polled
// through a callback. Confirm (or a touch) moves on; after the last one the scene leaves.
// Members: the first pop-up still to start, the number of unlocks, the current one, the resource list (the
// characters' result pictures), the character name text (0x32), flags (an upgrade advanced, the pop-up's
// animation finished, an upgrade plays, a pop-up shows), the step in the current unlock and the steps it
// takes, the screen's own unlock animations still to play, an event's links opening, a cup's node opening,
// the event and cup counts done, the current FeUnlock, an extra animation (start, end and object names), the
// event's node group, a hash never set here, the event's own group not animated / no link animating, the
// cup's node, the event grid's position on entry, a flag for the grid scroll finished / started, its target
// (y, x), its time and length, its step, the grid back in place, a touch, the touch helper, the mouse
// helper, the area list, and the upgrade's "finished" callback.
#include "SeCore/Common/SeTickRate.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "cUnlockPopupHelper.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cGrandPrixSelect.h"
#include "cMouseMenuHelper.h"
#include "cProgressUnlockHelpers.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "cWorldTourChapterSelect.h"
#include "cWorldTourSelectEvent.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SeCore/Common/SeClockManager.h"
#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "WTBaseNodeInfo.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_FramePositions.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include <vector>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: the unlocks gathered and their resources loading started,
	// waiting for them (then the pop-up on).
	enum
	{
		kPreStep_Load = 0,
		kPreStep_Loading = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kStringSize = 50;

	// the world tour event's upgrade needs no waiting.
	// A callback whose address is stored.
	bool UpgradeAlwaysFinished()
	{
		return true;
	}
}

bool cUnlockPopupHelper::m_bJustTriggeredUnlockPopup;  // 0x00C560B9
bool cUnlockPopupHelper::m_bTriggeredUnlockPopup;  // 0x00C560B8
unsigned int cUnlockPopupHelper::m_FromScreenHash;  // 0x00C560BC

void cUnlockPopupHelper::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		if (m_shown != 0 && (m_unlockA != 0 || m_unlockB != 0))
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("FRONTEND_UNLOCKS\\MAINGROUP"), Hash("OFF_START"),
				Hash("OFF_END"), PLAYBACK_LINEAR, true);
		}
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing)
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("FRONTEND_UNLOCKS\\MAINGROUP")))
		{
			NextState();
		}
	}
}

// the pop-up scene goes; on the event select the grid goes back where it was
void cUnlockPopupHelper::ClearData()
{
	ToolSceneManager()->KillScene(Hash("FRONTEND_UNLOCKS"));
	if (cUnlockPopupHelper::m_FromScreenHash == Hash("cWorldTourSelectEvent"))
	{
		CurrentKeyFrameState* const grid = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
		ToolSceneManager()->SetOverrideType(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"), OverrideType_Position);
		grid->m_x = m_gridX;
		grid->m_y = m_gridY;
		ToolSceneManager()->GetSumoObject(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"))->UpdateRenderProperties();
	}
	m_resources.UnloadResources();
	::cProgressUnlockHelpers::ClearUnlocks();
}

void cUnlockPopupHelper::Finish()
{
	m_bTriggeredUnlockPopup = false;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_fruitMachineActive = 0;
}

void cUnlockPopupHelper::HideAllObjects()
{
	ToolSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\CHARACTER_REWARD"), true);
	ToolSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\MIRROR_GP_REWARD"), true);
	ToolSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\INFO_PANEL"), true);
	ToolSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\SUPER_MOD_REWARD"), true);
	ToolSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\ALL_STAR_DIFF_REWARD"), true);
	ToolSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\COMPLETED_POP_UP"), true);
}

void cUnlockPopupHelper::TouchMenu_AreaPressed(unsigned int)
{
	if (m_state == kSceneState_Update)
	{
		m_pressed = 1;
	}
}

cUnlockPopupHelper::~cUnlockPopupHelper()
{
	delete m_pNameText;
	// then the members: the area list, the mouse helper, the touch helper and the
	// resource list (its destructor is UnloadResources)
}

// starts scrolling the event grid to an event's cell (column, row; the first and last rows
// nudged), or to a given position
void cUnlockPopupHelper::StartFocus(unsigned int column, unsigned int row, float x, float y, bool toPosition)
{
	m_focusDone = 0;
	m_focusStarted = 1;
	const CurrentKeyFrameState* const topLeft = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\MARKER_TOP_LEFT"));
	const float left = topLeft->m_x;
	const float top = topLeft->m_y;
	const CurrentKeyFrameState* const bottomRight = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\MARKER_BOTTOM_RIGHT"));
	const float width = bottomRight->m_x - left;
	const float height = bottomRight->m_y - top;
	const float cellWidth = width / 20.0f;
	const float cellHeight = height / 6.0f;
	m_focusX = (cellWidth - static_cast<float>(column) * cellWidth) + 0.025f;
	const float targetY = (cellHeight - static_cast<float>(row) * cellHeight) + 0.025f;
	m_focusY = targetY;
	const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
	unsigned int lastRow = 0;
	for (unsigned int node = 0; node < chapter->m_numNodes; ++node)
	{
		const unsigned int nodeRow = chapter->m_nodes[node].m_gridY;
		if (nodeRow > lastRow)
		{
			lastRow = nodeRow;
		}
	}
	if (row == 0)
	{
		m_focusY = targetY - 0.120000005f;
	}
	else if (row == lastRow)
	{
		m_focusY = targetY + 0.060000002f;
	}
	if (toPosition)
	{
		m_focusX = x;
		m_focusY = y;
	}
	m_focusTime = 0.0f;
	m_focusLength = 0.5f;
	ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
}

// moves the grid a step towards its target, or onto it once the time is up
void cUnlockPopupHelper::UpdateFocus()
{
	if (m_focusDone != 0)
	{
		return;
	}
	m_focusTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_realFrameTime;
	CurrentKeyFrameState* const grid = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
	if (m_focusTime >= m_focusLength)
	{
		grid->m_x = m_focusX;
		grid->m_y = m_focusY;
		m_focusDone = 1;
	}
	else
	{
		// not in the original: a 60 Hz tick's share of the way left, for a tick's length (the menus update at every tick)
		const float share = SeTickRate::FractionToTarget(m_focusTime / m_focusLength, SeTickRate::N());
		m_focusStepX = (grid->m_x - m_focusX) * share;
		m_focusStepY = (grid->m_y - m_focusY) * share;
		grid->m_x -= m_focusStepX;
		grid->m_y -= m_focusStepY;
	}
	ToolSceneManager()->GetSumoObject(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"))->UpdateRenderProperties();
	// not in the original: the slide drawn at each display frame's time, and held on its target once there
	if (m_focusDone != 0)
	{
		SumoToolFrame_Stop(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
	}
	else
	{
		SumoToolFrame_Track(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
	}
}

cUnlockPopupHelper::cUnlockPopupHelper()
{
	m_popupStarted = 0;
	m_firstPopup = 1;
	m_gridPlaced = 0;
	cUnlockPopupHelper::m_bTriggeredUnlockPopup = true;
	cUnlockPopupHelper::m_bJustTriggeredUnlockPopup = true;
	m_current = 0;
	m_unlockA = 0;
	m_unlockB = 1;
	m_screenAnims = 1;
	m_eventOpening = 0;
	m_cupOpening = 0;
	m_eventsDone = 0;
	m_cupsDone = 0;
	m_shown = ::cProgressUnlockHelpers::GetNumberOfFrontendUnlocks();
	m_pNameText = new CSizedStringGen(kStringSize);
	m_upgrading = 0;
	m_hasPopup = 0;
	m_focusDone = 0;
	m_focusStarted = 0;
	m_pressed = 0;
	m_pUpgradeFinished = 0;
	if (cUnlockPopupHelper::m_FromScreenHash == Hash("cWorldTourSelectEvent"))
	{
		CurrentKeyFrameState* const grid = ToolSceneManager()->GetObjectState(Hash("EVENT_SELECT_NEW\\GRID_CONTROLLER_GROUP"));
		m_gridX = grid->m_x;
		m_gridY = grid->m_y;
	}
}

// loads the result pictures of the characters unlocked (the first one's, once per character),
// then the pop-up scene and its single touch area, and goes on
void cUnlockPopupHelper::PreUpdate()
{
	const int step = m_preUpdateStep;
	if (step == kPreStep_Load)
	{
		if (::cProgressUnlockHelpers::HasACharacterBeenUnlocked())
		{
			const std::vector<FeUnlock*> characters = ::cProgressUnlockHelpers::GetUnlockedCharacters();
			for (unsigned int i = 0; i < characters.size(); ++i)
			{
				const RacerInfo* const racer = (GameDatabase::GetRacer(characters[0]->m_value));
				char path[50];
				sprintf_s(path, sizeof(path), "ui\\frontend\\raceresults\\raceresults%s", racer->m_pName);
				const SlStringT<char> name(path);
				m_resources.AddResource(name, eResourceType_SumoTool, false);
			}
			m_resources.StartLoadResources();
		}
		m_preUpdateStep = kPreStep_Loading;
		return;
	}
	if (step != kPreStep_Loading || (!m_resources.IsLoaded() && m_resources.GetSize() != 0))
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_fruitMachineActive = 1;
	ToolSceneManager()->CreateScene(Hash("FRONTEND_UNLOCKS"), true, 0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
		->RemapTextObjButtons(Hash("FRONTEND_UNLOCKS\\BUTTON_PROMPT"), 0, 0, 0, false);
	m_firstPopup = 1;
	m_areas.Clear();
	m_areas.AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	m_mouseHelper.m_pListener = this;
	m_mouseHelper.Start();
	m_mouseHelper.SetDefaultMouse();
	m_touchHelper.m_pListener = this;
	m_touchHelper.SetDefaultPadAndTracker();
	m_touchHelper.Start();
	m_pressed = 0;
	NextState();
}

// the next unlock's pop-up (or 3D upgrade): the kind decides what shows
void cUnlockPopupHelper::OverrideData()
{
	if (m_shown == 0)
	{
		return;
	}
	m_hasExtraAnim = 0;
	FeUnlock* unlock;
	if (m_unlockA < m_unlockB || m_firstPopup != 0)
	{
		unlock = ::cProgressUnlockHelpers::GetNextFeUnlock();
		m_pUnlock = unlock;
	}
	else
	{
		unlock = m_pUnlock;
	}

	if (unlock->m_kind == Hash("ALL_STAR_DIFFICULTY"))
	{
		m_unlockB = 1;
		m_hasPopup = 1;
		if (ToolSceneManager()->IsSceneCreated(Hash("FRONTEND_UNLOCKS")) == 0)
		{
			ToolSceneManager()->CreateScene(Hash("FRONTEND_UNLOCKS"), true, 0);
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
			->RemapTextObjButtons(Hash("FRONTEND_UNLOCKS\\BUTTON_PROMPT"), 0, 0, 0, false);
		HideAllObjects();
		ToolSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\ALL_STAR_DIFF_REWARD"), true);
		ToolSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\INFO_PANEL"), true);
		Announcer::PlayAnnouncerShout(HASH_ExpertDifficulty_Unlocked, 0, 0, 2000);
		return;
	}

	// a grand prix: first the cup's trophy upgrade, then (the sixth cup) the mirror cups' pop-up
	if (unlock->m_kind == Hash("GP_CHAPTER"))
	{
		if (m_unlockA == 0)
		{
			m_upgrading = 1;
			m_unlockB = unlock->m_value == Hash("GP6") ? 2 : 1;
			ToolSceneManager()->KillScene(Hash("FRONTEND_UNLOCKS"));
			const std::vector<GPInfo*> gps = FeGameDatabaseHelpers::GetAllGPs();
			unsigned int cup = 0;
			for (unsigned int i = 0; i < gps.size(); ++i)
			{
				if (gps[i]->m_nameHash == unlock->m_value)
				{
					cup = i;
					break;
				}
			}
			cGrandPrixSelect::PlayUnlockAnimations(cup);
			m_pUpgradeFinished = cGrandPrixSelect_UpdateTrophyIdle;
		}
		else if (unlock->m_value == Hash("GP6"))
		{
			m_hasPopup = 1;
			if (::GetSceneManager()->IsSceneCreated(Hash("FRONTEND_UNLOCKS")) == 0)
			{
				::GetSceneManager()->CreateScene(Hash("FRONTEND_UNLOCKS"), true, 0);
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
				->RemapTextObjButtons(Hash("FRONTEND_UNLOCKS\\BUTTON_PROMPT"), 0, 0, 0, false);
			HideAllObjects();
			::GetSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\INFO_PANEL"), true);
			::GetSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\MIRROR_GP_REWARD"), true);
		}
		return;
	}

	// a world tour chapter: first the chapter trophy's upgrade, then the "completed" pop-up
	if (unlock->m_kind == Hash("WT_CHAPTER"))
	{
		if (m_unlockA == 0)
		{
			m_upgrading = 1;
			m_unlockB = 2;
			const std::vector<WTChapterInfo*> chapters = FeGameDatabaseHelpers::GetAllWTChapters();
			unsigned int chapter = 0;
			for (unsigned int i = 0; i < chapters.size(); ++i)
			{
				if (chapters[i]->m_nameHash == unlock->m_value)
				{
					chapter = i;
					break;
				}
			}
			cWorldTourChapterSelect::PlayUnlockAnimations(chapter, false);
			m_pUpgradeFinished = cWorldTourChapterSelect_UpdateTrophyUnlock;
		}
		else
		{
			m_hasPopup = 1;
			if (::GetSceneManager()->IsSceneCreated(Hash("FRONTEND_UNLOCKS")) == 0)
			{
				::GetSceneManager()->CreateScene(Hash("FRONTEND_UNLOCKS"), true, 0);
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
				->RemapTextObjButtons(Hash("FRONTEND_UNLOCKS\\BUTTON_PROMPT"), 0, 0, 0, false);
			HideAllObjects();
			::GetSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\INFO_PANEL"), true);
			::GetSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\COMPLETED_POP_UP"), true);
			::GetSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\TEXT_COMPLETED_GP"), true);
			::GetSceneManager()->HideObject(Hash("FRONTEND_UNLOCKS\\TEXT_COMPLETED_WORLD_TOUR"), true);
			cWorldTourSelectEvent::m_bGoToChapterSelect = true;
		}
		return;
	}

	if (unlock->m_kind == Hash("WT_EVENT"))
	{
		cWorldTourSelectEvent::PlayUnlockAnimations(0);
		m_pUpgradeFinished = UpgradeAlwaysFinished;
		m_unlockB = 0;
		m_unlockA = 0;
		return;
	}

	if (unlock->m_kind != Hash("SUPERMOD"))
	{
		if (unlock->m_kind != Hash("GAME_MODE"))
		{
			if (unlock->m_kind == Hash("CHARACTER"))
			{
				m_unlockB = 1;
				m_hasPopup = 1;
				if (::GetSceneManager()->IsSceneCreated(Hash("FRONTEND_UNLOCKS")) == 0)
				{
					::GetSceneManager()->CreateScene(Hash("FRONTEND_UNLOCKS"), true, 0);
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
					->RemapTextObjButtons(Hash("FRONTEND_UNLOCKS\\BUTTON_PROMPT"), 0, 0, 0, false);
				HideAllObjects();
				::GetSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\INFO_PANEL"), true);
				::GetSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\CHARACTER_REWARD"), true);
				const RacerInfo* const racer = (GameDatabase::GetRacer(unlock->m_value));
				if (racer != 0)
				{
					CSizedStringGen* const name = m_pNameText;
					strncpy_s(name->m_pBuffer, name->m_uSize, racer->m_pDisplayName, name->m_uSize);
					const unsigned int title = Hash("FRONTEND_UNLOCKS\\CHARACTER_TITLE");
					::GetSceneManager()->ChangeTextObjectString(title, name);
					// the icon's table: "CHAR_" and the racer's short name in capitals
					const char* const shortName = racer->m_pName;
					const int length = static_cast<int>(strlen(shortName));
					char table[52];
					memcpy(table, "CHAR_", 5);
					for (int i = 0; i < length; ++i)
					{
						char c = shortName[i];
						if (c >= 'a' && c <= 'z')
						{
							c -= ('a' - 'A');
						}
						table[i + 5] = c;
					}
					table[length + 5] = 0;
					const unsigned int tableHash = Hash(table);
					const unsigned int icon = static_cast<unsigned int>(racer->m_imageUnlockHash);
					const unsigned int object = Hash("FRONTEND_UNLOCKS\\CHARACTER_ICON");
					::GetSceneManager()->SetNewTexture(object, icon, tableHash);
					Announcer::PlayAnnouncerShout(static_cast<unsigned int>(racer->m_charUnlockAudioHash), 0, 0, 2000);
				}
			}
			else if (unlock->m_kind != Hash("TRACK"))
			{
				Hash("MIRROR_TRACK");
			}
		}
		return;
	}

	// a super mod: its pack and the characters that wear it
	m_unlockB = 1;
	m_hasPopup = 1;
	if (::GetSceneManager()->IsSceneCreated(Hash("FRONTEND_UNLOCKS")) == 0)
	{
		::GetSceneManager()->CreateScene(Hash("FRONTEND_UNLOCKS"), true, 0);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
		->RemapTextObjButtons(Hash("FRONTEND_UNLOCKS\\BUTTON_PROMPT"), 0, 0, 0, false);
	HideAllObjects();
	::GetSceneManager()->ShowObject(Hash("FRONTEND_UNLOCKS\\SUPER_MOD_REWARD"), true);
	const unsigned int title = Hash("MOD_TITLE_7");
	const unsigned int object = Hash("FRONTEND_UNLOCKS\\SUPER_MOD_TITLE");
	::GetSceneManager()->ChangeTextObjectString(object, title);
	Announcer::PlayAnnouncerShout(HASH_ModPack_Unlocked, 0, 0, 2000);
	// the super mod's pack picture
	const char* picture = 0;
	switch (unlock->m_value)
	{
	case HASH_GenesisPackMod:
		picture = "Mod_GenesisPack.tga";
		break;
	case HASH_AllStarsPackMod:
		picture = "Mod_AllStarsPack.tga";
		break;
	case HASH_SaturnPackMod:
		picture = "Mod_SaturnPack.tga";
		break;
	case HASH_DreamcastPackMod:
		picture = "Mod_DreamcastPack.tga";
		break;
	case HASH_ArcadePackMod:
		picture = "Mod_ArcadePack.tga";
		break;
	case HASH_AgesPackMod:
		picture = "Mod_AgesPack.tga";
		break;
	}
	if (picture != 0)
	{
		const unsigned int texture = Hash(picture);
		const unsigned int object = Hash("FRONTEND_UNLOCKS\\SUPER_MOD_ICON");
		::GetSceneManager()->SetNewTexture(object, texture);
	}
	std::vector<RacerInfo*> wearers;
	const std::vector<RacerInfo*> racers = FeGameDatabaseHelpers::GetAllCharactersExcludingDLC(true);
	for (unsigned int i = 0; i < racers.size(); ++i)
	{
		RacerInfo* racer = racers[i];
		if (racer->m_superMod == unlock->m_value)
		{
			wearers.push_back(racer);
		}
	}
	const unsigned int count = static_cast<unsigned int>(wearers.size());
	if (count != 0)
	{
		char object[50];
		for (unsigned int i = 0; i < count; ++i)
		{
			sprintf_s(object, sizeof(object), "FRONTEND_UNLOCKS\\CHARACTER_%d", i + 1);
			ToolSceneManager()->SetNewTexture(Hash(object), static_cast<unsigned int>(wearers[i]->m_charSelectIconHash));
		}
		if (count < 6)
		{
			for (unsigned int slot = count + 1; slot < 7; ++slot)
			{
				sprintf_s(object, sizeof(object), "FRONTEND_UNLOCKS\\CHAR_%d", slot);
				ToolSceneManager()->HideObject(Hash(object), true);
			}
		}
		sprintf_s(m_extraAnimStart, kStringSize, "%d_ON_START", count);
		sprintf_s(m_extraAnimEnd, kStringSize, "%d_ON_END", count);
		sprintf_s(m_extraAnimObject, kStringSize, "FRONTEND_UNLOCKS\\SUPER_MOD_REWARD");
		m_hasExtraAnim = 1;
	}
}

void cUnlockPopupHelper::AnimDetectAndStart()
{
	OverrideData();
	if (static_cast<char>(m_hasPopup) == 0)
	{
		return;
	}

	SceneManager* scenes = ToolSceneManager();
	unsigned int end = Hash("ON");
	unsigned int start = Hash("OFF");
	scenes->PlayObjectAnimByHash(Hash("FRONTEND_UNLOCKS\\MAINGROUP"), start, end, PLAYBACK_LINEAR, true);
	if (static_cast<char>(m_hasExtraAnim) != 0)
	{
		scenes = ToolSceneManager();
		end = Hash(m_extraAnimEnd);
		start = Hash(m_extraAnimStart);
		scenes->PlayObjectAnimByHash(Hash(m_extraAnimObject), start, end, PLAYBACK_LINEAR, true);
	}
}

// first the calling screen's own unlock animations (the event select: scroll to each new event
// and open its links; the grand prix select: open each new cup's node), then the pop-ups one by
// one, confirmed by a button or a touch
void cUnlockPopupHelper::Update()
{
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	m_touchHelper.Update(true);
	m_mouseHelper.Update(1);
	if (m_screenAnims == 0)
	{
		// on the event select the grid first scrolls back where it was
		if ((cUnlockPopupHelper::m_FromScreenHash == Hash("cWorldTourSelectEvent")) && m_gridPlaced == 0)
		{
			if (m_focusStarted == 0)
			{
				StartFocus(0, 0, m_gridX, m_gridY, true);
			}
			else if (m_focusDone == 0)
			{
				UpdateFocus();
			}
			else
			{
				m_gridPlaced = 1;
			}
			return;
		}
		m_advanced = 0;
		m_animFinished = 0;
		if (m_upgrading != 0)
		{
			::cUnlockUpgradeFinishedFn const finished = m_pUpgradeFinished;
			if (finished == 0)
			{
				m_unlockA += 1;
				m_advanced = 1;
			}
			else
			{
				if (finished())
				{
					m_pUpgradeFinished = 0;
					return;
				}
				m_unlockA += 1;
				m_advanced = 1;
				if (m_unlockB <= m_unlockA &&
					m_shown <= m_current + 1)
				{
					NextState();
					return;
				}
			}
		}
		if (m_hasPopup != 0)
		{
			if (!ToolSceneManager()->IsObjectAnimFinished(Hash("FRONTEND_UNLOCKS\\MAINGROUP")))
			{
				return;
			}
			m_unlockA += 1;
			m_animFinished = 1;
		}
		if (m_firstPopup != 0)
		{
			AnimDetectAndStart();
			m_firstPopup = 0;
			return;
		}
		m_upgrading = 0;
		m_hasPopup = 0;
		if ((buttons & cFrontEndManager::Button_Accept) == 0 && m_unlockB <= m_unlockA &&
			m_advanced == 0 && (m_unlockA != 0 || m_unlockB != 0) &&
			m_pressed == 0)
		{
			return;
		}
		if ((buttons & cFrontEndManager::Button_Accept) != 0 || m_pressed != 0)
		{
			cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
		}
		m_pressed = 0;
		if (m_unlockA < m_unlockB)
		{
			m_unlockA += 1;
		}
		else
		{
			m_current += 1;
			if (m_shown <= m_current)
			{
				m_touchHelper.Stop(true);
				m_areas.ResetAreaStates();
				m_mouseHelper.Stop();
				NextState();
				return;
			}
			m_unlockA = 0;
			m_unlockB = 1;
		}
		AnimDetectAndStart();
		return;
	}

	// the event select: scroll to each newly unlocked event, open its group and links
	if (cUnlockPopupHelper::m_FromScreenHash == Hash("cWorldTourSelectEvent"))
	{
		if (!::cProgressUnlockHelpers::HasAWTEventBeenUnlocked())
		{
			m_screenAnims = 0;
			m_gridPlaced = 0;
			return;
		}
		if (m_eventOpening == 0)
		{
			const std::vector<FeUnlock*> events = ::cProgressUnlockHelpers::GetUnlockedWTEvents();
			const WTBaseNodeInfo* const event = (FeGameDatabaseHelpers::GetWTEventInChapter(
				cWorldTourChapterSelect::m_uiSelectedChapter, events[static_cast<unsigned int>(m_eventsDone)]->m_value));
			if (m_focusStarted == 0)
			{
				StartFocus(event->m_gridX, event->m_gridY, 0.0f, 0.0f, false);
			}
			else if (m_focusDone == 0)
			{
				UpdateFocus();
			}
			else
			{
				m_eventNotAnimated = 0;
				const int group = event->m_index;
				sprintf_s(m_eventGroup, kStringSize, "EVENT_SELECT_NEW\\NODE_GROUP_%d", group + 1);
				if (!::cProgressUnlockHelpers::CheckEventsUnlocksHaveBeenUnlocked(cWorldTourChapterSelect::m_uiSelectedChapter, group, false))
				{
					m_eventNotAnimated = 1;
				}
				else
				{
					::GetSceneManager()->PlayObjectAnimByHash(Hash(m_eventGroup), Hash("UNLOCK_ANIM_START"), Hash("UNLOCK_ANIM_END"), PLAYBACK_LINEAR, true);
				}
				cFrontEndScene::PlaySound(cFrontEndScene::kSound_Select, OutputRouting_Main);
				const WTChapterInfo* const chapter = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter];
				m_noLinkAnimating = 1;
				for (unsigned int link = 0; link < 4; ++link)
				{
					if (event->m_gridCodes[link] == WTBaseNodeInfo::kLink_None)
					{
						continue;
					}
					const unsigned int node = event->m_links[link];
					if (chapter->m_nodes[node].m_unlocked == 0)
					{
						continue;
					}
					const unsigned int object = event->m_connectors[link];
					const CurrentKeyFrameState* const state = ::GetSceneManager()->GetObjectState(object);
					if (state == 0)
					{
						continue;
					}
					CObjectEntry* const entry = ::GetSceneManager()->GetSumoObject(object);
					if (entry == 0)
					{
						continue;
					}
					const unsigned int first = entry->GetObjectKeyFrameActualFrame(Hash("UNLOCK_START"));
					const unsigned int last = entry->GetObjectKeyFrameActualFrame(Hash("UNLOCK_END"));
					const unsigned int frame = state->m_frame;
					if (frame < first || last < frame)
					{
						const unsigned int end = Hash("UNLOCK_END");
						const unsigned int start = Hash("UNLOCK_START");
						::GetSceneManager()->PlayObjectAnimByHash(object, start, end, PLAYBACK_LINEAR, true);
					}
					else
					{
						const unsigned int end = Hash("UNLOCK_END");
						::GetSceneManager()->MoveObjectToKeyFrame(object, end, PLAYBACK_LINEAR, true);
						m_noLinkAnimating = 0;
					}
				}
				m_eventsDone += 1;
				m_eventOpening = 1;
				m_focusDone = 0;
				m_focusStarted = 0;
			}
			return;
		}
		const std::vector<FeUnlock*> events = ::cProgressUnlockHelpers::GetUnlockedWTEvents();
		bool finished = false;
		if (m_eventNotAnimated != 0)
		{
			finished = m_noLinkAnimating != 0;
			if (!finished)
			{
				if (::GetSceneManager()->IsObjectAnimFinished(m_animHash))
				{
					finished = true;
				}
			}
		}
		else
		{
			const unsigned int group = Hash(m_eventGroup);
			finished = ::GetSceneManager()->IsObjectAnimFinished(group);
		}
		if (!finished)
		{
			return;
		}
		if (static_cast<unsigned int>(m_eventsDone) == events.size())
		{
			m_screenAnims = 0;
			m_gridPlaced = 0;
		}
		else
		{
			m_eventOpening = 0;
		}
		return;
	}

	// the grand prix select: open each new cup's node and link
	if ((cUnlockPopupHelper::m_FromScreenHash == Hash("cWorldTourChapterSelect")) || !(cUnlockPopupHelper::m_FromScreenHash == Hash("cGrandPrixSelect")))
	{
		if (cUnlockPopupHelper::m_FromScreenHash == Hash("cWorldTourChapterSelect"))
		{
			m_screenAnims = 0;
		}
		return;
	}
	if (!::cProgressUnlockHelpers::HasAGPChapterBeenUnlocked())
	{
		m_screenAnims = 0;
		return;
	}
	if (m_cupOpening != 0)
	{
		const unsigned int node = Hash(m_cupNode);
		if (::GetSceneManager()->IsObjectAnimFinished(node))
		{
			const std::vector<FeUnlock*> cups = ::cProgressUnlockHelpers::GetUnlockedGPChapters();
			if (static_cast<unsigned int>(m_cupsDone) == cups.size())
			{
				m_screenAnims = 0;
			}
			else
			{
				m_cupOpening = 0;
			}
		}
		return;
	}
	const std::vector<FeUnlock*> cups = ::cProgressUnlockHelpers::GetUnlockedGPChapters();
	const unsigned int cup = FeGameDatabaseHelpers::GetGPIndex(cups[static_cast<unsigned int>(m_cupsDone)]->m_value);
	sprintf_s(m_cupNode, kStringSize, "GRAND_PRIX_SELECT_NEW\\NODE_%d", cup + 1);
	::GetSceneManager()->PlayObjectAnimByHash(Hash(m_cupNode), Hash("UNLOCK_START"), Hash("UNLOCK_END"), PLAYBACK_LINEAR, true);
	char link[50];
	sprintf_s(link, sizeof(link), "GRAND_PRIX_SELECT_NEW\\LINK_GROUP_%d", cup);
	::GetSceneManager()->PlayObjectAnimByHash(Hash(link), Hash("UNLOCK_START"), Hash("UNLOCK_END"), PLAYBACK_LINEAR, true);
	Announcer::PlayAnnouncerShout(HASH_NewGP_Unlocked, 0, 0, 2000);
	m_cupsDone += 1;
	m_cupOpening = 1;
}
