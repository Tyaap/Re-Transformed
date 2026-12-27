#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "cGameDatabaseHelpers.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/Race/Source/RacingGame/c3dManager.h"
#include "cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cHeaderHelper.h"
#include "cLicence.h"
#include "cLobby.h"
#include "cLobbyVote.h"
#include "cMainMenuScene.h"
#include "cMouseMenuHelper.h"
#include "cNetwork.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "Libraries/Race/Source/GenHashTable_AnnouncerHashes.h"
#include "Libraries/Race/Source/CurrentKeyFrameState.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlCore/Common/MemAllocNew.h"
#include "SlInput/Common/SlInputDevices.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <new>
#include <stdio.h>
#include <vector>

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: its parts triggered on, waiting for them.
	enum
	{
		kPreStep_Open = 0,
		kPreStep_Opening = 1
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input.
	enum
	{
		kStep_Input = 0
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: its parts triggered off, waiting for them.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};

	const char* gLocators[3] = { "se_locator_vote_01_position_01", "se_locator_vote_01_position_02", "se_locator_vote_01_position_03" };                            // 0x00BA5648  "se_locator_vote_01_position_01", ...

	const unsigned int kOptions = 3;
	const unsigned int kMaxPlayers = 5;
}

unsigned int cLobbyVote::m_uiSelectedPos[5];  // 0x00C52C98  each pad's highlighted option

// the quit popup's answer: stay, or leave for the main menu
void cLobbyVote_NotOnlineCallback(void* data, int answer)
{
	cLobbyVote* const vote = static_cast<cLobbyVote*>(data);
	if (vote == 0 || vote->m_updateStep != cFrontEndScene::kStep_PopUp)
	{
		return;
	}
	if (answer == 0)
	{
		vote->m_updateStep = kStep_Input;
		return;
	}
	vote->NextState();
	vote->m_quit = 1;
}

// a touch on one of the three options votes for it (the master player)
void cLobbyVote::TouchMenu_AreaPressed(unsigned int option)
{
	const unsigned int pad = cFrontEndManager::m_MasterPlayerDevice;
	if (option >= kOptions || option == static_cast<unsigned int>(m_votes[pad]))
	{
		return;
	}
	if (Network_IsJoinedGame())
	{
		Network_SetLocalVoteOption(pad, option);
		m_votes[pad] = static_cast<int>(option);
		m_uiSelectedPos[pad] = option;
	}
	PlaySound(kSound_Select, OutputRouting_Main);
}

void cLobbyVote::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOff(m_quit);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->ResetAreaStates();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
		ToolSceneManager()->HideObject(Hash("TRACK_VOTE\\VOTE_INDICATOR_GROUP"), true);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("TRACK_VOTE\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->StartTransition();
		m_postUpdateStep = kPostStep_Closing;
	}
	if (m_postUpdateStep == kPostStep_Closing && cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("TRACK_VOTE\\MAINGROUP")))
		{
			NextState();
		}
	}
}

void cLobbyVote::ClearData()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->Kill();
	ToolSceneManager()->KillScene(Hash("TRACK_VOTE"));
}

// the event of one of the options (not in the original: the test; the host's number may be past the list: 0)
static const PPEventInfo* GetVoteEvent(const std::vector<PPEventInfo*>& events, unsigned int option)
{
	const unsigned int index = Network_GetGameVoteOption(option);
	return index < events.size() ? events[index] : 0;
}

// the vote camera over the island, with the three options' islands
void cLobbyVote::Setup3dScene()
{
	if (!Network_IsJoinedGame())
	{
		return;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->SetActiveCamera("se_entity_island_vote_cam_1", "se_animator_island_vote_cam_1", "se_camera_island_vote_cam_1");
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->ResetAssets();
	for (unsigned int option = 0; option < kOptions; ++option)
	{
		const PPEventInfo* const event = GetVoteEvent(m_events, option);
		if (event == 0)
		{
			continue;
		}
		const unsigned int asset = cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->GetAssetByLocation(event->m_track);
		if (asset != c3dManager::kNoAsset)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->AttachAsset(gLocators[option], asset);
		}
	}
}

// the vote counts, and each option's icons in the colours of the local players voting for it
void cLobbyVote::UpdateVotes()
{
	char object[50];
	for (unsigned int option = 0; option < kOptions; ++option)
	{
		sprintf_s(object, sizeof(object), "TRACK_VOTE\\VOTE_NUMBER_%d", option + 1);
		sprintf_s(m_countTexts[option]->m_pBuffer, 5, "%d", Network_GetVote(option));
		ToolSceneManager()->ChangeTextObjectString(Hash(object), m_countTexts[option]);
		unsigned int icons = 0;
		for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
		{
			if (static_cast<unsigned int>(m_votes[PartyManager::GetPadIndexByCount(member)]) != option)
			{
				continue;
			}
			++icons;
			sprintf_s(object, sizeof(object), "TRACK_VOTE\\OPTION_%d_ICON_%d", option + 1, icons);
			ToolSceneManager()->PlayObjectAnimByHash(Hash(object), Hash("ON"), Hash("ON"), PLAYBACK_LINEAR, true);
			ToolSceneManager()->ShowObject(Hash(object), true);
			CurrentKeyFrameState* const state = ToolSceneManager()->GetObjectState(Hash(object));
			ToolSceneManager()->SetOverrideType(Hash(object), OverrideType_Colour);
			switch (PartyManager::GetPadIndexByCount(member))
			{
			case 0:
				state->m_red = 0x00;
				state->m_green = 0xE3;
				state->m_blue = 0xFF;
				break;
			case 1:
				state->m_red = 0xFF;
				state->m_green = 0x00;
				state->m_blue = 0xE3;
				break;
			case 2:
				state->m_red = 0xFF;
				state->m_green = 0xE3;
				state->m_blue = 0x00;
				break;
			case 3:
				state->m_red = 0x00;
				state->m_green = 0xFF;
				state->m_blue = 0x00;
				break;
			case 4:
				state->m_red = 0x00;
				state->m_green = 0x11;
				state->m_blue = 0x88;
				break;
			}
		}
		while (icons < kMaxPlayers)
		{
			++icons;
			sprintf_s(object, sizeof(object), "TRACK_VOTE\\OPTION_%d_ICON_%d", option + 1, icons);
			ToolSceneManager()->HideObject(Hash(object), true);
		}
	}
}

// back to the lobby for the race (or to the main menu after a failure or a quit)
void cLobbyVote::Finish()
{
	if (!m_quit && !m_networkFailed)
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLobby", new ::cLobby(), 3);
	}
	else
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pNetwork->Reset(false);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cMainMenuScene", new ::cMainMenuScene(), 3);
	}
	unsigned int device = cFrontEndManager::m_MasterPlayerDevice;
	if (device > 3)
	{
		device = 3;
	}
	if (g_InputDevicesByPad[device] != 0)
	{
		static_cast<SlGamepadMenu_Platform*>(g_InputDevicesByPad[device])->m_subPadActive[1] = 1;
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->EnableIslandCamera(false);
}

// the three options: track name, game mode name and icon
void cLobbyVote::OverrideInfo()
{
	char object[50];
	if (!Network_IsJoinedGame())
	{
		return;
	}
	unsigned int modes[5];
	unsigned int playlists[5];
	unsigned int icons[5];
	modes[0] = Hash("SingleRace");
	modes[1] = Hash("BattleRace");
	modes[2] = Hash("BoostRace");
	modes[3] = Hash("CaptureTheChao");
	modes[4] = Hash("BattleArena");
	playlists[0] = Hash("PLAYLIST_1");
	playlists[1] = Hash("PLAYLIST_17");
	playlists[2] = Hash("PLAYLIST_19");
	playlists[3] = Hash("PLAYLIST_7");
	playlists[4] = Hash("PLAYLIST_18");
	icons[0] = Hash("GameMode_Race.tga");
	icons[1] = Hash("GameMode_BattleRace.tga");
	icons[2] = Hash("GameMode_BoostRace.tga");
	icons[3] = Hash("GameMode_CaptureTheChao.tga");
	icons[4] = Hash("GameMode_BattleArena.tga");
	for (unsigned int option = 0; option < kOptions; ++option)
	{
		const PPEventInfo* const event = GetVoteEvent(m_events, option);
		if (event == 0)
		{
			continue;
		}
		unsigned int mode = 0;
		for (unsigned int i = 0; i < 5; ++i)
		{
			if (event->m_eventType == modes[i])
			{
				mode = i;
				break;
			}
		}
		sprintf_s(object, sizeof(object), "TRACK_VOTE\\%d_TRACK_TITLE", option + 1);
		const TrackInfo* const track = GameDatabase::GetTrack(event->m_track);
		ToolSceneManager()->ChangeTextObjectString(Hash(object), Hash(track->m_pSumoToolRefString), Hash("BUTTON_BAR"));
		sprintf_s(object, sizeof(object), "TRACK_VOTE\\%d_EVENT_TITLE", option + 1);
		ToolSceneManager()->ChangeTextObjectString(Hash(object), playlists[mode]);
		sprintf_s(object, sizeof(object), "TRACK_VOTE\\%d_ICON", option + 1);
		ToolSceneManager()->SetNewTexture(Hash(object), icons[mode]);
	}
	UpdateVotes();
}

cLobbyVote::~cLobbyVote()
{
	for (unsigned int option = 0; option < kOptions; ++option)
	{
		delete m_countTexts[option];
	}
}

// shows each local player's highlighter on the option it highlights; the players on the same
// option share a split highlighter (the parts in their colours). 'animate' moves them into place.
void cLobbyVote::SortOutHighlighters(bool animate)
{
	char object[100];
	char colour[100];
	char key[50];
	unsigned char red[kMaxPlayers] = { 0x00, 0xFF, 0xFF, 0x00, 0x00 };
	unsigned char green[kMaxPlayers] = { 0xE3, 0x00, 0xE3, 0xFF, 0x11 };
	unsigned char blue[kMaxPlayers] = { 0xFF, 0xE3, 0x00, 0x00, 0x88 };
	const unsigned int members = PartyManager::CountMemberNum();
	for (unsigned int i = 1; i < 6; ++i)
	{
		sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P1_%d_POS", i);
		ToolSceneManager()->HideObject(Hash(object), true);
	}
	for (unsigned int i = 1; i < 3; ++i)
	{
		sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P2_%d_POS", i);
		ToolSceneManager()->HideObject(Hash(object), true);
	}
	for (unsigned int i = 3; i < 6; ++i)
	{
		sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P%d_POS", i);
		ToolSceneManager()->HideObject(Hash(object), true);
	}

	// for every pad, the pads of the other players highlighting the same option
	std::vector<unsigned int> sharing[kMaxPlayers];
	for (unsigned int a = 0; a < members; ++a)
	{
		for (unsigned int b = 0; b < members; ++b)
		{
			if (b == a)
			{
				continue;
			}
			if (m_uiSelectedPos[PartyManager::GetPadIndexByCount(a)] == m_uiSelectedPos[PartyManager::GetPadIndexByCount(b)])
			{
				const unsigned int other = PartyManager::GetPadIndexByCount(b);
				sharing[PartyManager::GetPadIndexByCount(a)].push_back(other);
			}
		}
	}

	bool shown3 = false;
	bool shown2First = false;
	bool shown2Second = false;
	bool shown4 = false;
	bool shown5 = false;
	unsigned int firstPairOption = 0;
	for (unsigned int member = 0; member < members; ++member)
	{
		const unsigned int pad = PartyManager::GetPadIndexByCount(member);
		const std::vector<unsigned int>& others = sharing[pad];
		CurrentKeyFrameState* state;
		char* const position = m_positionNames[pad];
		char* const highlighter = m_highlighterNames[pad];
		if (others.size() == 0)
		{
			sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P1_%d_POS", pad + 1);
			sprintf_s(position, sizeof(m_positionNames[0]), "%s", object);
			sprintf_s(highlighter, sizeof(m_positionNames[0]), "TRACK_VOTE\\HILITE_P1_%d", pad + 1);
			ToolSceneManager()->ShowObject(Hash(object), true);
			sprintf_s(colour, sizeof(colour), "TRACK_VOTE\\HILITE_1P_%d", pad + 1);
			ToolSceneManager()->SetOverrideType(Hash(colour), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash(colour));
			state->m_red = red[pad];
			state->m_green = green[pad];
			state->m_blue = blue[pad];
			if (animate)
			{
				sprintf_s(key, sizeof(key), "POS_%d", m_uiSelectedPos[pad] + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(position), Hash(key), Hash(key), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(highlighter), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			}
		}
		if (others.size() == 1)
		{
			if (!shown2First)
			{
				sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P2_1_POS");
				sprintf_s(position, sizeof(m_positionNames[0]), "%s", object);
				sprintf_s(highlighter, sizeof(m_positionNames[0]), "TRACK_VOTE\\\\HILITE_P2_1");
				ToolSceneManager()->ShowObject(Hash(object), true);
				ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_LEFT_2P_1"), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_LEFT_2P_1"));
				state->m_red = red[pad];
				state->m_green = green[pad];
				state->m_blue = blue[pad];
				ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_RIGHT_2P_1"), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_RIGHT_2P_1"));
				state->m_red = red[others[0]];
				state->m_green = green[others[0]];
				state->m_blue = blue[others[0]];
				if (animate)
				{
					sprintf_s(key, sizeof(key), "POS_%d", m_uiSelectedPos[pad] + 1);
					ToolSceneManager()->PlayObjectAnimByHash(Hash(position), Hash(key), Hash(key), PLAYBACK_LINEAR, false);
					ToolSceneManager()->PlayObjectAnimByHash(Hash(highlighter), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				}
				firstPairOption = m_uiSelectedPos[pad];
				shown2First = true;
			}
			else if (!shown2Second && m_uiSelectedPos[pad] != firstPairOption)
			{
				sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P2_2_POS");
				sprintf_s(position, sizeof(m_positionNames[0]), "%s", object);
				sprintf_s(highlighter, sizeof(m_positionNames[0]), "TRACK_VOTE\\\\HILITE_P2_2");
				ToolSceneManager()->ShowObject(Hash(object), true);
				ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_LEFT_2P_2"), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_LEFT_2P_2"));
				state->m_red = red[pad];
				state->m_green = green[pad];
				state->m_blue = blue[pad];
				ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_RIGHT_2P_2"), OverrideType_Colour);
				state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_RIGHT_2P_2"));
				state->m_red = red[others[0]];
				state->m_green = green[others[0]];
				state->m_blue = blue[others[0]];
				if (animate)
				{
					sprintf_s(key, sizeof(key), "POS_%d", m_uiSelectedPos[pad] + 1);
					ToolSceneManager()->PlayObjectAnimByHash(Hash(position), Hash(key), Hash(key), PLAYBACK_LINEAR, false);
					ToolSceneManager()->PlayObjectAnimByHash(Hash(highlighter), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
				}
				shown2Second = true;
			}
		}
		if (others.size() == 2 && !shown3)
		{
			sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P3_POS");
			sprintf_s(position, sizeof(m_positionNames[0]), "%s", object);
			sprintf_s(highlighter, sizeof(m_positionNames[0]), "TRACK_VOTE\\HILITE_P3");
			ToolSceneManager()->ShowObject(Hash(object), true);
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_LEFT_3P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_LEFT_3P"));
			state->m_red = red[pad];
			state->m_green = green[pad];
			state->m_blue = blue[pad];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_MID_3P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_MID_3P"));
			state->m_red = red[others[0]];
			state->m_green = green[others[0]];
			state->m_blue = blue[others[0]];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_RIGHT_3P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_RIGHT_3P"));
			state->m_red = red[others[1]];
			state->m_green = green[others[1]];
			state->m_blue = blue[others[1]];
			shown3 = true;
			if (animate)
			{
				sprintf_s(key, sizeof(key), "POS_%d", m_uiSelectedPos[pad] + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(position), Hash(key), Hash(key), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(highlighter), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			}
		}
		// (the four and five player cases look at the member's slot, not the pad's, as the
		// original does)
		if (sharing[member].size() == 3 && !shown4)
		{
			sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P4_POS");
			sprintf_s(position, sizeof(m_positionNames[0]), "%s", object);
			sprintf_s(highlighter, sizeof(m_positionNames[0]), "TRACK_VOTE\\HILITE_P4");
			ToolSceneManager()->ShowObject(Hash(object), true);
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_LEFT_TOP_4P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_LEFT_TOP_4P"));
			state->m_red = red[0];
			state->m_green = green[0];
			state->m_blue = blue[0];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_RIGHT_TOP_4P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_RIGHT_TOP_4P"));
			state->m_red = red[1];
			state->m_green = green[1];
			state->m_blue = blue[1];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_LEFT_BOTTOM_4P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_LEFT_BOTTOM_4P"));
			state->m_red = red[2];
			state->m_green = green[2];
			state->m_blue = blue[2];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_RIGHT_BOTTOM_4P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_RIGHT_BOTTOM_4P"));
			state->m_red = red[3];
			state->m_green = green[3];
			state->m_blue = blue[3];
			shown4 = true;
			if (animate)
			{
				sprintf_s(key, sizeof(key), "POS_%d", m_uiSelectedPos[pad] + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(position), Hash(key), Hash(key), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(highlighter), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			}
		}
		if (sharing[member].size() == 4 && !shown5)
		{
			sprintf_s(object, sizeof(object), "TRACK_VOTE\\HILITE_P5_POS");
			sprintf_s(position, sizeof(m_positionNames[0]), "%s", object);
			sprintf_s(highlighter, sizeof(m_positionNames[0]), "TRACK_VOTE\\HILITE_P5");
			ToolSceneManager()->ShowObject(Hash(object), true);
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_LEFT_TOP_5P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_LEFT_TOP_5P"));
			state->m_red = red[0];
			state->m_green = green[0];
			state->m_blue = blue[0];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_RIGHT_TOP_5P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_RIGHT_TOP_5P"));
			state->m_red = red[1];
			state->m_green = green[1];
			state->m_blue = blue[1];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_LEFT_BOTTOM_5P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_LEFT_BOTTOM_5P"));
			state->m_red = red[2];
			state->m_green = green[2];
			state->m_blue = blue[2];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_RIGHT_BOTTOM_5P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_RIGHT_BOTTOM_5P"));
			state->m_red = red[3];
			state->m_green = green[3];
			state->m_blue = blue[3];
			ToolSceneManager()->SetOverrideType(Hash("TRACK_VOTE\\HILITE_CENTRE_5P"), OverrideType_Colour);
			state = ToolSceneManager()->GetObjectState(Hash("TRACK_VOTE\\HILITE_CENTRE_5P"));
			state->m_red = red[4];
			state->m_green = green[4];
			state->m_blue = blue[4];
			shown5 = true;
			if (animate)
			{
				sprintf_s(key, sizeof(key), "POS_%d", m_uiSelectedPos[pad] + 1);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(position), Hash(key), Hash(key), PLAYBACK_LINEAR, true);
				ToolSceneManager()->PlayObjectAnimByHash(Hash(highlighter), Hash("SELECT_RIGHT_END"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			}
		}
	}
}

// moves a pad's highlight one option left or right, wrapping round; direction 0 just shows it
void cLobbyVote::Navigate(unsigned int direction, unsigned int pad)
{
	char key[50];
	char option[100];
	char flare[50];
	if (direction != 0)
	{
		unsigned int highlighted = m_uiSelectedPos[pad];
		switch (direction)
		{
		case cFrontEndManager::Button_Left:
			highlighted = highlighted == 0 ? 2 : highlighted - 1;
			break;
		case cFrontEndManager::Button_Right:
			highlighted = highlighted == 2 ? 0 : highlighted + 1;
			break;
		}
		m_uiSelectedPos[pad] = highlighted;
	}
	SortOutHighlighters(true);
	sprintf_s(key, sizeof(key), "POS_%d", m_uiSelectedPos[pad] + 1);
	ToolSceneManager()->PlayObjectAnimByHash(Hash(m_positionNames[pad]), Hash(key), Hash(key), PLAYBACK_LINEAR, false);
	if (direction == 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash(m_highlighterNames[pad]), Hash("SELECT_LEFT_END"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
	}
	else
	{
		switch (direction)
		{
		case cFrontEndManager::Button_Left:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(m_highlighterNames[pad]), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
			break;
		case cFrontEndManager::Button_Right:
			ToolSceneManager()->PlayObjectAnimByHash(Hash(m_highlighterNames[pad]), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
			break;
		}
		PlaySound(kSound_Navigate, OutputRouting_Main);
	}
	for (unsigned int i = 0; i < kOptions; ++i)
	{
		sprintf_s(option, 50, "TRACK_VOTE\\OPTION%d", i + 1);
		sprintf_s(flare, sizeof(flare), "TRACK_VOTE\\FLARE_%d", i + 1);
		if (i != m_uiSelectedPos[pad])
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(option), Hash("NO_HILITE"), Hash("NO_HILITE"), PLAYBACK_LINEAR, true);
		}
		else if (direction == 0)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(option), Hash("SELECT_LEFT_END"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
		}
		else if (direction == cFrontEndManager::Button_Left)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(option), Hash("SELECT_RIGHT_START"), Hash("SELECT_RIGHT_END"), PLAYBACK_LINEAR, true);
		}
		else if (direction == cFrontEndManager::Button_Right)
		{
			ToolSceneManager()->PlayObjectAnimByHash(Hash(option), Hash("SELECT_LEFT_START"), Hash("SELECT_LEFT_END"), PLAYBACK_LINEAR, true);
		}
	}
	SortOutHighlighters(false);
}

cLobbyVote::cLobbyVote()
{
	m_networkFailed = 0;
	m_quit = 0;
	for (unsigned int option = 0; option < kOptions; ++option)
	{
		m_countTexts[option] = new CSizedStringGen(5);
	}
	for (unsigned int pad = 0; pad < kMaxPlayers; ++pad)
	{
		m_votes[pad] = -1;
		cLobbyVote::m_uiSelectedPos[pad] = 0;
	}
	if (Network_IsJoinedGame())
	{
		m_events = FeGameDatabaseHelpers::GetAllMatchMakingEvents(Network_GetMatchmakingGameIndex());
	}
	m_voting = 0;
}

void cLobbyVote::PreUpdate()
{
	if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		RaceNetworkManager::ms_pSE_RTTI_SINGLETON->ForceCheckError_Lobby();
	}
	if (m_preUpdateStep == kPreStep_Open)
	{
		if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_inTransition)
		{
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->FinishTransition();
		}
		// when a pad of kind 2 is present, only those keep the flag
		bool kindTwo = false;
		for (unsigned int pad = 0; pad < 4; ++pad)
		{
			SlInputDevice* const device = g_InputDevicesByPad[pad];
			if (device != 0 && device->GetType() == SlInputDeviceType_Keyboard)
			{
				kindTwo = true;
				static_cast<SlGamepadMenu_Platform*>(device)->m_subPadActive[1] = 1;
			}
		}
		if (kindTwo)
		{
			for (unsigned int pad = 0; pad < 4; ++pad)
			{
				SlInputDevice* const device = g_InputDevicesByPad[pad];
				if (device != 0 && device->GetType() != SlInputDeviceType_Keyboard)
				{
					static_cast<SlGamepadMenu_Platform*>(device)->m_subPadActive[1] = 0;
				}
			}
		}
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_p3dManager->DisableIslandCamera(true);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->SetDetails(Hash("MENUSCENE"), Hash("LOBBY_VOTING"), Hash("SUBHEADER_LOBBYVOTE"), 1, 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->TriggerOn();
		ToolSceneManager()->CreateScene(Hash("TRACK_VOTE"), true, 0);
		ToolSceneManager()->PlayObjectAnimByHash(Hash("TRACK_VOTE\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
		for (unsigned int pad = 0; pad < kOptions; ++pad)
		{
			Navigate(0, pad);
		}
		OverrideInfo();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TRACK_VOTE\\SPEC_1"), 0, ::cTouchMenuArea::AreaType_Touch,
			TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TRACK_VOTE\\SPEC_2"), 1, ::cTouchMenuArea::AreaType_Touch,
			TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(Hash("TRACK_VOTE\\SPEC_3"), 2, ::cTouchMenuArea::AreaType_Touch,
			TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("MENUSCENE"), 0, true, 3, false, "{A}", Hash("SELECT"), "{B}", Hash("BACK"), "{Y}", Hash("LICENCE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
		Setup3dScene();
		m_preUpdateStep = kPreStep_Opening;
	}
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pHeader->HasHeaderHelperAnimFinished() &&
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->HasTransitionFinished())
	{
		if (ToolSceneManager()->IsObjectAnimFinished(Hash("TRACK_VOTE\\MAINGROUP")))
		{
			SortOutHighlighters(true);
			Announcer::PlayAnnouncerShout(HASH_TrackVote, 0, 0, 2000);
			cFrontEndManager::ms_pSE_RTTI_SINGLETON->KillTransitionScene();
			NextState();
		}
	}
}

void cLobbyVote::Update()
{
	const int flow = cFrontEndManager::ms_pSE_RTTI_SINGLETON->HandleNetworkFlow(m_voting != 0 ? cFrontEndManager::kNetMode_Voting : cFrontEndManager::kNetMode_Vote, true);
	if (m_voting == 0 && flow != cFrontEndManager::kNetFlow_Lost)
	{
		// the host starts the vote once everyone is in
		if (Network_IsLobbyReady())
		{
			if (Network_AmIHost())
			{
				Network_StartVoteCountDown(10);
			}
			if (Network_IsVoting())
			{
				m_voting = 1;
			}
		}
	}
	else if (flow != cFrontEndManager::kNetFlow_Continue)
	{
		// the vote is over (or the network failed): the winning event is played
		if (!m_networkFailed && flow == cFrontEndManager::kNetFlow_Lost)
		{
			m_networkFailed = 1;
		}
		const unsigned int option = Network_GetGameVoteOption(Network_GetWinningVote());
		if (Network_AmIHost())
		{
			Network_SetPlaylistIndex(option);
		}
		unsigned int list = 0;
		const unsigned int type = Network_GetGameType();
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
		const std::vector<PPEventInfo*> events = FeGameDatabaseHelpers::GetAllMatchMakingEvents(list);
		const PPEventInfo* const event = option < events.size() ? events[option] : 0;  // not in the original: the test
		const TrackInfo* const track = event != 0 ? GameDatabase::GetTrack(event->m_track) : 0;
		if (track != 0)
		{
			const unsigned int shout = !event->m_mirrored ? track->m_announcerNameHash : track->m_announcerNameMirrorHash;
			Announcer::PlayAnnouncerShout(shout, 0, 0, 2000);
		}
		if (m_updateStep == cFrontEndScene::kStep_PopUp)
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->PostCloseRequest(Hash("kMATCHMAKINGPOPUPQUIT"));
		}
		NextState();
		return;
	}
	if (m_updateStep == kStep_Input)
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
		for (unsigned int member = 0; member <PartyManager::CountMemberNum(); ++member)
		{
			const unsigned int pad = PartyManager::GetPadIndexByCount(member);
			const unsigned int buttons = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(pad);
			if (buttons & cFrontEndManager::Button_Accept)
			{
				if (static_cast<int>(m_uiSelectedPos[pad]) != m_votes[pad])
				{
					if (Network_IsJoinedGame())
					{
						Network_SetLocalVoteOption(pad, m_uiSelectedPos[pad]);
						m_votes[pad] = static_cast<int>(m_uiSelectedPos[pad]);
					}
					PlaySound(kSound_Select, OutputRouting_Main);
				}
			}
			else if (buttons & cFrontEndManager::Button_Right)
			{
				Navigate(cFrontEndManager::Button_Right, pad);
			}
			else if (buttons & cFrontEndManager::Button_Left)
			{
				Navigate(cFrontEndManager::Button_Left, pad);
			}
			else if (buttons & cFrontEndManager::Button_Cancel)
			{
				if (pad == cFrontEndManager::m_MasterPlayerDevice)
				{
					PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kMATCHMAKINGPOPUPQUIT"), cLobbyVote_NotOnlineCallback, this, -1, 0, 0, -1, 0);
					m_updateStep = cFrontEndScene::kStep_PopUp;
				}
			}
			else if ((buttons & cFrontEndManager::Button_Y) && pad == cFrontEndManager::m_MasterPlayerDevice)
			{
				PlaySound(kSound_Select, OutputRouting_Main);
				cLicence::SetLicenceType(false, 0);
				cLicence* const licence = new (kMemAlloc) cLicence();
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cLicence", licence, 55);
			}
		}
	}
	UpdateVotes();
}
