// The world tour event's details with the class (difficulty) selection: the "DIFFICULTY_SELECT" scene
// with the event's mode, goal and target (with its {n}, {p}, {d} and {t} fields), the class's bonus
// experience, medal and stars. Confirm stores the class and goes on to the character select, back returns
// to the event select. The events without AI (drift, boost, overtake, ring race, pursuit) have their own
// help texts.
// Members: the highest class (3, 2 without the all-star class), the no-AI event flag, going back, the
// selected class (the profile's difficulty is put back from it by the destructor), texts (10, 0xC0, 0x40,
// 0xC0 characters: the experience, unused, the target and the goal), "the selected class was touched
// again".
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"

#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cMouseMenuHelper.h"
#include "cProgressUnlockHelpers.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "cWorldTourEventDetailsAndDiffSelect.h"
#include "cWorldTourSelectEvent.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "SlCore/Common/SlStringT.h"
#include <new>
#include <stdio.h>
#include <string.h>
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "AnnouncerShoutHashes.h"

#include "WTBaseNodeInfo.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "cWorldTourChapterSelect.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/eDifficultyClass.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

unsigned int g_WTDiffSelect_HelpTexts[4] =
{
	Hash("HIGHLIGHT_GP_CCLASS"),
	Hash("HIGHLIGHT_GP_BCLASS"),
	Hash("HIGHLIGHT_GP_ACLASS"),
	Hash("HIGHLIGHT_GP_ASCLASS")
};      // 0x00C5620C
unsigned int g_WTDiffSelect_HelpTextsNoAI[4] = {
	Hash("HIGHLIGHT_WT_CCLASS_NO_AI"),
	Hash("HIGHLIGHT_WT_BCLASS_NO_AI"),
	Hash("HIGHLIGHT_WT_ACLASS_NO_AI"),
	Hash("HIGHLIGHT_WT_SCLASS_NO_AI")
};  // 0x00C5621C  per class, for the events without AI

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};
}

cWorldTourEventDetailsAndDiffSelect::cWorldTourEventDetailsAndDiffSelect()
{
	m_back = false;
	m_pXPText = new CSizedStringGen(10);
	m_unknown30 = new CSizedStringGen(0xC0);
	m_pTargetText = new CSizedStringGen(0x40);
	m_pGoalText = new CSizedStringGen(0xC0);
	m_maxClass = 3;
	m_selected = g_ASNProfile->m_difficulty;
}

cWorldTourEventDetailsAndDiffSelect::~cWorldTourEventDetailsAndDiffSelect()
{
	g_ASNProfile->m_difficulty = m_selected;
	delete m_pXPText;
	delete m_unknown30;
	delete m_pTargetText;
	delete m_pGoalText;
}

// the selected class touched again: confirm (the all-star class only when unlocked)
void cWorldTourEventDetailsAndDiffSelect::TouchMenu_AreaReleased(unsigned int area)
{
	const unsigned int selected = m_selected;
	if (area != selected || m_reselected == 0 || m_state != kSceneState_Update)
	{
		return;
	}
	m_reselected = 0;
	if (g_ASNProfile->m_allStarClass == 0 && selected == kClass_AllStar)
	{
		return;
	}
	g_ASNProfile->m_difficulty = selected;
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
	if (m_selected < 4)
	{
		switch (m_selected)
		{
		case ::kClass_C:
			Announcer::PlayAnnouncerShout(HASH_Diffculty_C, 0, 0, 2000);
			break;
		case ::kClass_B:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_B, 0, 0, 2000);
			break;
		case ::kClass_A:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_A, 0, 0, 2000);
			break;
		case ::kClass_AllStar:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_Sclass, 0, 0, 2000);
			break;
		}
	}
	NextState();
}

// on to the character select, or back to the event select
void cWorldTourEventDetailsAndDiffSelect::Finish()
{
	if (m_back != 0)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cWorldTourSelectEvent", new ::cWorldTourSelectEvent(), 3);
		cWorldTourSelectEvent::m_bResetAssets = false;
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cCharacterSelectMulti", new ::cCharacterSelectMulti(), 3);
}

// the class's details: experience, the event's mode, its stars (earned lit, the selected flashing),
// the target with its fields, the goal and the medal
void cWorldTourEventDetailsAndDiffSelect::DisplayInfo()
{
	static const char* positions[10] = {
		"FINISH_1ST", "FINISH_2ND", "FINISH_3RD", "FINISH_4TH",
		"FINISH_5TH", "FINISH_6TH", "FINISH_7TH", "FINISH_8TH",
		"FINISH_9TH", "FINISH_10TH"
	};  // 0x00BB19E8
	WTBaseNodeInfo node = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]
		->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
	const EventInfo* const event = GameDatabase::GetEvent(static_cast<unsigned int>(node.m_pEvent->m_eventType));
	const WTEventInfo* const info = node.m_pEvent;
	unsigned int bonus = 0;
	switch (m_selected)
	{
	case ::kClass_C:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass]);
		break;
	case ::kClass_B:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 1]);
		break;
	case ::kClass_A:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 2]);
		break;
	case ::kClass_AllStar:
		bonus = static_cast<unsigned int>(GameDatabase::GetBonusXPInfo()->m_bonusXP[kBonusXP_PerClass + 3]);
		break;
	}
	sprintf_s(m_pXPText->m_pBuffer, 10, "%d", bonus);
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\EVENT_TARGET"), static_cast<CStringGenerator*>(m_pXPText));
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GAME_MODE_TITLE"), event->m_sumoToolRefHash, Hash("GOAL_TEXT"));
	ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\GAME_MODE_ICON"), event->m_sumoToolImageHash, Hash("MENUSCENE"));
	const unsigned int earned = node.m_stars;
	for (unsigned int star = 0; star < 4; ++star)
	{
		char object[50];
		char from[30];
		char to[30];
		sprintf_s(object, 0x32, "DIFFICULTY_SELECT\\STAR_%d", star + 1);
		sprintf_s(from, 0x1E, "EARNED");
		sprintf_s(to, 0x1E, "EARNED");
		if (earned <= star)
		{
			if (m_selected < star)
			{
				sprintf_s(from, 0x1E, "UNEARNED");
				sprintf_s(to, 0x1E, "UNEARNED");
			}
			else
			{
				sprintf_s(from, 0x1E, "FLASH_LOOP_START");
				sprintf_s(to, 0x1E, "FLASH_LOOP_END");
			}
		}
		SceneManager* const playScenes = ToolSceneManager();
		const unsigned int end = Hash(to);
		const unsigned int loopStart = Hash(from);
		const unsigned int start = Hash(from);
		playScenes->PlayObjectAnimByHash(Hash(object), start, loopStart, end, PLAYBACK_LINEAR, -1, true);
	}
	if (!info->m_timeBased)
	{
		const int value = ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalValue(m_selected);
		char number[64];
		sprintf_s(number, 0x40, "%d", value);
		SlStringT<char> text(ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), event->m_targetHash));
		if (!(text == 0))
		{
			text.Replace("{n}", number);
			const unsigned int versusNames[4] = { Hash("VERSUS_EASY"), Hash("VERSUS_MEDIUM"), Hash("VERSUS_HARD"), Hash("VERSUS_EXPERT") };
			const unsigned int tankNames[4] = { Hash("PURSUIT_TANK_EASY"), Hash("PURSUIT_TANK_MEDIUM"), Hash("PURSUIT_TANK_HARD"),
											   Hash("PURSUIT_TANK_EXPERT") };
			text.Replace("{d}", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), versusNames[m_selected]));
			text.Replace("{t}", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), tankNames[m_selected]));
			if (value > 0 && value < 11)
			{
				sprintf_s(number, 0x40, "%s", ToolSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash(positions[value - 1])));
				text.Replace("{p}", number);
				text.SetToUpper();
			}
			sprintf_s(m_pTargetText->m_pBuffer, 0x40, "%s", text.AsChar());
		}
		else
		{
			sprintf_s(m_pTargetText->m_pBuffer, 0x40, "%d", value);
		}
	}
	else
	{
		sprintf_s(m_pTargetText->m_pBuffer, 0x40, "%s", ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalString(m_selected));
	}
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\EVENT_TARGET"), static_cast<CStringGenerator*>(m_pTargetText));
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\EVENT_GOAL"), event->m_objectiveHash, Hash("GOAL_TEXT"));
	sprintf_s(m_pGoalText->m_pBuffer, 0xC0, "%s", ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalText(m_selected));
	ToolSceneManager()->ChangeTextObjectString(Hash("DIFFICULTY_SELECT\\GOAL_TEXT"), static_cast<CStringGenerator*>(m_pGoalText));
	switch (m_selected)
	{
	case ::kClass_C:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_WorldTour_Bronze.tga"), Hash("MENUSCENE"));
		break;
	case ::kClass_B:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_WorldTour_Silver.tga"), Hash("MENUSCENE"));
		break;
	case ::kClass_A:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_WorldTour_Gold.tga"), Hash("MENUSCENE"));
		break;
	case ::kClass_AllStar:
		ToolSceneManager()->SetNewTexture(Hash("DIFFICULTY_SELECT\\MEDAL_ICON"), Hash("Medal_WorldTour_AllStar.tga"), Hash("MENUSCENE"));
		break;
	}
}

// moves the class panel (0 show the selected class, 0x10 right, 8 left; arrived: jump to the end),
// lights it and redraws the details
void cWorldTourEventDetailsAndDiffSelect::SetDifficulty(unsigned int move, bool arrived)
{
	char from[50];
	char to[50];
	const unsigned int selected = m_selected;
	if (move == 0)
	{
		if (selected == kClass_AllStar)
		{
			sprintf_s(from, 0x32, "%d_TO_%d_END", selected, selected + 1);
		}
		else
		{
			sprintf_s(from, 0x32, "%d_TO_%d_START", selected + 1, selected + 2);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(from), Hash(from), PLAYBACK_LINEAR, true);
	}
	else
	{
		unsigned int first;
		unsigned int last;
		if (move == ::cFrontEndManager::Button_Right)
		{
			sprintf_s(from, 0x32, "%d_TO_%d_START", selected, selected + 1);
			first = m_selected;
			last = first;
		}
		else
		{
			sprintf_s(from, 0x32, "%d_TO_%d_START", selected + 2, selected + 1);
			last = m_selected;
			first = last + 2;
		}
		sprintf_s(to, 0x32, "%d_TO_%d_END", first, last + 1);
		if (arrived)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(to), Hash(to), PLAYBACK_LINEAR, true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_PANEL"), Hash(from), Hash(to), PLAYBACK_LINEAR, true);
		}
	}
	ToolSceneManager()->ShowObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\FLARE_MEDAL"), Hash("KEYFRAME_22"), Hash("KEYFRAME_21"), PLAYBACK_LINEAR, true);
	DisplayInfo();
}

// the panel comes on with the event's details, the class touch areas and the button bar (the no-AI
// events' help texts), then waits for the transition
void cWorldTourEventDetailsAndDiffSelect::PreUpdate()
{
	m_reselected = 0;
	if (m_preUpdateStep == kPreStep_Open)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition != 0)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		::cWorldTourSelectEvent::Setup3dScene();
		ToolSceneManager()->CreateScene(Hash("POINTER_AREA"), true, 0);
		ToolSceneManager()->CreateScene(Hash("DIFFICULTY_SELECT"), true, 0);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\GRAND_PRIX_PANEL"), true);
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\PARTY_PLAY_PANEL"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("TITLE_DIFFICULTY_SELECT"), Hash("SELECTDIFFICULTY"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
		if (g_ASNProfile->m_allStarClass == 0)
		{
			// only three classes without the all-star class
			::ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_POS"), Hash("3_OPTIONS"), Hash("3_OPTIONS"), PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\STARS_GROUP"), Hash("3_OPTIONS"), Hash("3_OPTIONS"), PLAYBACK_LINEAR, false);
			ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\4_SELECT_ALL_STAR_CLASS"), true);
			ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\STAR_4_MOVE"), true);
			m_maxClass = 2;
		}
		DisplayInfo();
		// the front end's helpers are read again for each call
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\C_BUTTON_SELECT"), 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\B_BUTTON_SELECT"), 1, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\A_BUTTON_SELECT"), 2, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("DIFFICULTY_SELECT\\ALL_STAR_BUTTON_SELECT"), 3, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("POINTER_AREA\\RIGHT_POINTER"), ::cFrontEndManager::Button_Accept, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		WTBaseNodeInfo node = GameDatabase::m_pWTChapterInfo[cWorldTourChapterSelect::m_uiSelectedChapter]
			->m_nodes[cWorldTourSelectEvent::m_uiSelectedEvent[cWorldTourChapterSelect::m_uiSelectedChapter]];
		const EventInfo* const event = GameDatabase::GetEvent(static_cast<unsigned int>(node.m_pEvent->m_eventType));
		m_noAI = 0;
		unsigned int help;
		if (event->m_nameHash == Hash("DriftChallenge") || event->m_nameHash == Hash("BoostChallenge") || event->m_nameHash == Hash("Overtake") ||
			event->m_nameHash == Hash("RingRace") || event->m_nameHash == Hash("Pursuit"))
		{
			m_noAI = 1;
			help = g_WTDiffSelect_HelpTextsNoAI[m_selected];
		}
		else
		{
			help = g_WTDiffSelect_HelpTexts[m_selected];
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), help, true, 3, false, "{A}", Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOn, OutputRouting_Main);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("DIFFICULTY_SELECT\\MAINGROUP")) != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			SetDifficulty(0, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			NextState();
		}
	}
}

// confirm (the all-star class only when unlocked), back, left / right between the classes, the
// licence
void cWorldTourEventDetailsAndDiffSelect::Update()
{
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if ((buttons & ::cFrontEndManager::Button_Accept) != 0)
	{
		if (g_ASNProfile->m_allStarClass == 0 && m_selected == kClass_AllStar)
		{
			return;
		}
		g_ASNProfile->m_difficulty = m_selected;
		switch (m_selected)
		{
		case ::kClass_C:
			Announcer::PlayAnnouncerShout(HASH_Diffculty_C, 0, 0, 2000);
			break;
		case ::kClass_B:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_B, 0, 0, 2000);
			break;
		case ::kClass_A:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_A, 0, 0, 2000);
			break;
		case ::kClass_AllStar:
			Announcer::PlayAnnouncerShout(HASH_Difficulty_Sclass, 0, 0, 2000);
			break;
		}
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
		NextState();
		return;
	}
	if ((buttons & ::cFrontEndManager::Button_Cancel) != 0)
	{
		m_back = true;
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Back, OutputRouting_Main);
		NextState();
		return;
	}
	unsigned int move;
	if ((buttons & ::cFrontEndManager::Button_Right) != 0)
	{
		if (m_selected >= m_maxClass)
		{
			return;
		}
		m_selected += 1;
		move = ::cFrontEndManager::Button_Right;
	}
	else if ((buttons & ::cFrontEndManager::Button_Left) != 0)
	{
		if (m_selected == 0)
		{
			return;
		}
		m_selected -= 1;
		move = ::cFrontEndManager::Button_Left;
	}
	else
	{
		if ((buttons & ::cFrontEndManager::Button_Y) != 0)
		{
			::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
			::cLicence::SetLicenceType(false, 0);
			::cLicence* const licence = new (kMemAlloc) ::cLicence();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 0x37);
		}
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(m_noAI == 0 ? g_WTDiffSelect_HelpTexts[m_selected] : g_WTDiffSelect_HelpTextsNoAI[m_selected], Hash("MENUSCENE"));
	SetDifficulty(move, false);
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
}

// a class touched: selected (moving the panel), or touched again (see TouchMenu_AreaReleased)
void cWorldTourEventDetailsAndDiffSelect::TouchMenu_AreaPressed(unsigned int area)
{
	if (area > m_maxClass)
	{
		return;
	}
	const unsigned int old = m_selected;
	m_reselected = 0;
	if (old == area)
	{
		m_reselected = 1;
		return;
	}
	m_selected = area;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetHelpText(g_WTDiffSelect_HelpTexts[m_selected], Hash("MENUSCENE"));
	SetDifficulty(old < area ? ::cFrontEndManager::Button_Right : ::cFrontEndManager::Button_Left, false);
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Navigate, OutputRouting_Main);
}

// leaving: the bar, header and panel go off (the "back" animations and the camera zoom when going
// back, the transition otherwise), the touch helpers stop
void cWorldTourEventDetailsAndDiffSelect::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_back);
		if (m_back)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("BACK_START"), Hash("BACK_END"), PLAYBACK_LINEAR, false);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\MAINGROUP"), Hash("OFF_START"), Hash("OFF_END"), PLAYBACK_LINEAR, false);
		}
		ToolSceneManager()->HideObject(Hash("DIFFICULTY_SELECT\\HILITE"), true);
		if (g_ASNProfile->m_allStarClass == 0)
		{
			// only three classes without the all-star class
			::ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\DIFF_SELECT_POS"), Hash("3_OPTIONS"), Hash("3_OPTIONS"), PLAYBACK_LINEAR, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("DIFFICULTY_SELECT\\STARS_GROUP"), Hash("3_OPTIONS"), Hash("3_OPTIONS"), PLAYBACK_LINEAR, false);
		}
		SetDifficulty(0, true);
		if (m_back)
		{
			::cWorldTourSelectEvent::PlayCameraZoom(false);
		}
		if (!m_back)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->ResetAreaStates();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("DIFFICULTY_SELECT\\MAINGROUP")) != 0 && cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
		{
			NextState();
		}
	}
}

// a click on a difficulty: marked as chosen again, then the touch release
void cWorldTourEventDetailsAndDiffSelect::MouseMenu_AreaClicked(unsigned int area)
{
	m_reselected = true;
	TouchMenu_AreaReleased(area);
}

// 0x008CA3D0 folded into cGrandPrixDiffSelect::ClearData on PC (identical code)
void cWorldTourEventDetailsAndDiffSelect::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("DIFFICULTY_SELECT"));
	ToolSceneManager()->KillScene(Hash("POINTER_AREA"));
}
