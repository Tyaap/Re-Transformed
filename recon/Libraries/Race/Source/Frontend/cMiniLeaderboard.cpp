// The small two-row leaderboard panel (scene MINI_LEADERBOARD) shown over a front-end screen: the
// player's neighbours on the chosen board (m_uLeaderboardMode 3 = times, 5 = matchmaking score; 4 shows
// nothing). Selecting it (button 0x2000) pauses the calling screen and opens the friends / leaderboard
// menu. The rows are cached per board in 0x74-byte records (names, ranks (0 = none read, -1 = none),
// scores).
// The scene: pre-update step, update step and post-update step; text generators for gamertags, positions,
// scores and times; a cTouchMenuHelper with its area list, and a cMouseMenuHelper set while a sign-in
// started from the panel is running.
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/PartyManager.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.h"
#include "Libraries/SumoPlatform/Common/SumoUser.h"
#include "Libraries/SumoPlatform/Common/SumoUserManager.h"
#include "cButtonBar.h"
#include "cFriendsMenu.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "cFrontEndScene.h"
#include "cMiniLeaderboard.h"
#include "cMouseMenuHelper.h"
#include "cTouchAreaList.h"
#include "cTouchMenuHelper.h"
#include "MiniLeaderboardCache.h"
#include "Libraries/SumoPlatform/Common/SumoPlatform.inl"
#include <new>
#include <string.h>

#include "cLicence.h"
#include <stdio.h>
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/LeaderboardFEHelpers.h"

namespace
{
	// Guessed: the names. The scene's steps in m_preUpdateStep: waiting for the master user's friend list, the shown board's first frame, the scene created and its touch areas set up, done.
	enum
	{
		kPreStep_WaitFriends = 0,
		kPreStep_Show = 1,
		kPreStep_Create = 10,
		kPreStep_Created = 11
	};

	// Guessed: the names. The scene's steps in m_updateStep: taking input.
	enum
	{
		kStep_Input = 0
	};

	// Guessed: the names. The scene's steps in m_postUpdateStep: waiting for the leaderboard read (the board triggered off), waiting for the board.
	enum
	{
		kPostStep_Close = 0,
		kPostStep_Closing = 1
	};
}
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

bool cMiniLeaderboard::m_bHasTriggeredOff;                                  // 0x00C5714D
bool cMiniLeaderboard::m_bHide;                                             // 0x00C5714B
bool cMiniLeaderboard::m_bOn;                                               // 0x00C5714C
bool cMiniLeaderboard::m_bStartRefresh;                                     // 0x00C5714E
unsigned int cMiniLeaderboard::m_uLeaderboardID;                            // 0x00C57158

char cMiniLeaderboard::m_szCallingscreen[50];                               // 0x00C57118
bool cMiniLeaderboard::m_bTriggeredOn = true;                        // 0x00BB3A20
bool cMiniLeaderboard::m_bShow;                                             // 0x00C5714A
bool cMiniLeaderboard::m_bReading;                                          // 0x00C5714F
bool cMiniLeaderboard::m_bTriggeredLeaderboard;                             // 0x00C57150
unsigned int cMiniLeaderboard::m_uLeaderboardMode;                          // 0x00C57154
int cMiniLeaderboard::m_iFilter = 2;                                    // 0x00BB3A24
MiniLeaderboardCache cMiniLeaderboard::m_Cache[10];                 // 0x00C56C90

void cMiniLeaderboard::SetCallingScreen(const char* screen)
{
	sprintf_s(m_szCallingscreen, 0x32, "%s", screen);
}

// opens the full leaderboard over the calling screen
void cMiniLeaderboard::Proceed()
{
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->PauseScene(m_szCallingscreen);
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideScene(Hash("MINI_LEADERBOARD"));
	m_bTriggeredLeaderboard = true;
	::cFriendsMenu* const friends = new ::cFriendsMenu();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->AddScene("cFriendsMenu", friends, 0x33);
	::cFriendsMenu::SetLeaderboard(m_uLeaderboardMode, m_uLeaderboardID);
}

void cMiniLeaderboard::TriggerOff()
{
	m_bTriggeredOn = false;
}

void cMiniLeaderboard::PostUpdate()
{
	if (m_postUpdateStep == kPostStep_Close)
	{
		const unsigned int from = Hash(m_bOn ? "ON" : "OFF");
		m_bOn = false;
		SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
		const unsigned int off = Hash("OFF");
		scenes->PlayObjectAnimByHash(Hash("MINI_LEADERBOARD\\MAINGROUP"), from, off, PLAYBACK_LINEAR, true);
		m_touchHelper.Stop(false);
		m_areas.ResetAreaStates();
		m_mouseHelper.Stop();
		const int read = Leaderboards_UpdateRead(m_uLeaderboardMode, m_uLeaderboardID, m_iFilter);
		if (read == 1 || read == -1)
		{
			m_bReading = false;
			m_postUpdateStep = kPostStep_Closing;
		}
	}
	if (m_postUpdateStep == kPostStep_Closing)
	{
		if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash("MINI_LEADERBOARD\\MAINGROUP")))
		{
			NextState();
		}
	}
}

void cMiniLeaderboard::ClearData()
{
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("MINI_LEADERBOARD"));
}

void cMiniLeaderboard::Finish()
{
	m_bHasTriggeredOff = true;
}

// caches the player's record and the one after it (or the last two when the player is not on
// the board); no rows are marked -1
void cMiniLeaderboard::UpdateLeaderboardCacheOnline()
{
	const int count = Leaderboards_GetNumRecords(m_iFilter);
	int first = Leaderboards_GetMyRecordNumber(m_iFilter);
	bool none = false;
	if (first == 0)
	{
		none = count < 2;
	}
	else if (first < 1)
	{
		if (count < 1)
		{
			none = true;
		}
		else
		{
			first = count - 2;
			if (first < 1)
			{
				first = 0;
			}
		}
	}
	else
	{
		first = first - 1;
		if (first < 1)
		{
			first = 0;
		}
	}
	if (none || first < 0)
	{
		cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[0] = -1;
		cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[1] = -1;
		return;
	}
	if (count > 0)
	{
		strcpy_s(cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_names[0], 0x32, Leaderboards_GetName(cMiniLeaderboard::m_iFilter, first));
		cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[0] = Leaderboards_GetRank(cMiniLeaderboard::m_iFilter, first);
		cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_scores[0] = cMiniLeaderboard::m_uLeaderboardMode == LeaderboardMode_Matchmaking
			? static_cast<unsigned int>(Leaderboards_GetScoreMatchmaking(cMiniLeaderboard::m_iFilter, first))
			: static_cast<unsigned int>(Leaderboards_GetScoreGrandPrix(cMiniLeaderboard::m_iFilter, first));
	}
	if (count > 1)
	{
		strcpy_s(cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_names[1], 0x32, Leaderboards_GetName(cMiniLeaderboard::m_iFilter, first + 1));
		cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[1] = Leaderboards_GetRank(cMiniLeaderboard::m_iFilter, first + 1);
		cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_scores[1] = cMiniLeaderboard::m_uLeaderboardMode == LeaderboardMode_Matchmaking
			? static_cast<unsigned int>(Leaderboards_GetScoreMatchmaking(cMiniLeaderboard::m_iFilter, first + 1))
			: static_cast<unsigned int>(Leaderboards_GetScoreGrandPrix(cMiniLeaderboard::m_iFilter, first + 1));
	}
}
int cMiniLeaderboard::GetCachedScore(int row)
{
	const int rank = cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[row];
	if (rank != 0 && rank != -1)
	{
		return cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_scores[row];
	}
	return 0;
}

// fills in the two rows (gamertag, position and the time or score)
void cMiniLeaderboard::OverrideInfo()
{
	if (m_uLeaderboardMode == LeaderboardMode_TimeAttack)
	{
		return;
	}
	static const char* const s_option[2] = { "MINI_LEADERBOARD\\OPTION_1", "MINI_LEADERBOARD\\OPTION_2" };
	static const char* const s_gamertag[2] = { "MINI_LEADERBOARD\\GAMERTAG_1", "MINI_LEADERBOARD\\GAMERTAG_2" };
	static const char* const s_position[2] = { "MINI_LEADERBOARD\\POS_TEXT_1", "MINI_LEADERBOARD\\POS_TEXT_2" };
	static const char* const s_score[2] = { "MINI_LEADERBOARD\\SCORE_TEXT_1", "MINI_LEADERBOARD\\SCORE_TEXT_2" };
	static const char* const s_time[2] = { "MINI_LEADERBOARD\\TIME_TEXT_1", "MINI_LEADERBOARD\\TIME_TEXT_2" };
	for (int row = 0; row < 2; ++row)
	{
		const int rank = cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[row];
		if (rank == 0 || rank == -1)
		{
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(s_option[row]), true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(s_gamertag[row]), true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(s_position[row]), true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(s_score[row]), true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(s_time[row]), true);
			continue;
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(Hash(s_option[row]), true);
		CSizedStringGen* const gamertag = m_gamertagTexts[row];
		sprintf_s(gamertag->m_pBuffer, 0x32, "%s", cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_names[row]);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(s_gamertag[row]), gamertag);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(Hash(s_gamertag[row]), true);
		CSizedStringGen* const position = m_positionTexts[row];
		sprintf_s(position->m_pBuffer, 0x32, "%d", cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[row]);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(s_position[row]), position);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(Hash(s_position[row]), true);
		if (m_uLeaderboardMode == LeaderboardMode_GrandPrix)
		{
			CSizedStringGen* const time = m_timeTexts[row];
			sprintf_s(time->m_pBuffer, 0x32, "%s", CreateStringFromTimeMS(static_cast<float>(GetCachedScore(row)) / 1000.0f, true, false));
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(s_time[row]), time);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(Hash(s_time[row]), true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(s_score[row]), true);
		}
		else if (m_uLeaderboardMode == LeaderboardMode_Matchmaking)
		{
			CSizedStringGen* const score = m_scoreTexts[row];
			sprintf_s(score->m_pBuffer, 0x32, "%d", GetCachedScore(row));
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash(s_score[row]), score);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(Hash(s_score[row]), true);
			static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash(s_time[row]), true);
		}
		else if (row == 1)
		{
			return;
		}
	}
}

int cMiniLeaderboard::SetLeaderboard(unsigned int mode, unsigned int board, bool refresh)
{
	if (!m_bStartRefresh && !m_bReading)
	{
		m_uLeaderboardMode = mode;
		m_uLeaderboardID = board;
		m_bStartRefresh = refresh;
		return m_Cache[board].m_ranks[0] == 0;
	}
	return 0;
}

void cMiniLeaderboard::PreUpdate()
{
	if (m_preUpdateStep == kPreStep_WaitFriends)
	{
		// wait while the master user is busy
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		if (platform != 0)
		{
			SumoUserManager* const users = &platform->m_userManager;
			if (users != 0)
			{
				SumoUser* const user = users->GetMasterUser();
				if (user != 0 && user->m_friendList.m_refreshing != 0)
				{
					return;
				}
			}
		}
		m_preUpdateStep = m_bShow ? kPreStep_Show : kPreStep_Create;
		return;
	}
	if (m_preUpdateStep == kPreStep_Show)
	{
		m_preUpdateStep = kPreStep_Create;
	}
	if (m_preUpdateStep == kPreStep_Create)
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("MINI_LEADERBOARD"), true, 0);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash("MINI_LEADERBOARD\\OPTION_1"), true);
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideObject(Hash("MINI_LEADERBOARD\\OPTION_2"), true);
		OverrideInfo();
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar
			->RemapTextObjButtons(Hash("MINI_LEADERBOARD\\TOP_DYN"), 0, 0, 0, false);
		if (m_bTriggeredOn)
		{
			const unsigned int to = Hash(m_bShow ? "ON" : "OFF");
			m_bOn = m_bShow;
			m_bShow = false;
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			const unsigned int off = Hash("OFF");
			scenes->PlayObjectAnimByHash(Hash("MINI_LEADERBOARD\\MAINGROUP"), off, to, PLAYBACK_LINEAR, true);
		}
		::cTouchAreaList* const areas = &m_areas;
		areas->Clear();
		areas->AddArea(Hash("MINI_LEADERBOARD\\PANEL_1"), ::cFrontEndManager::Button_RightShoulder, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("MINI_LEADERBOARD\\PANEL_2"), ::cFrontEndManager::Button_RightShoulder, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		areas->AddArea(Hash("MINI_LEADERBOARD\\POINTER_AREA"), ::cFrontEndManager::Button_RightShoulder, ::cTouchMenuArea::AreaType_Button, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
		m_mouseHelper.m_pListener = this;
		m_mouseHelper.m_pAreas = areas;
		m_mouseHelper.SetDefaultMouse();
		::cTouchMenuHelper* const touch = &m_touchHelper;
		touch->m_pListener = this;
		touch->SetDefaultPadAndTracker();
		touch->m_pAreas = areas;
		touch->m_pTracker = &m_touchTracker;
		touch->Start();
		m_preUpdateStep = kPreStep_Created;
	}
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsObjectAnimFinished(Hash("MINI_LEADERBOARD\\MAINGROUP")))
	{
		NextState();
	}
}

void cMiniLeaderboard::Update()
{
	if (m_updateStep == kStep_Input)
	{
		SumoPlatform* const platform = SumoPlatform::GetInstance();
		if (m_signingIn != 0 && platform->m_pPlatform->m_signingIn == 0)
		{
			SumoPlatform::GetInstance();
			m_signingIn = 0;
		}
		if (cLicence::m_bTriggeredLicence || cFriendsMenu::m_bTriggeredFriends)
		{
			return;
		}
		if (m_bShow && m_bTriggeredOn)
		{
			GetSceneManager()->PlayObjectAnimByHash(Hash("MINI_LEADERBOARD\\MAINGROUP"), Hash("OFF"), Hash("ON"), PLAYBACK_LINEAR, true);
			m_bShow = false;
			m_bOn = true;
		}
		if (m_bHide)
		{
			SceneManager* const scenes = static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager());
			scenes->PlayObjectAnimByHash(Hash("MINI_LEADERBOARD\\MAINGROUP"), Hash("ON"), Hash("OFF"), PLAYBACK_LINEAR, true);
			m_bHide = false;
			m_bOn = false;
		}
		if (m_bTriggeredOn)
		{
			if (m_bTriggeredLeaderboard)
			{
				// back from the full leaderboard
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOnOld();
				GetSceneManager()->ShowScene(Hash("MINI_LEADERBOARD"));
				m_bTriggeredLeaderboard = false;
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->UnPauseScene(m_szCallingscreen);
			}
			else
			{
				m_touchHelper.Update(false);
				m_mouseHelper.Update(0);
				if (m_bTriggeredLeaderboard)
				{
					return;
				}
			}
			if ((cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetControllerState(cFrontEndManager::m_MasterPlayerDevice) & ::cFrontEndManager::Button_RightShoulder) != 0 &&
				m_bOn)
			{
				if (!PartyManager::IsNetworkAvailableForMaster(false))
				{
					::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
					if (PartyManager::SignInFlow(PartyManager::kFlow_Party, false, 0) == PartyManager::kSignIn_Started)
					{
						m_signingIn = 1;
					}
				}
				else
				{
					SumoUser* const user = SumoPlatform::GetInstance()->m_userManager.GetMasterUser();
					if (user->IsAllowedToViewOthersProfiles() == 0)
					{
						PopUpManager::ms_pSE_RTTI_SINGLETON->PostOpenRequest(Hash("kDIALOG_NETWORK_PARENTAL_RESTRICTED"), 0, 0, -1, 0, 0, -1, 0);
					}
					else
					{
						Proceed();
					}
				}
			}
		}
		else
		{
			NextState();
		}
	}

	// the board read started by SetLeaderboard
	if (m_bStartRefresh)
	{
		if (cMiniLeaderboard::m_Cache[cMiniLeaderboard::m_uLeaderboardID].m_ranks[0] == 0)
		{
			const int started = Leaderboards_StartRead(m_uLeaderboardMode, m_uLeaderboardID, m_iFilter);
			m_bStartRefresh = false;
			m_bReading = started != -1;
			return;
		}
		OverrideInfo();
		m_bReading = false;
		m_bStartRefresh = false;
		return;
	}
	if (m_bReading)
	{
		const int read = Leaderboards_UpdateRead(m_uLeaderboardMode, m_uLeaderboardID, m_iFilter);
		if (read == 1)
		{
			UpdateLeaderboardCacheOnline();
			OverrideInfo();
			m_bReading = false;
			return;
		}
		if (read == -1)
		{
			m_bReading = false;
		}
	}
}

// the touch helper, the area list, the mouse helper and the single-touch
// tracker; the leaderboard statics reset; two rows of four texts
cMiniLeaderboard::cMiniLeaderboard()
{
	m_signingIn = 0;
	cMiniLeaderboard::m_bTriggeredOn = true;
	cMiniLeaderboard::m_bShow = false;
	cMiniLeaderboard::m_bHide = false;
	cMiniLeaderboard::m_bHasTriggeredOff = false;
	cMiniLeaderboard::m_bTriggeredLeaderboard = false;
	cMiniLeaderboard::m_uLeaderboardID = 0;
	cMiniLeaderboard::m_iFilter = 2;
	memset(cMiniLeaderboard::m_Cache, 0, 0x488);
	for (unsigned int row = 0; row < 2; ++row)
	{
		m_gamertagTexts[row] = new CSizedStringGen(0x32);
		m_positionTexts[row] = new CSizedStringGen(0x32);
		m_scoreTexts[row] = new CSizedStringGen(0x32);
		m_timeTexts[row] = new CSizedStringGen(0x32);
	}
}

cMiniLeaderboard::~cMiniLeaderboard()
{
	for (unsigned int row = 0; row < 2; ++row)
	{
		delete m_timeTexts[row];
		delete m_scoreTexts[row];
		delete m_positionTexts[row];
		delete m_gamertagTexts[row];
	}
	// then the members: the mouse helper and the area records need nothing; the touch helper's
	// destructor (0x007461A0)
}
