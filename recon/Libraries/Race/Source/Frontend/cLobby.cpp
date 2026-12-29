#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cASNProfile.h"
#include "cButtonBar.h"
#include "cCharacterSelectMulti.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cLobby.h"
#include "cMainMenuScene.h"
#include "cMouseMenuHelper.h"
#include "cNetwork.h"
#include "cPartyPlayGameModeSelect.h"
#include "cStartGame.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/PopupHelper_functions.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "cPartyPlayChooseNetType.h"
#include "SlCore/Common/MemAllocNew.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/TextObject.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlTexture.h"
#include "Libraries/Race/Source/SmoVector2.h"
#include "TouchArea.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/eFrontEndMode.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/Race/Source/eDifficultyClass.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <vector>
#include <new>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

namespace
{
	// a touch area's id: the kind (PopupHelper::kArea_*, 0 the players' bars), and the row, with a bit of the mute mask for its mute
	// button
	const unsigned int kTouchArea_KindMask = 0xFFFFFF00;
	const unsigned int kTouchArea_IndexMask = 0xFF;
	const unsigned int kTouchArea_MuteMask = 0xF0;
	const unsigned int kTouchArea_RowMask = 0xF;

	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input; a PopupHelper pop-up shown (nothing here sets it), played off.
	enum
	{
		kStep_Input = 0,
		kStep_PopupShown = 11,
		kStep_PopupClosing = 12
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const unsigned int kTextSize = 256;
	const int kMaxGlyphs = 8;

	// the sticker ids: none, and the last one
	const unsigned int kNoSticker = 201;
	const unsigned int kLastSticker = 120;
}

unsigned int cLobby::m_uiSelectedPos;  // 0x00C51A00
bool cLobby::m_bFromLobby;  // 0x00C51A04
PPEventInfo* cLobby::m_PartyPlayEvent;  // 0x00C519F8
TrackInfo* g_PartyPlaySelectedTrack;  // 0x00C519FC  the chosen track record
unsigned int g_LobbyRecentTracks[3];  // 0x00C51A0C  the tracks of the last vote (not offered again)
// the events of the play list last confirmed
std::vector<PPEventInfo*> cLobby::m_MatchMakingPlayList;  // 0x00C51A58

bool cLobby::m_bBeenToCharSelect;  // 0x00C51A05

// the quit popup's answer (shared with cLobbyVote)
void cLobby_NotOnlineCallback(void* data, int answer)
{
	cFrontEndScene* const scene = static_cast<cFrontEndScene*>(data);
	if (scene == 0 || scene->m_updateStep != cFrontEndScene::kStep_PopUp)
	{
		return;
	}
	if (answer == 0)
	{
		scene->m_updateStep = kStep_Input;
		return;
	}
	scene->NextState();
	static_cast<cLobby*>(scene)->m_quit = 1;
}

cLobby::cLobby()
{
	m_popupSelection = 0;  // not in the original
	m_toCharacterSelect = 0;
	m_toMainMenu = 0;
	m_quit = 0;
	cLobby::m_bFromLobby = true;
	m_toModeSelect = 0;
	for (unsigned int row = 0; row <RaceHandler::kMaxRacers; ++row)
	{
		m_sorted[row] = row;
		m_gamertagTexts[row] = new CSizedStringGen(50);
		m_scoreTexts[row] = new CSizedStringGen(50);
	}
	m_pLobbyText = new CSizedStringGen(kTextSize);
	m_playlistPicked = 0;
	Network_InstallMatchCallbacks();
}

cLobby::~cLobby()
{
	for (unsigned int row = 0; row <RaceHandler::kMaxRacers; ++row)
	{
		delete m_scoreTexts[row];
		delete m_gamertagTexts[row];
	}
	delete m_pLobbyText;
}

// the button prompts above the player list: 'count' pairs of a glyph ("{L}") and a LOBBYNEW text
// hash; the button bar turns the glyphs into button pictures and their places are kept for the
// touch areas
void cLobby::ChangeLobbyText(unsigned int count, ...)
{
	char part[256];
	unsigned int length = 0;
	m_glyphCount = 0;
	char* const text = m_text;
	text[0] = 0;
	ToolSceneManager()->ShowObject(Hash("LOBBYNEW\\BUTTON_GROUP"), true);
	va_list args;
	va_start(args, count);
	for (unsigned int i = 0; i < count; ++i)
	{
		const char* const glyph = va_arg(args, const char*);
		const unsigned int hash = va_arg(args, unsigned int);
		if (hash == 0)
		{
			continue;
		}
		SceneManager* const scenes = ToolSceneManager();
		const char* const label = scenes->GetTextString(Hash("LOBBYNEW"), hash);
		if (label != 0)
		{
			sprintf_s(part, sizeof(part), "%s%s ", glyph, label);
			sprintf_s(text + length, kTextSize - length, "%s%s ", glyph, label);
			length += static_cast<unsigned int>(strlen(part));
			++m_glyphCount;
		}
	}
	va_end(args);
	cButtonBar* const bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
	bar->ReplaceText(reinterpret_cast<unsigned char*>(m_pLobbyText->m_pBuffer), reinterpret_cast<const unsigned char*>(text), 0, 0, 0, false);
	ToolSceneManager()->ChangeTextObjectString(Hash("LOBBYNEW\\TOP_BUTTON"), m_pLobbyText);
	for (int i = 0; i < kMaxGlyphs; ++i)
	{
		if (i < m_glyphCount)
		{
			m_glyphButtons[i] = bar->GetReplacedButton(0, i);
			m_glyphPositions[i] = bar->GetReplacedButtonPosition(0, i);
		}
		else
		{
			m_glyphButtons[i] = 0;
			m_glyphPositions[i] = 0;
		}
	}
}

void cLobby::HideLobbyText()
{
	ToolSceneManager()->HideObject(Hash("LOBBYNEW\\BUTTON_GROUP"), true);
}

// releasing the highlighted player's bar opens the licence (as {Y})
void cLobby::TouchMenu_AreaReleased(unsigned int id)
{
	if (m_updateStep == kStep_Input && (id & kTouchArea_KindMask) == 0 && (id & kTouchArea_IndexMask) == m_uiSelectedPos)
	{
		if (!ToolSceneManager()->IsSceneCreated(Hash("LOBBY_SEARCHING")))
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddButtonPress(cFrontEndManager::m_MasterPlayerDevice, cFrontEndManager::Button_Y);
		}
	}
}

// the touch "continue" on the quit popup
void cLobby::TouchMenu_Progress()
{
	if (m_updateStep == kStep_PopupShown)
	{
		PlaySound(kSound_Select, OutputRouting_Main);
		PopupHelper::PlayOffPopup();
		m_updateStep = kStep_PopupClosing;
	}
}

void cLobby::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_quit);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->ResetAreaStates();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		ToolSceneManager()->HideObject(Hash("LOBBYNEW\\BUTTON_GROUP"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		PlaySound(kSound_LargePaneOff, OutputRouting_Main);
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("LOBBYNEW\\MAINGROUP")))
		{
			NextState();
		}
	}
}

// party play lists the players by the session's score (a bubble sort of the indices)
void cLobby::SortPlayersBySessionScore()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_PartyPlay)
	{
		return;
	}
	for (unsigned int i = 0; i <RaceHandler::kMaxRacers; ++i)
	{
		m_sorted[i] = i;
	}
	if (!cPartyPlayChooseNetType::m_bIsLocal)
	{
		const unsigned int count = static_cast<unsigned int>(Network_LobbyGetNumPlayers());
		for (unsigned int pass = count; pass != 0; --pass)
		{
			for (unsigned int i = 0; i < count - 1; ++i)
			{
				if (static_cast<unsigned int>(Network_LobbyGetScore(m_sorted[i])) < static_cast<unsigned int>(Network_LobbyGetScore(m_sorted[i + 1])))
				{
					const unsigned int swap = m_sorted[i];
					m_sorted[i] = m_sorted[i + 1];
					m_sorted[i + 1] = swap;
				}
			}
		}
		return;
	}
	const unsigned int count = PartyManager::CountMemberNum();
	for (unsigned int pass = count; pass != 0; --pass)
	{
		for (unsigned int i = 0; i < count - 1; ++i)
		{
			const unsigned int before = PartyManager::GetMemberPartyPlayOfflineScore(PartyManager::GetPadIndexByCount(m_sorted[i]));
			const unsigned int after = PartyManager::GetMemberPartyPlayOfflineScore(PartyManager::GetPadIndexByCount(m_sorted[i + 1]));
			if (before < after)
			{
				const unsigned int swap = m_sorted[i];
				m_sorted[i] = m_sorted[i + 1];
				m_sorted[i + 1] = swap;
			}
		}
	}
}

unsigned int cLobby::GetSortedPlayerId(unsigned int row)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay)
	{
		return m_sorted[row];
	}
	return row;
}

void cLobby::HidePlayersDetails(unsigned int row)
{
	char object[50];
	const unsigned int number = row + 1;
	sprintf_s(object, sizeof(object), "LOBBYNEW\\CHAR_PIC_%d", number);
	ToolSceneManager()->HideObject(Hash(object), true);
	sprintf_s(object, sizeof(object), "LOBBYNEW\\STICKERSGROUP_%d", number);
	ToolSceneManager()->HideObject(Hash(object), true);
	sprintf_s(object, sizeof(object), "LOBBYNEW\\GAMERTAG_%d", number);
	ToolSceneManager()->HideObject(Hash(object), true);
	sprintf_s(object, sizeof(object), "LOBBYNEW\\SCORE_RANK_%d", number);
	ToolSceneManager()->HideObject(Hash(object), true);
	sprintf_s(object, sizeof(object), "LOBBYNEW\\MUTED_GROUP_%d", number);
	ToolSceneManager()->HideObject(Hash(object), true);
}

// moves the highlight up (2) or down (4) a player, or just puts it in place (0)
void cLobby::HandleSelectingPlayers(unsigned int direction)
{
	char start[50];
	char end[50];
	unsigned int last = !cPartyPlayChooseNetType::m_bIsLocal ? static_cast<unsigned int>(Network_LobbyGetNumPlayers()) : PartyManager::CountMemberNum();
	if (last > RaceHandler::kMaxRacers)
	{
		last = RaceHandler::kMaxRacers;
	}
	--last;
	if (m_uiSelectedPos > last)
	{
		m_uiSelectedPos = last;
	}
	if (direction == 0)
	{
		if (m_uiSelectedPos != 9)
		{
			sprintf_s(start, sizeof(start), "%d_TO_%d_ANIM_START", m_uiSelectedPos + 1, m_uiSelectedPos + 2);
		}
		else
		{
			sprintf_s(start, sizeof(start), "%d_TO_%d_ANIM_END", 9, 10);
		}
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\PLAYERGROUP"), Hash(start), Hash(start), PLAYBACK_LINEAR, true);
		return;
	}
	if (direction == 4)
	{
		if (m_uiSelectedPos >= last)
		{
			return;
		}
		sprintf_s(start, sizeof(start), "%d_TO_%d_ANIM_START", m_uiSelectedPos + 1, m_uiSelectedPos + 2);
		sprintf_s(end, sizeof(end), "%d_TO_%d_ANIM_END", m_uiSelectedPos + 1, m_uiSelectedPos + 2);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\PLAYERGROUP"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		++m_uiSelectedPos;
	}
	else
	{
		if (direction != 2 || m_uiSelectedPos == 0)
		{
			return;
		}
		sprintf_s(start, sizeof(start), "%d_TO_%d_ANIM_START", m_uiSelectedPos + 1, m_uiSelectedPos);
		sprintf_s(end, sizeof(end), "%d_TO_%d_ANIM_END", m_uiSelectedPos + 1, m_uiSelectedPos);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\PLAYERGROUP"), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
		--m_uiSelectedPos;
	}
	PlaySound(kSound_NavAlt, OutputRouting_Main);
}

void cLobby::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("LOBBYNEW"));
}

void cLobby::Finish()
{
	cFrontEndScene* scene;
	const char* name;
	if (m_toMainMenu)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->SetNetworkState(cNetwork::kNetworkState_Idle);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		Network_Reset(false);
		m_bFromLobby = false;
		if (ToolSceneManager()->IsSceneCreated(Hash("VOICE")))
		{
			ToolSceneManager()->KillScene(Hash("VOICE"));
		}
		scene = static_cast<cFrontEndScene*>(new cMainMenuScene());
		name = "cMainMenuScene";
	}
	else if (m_quit || (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_networkErrorShown && !cPartyPlayChooseNetType::m_bIsLocal))
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->SetNetworkState(cNetwork::kNetworkState_Idle);
		Network_Reset(false);
		m_bFromLobby = false;
		if (ToolSceneManager()->IsSceneCreated(Hash("VOICE")))
		{
			ToolSceneManager()->KillScene(Hash("VOICE"));
		}
		scene = static_cast<cFrontEndScene*>(new cMainMenuScene());
		name = "cMainMenuScene";
	}
	else if (m_toCharacterSelect)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_waitingShown = 0;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_votingWaitShown = 0;
		scene = static_cast<cFrontEndScene*>(new cCharacterSelectMulti());
		name = "cCharacterSelectMulti";
	}
	else if (m_toModeSelect)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->PlayNavigationZoomAnimation(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_waitingShown = 0;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_votingWaitShown = 0;
		m_bFromLobby = false;
		scene = static_cast<cFrontEndScene*>(new (kMemAlloc) cPartyPlayGameModeSelect());
		name = "cPartyPlayGameModeSelect";
	}
	else
	{
		scene = static_cast<cFrontEndScene*>(new (kMemAlloc) cStartGame());
		name = "cStartGame";
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene(name, scene, 3);
}

// the button bar and the lobby text for who this player is (host or guest, local or online,
// party play or matchmaking) and whether the game runs
void cLobby::SortOutButtonBar()
{
	const unsigned int invite = Hash("INVITE");
	cButtonBar* bar;
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay)
	{
		if (cPartyPlayChooseNetType::m_bIsLocal)
		{
			ChangeLobbyText(2, "{L}", Hash("OPTIONS"), "{G}", Hash("START"));
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", Hash("CHARACTER"),
				"{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
			return;
		}
		if (!Network_IsJoinedGame())
		{
			return;
		}
		if (Network_AmIHost())
		{
			if (Network_GetNumPlayingPeers() < 2 || !Network_IsLobbyReady())
			{
				if (invite == Hash("INVITE_FRIENDS"))
				{
					ChangeLobbyText(1, "{L}", Hash("OPTIONS"));
				}
				else
				{
					ChangeLobbyText(2, "{R}", invite, "{L}", Hash("OPTIONS"));
				}
			}
			else if (invite == Hash("INVITE_FRIENDS"))
			{
				ChangeLobbyText(2, "{L}", Hash("OPTIONS"), "{G}", Hash("START"));
			}
			else
			{
				ChangeLobbyText(3, "{R}", invite, "{L}", Hash("OPTIONS"), "{G}", Hash("START"));
			}
			bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		}
		else if (!Network_AmIInGame() && Network_IsGameStarted())
		{
			// a game runs without this guest: no character select
			if (invite == Hash("INVITE_FRIENDS"))
			{
				HideLobbyText();
			}
			else
			{
				ChangeLobbyText(1, "{R}", invite);
			}
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{B}", Hash("BACK"), "{Y}",
				Hash("LICENCE"), "{D}", Hash("MUTE"), 0);
			return;
		}
		else
		{
			if (invite == Hash("INVITE_FRIENDS"))
			{
				HideLobbyText();
			}
			else
			{
				ChangeLobbyText(1, "{R}", invite);
			}
			bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		}
	}
	else
	{
		if (Network_IsJoinedGame())
		{
			if (Network_AmIInGame() || !Network_IsGameStarted())
			{
				if (invite == Hash("INVITE_FRIENDS"))
				{
					ToolSceneManager()->HideObject(Hash("LOBBYNEW\\BUTTON_GROUP"), true);
				}
				else
				{
					ChangeLobbyText(1, "{R}", invite);
				}
				bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
			}
			else
			{
				if (invite == Hash("INVITE_FRIENDS"))
				{
					HideLobbyText();
				}
				else
				{
					ChangeLobbyText(1, "{R}", invite);
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{B}", Hash("BACK"),
					"{Y}", Hash("LICENCE"), "{D}", Hash("MUTE"), 0);
				return;
			}
		}
		else
		{
			if (invite == Hash("INVITE_FRIENDS"))
			{
				ToolSceneManager()->HideObject(Hash("LOBBYNEW\\BUTTON_GROUP"), true);
			}
			else
			{
				ChangeLobbyText(1, "{R}", invite);
			}
			bar = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar;
		}
	}
	bar->SetText(Hash("MENUSCENE"), 0, true, 4, false, "{A}", Hash("CHARACTER"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), "{D}", Hash("MUTE"), 0);
}

void cLobby::HideAllPlayersDetails()
{
	for (unsigned int row = 0; row <RaceHandler::kMaxRacers; ++row)
	{
		HidePlayersDetails(row);
	}
	ToolSceneManager()->HideObject(Hash("LOBBYNEW\\HILITE_MOVE"), true);
}

void cLobby::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_Open)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			if (!Network_IsJoinedGame())
			{
				Network_Init();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->SetNetworkState(cNetwork::kNetworkState_Start);
			}
			else if (Network_AmIHost() && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay)
			{
				Network_SetPlaylistIndex(FeGameDatabaseHelpers::GetPartyPlayEventIndex(m_PartyPlayEvent));
				Network_SetDifficulty(g_ASNProfile->m_difficulty);
			}
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("LOBBY"), Hash("SUBHEADER_LOBBY"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		ToolSceneManager()->CreateScene(Hash("LOBBYNEW"), true, 0);
		if (ToolSceneManager()->IsSceneCreated(Hash("VOICE")))
		{
			ToolSceneManager()->KillScene(Hash("VOICE"));
		}
		ToolSceneManager()->CreateScene(Hash("VOICE"), true, 0);
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			// online the list stays hidden until the match is there (OverrideInfo shows it)
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\MAINGROUP"), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
			ToolSceneManager()->HideObject(Hash("LOBBYNEW\\MAINGROUP"), true);
		}
		else
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		}
		HideAllPlayersDetails();
		ToolSceneManager()->HideObject(Hash("LOBBYNEW\\MATCHMAKING_GROUP"), true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("LOBBYNEW\\BAR_%d"), 0, 1,
			::cTouchMenuArea::AreaType_Touch, RaceHandler::kMaxRacers, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("LOBBYNEW\\MUTED_%d"), 0x10, 1,
			::cTouchMenuArea::AreaType_Touch, RaceHandler::kMaxRacers, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		ToolSceneManager()->HideObject(Hash("LOBBYNEW\\BUTTON_GROUP"), true);
		SortOutButtonBar();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->ShowFriendsListPrompt(true);
		PlaySound(kSound_LargePaneOn, OutputRouting_Main);
		memset(m_text, 0, kTextSize);
		memset(m_measuredText, 0, kTextSize);
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("LOBBYNEW\\MAINGROUP")))
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			HandleSelectingPlayers(0);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\BOX_EVENT_GROUP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\BOX_TRACK_GROUP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			ToolSceneManager()->PlayObjectAnimByHash(Hash("LOBBYNEW\\MATCHMAKING_GROUP"), Hash("LOOP_START"), Hash("LOOP_START"), Hash("LOOP_END"), PLAYBACK_LINEAR, -1, true);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_waitingShown = 0;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_votingWaitShown = 0;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_modeChosen = 1;
			NextState();
		}
	}
}

// When the prompt text has changed since it was last measured, the touch areas are built again: the player bars and
// mute buttons, the searching pointer, and one area per prompt button, laid out right to left from the prompt
// object's position by the pixel widths of its text up to each glyph (in thousandths of the screen width).
void cLobby::UpdateLobbyTextAreas()
{
	char* const text = m_text;
	char* const measured = m_measuredText;
	if (_stricmp(text, measured) == 0)
	{
		return;
	}
	strcpy(measured, text);
	int widths[kMaxGlyphs] = { 0 };
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("LOBBYNEW\\BAR_%d"), 0, 1,
		::cTouchMenuArea::AreaType_Touch, RaceHandler::kMaxRacers, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddAreas(const_cast<char*>("LOBBYNEW\\MUTED_%d"), 0x10, 1,
		::cTouchMenuArea::AreaType_Touch, RaceHandler::kMaxRacers, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("LOBBY_SEARCHING\\LOBBY_SEARCHING_BUTTONTEXT_POINTER"),
		::cFrontEndManager::Button_Cancel, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
	CTextObject* const prompt = static_cast<CTextObject*>(ToolSceneManager()->GetSumoObject(Hash("LOBBYNEW\\TOP_BUTTON")));
	if (prompt != 0)
	{
		const SlTexture* const frame = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get();
		unsigned int screenWidth;
		if (SeWindowManager::ms_pActiveWindow != 0)
		{
			screenWidth = frame != 0 ? frame->m_width : 1280;
		}
		else
		{
			screenWidth = frame != 0 ? frame->m_width : 1280;
		}
		const float pixelWidth = static_cast<float>(screenWidth);
		unsigned int measuredWidth = 0;
		if (m_glyphCount > 0)
		{
			const double scale = 1000.0 / pixelWidth;
			for (int i = 0; i < m_glyphCount; ++i)
			{
				const int width = prompt->GetStringPixelWidth(m_glyphPositions[i + 1] - i * 2 - 2) - measuredWidth;
				measuredWidth += width;
				widths[i] = width;
				widths[i] = static_cast<unsigned int>(static_cast<float>(widths[i]) * scale);
			}
		}
		SmoVector2 position;
		prompt->GetObjectPosition(position);
		position.x = position.x * 1000.0f;
		const float y = position.y * 1000.0f;
		position.y = y - 50.0f;
		for (int i = m_glyphCount - 1; i >= 0; --i)
		{
			const float left = position.x - static_cast<float>(widths[i]);
			const CSceneEntry* const scene = prompt->m_pScene;
			const SiffTransform& transform = scene->m_transforms[2];
			const float* const matrix = transform.m_matrix;
			TouchAreaRect rect;
			rect.m_left = left / 1000.0f;
			rect.m_top = position.y / 1000.0f;
			rect.m_right = position.x / 1000.0f;
			rect.m_bottom = 0.15f;
			const float top = rect.m_left * matrix[3] + rect.m_top * matrix[4] + matrix[5];
			rect.m_left = rect.m_left * matrix[0] + rect.m_top * matrix[1] + matrix[2];
			rect.m_top = top;
			const float bottom = rect.m_right * matrix[3] + rect.m_bottom * matrix[4] + matrix[5];
			rect.m_right = rect.m_right * matrix[0] + rect.m_bottom * matrix[1] + matrix[2];
			rect.m_bottom = bottom;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(rect, static_cast<const TouchAreaTransform&>(transform),
				static_cast<const TouchAreaTransform&>(scene->m_transforms[3]), m_glyphButtons[i], 3,
					TouchArea::kFlag_OwnEdges | TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
			position.x = left;
		}
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
}

// the event coming up: its track (name, picture, logo, mirrored), game mode (name, description,
// logo) and for party play races the difficulty medal
void cLobby::OverrideInfo()
{
	if (!cPartyPlayChooseNetType::m_bIsLocal)
	{
		if (!Network_IsJoinedGame())
		{
			return;
		}
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			ToolSceneManager()->ShowObject(Hash("LOBBYNEW\\MAINGROUP"), true);
		}
	}
	unsigned int index;
	if (cPartyPlayChooseNetType::m_bIsLocal)
	{
		index = FeGameDatabaseHelpers::GetPartyPlayEventIndex(m_PartyPlayEvent);
	}
	else
	{
		index = Network_GetPlaylistIndex();
		m_PartyPlayEvent = FeGameDatabaseHelpers::GetPartyPlayEventByIndex(index);
	}
	const unsigned int events = static_cast<unsigned int>(FeGameDatabaseHelpers::GetAllPartyPlayEvents().size());
	if (index >= events)
	{
		ToolSceneManager()->HideObject(Hash("LOBBYNEW\\MATCHMAKING_GROUP"), true);
		return;
	}
	ToolSceneManager()->ShowObject(Hash("LOBBYNEW\\MATCHMAKING_GROUP"), true);
	const unsigned int type = cPartyPlayChooseNetType::m_bIsLocal ? NetGameType_Race : Network_GetGameType();
	const TrackInfo* track = 0;
	const PPEventInfo* matchEvent = 0;
	const PPEventInfo* partyEvent = 0;
	bool mirrored = false;
	const char* header;
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay)
	{
		partyEvent = FeGameDatabaseHelpers::GetPartyPlayEventByIndex(index);
		if (partyEvent != 0)
		{
			mirrored = partyEvent->m_mirrored;
			track = GameDatabase::GetTrack(partyEvent->m_track);
			g_PartyPlaySelectedTrack = const_cast<TrackInfo*>(track);
		}
		header = "LOBBY_SCORE";
	}
	else
	{
		int list = -1;
		switch (type)
		{
		case NetGameType_Race:
			list = 0;
			break;
		case NetGameType_Battle:
			list = 1;
			break;
		case NetGameType_LuckyDip:
			list = 2;
			break;
		}
		if (list >= 0)
		{
			matchEvent = FeGameDatabaseHelpers::GetMatchMakingEventByIndex(static_cast<unsigned int>(list), index);
			if (matchEvent != 0)
			{
				track = GameDatabase::GetTrack(matchEvent->m_track);
				mirrored = matchEvent->m_mirrored;
			}
		}
		header = "RANK_HEADER";
	}
	ToolSceneManager()->ChangeTextObjectString(Hash("LOBBYNEW\\SUB_HEADER"), Hash(header));
	if (track != 0)
	{
		ToolSceneManager()->ChangeTextObjectString(Hash("LOBBYNEW\\1_HEADER_TITLE"),
			Hash(track->m_pSumoToolRefString), Hash("BUTTON_BAR"));
		ToolSceneManager()->SetNewTexture(Hash("LOBBYNEW\\TRACK_PIC"), static_cast<unsigned int>(track->m_trackLobbyImageHash));
		ToolSceneManager()->SetNewTexture(Hash("LOBBYNEW\\IP_LOGO"), static_cast<unsigned int>(track->m_trackLogoImageHash));
		if (mirrored)
		{
			ToolSceneManager()->ShowObject(Hash("LOBBYNEW\\MIRROR_TRACK_ICON"), true);
		}
		else
		{
			ToolSceneManager()->HideObject(Hash("LOBBYNEW\\MIRROR_TRACK_ICON"), true);
		}
	}
	unsigned int logos[7];
	unsigned int modes[7];
	unsigned int names[7];
	unsigned int infos[7];
	logos[0] = Hash("GameMode_Race.tga");
	logos[1] = Hash("GameMode_BattleArena.tga");
	logos[2] = Hash("GameMode_BattleRace.tga");
	logos[3] = Hash("GameMode_CrazyConga.tga");
	logos[4] = Hash("GameMode_CaptureTheChao.tga");
	logos[5] = Hash("GameMode_BoostChall.tga");
	logos[6] = Hash("GameMode_BoostRace.tga");
	modes[0] = Hash("SingleRace");
	modes[1] = Hash("BattleArena");
	modes[2] = Hash("BattleRace");
	modes[3] = Hash("CrazyConga");
	modes[4] = Hash("CaptureTheChao");
	modes[5] = Hash("BoostChallenge");
	modes[6] = Hash("BoostRace");
	names[0] = Hash("PLAYLIST_1");
	names[1] = Hash("PLAYLIST_18");
	names[2] = Hash("PLAYLIST_17");
	names[3] = Hash("PLAYLIST_8");
	names[4] = Hash("PLAYLIST_7");
	names[5] = Hash("PLAYLIST_2");
	names[6] = Hash("PLAYLIST_19");
	infos[0] = Hash("MODE_RACE_INFO");
	infos[1] = Hash("MODE_BATTLE_ARENA_INFO");
	infos[2] = Hash("MODE_BATTLE_RACE_INFO");
	infos[3] = Hash("MODE_CRAZY_CONGA_INFO");
	infos[4] = Hash("MODE_CHAO_INFO");
	infos[5] = Hash("MODE_BOOST_CHAL_INFO");
	infos[6] = Hash("MODE_BOOST_RACE_INFO");
	unsigned int mode = 0;
	for (unsigned int i = 0; i < 7; ++i)
	{
		const PPEventInfo* const event = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay ? partyEvent : matchEvent;
		if (event != 0 && event->m_eventType == modes[i])
		{
			mode = i;
			break;
		}
	}
	ToolSceneManager()->ChangeTextObjectString(Hash("LOBBYNEW\\2_HEADER_TITLE"), names[mode]);
	ToolSceneManager()->ChangeTextObjectString(Hash("LOBBYNEW\\2_EVENT_INFO"), infos[mode]);
	ToolSceneManager()->SetNewTexture(Hash("LOBBYNEW\\EVENT_LOGO"), logos[mode]);
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay)
	{
		unsigned int difficulty = 0;
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			unsigned int playerMax;
			unsigned int privateMax;
			unsigned int level;
			unsigned int gameType;
			unsigned int rounds;
			unsigned int round;
			unsigned int option;
			Network_GetOptions(playerMax, privateMax, level, gameType, rounds, round, option, difficulty);
		}
		if (partyEvent != 0 && partyEvent->m_eventType == Hash("SingleRace"))
		{
			if (cPartyPlayChooseNetType::m_bIsLocal)
			{
				difficulty = g_ASNProfile->m_difficulty;
			}
			const char* medal;
			switch (difficulty)
			{
			case kClass_C:
				medal = "Medal_Generic_Bronze.tga";
				break;
			case kClass_B:
				medal = "Medal_Generic_Silver.tga";
				break;
			case kClass_A:
				medal = "Medal_Generic_Gold.tga";
				break;
			case kClass_AllStar:
				medal = "Medal_Generic_AllStar.tga";
				break;
			default:
				return;
			}
			const unsigned int texture = Hash(medal);
			GetSceneManager()->SetNewTexture(Hash("LOBBYNEW\\PP_DIFF_ICON_0"), texture);
			return;
		}
	}
	ToolSceneManager()->HideObject(Hash("LOBBYNEW\\PP_DIFF_ICON_0"), true);
}

// the players' rows: gamer tag (greyed online while in a game), stickers, score, character and
// the voice mute state of the online players
void cLobby::OverridePlayers()
{
	char object[50];
	char texture[50];
	if (!cPartyPlayChooseNetType::m_bIsLocal && !Network_IsJoinedGame())
	{
		return;
	}
	const unsigned int count = !cPartyPlayChooseNetType::m_bIsLocal ? static_cast<unsigned int>(Network_LobbyGetNumPlayers()) : PartyManager::CountMemberNum();
	if (count - 1 < m_uiSelectedPos)
	{
		m_uiSelectedPos = 0;
		HandleSelectingPlayers(0);
	}
	for (unsigned int row = 0; row < count; ++row)
	{
		const unsigned int number = row + 1;
		sprintf_s(object, sizeof(object), "LOBBYNEW\\%d", number);
		ToolSceneManager()->ShowObject(Hash(object), true);
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			// a player in a running game is dimmed
			if (Network_LobbyIsInGame(GetSortedPlayerId(row)))
			{
				ToolSceneManager()->SetOverrideType(Hash(object), OverrideType_Colour);
				SceneManager* const stateScenes = ToolSceneManager();
				stateScenes->GetObjectState(Hash(object))->m_alpha = 0x80;
			}
			else
			{
				ToolSceneManager()->SetOverrideType(Hash(object), OverrideType_Colour);
				SceneManager* const stateScenes = ToolSceneManager();
				stateScenes->GetObjectState(Hash(object))->m_alpha = 0xFF;
			}
		}
		const char* name;
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			name = Network_LobbyGetName(GetSortedPlayerId(row));
		}
		else
		{
			name = static_cast<const char*>(
				PartyManager::GetMemberName(GetSortedPlayerId(PartyManager::GetPadIndexByCount(row))));
		}
		strcpy_s(m_gamertagTexts[row]->m_pBuffer, 50, name);
		sprintf_s(object, sizeof(object), "LOBBYNEW\\GAMERTAG_%d", number);
		ToolSceneManager()->ChangeTextObjectString(Hash(object), m_gamertagTexts[row]);

		// the stickers: the master player's from the profile, other local players none
		int stickers[3];
		bool own;
		bool fromLobby = false;
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			if (Network_LobbyIsLocal(GetSortedPlayerId(row)))
			{
				const unsigned int player = GetSortedPlayerId(row);
				const int master = static_cast<int>(cFrontEndManager::m_MasterPlayerDevice);
				own = Network_LobbyGetLocalPadIndex(player) == master;
			}
			else
			{
				Network_LobbyGetStickers(GetSortedPlayerId(row), stickers[0], stickers[1], stickers[2]);
				fromLobby = true;
				own = false;
			}
		}
		else
		{
			own = static_cast<int>(GetSortedPlayerId(PartyManager::GetPadIndexByCount(row))) ==
				static_cast<int>(cFrontEndManager::m_MasterPlayerDevice);
		}
		if (!fromLobby)
		{
			if (own)
			{
				stickers[0] = g_ASNProfile->m_stickers[0];
				stickers[1] = g_ASNProfile->m_stickers[1];
				stickers[2] = g_ASNProfile->m_stickers[2];
			}
			else
			{
				stickers[0] = kNoSticker;
				stickers[1] = kNoSticker;
				stickers[2] = kNoSticker;
			}
		}
		for (unsigned int i = 0; i < 3; ++i)
		{
			sprintf_s(object, sizeof(object), "LOBBYNEW\\%dSTICKERS_%02d", number, i + 1);
			sprintf_s(texture, sizeof(texture), "PH_%d.tga", stickers[i] + 1);
			if (stickers[i] <= static_cast<int>(kLastSticker))
			{
				ToolSceneManager()->SetNewTexture(Hash(object), Hash(texture), Hash("STICKERSIMAGES"));
			}
			else
			{
				ToolSceneManager()->SetNewTexture(Hash(object), Hash("empty.tga"), Hash("STICKERSIMAGES"));
			}
		}

		// the score: matchmaking shows the rating (at least 1000), party play the session's points
		sprintf_s(object, sizeof(object), "LOBBYNEW\\SCORE_RANK_%d", number);
		unsigned int score = 0;
		if (!cPartyPlayChooseNetType::m_bIsLocal && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online)
		{
			score = Network_LobbyGetRating(GetSortedPlayerId(row));
			score = score < 1000000000 ? score / 100000 : score / 1000000;
			if (score < 1000)
			{
				score = 1000;
			}
		}
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay)
		{
			if (!cPartyPlayChooseNetType::m_bIsLocal)
			{
				score = static_cast<unsigned int>(Network_LobbyGetScore(GetSortedPlayerId(row)));
			}
			else
			{
				score = PartyManager::GetMemberPartyPlayOfflineScore(
					GetSortedPlayerId(PartyManager::GetPadIndexByCount(row)));
			}
		}
		if (score == 0)
		{
			if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay)
			{
				sprintf_s(m_scoreTexts[row]->m_pBuffer, 50, "0");
			}
			else
			{
				sprintf_s(m_scoreTexts[row]->m_pBuffer, 50, "-");
			}
		}
		else
		{
			sprintf_s(m_scoreTexts[row]->m_pBuffer, 50, "%d", score);
		}
		ToolSceneManager()->ChangeTextObjectString(Hash(object), m_scoreTexts[row]);

		// the character
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			const int character = Network_LobbyGetCharacter(GetSortedPlayerId(row));
			if (character < 0)
			{
				sprintf_s(object, sizeof(object), "LOBBYNEW\\CHAR_PIC_%d", number);
				ToolSceneManager()->SetNewTexture(Hash(object), Hash("Random_IconSmall.tga"), Hash("MENUSCENE"));
			}
			else
			{
				const RacerInfo* const racer = GameDatabase::GetRacerFromNetworkID(character);
				if (racer != 0)
				{
					sprintf_s(object, sizeof(object), "LOBBYNEW\\CHAR_PIC_%d", number);
					ToolSceneManager()->SetNewTexture(Hash(object), static_cast<unsigned int>(racer->m_charSelectIconHash), Hash("MENUSCENE"));
				}
			}
		}
		else
		{
			if (PartyManager::GetMemberCharacter(GetSortedPlayerId(PartyManager::GetPadIndexByCount(row))) == -1)
			{
				sprintf_s(object, sizeof(object), "LOBBYNEW\\CHAR_PIC_%d", number);
				ToolSceneManager()->SetNewTexture(Hash(object), Hash("Random_IconSmall.tga"), Hash("MENUSCENE"));
			}
			else
			{
				const std::vector<RacerInfo*> characters = FeGameDatabaseHelpers::GetPlayerUseableUnlockedCharacters(true);
				const RacerInfo* const racer = characters[PartyManager::GetMemberCharacter(
					GetSortedPlayerId(PartyManager::GetPadIndexByCount(row)))];
				if (racer != 0)
				{
					sprintf_s(object, sizeof(object), "LOBBYNEW\\CHAR_PIC_%d", number);
					ToolSceneManager()->SetNewTexture(Hash(object), static_cast<unsigned int>(racer->m_charSelectIconHash), Hash("MENUSCENE"));
				}
			}
		}

		// the voice mute of the online players
		if (Network_IsJoinedGame())
		{
			if (!Network_LobbyIsLocal(GetSortedPlayerId(row)))
			{
				if (Network_LobbyIsMuted(GetSortedPlayerId(row)) == 1)
				{
					sprintf_s(object, sizeof(object), "LOBBYNEW\\MUTED_%d", number);
					ToolSceneManager()->SetToKeyframe(Hash(object), Hash("MUTED"), true);
					sprintf_s(object, sizeof(object), "LOBBYNEW\\NOT_MUTED_%d", number);
					ToolSceneManager()->SetToKeyframe(Hash(object), Hash("MUTED"), true);
				}
				else
				{
					sprintf_s(object, sizeof(object), "LOBBYNEW\\MUTED_%d", number);
					ToolSceneManager()->SetToKeyframe(Hash(object), Hash("NOT_MUTED"), true);
					sprintf_s(object, sizeof(object), "LOBBYNEW\\NOT_MUTED_%d", number);
					ToolSceneManager()->SetToKeyframe(Hash(object), Hash("NOT_MUTED"), true);
				}
			}
			else
			{
				sprintf_s(object, sizeof(object), "LOBBYNEW\\MUTED_GROUP_%d", number);
				ToolSceneManager()->HideObject(Hash(object), true);
			}
		}
	}
	for (unsigned int row = count; row <RaceHandler::kMaxRacers; ++row)
	{
		HidePlayersDetails(row);
	}
	ToolSceneManager()->ShowObject(Hash("LOBBYNEW\\HILITE_MOVE"), true);
}

namespace
{
	const unsigned int kMaxFirstPickTries = 1000;  // not in the original

	bool IsRecentTrack(unsigned int track)
	{
		return track == g_LobbyRecentTracks[0] || track == g_LobbyRecentTracks[1] || track == g_LobbyRecentTracks[2];
	}

	// The first event from start on, going round the list, whose track is not picked already or (when asked) recent.
	// The original's search leaves out the last event and never ends when no other is free. Here every event is tried,
	// then again with recent tracks let in; with fewer tracks than picks the start event is taken.
	unsigned int FindFreeEvent(const std::vector<PPEventInfo*>& events, unsigned int range, unsigned int start, bool avoidRecent,
		const unsigned int* picks, unsigned int numPicks)
	{
		for (int pass = avoidRecent ? 0 : 1; pass < 2; ++pass)
		{
			for (unsigned int i = 0; i < range; ++i)
			{
				const unsigned int event = (start + i) % range;
				const unsigned int track = events[event]->m_track;
				bool clash = pass == 0 && IsRecentTrack(track);
				for (unsigned int pick = 0; pick < numPicks; ++pick)
				{
					clash = clash || track == events[picks[pick]]->m_track;
				}
				if (!clash)
				{
					return event;
				}
			}
		}
		return start;
	}
}

void cLobby::GenerateNextPlayListIndexes()
{
	const unsigned int list = Network_GetMatchmakingGameIndex();
	const std::vector<PPEventInfo*> events = FeGameDatabaseHelpers::GetAllMatchMakingEvents(list);
	const unsigned int total = static_cast<unsigned int>(FeGameDatabaseHelpers::GetAllMatchMakingEvents(list).size());
	++g_PartyPlayGameModeSelect_customEventCounter;
	unsigned int first = 0;
	unsigned int end = total;
	stFrontEndExposedGlobals* const globals = stFrontEndExposedGlobals::GetInstance();
	if (g_PartyPlayGameModeSelect_customEventCounter == static_cast<int>(globals->m_customEventTrigger))
	{
		switch (list)
		{
		case cASNProfile::kMatchmaking_Race:
			first = GameDatabase::m_uNumOPSingleRaceEventsNonMirrored;
			break;
		case cASNProfile::kMatchmaking_LuckyDip:
			first = GameDatabase::m_uNumOPLuckySingleRaceNonMirrored;
			break;
		}
		g_PartyPlayGameModeSelect_customEventCounter = 0;
	}
	else if (list == cASNProfile::kMatchmaking_Race)
	{
		end = GameDatabase::m_uNumOPSingleRaceEventsNonMirrored;
	}
	else if (list == cASNProfile::kMatchmaking_LuckyDip)
	{
		end = GameDatabase::m_uNumOPLuckySingleRaceNonMirrored;
	}
	const bool avoidRecent = list == cASNProfile::kMatchmaking_Race || list == cASNProfile::kMatchmaking_LuckyDip;
	const unsigned int range = end - first;
	// (the events are indexed from the list's start while searching)
	// (drawn from a copy of the game generator, stored back after the third pick)
	SlQuickRand32 random = RandGame;
	unsigned int picks[3];
	picks[0] = random.genrand_u32() % range;
	if (avoidRecent)
	{
		// (the original draws until it finds one; with only recent tracks in the list that never ends)
		for (unsigned int tries = 0; tries < kMaxFirstPickTries && IsRecentTrack(events[picks[0]]->m_track); ++tries)
		{
			picks[0] = random.genrand_u32() % range;
		}
	}
	picks[1] = FindFreeEvent(events, range, random.genrand_u32() % range, avoidRecent, picks, 1);
	const unsigned int draw = random.genrand_u32();
	RandGame = random;
	picks[2] = FindFreeEvent(events, range, draw % range, avoidRecent, picks, 2);
	const unsigned int a = picks[0];
	const unsigned int b = picks[1];
	const unsigned int c = picks[2];
	g_LobbyRecentTracks[0] = events[first + a]->m_track;
	g_LobbyRecentTracks[1] = events[first + b]->m_track;
	g_LobbyRecentTracks[2] = events[first + c]->m_track;
	Network_SetGameVoteOptions(first + a, first + b, first + c);
}

void cLobby::Update()
{
	if (!cPartyPlayChooseNetType::m_bIsLocal)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(cFrontEndManager::kNetMode_Lobby, true) != cFrontEndManager::kNetFlow_Continue)
		{
			// the network failed
			if (m_updateStep == cFrontEndScene::kStep_PopUp)
			{
				PopUpManager::ms_pSE_RTTI_SINGLETON->PostCloseRequest(Hash(cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ? "kMATCHMAKINGPOPUPQUIT" : "kPARTYPOPUPQUIT"));
			}
			Network_ResetVotes();
			NextState();
			return;
		}
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online && Network_IsJoinedGame() && Network_AmIHost() && !m_playlistPicked)
		{
			GenerateNextPlayListIndexes();
			m_playlistPicked = 1;
		}
	}
	if (m_updateStep != kStep_Input)
	{
		return;
	}
	SortPlayersBySessionScore();
	OverrideInfo();
	OverridePlayers();
	ToolSceneManager()->HideObject(Hash("LOBBYNEW\\BUTTON_GROUP"), true);
	SortOutButtonBar();
	HandleSelectingPlayers(0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->ShowFriendsListPrompt(true);
	if (cLicence::m_bTriggeredLicence)
	{
		return;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_PartyPlay || !cPartyPlayChooseNetType::m_bIsLocal)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_PartyPlay && !cPartyPlayChooseNetType::m_bIsLocal)
		{
			if (Network_IsJoinedGame() && Network_AmIHost())
			{
				const unsigned int invite = Hash("INVITE");
				if (invite == Hash("INVITE_FRIENDS"))
				{
					ChangeLobbyText(2, "{L}", Hash("OPTIONS"), "{G}", Hash("START"));
				}
				else
				{
					ChangeLobbyText(3, "{R}", invite, "{L}", Hash("OPTIONS"), "{G}", Hash("START"));
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 4, false, "{A}",
					Hash("CHARACTER"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), "{D}", Hash("MUTE"), 0);
			}
		}
		if (!cPartyPlayChooseNetType::m_bIsLocal && Network_IsJoinedGame() && !Network_AmIHost())
		{
			const unsigned int invite = Hash("INVITE");
			if (!Network_AmIInGame() && Network_IsGameStarted())
			{
				if (invite == Hash("INVITE_FRIENDS"))
				{
					HideLobbyText();
				}
				else
				{
					ChangeLobbyText(1, "{R}", invite);
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{B}", Hash("BACK"),
					"{Y}", Hash("LICENCE"), "{D}", Hash("MUTE"), 0);
			}
			else
			{
				if (invite == Hash("INVITE_FRIENDS"))
				{
					HideLobbyText();
				}
				else
				{
					ChangeLobbyText(1, "{R}", invite);
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 4, false, "{A}",
					Hash("CHARACTER"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), "{D}", Hash("MUTE"), 0);
			}
		}
	}
	if (m_toCharacterSelect)
	{
		return;
	}
	UpdateLobbyTextAreas();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	if (m_state != kSceneState_Update)
	{
		return;
	}
	const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice);
	if (buttons & cFrontEndManager::Button_Start)
	{
		// {G}: start the game
		if (SeApp::ms_pSingleton->FindCommandLineArg("netmanualstart") != 0)
		{
			Network_StartGameCountDown(0);
		}
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_Online && !Network_HasCountdownStarted() && Network_GetNumPlayingPeers() > 1 &&
				Network_AmIHost() && Network_IsLobbyReady())
			{
				Network_StartGameCountDown(0);
			}
			return;
		}
		if (PartyManager::CountMemberNum() < 2)
		{
			PlaySound(kSound_Error, OutputRouting_Main);
			return;
		}
		PlaySound(kSound_Select, OutputRouting_Main);
		NextState();
		return;
	}
	if (buttons & cFrontEndManager::Button_Y)
	{
		// {Y}: the highlighted player's licence
		if (cPartyPlayChooseNetType::m_bIsLocal)
		{
			if (PartyManager::CountMemberNum() <= m_uiSelectedPos)
			{
				return;
			}
			PlaySound(kSound_Select, OutputRouting_Main);
			cLicence::SetLicenceType(false, GetSortedPlayerId(m_uiSelectedPos));
			cLicence* const licence = new (kMemAlloc) cLicence();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			return;
		}
		if (!Network_IsJoinedGame() || static_cast<unsigned int>(Network_LobbyGetNumPlayers()) <= m_uiSelectedPos)
		{
			return;
		}
		PlaySound(kSound_Select, OutputRouting_Main);
		if (Network_LobbyIsLocal(GetSortedPlayerId(m_uiSelectedPos)))
		{
			cLicence::SetLicenceType(false, GetSortedPlayerId(m_uiSelectedPos));
			cLicence* const licence = new (kMemAlloc) cLicence();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
		}
		else
		{
			cLicence::SetLicenceType(true, GetSortedPlayerId(m_uiSelectedPos));
			cLicence* const licence = new (kMemAlloc) cLicence();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
		}
		return;
	}
	if (buttons & cFrontEndManager::Button_Up)
	{
		HandleSelectingPlayers(2);
		return;
	}
	if (buttons & cFrontEndManager::Button_Down)
	{
		HandleSelectingPlayers(4);
		return;
	}
	if (buttons & cFrontEndManager::Button_Cancel)
	{
		PlaySound(kSound_Back, OutputRouting_Main);
		const char* const popup = !cPartyPlayChooseNetType::m_bIsLocal &&
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode == eFrontEndMode_Online ? "kMATCHMAKINGPOPUPQUIT" : "kPARTYPOPUPQUIT";
		PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash(popup), cLobby_NotOnlineCallback, this, -1, 0, 0, -1, 0);
		m_updateStep = cFrontEndScene::kStep_PopUp;
		return;
	}
	if (buttons & cFrontEndManager::Button_LeftThumb)
	{
		// {D}: mute the highlighted online player
		if (Network_IsJoinedGame())
		{
			Network_LobbyToggleMute(GetSortedPlayerId(m_uiSelectedPos));
			OverridePlayers();
		}
		return;
	}
	if (buttons & cFrontEndManager::Button_RightShoulder)
	{
		// {R}: invite
		if (!cPartyPlayChooseNetType::m_bIsLocal && Network_IsJoinedGame())
		{
			Network_ShowInviteUI(cFrontEndManager::m_MasterPlayerDevice);
		}
		return;
	}
	if (buttons & cFrontEndManager::Button_Accept)
	{
		// {A}: the character select (not while the game runs without this player)
		if (!cPartyPlayChooseNetType::m_bIsLocal && ((!Network_AmIInGame() && Network_IsGameStarted()) || !Network_IsJoinedGame()))
		{
			return;
		}
		m_toCharacterSelect = 1;
		m_bBeenToCharSelect = true;
		m_bFromLobby = true;
	}
	else
	{
		if ((buttons & cFrontEndManager::Button_LeftShoulder) == 0)
		{
			return;
		}
		// {L}: the game options (the host of a party play)
		if (!cPartyPlayChooseNetType::m_bIsLocal)
		{
			if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_mode != eFrontEndMode_PartyPlay || !Network_IsJoinedGame() || !Network_AmIHost())
			{
				return;
			}
			m_toModeSelect = 1;
			Network_StopCountdown();
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_waitingShown = 0;
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_votingWaitShown = 0;
		}
		else
		{
			m_toModeSelect = 1;
		}
	}
	PlaySound(kSound_Select, OutputRouting_Main);
	NextState();
}

// the low byte is the bar (0..9, or 0x10 + the bar for its mute button); the quit popup's
// options come as PopupHelper::kArea_Options + the option
void cLobby::TouchMenu_AreaPressed(unsigned int id)
{
	unsigned int index = id & kTouchArea_IndexMask;
	const unsigned int area = id & kTouchArea_KindMask;
	int mute = 0;
	if ((index & kTouchArea_MuteMask) != 0)
	{
		mute = 1;
		index &= kTouchArea_RowMask;
	}
	if (area == 0)
	{
		if (m_updateStep != kStep_Input)
		{
			return;
		}
		if (mute == 0)
		{
			if (index <= 10)
			{
				if (index > m_uiSelectedPos)
				{
					m_uiSelectedPos = index - 1;
					HandleSelectingPlayers(4);
					return;
				}
				m_uiSelectedPos = index + 1;
				HandleSelectingPlayers(2);
			}
		}
		else
		{
			if (index <RaceHandler::kMaxRacers && Network_IsJoinedGame())
			{
				Network_LobbyToggleMute(GetSortedPlayerId(index));
				OverridePlayers();
			}
		}
	}
	else if (m_updateStep == kStep_PopupShown && area == PopupHelper::kArea_Options && m_popupSelection != index)
	{
		PopupHelper::StepHighlighter(index, m_popupSelection);
		m_popupSelection = index;
	}
}
