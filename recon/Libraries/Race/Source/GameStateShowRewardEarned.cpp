#include "WTEventInfo.h"
#include "CSizedStringGen.h"
#include "Libraries/Race/Source/GameStateShowRewardEarned.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "ResourceManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"

#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuickRand32.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/Frontend/UnlockHashes.h"
#include <stdio.h>
#include <string.h>
#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "GenHashTableAnimationHashes.h"
#include "Animator.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"

#include "Driver.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "ToolSceneManager.h"
#include "Libraries/Race/Source/Frontend/cFrontEndScene.h"
#include "SeCore/Common/SeClockManager.h"
#include "World.h"
#include <stdlib.h>
#include "AnimSequenceManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Race/Source/GameManager.h"
#include "HUDManager.h"
#include "PartyManager.h"
#include "Libraries/Race/Source/RacingGame/ScoringMoveService.h"
#include "ServiceList.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"

#include "Libraries/Race/Source/Frontend/cButtonBar.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"

#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cProgressUnlockHelpers.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/RacingGame/ScoringMove.h"

#include "Libraries/Race/Source/RacingGame/stFrontEndExposedGlobals.inl"
#include "CSizedStringGen.inl"

#include "Libraries/Race/Source/Frontend/WTBaseNodeInfo.h"

#include "GameDatabase.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/RacingGame/UIDataFunctions.h"
#include "Libraries/Race/Source/SceneHelper.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Water/Common/Water13Simulation.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_ShowReward_PictureTime;                                              // 0x00C4F420

namespace
{
	// Guessed: the names (the scene objects each shows). The reward screen state, in m_iState: the world tour
	// event result, the XP rewards, each earned item shown, held and taken off, the network game end, and
	// Leave (also the state before OnEnter); FadeWait and StartSequence (a fade, then the sequence OnEnter) have
	// no writer outside that pair.
	enum
	{
		kState_Load = 0,
		kState_FadeWait = 1,
		kState_StartSequence = 2,
		kState_FadeIn = 3,
		kState_EventResult = 4,
		kState_EventResultIn = 5,
		kState_Medal = 6,
		kState_Stars = 7,
		kState_StarsDone = 8,
		kState_EventResultHold = 9,
		kState_EventResultOff = 10,
		kState_Rewards = 0xB,
		kState_RewardsIn = 0xC,
		kState_RewardsCount = 0xD,
		kState_RewardsHold = 0xE,
		kState_RewardsOff = 0xF,
		kState_Mod = 0x10,
		kState_ModHold = 0x11,
		kState_ModOff = 0x12,
		kState_Licence = 0x13,
		kState_LicenceHold = 0x14,
		kState_LicenceOff = 0x15,
		kState_Stickers = 0x16,
		kState_StickersShow = 0x17,
		kState_StickersHold = 0x18,
		kState_StickersOff = 0x19,
		kState_Tracks = 0x1B,
		kState_TracksHold = 0x1C,
		kState_TracksOff = 0x1D,
		kState_GameMode = 0x1E,
		kState_GameModeHold = 0x1F,
		kState_GameModeOff = 0x20,
		kState_ButtonBarOff = 0x21,
		kState_GameEnd = 0x22,
		kState_WaitForPlayers = 0x23,
		kState_AllEnded = 0x24,
		kState_Done = 0x26,
		kState_Leave = 0x27
	};

	// the gamer tag colour of each racer slot
	const unsigned char kRacerColours[5][4] = {
		{ 0xFF, 0x00, 0xE3, 0xFF },{ 0xFF, 0xFF, 0x00, 0xE3 },{ 0xFF, 0xFF, 0xE3, 0x00 },{ 0xFF, 0x00, 0xFF, 0x00 },{ 0xFF, 0x00, 0x11, 0x88 } };
}

// a racer's place in the reward standings: the racer and the event's score for it
struct RewardStanding
{
	unsigned int m_racer;
	unsigned int m_score;
};

CSceneHelper g_ShowReward_PostRaceStrings;                          // 0x00C4F468
// the rewards scene helper: an array of one; the end-of-race checks also read rewards[1], one
// past it (data that belongs to the objects after it), which this reproduces
CSceneHelper g_ShowReward_Rewards[1];                                    // 0x00C4F4C8
// qsort comparisons of two standings, by score then racer (higher first, lower first)
int CompareUInt64Descending(const void* first, const void* second)
{
	const RewardStanding* const a = static_cast<const RewardStanding*>(first);
	const RewardStanding* const b = static_cast<const RewardStanding*>(second);
	if (a->m_score < b->m_score)
	{
		return 1;
	}
	if (a->m_score > b->m_score)
	{
		return -1;
	}
	if (a->m_racer > b->m_racer)
	{
		return 1;
	}
	return a->m_racer < b->m_racer ? -1 : 0;
}

int CompareUInt64Ascending(const void* first, const void* second)
{
	const RewardStanding* const a = static_cast<const RewardStanding*>(first);
	const RewardStanding* const b = static_cast<const RewardStanding*>(second);
	if (a->m_score > b->m_score)
	{
		return 1;
	}
	if (a->m_score < b->m_score)
	{
		return -1;
	}
	if (a->m_racer > b->m_racer)
	{
		return 1;
	}
	return a->m_racer < b->m_racer ? -1 : 0;
}

// a touch released anywhere skips the screen, with the front end's skip sound
void GameState_ShowRewardEarned::TouchMenu_AreaReleased(unsigned int)
{
	m_bTouchSkip = 1;
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
}

int GetLocalPlayerAfterIndex(int index)
{
	for (;;)
	{
		++index;
		if (index >= RaceHandler::m_iNumActiveRacers)
		{
			return -1;
		}
		if (RaceHandler::m_ppCar == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		const Racer* const racer = RaceHandler::m_ppCar[index];
		if (racer == 0)
		{
			continue;
		}
		const int type = racer->m_control;
		if (type != EControlType_AI && type != EControlType_RemoteAI && type != EControlType_Remote)
		{
			return index;
		}
	}
}

void GameState_ShowRewardEarned::OnEnter()
{
	for (int i = 0; i < 17; ++i)
	{
		m_apTexts[i] = new CSizedStringGen(0x40);
	}
	m_firstPage = 1;
	m_pageCount = 4;
	CaptureFocus(m_uFocus);
	OnLoadResources();
	m_iState = kState_Leave;
	if (!g_ShowReward_PostRaceStrings.CreateScene("POST_RACE_STRINGS", true, 0))
	{
		return;
	}
	m_iPlayerCount = 0;
	for (int racer = GetLocalPlayerAfterIndex(-1); racer != -1; racer = GetLocalPlayerAfterIndex(racer))
	{
		m_aiRacers[m_iPlayerCount++] = racer;
	}
	if (m_aiRacers[0] == -1)
	{
		return;
	}
	m_iModPlayer = 0;
	if (!Network_IsNetworkGame())
	{
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->SetText(Hash("POST_RACE_STRINGS"), 0, false, 1, false, "{A}", Hash("CONTINUE"), 0);
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOn(false, true, true, true, 0, 0);
	}
	m_bSoundPlayed = 0;
	m_selection = 0;
	m_bSkipping = 0;
	m_bTouchSkip = 0;
	if (ToolSceneManager()->IsSceneCreated(Hash("GRADS")))
	{
		ToolSceneManager()->KillScene(Hash("GRADS"));
		const unsigned int off = Hash("OFF");
		const unsigned int on = Hash("ON");
		ToolSceneManager()->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), on, off, PLAYBACK_LINEAR, true);
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, 0, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pListener = static_cast<IMouseMenu*>(this);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = static_cast<ITouchMenu*>(this);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
	m_iState = kState_Load;
}

void GameState_ShowRewardEarned::OnLoadResources()
{
	g_pResourceManager->LoadResource(SlStringT<char>("ui\\frontend\\ProgressionRewards\\ProgressionRewards"), ::eResourceType_SumoTool, false);
	char path[0x80];
	sprintf_s(path, 0x80, "ui\\frontend\\GP_Next_Race\\GP_Next_Race_%s", RaceHandler::m_pTrack->m_pInfo->m_pTrackDirectory);
	g_pResourceManager->LoadResource(SlStringT<char>(path), ::eResourceType_SumoTool, false);
	g_pResourceManager->LoadResource(SlStringT<char>("ui\\frontend\\Stickers\\Stickers"), ::eResourceType_SumoTool, false);
}

void GameState_ShowRewardEarned::PlayerGrowXP::SetXPString()
{
	m_bFinishing = 0;
	if (m_tItems.m_uCount == 0)
	{
		return;
	}
	const stXPGrow item = m_tItems.m_aItems[m_tItems.m_uHead];
	char name[0x40];
	sprintf_s(name, 0x40, "EVENT_GOAL_P%d", m_iPlayer + 1);
	if (item.m_uArgument != 0)
	{
		m_pScene->ChangeObjectString(name, item.m_uGoalString, item.m_uArgument);
	}
	else
	{
		m_pScene->ChangeObjectString(name, item.m_uGoalString);
	}
	sprintf_s(name, 0x40, "EVENT_TARGET_P%d", m_iPlayer + 1);
	char target[0x20];
	sprintf_s(target, 0x20, "%d", item.m_uTarget);
	CSizedStringGen* const text = m_pTexts[kText_Target];
	if (strlen(item.m_szPrefix) != 0)
	{
		sprintf_s(text->m_pBuffer, 0x20, "%s%s", item.m_szPrefix, target);
	}
	else
	{
		strcpy_s(text->m_pBuffer, 0x20, target);
	}
	m_pScene->ChangeObjectString(name, m_pTexts[kText_Target]);
	sprintf_s(name, 0x40, "REWARD_STRING_P%d", m_iPlayer + 1);
	m_pScene->PlayObjectAnim(name, "STRING_ON_START", "STRING_ON_END", PLAYBACK_LINEAR, true);
	m_uAnimHash = HashSceneObjectName(m_pScene->m_name.AsChar(), name);
}

void GameState_ShowRewardEarned::PlayerGrowXP::UpdateElements()
{
	char name[0x40];
	Racer* const racer = RaceHandler::m_ppCar != 0 && m_iRacer >= 0 && m_iRacer < RaceHandler::m_iNumCarsInRace ? RaceHandler::m_ppCar[m_iRacer] : 0;
	if (racer != 0)
	{
		const RacerInfo* const character = racer->m_pRacerInfo;
		if (character != 0)
		{
			sprintf(name, "CHAR_PIC_P%d", m_iPlayer + 1);
			if (character->m_hash == Hash("mii"))
			{
				EmSumoToolManager* const manager = EmSumoToolManager::ms_pSE_RTTI_SINGLETON;   // read before the hash (0x0081FCBB)
				const unsigned int object = HashSceneObjectName(m_pScene->m_name.AsChar(), name);
				CObjectEntry* const entry = manager->GetSceneManager()->GetSumoObject(object);
				if (entry != 0 && entry->IsAnimFinished())
				{
					CurrentKeyFrameState* const state = entry->GetKeyFrameState();
					if (state != 0)
					{
						state->m_x = g_ShowReward_PictureTime + 0.01171875f;
					}
					entry->SetOverrideType(OverrideType_Position);
				}
			}
		}
	}
	sprintf(name, "CURRENT_LEVEL_P%d", m_iPlayer + 1);
	if (m_uLevel < 5)
	{
		sprintf_s(m_pTexts[kText_CurrentLevel]->m_pBuffer, 0x20, "%d", m_uLevel + 1);
	}
	else
	{
		sprintf_s(m_pTexts[kText_CurrentLevel]->m_pBuffer, 0x20, "");
		m_pTexts[kText_CurrentLevel]->m_pBuffer[0] = '\xEF';
		m_pTexts[kText_CurrentLevel]->m_pBuffer[1] = '\x80';
		m_pTexts[kText_CurrentLevel]->m_pBuffer[2] = '\x80';
		m_pTexts[kText_CurrentLevel]->m_pBuffer[3] = 0;
	}
	m_pScene->ChangeObjectString(name, m_pTexts[kText_CurrentLevel]);
	sprintf(name, "NEXT_LEVEL_P%d", m_iPlayer + 1);
	if ((m_uLevel + 1) < 5)
	{
		sprintf_s(m_pTexts[kText_NextLevel]->m_pBuffer, 0x20, "%d", (m_uLevel + 1) + 1);
	}
	else
	{
		sprintf_s(m_pTexts[kText_NextLevel]->m_pBuffer, 0x20, "");
		m_pTexts[kText_NextLevel]->m_pBuffer[0] = '\xEF';
		m_pTexts[kText_NextLevel]->m_pBuffer[1] = '\x80';
		m_pTexts[kText_NextLevel]->m_pBuffer[2] = '\x80';
		m_pTexts[kText_NextLevel]->m_pBuffer[3] = 0;
	}
	m_pScene->ChangeObjectString(name, m_pTexts[kText_NextLevel]);
	const unsigned int shown = static_cast<unsigned int>(m_uLevel < 5 || m_bLevellingUp != 0 ? m_fXP : m_fXPNeeded);
	sprintf_s(m_pTexts[kText_Score]->m_pBuffer, 0x20, "%d / %d", shown, static_cast<unsigned int>(m_fXPNeeded));
	sprintf(name, "CURRENT_SCORE_P%d", m_iPlayer + 1);
	m_pScene->ChangeObjectString(name, m_pTexts[kText_Score]);
	if (m_bLevellingUp == 0)
	{
		if (m_bFinishing == 0)
		{
			sprintf(name, "LEVEL_UP_GROUP_P%d", m_iPlayer + 1);
			m_pScene->SetObjectKeyframe(name, "XP_BAR_START", "XP_BAR_END", m_uLevel < 5 ? m_fXP / m_fXPNeeded : 1.0f, true);
			return;
		}
		RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_Text_Inside_Boxes_Move"), 0, 0);
		sprintf(name, "LEVEL_UP_GROUP_P%d", m_iPlayer + 1);
		m_pScene->SetObjectKeyframe(name, "XP_BAR_START", "XP_BAR_END", m_fXP / m_fXPNeeded, true);
		sprintf(name, "REWARD_STRING_P%d", m_iPlayer + 1);
		m_pScene->PlayObjectAnim(name, "STRING_OFF_START", "STRING_OFF_END", PLAYBACK_LINEAR, true);
		m_uAnimHash = HashSceneObjectName(m_pScene->m_name.AsChar(), name);
		return;
	}
	sprintf(name, "LEVEL_UP_GROUP_P%d", m_iPlayer + 1);
	m_pScene->SetObjectKeyframe(name, "XP_BAR_START", "XP_BAR_END", m_fXP / m_fXPNeeded, true);
	sprintf(name, "REWARDS_P%d", m_iPlayer + 1);
	m_pScene->PlayObjectAnim(name, "LEVEL_UP_START", "LEVEL_UP_END", PLAYBACK_LINEAR, true);
	m_uAnimHash = HashSceneObjectName(m_pScene->m_name.AsChar(), name);
	::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_XPLevelAward, OutputRouting_Main);
	Announcer::PlayAnnouncerShout(HASH_LevelUp, 1, 100, 2000);
	Announcer::PlayAnnouncerShout(Hash("PostRace_ModUnlocked"), 1, 0x5DC, 2000);
	StopPointsSound();
	if (GetGameMode() == eGameMode_TimeAttack || GetGameMode() == eGameMode_WorldTour)
	{
		SlQuickRand32 random;
		random.Seed(static_cast<unsigned int>((static_cast<float>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_seconds) + SeClockManager::ms_pSE_RTTI_SINGLETON->m_clock.m_fraction) * 1000.0f));
		for (unsigned int i = 0; i < RaceHandler::GetNumHumanRacers(); ++i)
		{
			const Racer* const other = RaceHandler::m_ppCar == 0 || static_cast<int>(i) < 0 || static_cast<int>(i) >= RaceHandler::m_iNumCarsInRace ? 0 : RaceHandler::m_ppCar[i];
			if (GetGameMode() == eGameMode_TimeAttack)
			{
				continue;
			}
			if (RaceHandler::m_pGameType->Succeeded(-1) != 0 && i == static_cast<unsigned int>(RaceHandler::GetBestHumanRacer()))
			{
				continue;
			}
			const unsigned int draw = random.genrand_u32();
			const unsigned int reactions[4] = { HASH_Anim_Happy_01, HASH_Anim_Happy_02, HASH_Anim_Happy_03, HASH_Anim_Happy_04 };
			const unsigned int reaction = reactions[draw & 3];
			if (other == 0)
			{
				continue;
			}
			const int control = other->m_control;
			Driver* const driver = other->m_pDriver;
			if (control == EControlType_AI || control == EControlType_RemoteAI ||
				control == EControlType_Remote || driver == 0)
			{
				continue;
			}
			Animator* const animator = driver->GetMyAnimator();
			if (animator != 0)
			{
				animator->PlayAnimation(reaction, 1.0f, false);
			}
		}
	}
	m_tLevelUpEffect.Restart();
	m_tLevelUpEffect.Start(0.0f);
}

GameState_ShowRewardEarned::PlayerGrowXP::PlayerGrowXP()
	: m_tItems(stXPGrow()),
	m_iRacer(0), m_iPlayer(0), m_fXP(0.0f), m_fXPNeeded(0.0f), m_uLevel(0), m_pScene(0), m_bLevellingUp(0),
	m_bFinishing(0), m_bFinished(0), m_bSkipped(0), m_uAnimHash(0)
{
	for (int i = 0; i < kNumTexts; ++i)
	{
		m_pTexts[i] = 0;
	}
}

GameState_ShowRewardEarned::PlayerGrowXP::~PlayerGrowXP()
{
	DeleteStringGen();
}

// an award to count up (or just show, for its duration) on the bar
void GameState_ShowRewardEarned::PlayerGrowXP::RegisterItem(unsigned int goalString, unsigned int argument, unsigned int target, const char* prefix,
	float duration, int counts)
{
	if (target == 0)
	{
		return;
	}
	stXPGrow item;
	item.m_fDuration = duration;
	item.m_uGoalString = goalString;
	item.m_uTarget = target;
	item.m_uArgument = argument;
	item.m_bCounts = counts;
	strcpy_s(item.m_szPrefix, sizeof(item.m_szPrefix), prefix);
	m_tItems.Push(item);
}

void GameState_ShowRewardEarned::PlayerGrowXP::PlayPointsSound()
{
	if (m_uPointsSound == 0)
	{
		m_uPointsSound = RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_XP_Progress_Bar"), 0, 0);
	}
}

// straight to the result: the bar full (or at the earned XP), the queue down to its last item
void GameState_ShowRewardEarned::PlayerGrowXP::SkipToEnd()
{
	if (m_bLevellingUp != 0 || m_bSkipped != 0)
	{
		return;
	}
	const unsigned int level = m_uLevel;
	m_bSkipped = 1;
	if (level != GetPlayerCurrentLevel(m_iRacer))
	{
		const double next = GetXPForLevel(m_uLevel + 1);
		const double current = GetXPForLevel(m_uLevel);
		m_bLevellingUp = 1;
		m_fXP = static_cast<float>(next - current);
	}
	else
	{
		m_fXP = static_cast<float>(GetPlayerCurrentXP(m_iRacer) - GetXPForLevel(m_uLevel));
	}
	while (m_tItems.m_uCount > 1)
	{
		m_tItems.Pop();
	}
	m_bFinishing = 1;
	SetXPString();
	UpdateElements();
	if (m_uPointsSound != 0)
	{
		RaceHandler::m_pWorld->m_pAudioManager->Fade2DSound(m_uPointsSound, 100);
		m_uPointsSound = 0;
	}
}

// the panel's names, colour, picture and the reward of the next level
void GameState_ShowRewardEarned::PlayerGrowXP::InitElements()
{
	char name[0x40];
	sprintf(name, "REWARDS_P%d", m_iPlayer + 1);
	m_pScene->ShowObject(name, true);
	sprintf(name, "GAMERTAG_NAME_P%d", m_iPlayer + 1);
	m_pScene->ChangeObjectStringToCharacterName(name, m_iRacer, m_pTexts[kText_Name], 0x20);
	switch (m_iRacer)
	{
	case 0:
		m_pScene->SetObjectColour(Hash(name), kRacerColours[0]);
		break;
	case 1:
		m_pScene->SetObjectColour(Hash(name), kRacerColours[1]);
		break;
	case 2:
		m_pScene->SetObjectColour(Hash(name), kRacerColours[2]);
		break;
	case 3:
		m_pScene->SetObjectColour(Hash(name), kRacerColours[3]);
		break;
	case 4:
		m_pScene->SetObjectColour(Hash(name), kRacerColours[4]);
		break;
	}
	Racer* const racer = RaceHandler::GetCar(m_iRacer);
	const RacerInfo* const character = racer != 0 ? racer->m_pRacerInfo : 0;
	if (character != 0)
	{
		sprintf(name, "CHAR_PIC_P%d", m_iPlayer + 1);
		unsigned int icon = character->m_charSelectIconHash;
		if (character->m_hash == Hash("mii"))
		{
			icon = racer->GetBigIconHash();
			EmSumoToolManager* const manager = EmSumoToolManager::ms_pSE_RTTI_SINGLETON;
			const unsigned int object = HashSceneObjectName(m_pScene->m_name.AsChar(), name);
			CObjectEntry* const entry = manager->GetSceneManager()->GetSumoObject(object);
			if (entry != 0)
			{
				CurrentKeyFrameState* const state = entry->GetKeyFrameState();
				if (state != 0)
				{
					state->m_scaleX = 0.7f;
					state->m_scaleY = 1.0f;
					g_ShowReward_PictureTime = state->m_x;
					state->m_x = g_ShowReward_PictureTime + 0.01171875f;
				}
				entry->SetOverrideType(OverrideType_Scale);
				entry->SetOverrideType(OverrideType_Position);
			}
		}
		m_pScene->SetNewTexture(name, icon);
		sprintf(name, "MOD_NAME_P%d", m_iPlayer + 1);
		m_pScene->ChangeObjectString(name, GetModNameForLevel(m_uLevel + 1, character->m_hash));
		sprintf(name, "MOD_ICON_P%d", m_iPlayer + 1);
		m_pScene->SetNewTexture(name, GetModHashForLevel(m_uLevel + 1, character->m_hash));
	}
	UpdateElements();
}

// a level gained: the next level's panel, the bar from empty (or full, once skipped)
void GameState_ShowRewardEarned::PlayerGrowXP::LevelUp()
{
	++m_uLevel;
	m_bLevellingUp = 0;
	InitElements();
	if (m_uLevel < 5)
	{
		m_fXP = m_bSkipped == 0 ? 0.0f : static_cast<float>(GetPlayerCurrentXP(m_iRacer) - GetXPForLevel(m_uLevel));
		m_fXPNeeded = static_cast<float>(GetXPNeededForFullLevel(m_uLevel + 1));
	}
	else
	{
		m_fXP = static_cast<float>(GetXPNeededForFullLevel(5));
		m_fXPNeeded = static_cast<float>(GetXPNeededForFullLevel(5));
	}
	m_tLevelUpEffect.Stop();
}

void GameState_ShowRewardEarned::PlayerGrowXP::Init(unsigned int player, unsigned int racer, CSceneHelper* scene)
{
	CreateStringGen();
	m_iRacer = racer;
	m_iPlayer = player;
	m_pScene = scene;
	m_uLevel = GetLevelForXP(GetPlayerCurrentXP(racer) - GetPlayerEarnedXP(m_iRacer));
	if (m_uLevel == 5)
	{
		m_fXP = static_cast<float>(GetXPNeededForFullLevel(5));
		m_fXPNeeded = static_cast<float>(GetXPNeededForFullLevel(5));
	}
	else
	{
		m_fXP = static_cast<float>(GetPlayerCurrentXP(m_iRacer) - GetPlayerEarnedXP(m_iRacer) - GetXPForLevel(m_uLevel));
		m_fXPNeeded = static_cast<float>(GetXPNeededForFullLevel(m_uLevel + 1));
	}
	SetXPString();
	InitElements();
	UpdateElements();
	m_uPointsSound = 0;
	Racer* const car = RaceHandler::GetCar(m_iRacer);
	if (car == 0)
	{
		return;
	}
	SeInstanceNode* entity = car->GetEntity(::eVehicleType_Current);
	const char* const model = car->m_pRacerInfo->m_pCharacterMayaFile;
	if ((strcmp("reala", model) == 0 || strcmp("nights", model) == 0) && car->m_isAlternateVersion != 0)
	{
		entity = car->m_pDriver->GetAltDriverModel();
	}
	m_tLevelUpEffect.OnInstance(entity, "SeDefinitionParticleSystem_LevelUp_01", 0, 1);
	m_tLevelUpEffect.Stop();
}

void GameState_ShowRewardEarned::PlayerGrowXP::StopPointsSound()
{
	if (m_uPointsSound != 0)
	{
		RaceHandler::m_pWorld->m_pAudioManager->Fade2DSound(m_uPointsSound, 100);
		m_uPointsSound = 0;
	}
}

// the panel's five texts (name, current level, next level, score, target)
void GameState_ShowRewardEarned::PlayerGrowXP::DeleteStringGen()
{
	for (int i = 0; i < kNumTexts; ++i)
	{
		if (m_pTexts[i] != 0)
		{
			delete m_pTexts[i];
			m_pTexts[i] = 0;
		}
	}
	m_tLevelUpEffect.Stop();
	StopPointsSound();
}

void GameState_ShowRewardEarned::PlayerGrowXP::CreateStringGen()
{
	DeleteStringGen();
	for (int i = 0; i < kNumTexts; ++i)
	{
		m_pTexts[i] = new CSizedStringGen(0x20);
	}
}

// The bar's progress: an award that counts runs the XP up (half its target a second, at least
// a point a frame) until the level fills (levelling up) or the award is counted (finishing,
// which pops it); one that does not count just shows for its duration. The last award stays.
void GameState_ShowRewardEarned::PlayerGrowXP::UpdateValues(float elapsed)
{
	if (m_bLevellingUp != 0)
	{
		StopPointsSound();
		LevelUp();
		const stXPGrow& item = m_tItems.Front();
		if (item.m_uTarget <= item.m_fCounted + 1e-05f && m_tItems.m_uCount > 1)
		{
			m_tItems.Pop();
		}
		SetXPString();
		return;
	}
	if (m_bFinishing != 0)
	{
		StopPointsSound();
		m_tItems.Pop();
		SetXPString();
		return;
	}
	if (m_bFinished != 0)
	{
		return;
	}
	if (m_tItems.m_uCount != 0)
	{
		m_tItems.Front().m_fTimer += elapsed;
	}
	if (m_tItems.m_uCount > 1)
	{
		stXPGrow& item = m_tItems.Front();
		if (item.m_bCounts == 0)
		{
			if (item.m_fDuration < item.m_fTimer)
			{
				m_bFinishing = 1;
			}
		}
		else
		{
			PlayPointsSound();
			if (m_uLevel < 5)
			{
				const float target = static_cast<float>(item.m_uTarget);
				float rate = elapsed * 0.5f;
				float step = target * rate;
				float remaining = (target - item.m_fCounted) + 1e-05f;
				step = SlMinFloat(&remaining, &step);
				step = SlMax(step, rate);
				if (step + m_fXP >= m_fXPNeeded - 1e-05f)
				{
					item.m_fCounted = (m_fXPNeeded - m_fXP) + 1e-05f + item.m_fCounted;
					m_bLevellingUp = 1;
					m_fXP = m_fXPNeeded + 1e-05f;
				}
				else
				{
					item.m_fCounted += step;
					m_fXP = step + m_fXP;
				}
			}
			if (m_bLevellingUp == 0 && (item.m_uTarget + 1e-06f <= item.m_fCounted || m_uLevel >= 5) && m_tItems.m_uCount > 1)
			{
				m_bFinishing = 1;
				StopPointsSound();
			}
		}
	}
	if (m_bFinishing == 0 && m_bLevellingUp == 0 &&
		(m_tItems.m_uCount == 0 || (m_tItems.Front().m_fDuration <= m_tItems.Front().m_fTimer && m_tItems.m_uCount == 1)))
	{
		m_bFinished = 1;
	}
}

// once the awaited animation has finished
void GameState_ShowRewardEarned::PlayerGrowXP::Update(float elapsed)
{
	if (m_pScene->ObjectAnimFinished(m_uAnimHash))
	{
		UpdateValues(elapsed);
		UpdateElements();
	}
}

void GameState_ShowRewardEarned::OnExit()
{
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	g_ShowReward_Rewards[0].Release();
	g_ShowReward_PostRaceStrings.Release();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->Kill();
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\Stickers\\Stickers"));
	g_pResourceManager->UnloadResource(SlStringT<char>("ui\\frontend\\ProgressionRewards\\ProgressionRewards"));
	char path[0x80];
	sprintf_s(path, 0x80, "ui\\frontend\\GP_Next_Race\\GP_Next_Race_%s", RaceHandler::m_pTrack->m_pInfo->m_pTrackDirectory);
	g_pResourceManager->UnloadResource(SlStringT<char>(path));
	ReleaseFocus(m_uFocus);
	for (int i = 0; i < 17; ++i)
	{
		if (m_apTexts[i] != 0)
		{
			delete m_apTexts[i];
		}
	}
	for (int i = 0; i < m_iPlayerCount; ++i)
	{
		m_aPlayers[i].DeleteStringGen();
	}
}

void GameState_ShowRewardEarned::OnUpdate()
{
	static float fTransparency = 1.0f;                                    // 0x00B9AFF8
	static const char* positions[10] = {
		"FINISH_1ST", "FINISH_2ND", "FINISH_3RD", "FINISH_4TH",
		"FINISH_5TH", "FINISH_6TH", "FINISH_7TH", "FINISH_8TH",
		"FINISH_9TH", "FINISH_10TH"
	};  // 0x00B9AFFC
	static unsigned int arrViewports[4][4] = { { 2, 0, 0, 0 }, { 0, 2, 0, 0 }, { 0, 1, 2, 0 }, { 0, 1, 2, 3 } };  // 0x00B9AFB8
	if (GetGameMode() == eGameMode_TimeAttack || GetGameMode() == eGameMode_WorldTour)
	{
		g_AnimSequence.OnUpdate();
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Update(0);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Update();
	StateTimer& timer = m_tTimer;
	timer.m_fElapsed += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	if (GetSceneManager() == 0 && m_iState != kState_Leave)
	{
		return;
	}
	CSceneHelper& rewards = g_ShowReward_Rewards[0];
	switch (m_iState)
	{
	case kState_Load:
	{
		// the resources loaded: the rewards scene, then (world tour) a fade first
		char path[0x80];
		sprintf_s(path, 0x80, "ui\\frontend\\GP_Next_Race\\GP_Next_Race_%s", RaceHandler::m_pTrack->m_pInfo->m_pTrackDirectory);
		const bool loaded = g_pResourceManager->IsLoading(SlStringT<char>("ui\\frontend\\ProgressionRewards\\ProgressionRewards")) == 0 &&
			g_pResourceManager->IsLoading(SlStringT<char>(path)) == 0;
		if (!loaded)
		{
			break;
		}
		m_iState = kState_Leave;
		if (!rewards.CreateDisplayList("REWARDS", 0))
		{
			break;
		}
		rewards.HideObject("MAINGROUP", true);
		rewards.ShowObject("GRAD_GROUP", true);
		rewards.PlayObjectAnim("GRAD_GROUP", "OFF", "ON", PLAYBACK_LINEAR, true);
		if (GetGameMode() != eGameMode_WorldTour && GetGameMode() != eGameMode_TimeAttack)
		{
			m_iState = kState_EventResult;
			break;
		}
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, ::eFaderOptions_OverEverything);
		m_iState = kState_FadeIn;
		break;
	}
	case kState_FadeWait:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			m_iState = kState_StartSequence;
		}
		break;
	case kState_StartSequence:
		if (GetGameMode() == eGameMode_TimeAttack || GetGameMode() == eGameMode_WorldTour)
		{
			EmSumoToolNode::FadeScreen(0, 0, 0, 0, 1.0f, ::eFaderOptions_OverEverything);
			g_AnimSequence.OnEnter();
			m_iState = kState_FadeIn;
			break;
		}
		m_iState = kState_EventResult;
		break;
	case kState_FadeIn:
		if (EmSumoToolNode::IsFadeActive() == 0)
		{
			m_iState = kState_EventResult;
		}
		break;
	case kState_EventResult:
		if (!timer.HasExpired() && !InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) && m_bTouchSkip == 0)
		{
			break;
		}
		m_bTouchSkip = 0;
		if (GetGameMode() == eGameMode_WorldTour)
		{
			{
				const EventInfo* const event = RaceHandler::m_pCurrentEvent;
				const WTBaseNodeInfo info = GameDatabase::m_pWTChapterInfo[GetSelectedWTChapter()]->m_nodes[GetSelectedWTEvent()];
				CSceneHelper& rewards = g_ShowReward_Rewards[0];
				rewards.ShowObject("EVENT_PASSED_FAILED", true);
				rewards.ChangeObjectString("GAME_MODE_TITLE", event->m_sumoToolRefHash, Hash("GOAL_TEXT"));
				char text[0x40];
				if (info.m_pEvent->m_timeBased)
				{
					sprintf_s(m_apTexts[15]->m_pBuffer, 0x40, "%s", ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalString(g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0));
					rewards.ChangeObjectString("EVENT_TARGET", m_apTexts[15]);
				}
				else
				{
					const unsigned int value = ::cProgressUnlockHelpers::GetWorldTourPrimaryGoalValue(g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0);
					sprintf_s(text, 0x40, "%d", value);
					const char* const goal = GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), event->m_targetHash);
					if (goal != 0)
					{
						SlStringT<char> target(goal);
						target.Replace("{n}", text);
						const unsigned int versus[4] = { Hash("VERSUS_EASY"), Hash("VERSUS_MEDIUM"), Hash("VERSUS_HARD"), Hash("VERSUS_EXPERT") };
						const unsigned int tanks[4] = { Hash("PURSUIT_TANK_EASY"), Hash("PURSUIT_TANK_MEDIUM"), Hash("PURSUIT_TANK_HARD"),
													   Hash("PURSUIT_TANK_EXPERT") };
						target.Replace("{d}", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), versus[(g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0)]));
						target.Replace("{t}", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), tanks[(g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0)]));
						if (static_cast<int>(value) > 0 && value < 11)
						{
							sprintf_s(text, 0x40, "%s", GetSceneManager()->GetTextString(Hash("GOAL_TEXT"), Hash(positions[value - 1])));
							target.Replace("{p}", text);
							target.SetToUpper();
						}
						strcpy_s(m_apTexts[15]->m_pBuffer, 0x40, target.AsChar());
						rewards.ChangeObjectString("EVENT_TARGET", m_apTexts[15]);
					}
					else
					{
						strcpy_s(m_apTexts[0]->m_pBuffer, 0x40, text);
						rewards.ChangeObjectString("EVENT_TARGET", m_apTexts[15]);
					}
				}
				rewards.ChangeObjectString("EVENT_GOAL", event->m_objectiveHash, Hash("GOAL_TEXT"));
				GetWorldTourEventOutcomeString(text, -1);
				strcpy_s(m_apTexts[16]->m_pBuffer, 0x40, text);
				rewards.ChangeObjectString("EVENT_TARGET_RESULT", m_apTexts[16]);
				const char* jingle;
				if (IsWorldTourPassed() == 0)
				{
					rewards.HideObject("PASSED_GROUP", true);
					jingle = "Play_jing_Jingle_Fail";
				}
				else
				{
					rewards.HideObject("FAILED_GROUP", true);
					jingle = "Play_jing_Jingle_Success";
				}
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayJingle(SlAudio_Wwise::GetIDFromString(jingle), OutputRouting_Main);
				cFrontEndManager::ms_pSE_RTTI_SINGLETON->PlayFEMusic(::cFrontEndManager::FE_Music_Results, OutputRouting_Main);
				const int stars = GetWorldTourEventNumberOfStarsToEnable();
				m_iStars = stars;
				char name[0x40];
				for (int star = 4 - stars; star != 0; --star)
				{
					sprintf(name, "STAR_%d_MOVE", stars + star);
					rewards.HideObject(name, true);
				}
				if (!GetWorldTourEventShowMultiplayerLeaderboardPanel())
				{
					rewards.HideObject("MULTIPLAYER_LEADERBOARDS", true);
				}
				else
				{
					// the standings: (racer, score) pairs sorted by the event's kind of score
					const int members = GetWorldTourEventNumberMuliplayerDetailsToShow();
					for (int row = 5 - members; row != 0; --row)
					{
						sprintf(name, "P%d_MOVE", members + row);
						rewards.HideObject(name, true);
					}
					RewardStanding standings[5];
					for (int i = 0; i < members; ++i)
					{
						standings[i].m_racer = i;
						standings[i].m_score = RaceHandler::m_pGameType->GetWTCriteria(i);
					}
					const int type = GetEventType();
					const bool descending = type == eEventType_CaptureTheChao || type == eEventType_CrazyConga || type == eEventType_Overtake || type == eEventType_Swag || type == eEventType_DriftChallenge || type == eEventType_Pursuit ||
						type == eEventType_SkiesOfArcadia || type == eEventType_JetSetTag || type == eEventType_Shinobi || type == eEventType_WiiUPursuit;
					if (descending)
					{
						qsort(standings, members, sizeof(RewardStanding), CompareUInt64Descending);
					}
					else if (type == eEventType_Versus || type == eEventType_BoostChallenge || type == eEventType_BillyHatcher || type == eEventType_GoldenAxe)
					{
						qsort(standings, members, sizeof(RewardStanding), CompareUInt64Descending);
					}
					else
					{
						qsort(standings, members, sizeof(RewardStanding), CompareUInt64Ascending);
						for (unsigned int row = 1; row < 6; ++row)
						{
							sprintf(text, "POS_P%d", row);
							rewards.HideObject(text, true);
						}
					}
					for (int row = members; row != 0; --row)
					{
						const int racer = static_cast<int>(standings[row - 1].m_racer);
						CSizedStringGen* const* const texts = &m_apTexts[(row - 1) * 3];
						sprintf(name, "GAMERTAG_P%d", row);
						strcpy_s(texts[0]->m_pBuffer, 0x40, GetPlayerGametagString(racer));
						rewards.ChangeObjectString(name, texts[0]);
						sprintf(name, "OUTCOME_P%d", row);
						GetWorldTourEventOutcomeString(text, racer);
						strcpy_s(texts[1]->m_pBuffer, 0x40, text);
						rewards.ChangeObjectString(name, texts[1]);
						sprintf(name, "POS_P%d", row);
						sprintf_s(texts[2]->m_pBuffer, 8, "%d", RaceHandler::GetFinalPositionForRacer(racer) + 1);
						rewards.ChangeObjectString(name, texts[2]);
					}
					rewards.SetPlayerObjectColour("ICON_", 0, kRacerColours[0], 1, 1);
					rewards.SetPlayerObjectColour("ICON_", 1, kRacerColours[1], 1, 1);
					rewards.SetPlayerObjectColour("ICON_", 2, kRacerColours[2], 1, 1);
					rewards.SetPlayerObjectColour("ICON_", 3, kRacerColours[3], 1, 1);
					rewards.SetPlayerObjectColour("ICON_", 4, kRacerColours[4], 1, 1);
					rewards.SetPlayerObjectColour("GAMERTAG_", 0, kRacerColours[0], 1, 1);
					rewards.SetPlayerObjectColour("GAMERTAG_", 1, kRacerColours[1], 1, 1);
					rewards.SetPlayerObjectColour("GAMERTAG_", 2, kRacerColours[2], 1, 1);
					rewards.SetPlayerObjectColour("GAMERTAG_", 3, kRacerColours[3], 1, 1);
					rewards.SetPlayerObjectColour("GAMERTAG_", 4, kRacerColours[4], 1, 1);
					rewards.SetPlayerObjectColour("OUTCOME_", 0, kRacerColours[0], 1, 1);
					rewards.SetPlayerObjectColour("OUTCOME_", 1, kRacerColours[1], 1, 1);
					rewards.SetPlayerObjectColour("OUTCOME_", 2, kRacerColours[2], 1, 1);
					rewards.SetPlayerObjectColour("OUTCOME_", 3, kRacerColours[3], 1, 1);
					rewards.SetPlayerObjectColour("OUTCOME_", 4, kRacerColours[4], 1, 1);
				}
				rewards.PlayObjectAnim("EVENT_PASSED_FAILED", "OFF", "ON", PLAYBACK_LINEAR, true);
				rewards.WaitObjectAnim("EVENT_PASSED_FAILED");

				// the medal: the one held before and the one this result is worth
				m_iPreviousMedal = static_cast<int>(info.m_previousStars);
				const int worth = g_ASNProfile != 0 ? (g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0) + 1 : 2;
				const int next = m_iPreviousMedal < worth ? worth : m_iPreviousMedal;
				m_bMedalImproved = m_iPreviousMedal < worth && IsWorldTourPassed() != 0;
				const char* medal;
				switch (IsWorldTourPassed() != 0 ? m_iPreviousMedal : next)
				{
				case 1:
					medal = "Medal_WorldTour_Bronze.tga";
					break;
				case 2:
					medal = "Medal_WorldTour_Silver.tga";
					break;
				case 3:
					medal = "Medal_WorldTour_Gold.tga";
					break;
				case 4:
					medal = "Medal_WorldTour_AllStar.tga";
					break;
				default:
					medal = "Medal_WorldTour_No.tga";
				}
				rewards.SetNewTexture("MEDAL_ICON", Hash(medal));
				const char* nextMedal;
				switch (next)
				{
				case 1:
					nextMedal = "Medal_WorldTour_Bronze.tga";
					break;
				case 2:
					nextMedal = "Medal_WorldTour_Silver.tga";
					break;
				case 3:
					nextMedal = "Medal_WorldTour_Gold.tga";
					break;
				case 4:
					nextMedal = "Medal_WorldTour_AllStar.tga";
					break;
				default:
					nextMedal = "Medal_WorldTour_No.tga";
				}
				rewards.SetNewTexture("NEXT_MEDAL_ICON", Hash(nextMedal));
				sprintf_s(text, 0x40, "%d_OPTIONS", m_iStars);
				rewards.PlayObjectAnim("STARS_GROUP", text, text, PLAYBACK_LINEAR, true);
				int shown = g_ASNProfile != 0 ? (g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0) + 1 : 2;
				if (m_iStars < shown)
				{
					shown = m_iStars;
				}
				for (int star = m_iStars; next < star; --star)
				{
					sprintf(name, "STAR_%d", star);
					rewards.PlayObjectAnim(name, "UNEARNED", "UNEARNED", PLAYBACK_LINEAR, true);
				}
				for (int star = m_iPreviousMedal; star > 0; --star)
				{
					sprintf(name, "STAR_%d", star);
					rewards.PlayObjectAnim(name, "EARNED", "EARNED", PLAYBACK_LINEAR, true);
				}
				for (int star = m_iPreviousMedal + 1; star <= shown; ++star)
				{
					sprintf(name, "STAR_%d", star);
					rewards.PlayObjectAnim(name, "FLASH_LOOP_START", "FLASH_LOOP_START", "FLASH_LOOP_END", PLAYBACK_LINEAR, -1, true);
				}
			}
			m_iState = kState_EventResultIn;
		}
		else
		{
			m_iState = kState_Rewards;
		}
		timer.m_fLimit = 3.0f;
		timer.m_fDuration = 3.0f;
		timer.m_fElapsed = 0.0f;
		break;
	case kState_EventResultIn:
		m_bSkipping = (m_bSkipping != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0);
		if (g_ShowReward_Rewards[0].ObjectAnimFinished() || m_bSkipping != 0)
		{
			m_bTouchSkip = 0;
			const char* group;
			if (IsWorldTourPassed() == 0)
			{
				Announcer::PlayAnnouncerShout(HASH_Event_Failed, 1, 0xFA, 2000);
				rewards.PlayObjectAnim("FAILED_GROUP", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
				group = "FAILED_GROUP";
			}
			else
			{
				Announcer::PlayAnnouncerShout(HASH_Event_Complete, 1, 0xFA, 2000);
				rewards.PlayObjectAnim("PASSED_GROUP", "ANIM_ON_START", "ANIM_ON_END", PLAYBACK_LINEAR, true);
				group = "PASSED_GROUP";
			}
			rewards.WaitObjectAnim(group);
			m_iState = kState_Medal;
		}
		break;
	case kState_Medal:
		m_bSkipping = (m_bSkipping != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0);
		if (g_ShowReward_Rewards[0].ObjectAnimFinished() || m_bSkipping != 0)
		{
			m_bTouchSkip = 0;
			if (m_bMedalImproved == 0)
			{
				rewards.PlayObjectAnim("MEDAL_GROUP", "FAIL_START", "FAIL_END", PLAYBACK_LINEAR, true);
			}
			else
			{
				RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_hud_coin"), 0, 0);
				rewards.PlayObjectAnim("MEDAL_GROUP", "PASS_START", "PASS_END", PLAYBACK_LINEAR, true);
			}
			rewards.WaitObjectAnim("MEDAL_GROUP");
			m_iState = kState_Stars;
		}
		break;
	case kState_Stars:
		m_bSkipping = (m_bSkipping != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0);
		if (g_ShowReward_Rewards[0].ObjectAnimFinished() || m_bSkipping != 0)
		{
			m_bTouchSkip = 0;
			int star = g_ASNProfile != 0 ? (g_ASNProfile != 0 ? static_cast<int>(g_ASNProfile->m_difficulty) : 0) + 1 : 2;
			if (m_iStars < star)
			{
				star = m_iStars;
			}
			char name[0x40];
			for (; star != 0; --star)
			{
				if (m_iPreviousMedal <= star - 1)
				{
					sprintf(name, "STAR_%d", star);
					if (IsWorldTourPassed() == 0)
					{
						rewards.PlayObjectAnim(name, "FAIL_START", "FAIL_END", PLAYBACK_LINEAR, true);
					}
					else
					{
						rewards.PlayObjectAnim(name, "PASS_START", "PASS_END", PLAYBACK_LINEAR, true);
					}
				}
			}
			m_iState = kState_StarsDone;
		}
		break;
	case kState_StarsDone:
		m_bSkipping = (m_bSkipping != 0 || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0);
		if (g_ShowReward_Rewards[0].ObjectAnimFinished() || m_bSkipping != 0)
		{
			m_bTouchSkip = 0;
			fTransparency -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * 0.5f;
			if (fTransparency <= 0.5f)
			{
				m_iState = kState_EventResultHold;
				timer.m_fLimit = 5.0f;
				timer.m_fDuration = 5.0f;
				timer.m_fElapsed = 0.0f;
			}
		}
		break;
	case kState_EventResultHold:
		if (timer.HasExpired() || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0)
		{
			m_bTouchSkip = 0;
			rewards.PlayObjectAnim("EVENT_PASSED_FAILED", "OFF_START", "OFF_END", PLAYBACK_LINEAR, false);
			rewards.WaitObjectAnim("EVENT_PASSED_FAILED");
			m_iState = kState_EventResultOff;
		}
		break;
	case kState_EventResultOff:
		if (rewards.ObjectAnimFinished())
		{
			rewards.HideObject("EVENT_PASSED_FAILED", true);
			m_iState = kState_Rewards;
		}
		break;
	case kState_Rewards:
		rewards.ShowObject("REWARDS_MULTIPLAYER", true);
		rewards.HideObject("REWARDS_P1", true);
		rewards.HideObject("REWARDS_P2", true);
		rewards.HideObject("REWARDS_P3", true);
		rewards.HideObject("REWARDS_P4", true);
		rewards.PlayObjectAnim("REWARDS_MULTIPLAYER", "OFF", "ON", PLAYBACK_LINEAR, true);
		rewards.WaitObjectAnim("REWARDS_MULTIPLAYER");
		for (int i = m_iPlayerCount; i != 0; --i)
		{
			{
				const unsigned int total = static_cast<unsigned int>(::stFrontEndExposedGlobals::GetInstance()->m_fMaxEarnedXP);
				unsigned int sum;
				const int mode = GetGameMode();
				if (mode == eGameMode_WorldTour || mode == eGameMode_TimeAttack)
				{
					sum = GetPlayerEarnedXPTrophyPoints(m_aiRacers[i - 1]);
					if (total <= sum)
					{
						sum = total;
					}
					m_aPlayers[i - 1].RegisterItem(Hash("XP_POINTS_COMPLETE"), Hash("REWARDS"), sum, "", 1.0f, 1);
				}
				else
				{
					char name[0x20];
					sprintf_s(name, 0x20, "XP_POINTS_PLACE_%d", RaceHandler::GetFinalPositionForRacer(m_aiRacers[i - 1]) + 1);
					sum = GetPlayerEarnedXPOutcomePoints(m_aiRacers[i - 1]);
					if (total <= sum)
					{
						sum = total;
					}
					m_aPlayers[i - 1].RegisterItem(Hash(name), Hash("REWARDS"), sum, "", 1.0f, 1);
				}
				unsigned int next = sum + GetPlayerEarnedXPDrivingPoints(m_aiRacers[i - 1]);
				if (total <= next)
				{
					next = total;
				}
				m_aPlayers[i - 1].RegisterItem(Hash("XP_POINTS_DRIVING"), Hash("REWARDS"), next - sum, "", 1.0f, 1);
				sum = next;
				next = sum + GetPlayerEarnedXPWeaponPoints(m_aiRacers[i - 1]);
				if (total <= next)
				{
					next = total;
				}
				m_aPlayers[i - 1].RegisterItem(Hash("XP_POINTS_WEAPON"), Hash("REWARDS"), next - sum, "", 1.0f, 1);
				sum = next;
				Racer* const racer = RaceHandler::GetCar(m_aiRacers[i - 1]);
				if (racer != 0)
				{
					ScoringMoveService* const moves = static_cast<ScoringMoveService*>(
						racer->m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
					if (moves != 0)
					{
						ScoringMove move(ScoringMove::kMove_None);
						for (;;)
						{
							move = moves->PopResultsMove();
							if (move.m_id == 0)
							{
								break;
							}
							next = sum + move.m_score;
							if (total <= next)
							{
								next = total;
							}
							m_aPlayers[i - 1].RegisterItem(move.m_nameHash, Hash("SCORING_MOVES"), next - sum, "", 1.0f, 1);
							sum = next;
						}
					}
				}
				const char glyph[4] = { '\xEF', '\x80', '\x80', 0 };
				m_aPlayers[i - 1].RegisterItem(Hash("TOKENS_COLLECTED"), Hash("REWARDS"), racer->m_experience, glyph, 1.0f, 0);
				m_aPlayers[i - 1].RegisterItem(Hash("XP_POINTS_TOTAL"), Hash("REWARDS"), sum, "", 0.0f, 0);
			}
		}
		m_iState = kState_RewardsIn;
		break;
	case kState_RewardsIn:
		if (rewards.ObjectAnimFinished())
		{
			for (int i = m_iPlayerCount; i != 0; --i)
			{
				m_aPlayers[i - 1].Init(arrViewports[m_iPlayerCount - 1][i - 1], m_aiRacers[i - 1], &rewards);
			}
			m_iState = kState_RewardsCount;
		}
		break;
	case kState_RewardsCount:
	{
		bool finished = true;
		for (int i = m_iPlayerCount; i != 0; --i)
		{
			PlayerGrowXP& panel = m_aPlayers[i - 1];
			if (panel.m_bSkipped == 0 && (InputSkip(PartyManager::GetPadIndexByCount(i - 1), 1, 0) || m_bTouchSkip != 0))
			{
				m_bTouchSkip = 0;
				panel.SkipToEnd();
				if (panel.m_bSkipped != 0)
				{
					::cFrontEndScene::PlaySound(::cFrontEndScene::kSound_Select, OutputRouting_Main);
				}
			}
			panel.Update(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
			if (panel.m_bFinished == 0)
			{
				finished = false;
			}
		}
		if (finished)
		{
			m_iState = kState_RewardsHold;
			timer.m_fLimit = 3.0f;
			timer.m_fDuration = 3.0f;
			timer.m_fElapsed = 0.0f;
		}
		break;
	}
	case kState_RewardsHold:
		if (rewards.ObjectAnimFinished() && g_ShowReward_Rewards[1].ObjectAnimFinished() &&
			(InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0 || timer.HasExpired()))
		{
			m_bTouchSkip = 0;
			rewards.PlayObjectAnim("REWARDS_MULTIPLAYER", "OFF_START", "OFF_END", PLAYBACK_LINEAR, false);
			m_iState = kState_RewardsOff;
		}
		break;
	case kState_RewardsOff:
		if (rewards.ObjectAnimFinished() && g_ShowReward_Rewards[1].ObjectAnimFinished())
		{
			rewards.HideObject("REWARDS_GROUP", true);
			m_iState = kState_Licence;
		}
		break;
	case kState_Mod:
		// a mod earned by each player in turn
		if (m_iModPlayer < m_iPlayerCount)
		{
			const int racer = m_aiRacers[m_iModPlayer];
			if (!GetHasPlayerEarnedMod(racer))
			{
				++m_iModPlayer;
				break;
			}
			rewards.ShowObject("MOD_EARNED", true);
			rewards.ChangeObjectStringToPlayerName("MOD_CHAR", racer, m_apTexts[0], 0x40);
			strcpy_s(m_apTexts[1]->m_pBuffer, 0x40, GetPlayerModEarnedTitleText(racer));
			rewards.ChangeObjectString("MOD_TITLE", m_apTexts[1]);
			strcpy_s(m_apTexts[2]->m_pBuffer, 0x40, GetPlayerModEarnedDescriptionText(racer));
			rewards.ChangeObjectString("MOD_DESCRIPTION", m_apTexts[2]);
			rewards.SetNewTexture("MOD_ICON", GetPlayerModEarnedIcon(racer));
			rewards.PlayObjectAnim("MOD_EARNED", "MOD_ON_START", "MOD_ON_END", PLAYBACK_LINEAR, true);
			rewards.WaitObjectAnim("MOD_EARNED");
			timer.m_fLimit = 3.0f;
			timer.m_fDuration = 3.0f;
			timer.m_fElapsed = 0.0f;
			m_iState = kState_ModHold;
		}
		else
		{
			m_iModPlayer = 0;
			m_iState = kState_Licence;
		}
		break;
	case kState_ModHold:
		if ((g_ShowReward_Rewards[0].ObjectAnimFinished() && timer.HasExpired()) || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0)
		{
			m_bTouchSkip = 0;
			rewards.PlayObjectAnim("MOD_EARNED", "MOD_OFF_START", "MOD_OFF_END", PLAYBACK_LINEAR, true);
			m_iState = kState_ModOff;
		}
		break;
	case kState_ModOff:
		if (rewards.ObjectAnimFinished())
		{
			rewards.HideObject("MOD_EARNED", true);
			m_iState = kState_Mod;
		}
		break;
	case kState_Licence:
		if (!GetHasEarnedLicenseUpgrade())
		{
			m_iState = kState_Stickers;
			break;
		}
		{
			rewards.ShowObject("LICENCE_UPGRADE", true);
			rewards.PlayObjectAnim("LICENCE_UPGRADE", "MOD_ON_START", "MOD_ON_END", PLAYBACK_LINEAR, true);
			rewards.WaitObjectAnim("LICENCE_UPGRADE");
			rewards.ChangeObjectString("LICENCE_TITLE_0", Hash(GetLicenseUpgradeText()));
			rewards.SetNewTexture("LICENCE_ICON", Hash(GetLicenseUpgradeIcon()));
			const char* shout;
			switch (Hash(GetLicenseUpgradeText()))
			{
			case HASH_LICENCE_GOLD:
				shout = "PostRace_GoldLicenseUnlocked";
				break;
			case HASH_LICENCE_BRONZE:
				shout = "PostRace_BronzeLicenseUnlocked";
				break;
			case HASH_LICENCE_SUPER_ALLSTAR:
				shout = "PostRace_SuperStarLicenseUnlocked";
				break;
			case HASH_LICENCE_SILVER:
				shout = "PostRace_SilverLicenseUnlocked";
				break;
			case HASH_LICENCE_ALLSTAR:
				shout = "PostRace_AllStarLicenseUnlocked";
				break;
			default:
				shout = "PostRace_LicenseUpgrade";
				break;
			}
			Announcer::PlayAnnouncerShout(Hash(shout), 1, 0x15E, 2000);
			timer.m_fLimit = 3.0f;
			timer.m_fDuration = 3.0f;
			timer.m_fElapsed = 0.0f;
			m_iState = kState_LicenceHold;
		}
		break;
	case kState_LicenceHold:
		if ((g_ShowReward_Rewards[0].ObjectAnimFinished() && timer.HasExpired()) || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0)
		{
			m_bTouchSkip = 0;
			rewards.PlayObjectAnim("LICENCE_UPGRADE", "MOD_OFF_START", "MOD_OFF_END", PLAYBACK_LINEAR, true);
			m_iState = kState_LicenceOff;
		}
		break;
	case kState_LicenceOff:
		if (rewards.ObjectAnimFinished())
		{
			rewards.HideObject("LICENCE_UPGRADE", true);
			m_iState = kState_Stickers;
		}
		break;
	case kState_Stickers:
		if (!GetHasEarnedStickers())
		{
			m_iState = kState_Tracks;
			break;
		}
		Announcer::PlayAnnouncerShout(Hash("PostRace_StickersUnlocked"), 1, 0x15E, 2000);
		rewards.ShowObject("STICKERS_EARNED_MOVE", true);
		rewards.PlayObjectAnim("STICKERS_EARNED_MOVE", "OFF", "ON", PLAYBACK_LINEAR, true);
		rewards.WaitObjectAnim("STICKERS_EARNED_MOVE");
		m_iState = kState_StickersShow;
		break;
	case kState_StickersShow:
	{
		if (!rewards.ObjectAnimFinished())
		{
			break;
		}
		const int earned = GetNumberOfStickersEarned();
		int count = earned;
		if (count > 2)
		{
			count = 3;
		}
		switch (count)
		{
		case 3:
			rewards.PlayObjectAnim("STICKERS_EARNED", "STICKER_THREE_ANIM_ON_START", "STICKER_THREE_ANIM_ON_END", PLAYBACK_LINEAR, true);
			break;
		case 2:
			rewards.PlayObjectAnim("STICKERS_EARNED", "STICKER_TWO_ON_START", "STICKER_TWO_ON_END", PLAYBACK_LINEAR, true);
			break;
		case 1:
			rewards.PlayObjectAnim("STICKERS_EARNED", "STICKER_ONE_ON_START", "STICKER_ONE_ON_END", PLAYBACK_LINEAR, true);
			break;
		default:
			rewards.PlayObjectAnim("STICKERS_EARNED", "STICKER_ONE_ON_START", "STICKER_ONE_ON_END", PLAYBACK_LINEAR, true);
			break;
		}
		int sticker = earned;
		char name[0x40];
		for (int slot = count; slot != 0; --slot)
		{
			if (sticker != 0)
			{
				--sticker;
			}
			sprintf(name, "STICKER_EARNED_ICON_%d", slot);
			rewards.SetNewTexture(name, GetStickerEarnedIcon(sticker), "STICKERSIMAGES");
			sprintf(name, "STICKER_TITLE_%d", slot);
			rewards.ChangeObjectString(name, GetStickerEarnedTitleHash(sticker), Hash("STICKERS"));
			sprintf(name, "STICKER_INFO_%d", slot);
			rewards.ChangeObjectString(name, GetStickerEarnedTextHash(sticker), Hash("STICKERS"));
		}
		rewards.WaitObjectAnim("STICKERS_EARNED");
		const float delay = Network_IsNetworkGame() ? 5.0f : 15.0f;
		timer.m_fLimit = delay;
		timer.m_fDuration = delay;
		timer.m_fElapsed = 0.0f;
		m_iState = kState_StickersHold;
		break;
	}
	case kState_StickersHold:
		if (m_bSoundPlayed == 0)
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlStringT<char>("Play_New_Sticker"), 0, 0);
			m_bSoundPlayed = 1;
		}
		if ((g_ShowReward_Rewards[0].ObjectAnimFinished() && timer.HasExpired()) || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0)
		{
			m_bTouchSkip = 0;
			rewards.PlayObjectAnim("STICKERS_EARNED_MOVE", "OFF_START", "OFF_END", PLAYBACK_LINEAR, false);
			rewards.WaitObjectAnim("STICKERS_EARNED_MOVE");
			m_iState = kState_StickersOff;
		}
		break;
	case kState_StickersOff:
		if (rewards.ObjectAnimFinished())
		{
			rewards.HideObject("STICKERS_EARNED_MOVE", true);
			m_iState = kState_Tracks;
		}
		break;
	case kState_Tracks:
	{
		if (!GetHasEarnedTracks())
		{
			m_iState = kState_GameMode;
			break;
		}
		Announcer::PlayAnnouncerShout(Hash("PostRace_LocationUnlocked"), 1, 0x15E, 2000);
		rewards.ShowObject("TRACKS_EARNED", true);
		int tracks = GetNumberOfTracksEarned();
		switch (tracks)
		{
		case 2:
			rewards.PlayObjectAnim("TRACKS_EARNED", "2_TRACKS_START", "2_TRACKS_END", PLAYBACK_LINEAR, true);
			break;
		case 3:
			rewards.PlayObjectAnim("TRACKS_EARNED", "3_TRACKS_START", "3_TRACKS_END", PLAYBACK_LINEAR, true);
			break;
		case 4:
			rewards.PlayObjectAnim("TRACKS_EARNED", "4_TRACKS_START", "4_TRACKS_END", PLAYBACK_LINEAR, true);
			break;
		default:
			rewards.PlayObjectAnim("TRACKS_EARNED", "1_TRACK_START", "1_TRACK_END", PLAYBACK_LINEAR, true);
			break;
		}
		char name[0x40];
		char track[0x40];
		for (; tracks != 0; --tracks)
		{
			sprintf(name, "TRACK_TITLE_%d", tracks);
			rewards.ChangeObjectString(name, GetTrackEarnedText(tracks - 1), Hash("BUTTON_BAR"));
			strcpy_s(track, 0x40, RaceHandler::m_pTrack->m_pInfo->m_pTrackDirectory);
			for (unsigned int c = 0; c < strlen(track); ++c)
			{
				if (track[c] >= 'a' && track[c] <= 'z')
				{
					track[c] = static_cast<char>(track[c] - 0x20);
				}
			}
			sprintf(name, "TRACK_ICON_%d", tracks);
			const unsigned int trackHash = Hash(track);
			rewards.SetNewTexture(name, GetTrackEarnedIcon(tracks - 1), trackHash);
		}
		rewards.WaitObjectAnim("TRACKS_EARNED");
		timer.m_fLimit = 3.0f;
		timer.m_fDuration = 3.0f;
		timer.m_fElapsed = 0.0f;
		m_iState = kState_TracksHold;
		break;
	}
	case kState_TracksHold:
		if ((g_ShowReward_Rewards[0].ObjectAnimFinished() && timer.HasExpired()) || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0)
		{
			m_bTouchSkip = 0;
			switch (GetNumberOfTracksEarned())
			{
			case 2:
				rewards.PlayObjectAnim("TRACKS_EARNED", "2_TRACKS_OFF_START", "2_TRACKS_OFF_END", PLAYBACK_LINEAR, true);
				break;
			case 3:
				rewards.PlayObjectAnim("TRACKS_EARNED", "3_TRACKS_OFF_START", "3_TRACKS_OFF_END", PLAYBACK_LINEAR, true);
				break;
			case 4:
				rewards.PlayObjectAnim("TRACKS_EARNED", "4_TRACKS_OFF_START", "4_TRACKS_OFF_END", PLAYBACK_LINEAR, true);
				break;
			default:
				rewards.PlayObjectAnim("TRACKS_EARNED", "1_TRACK_OFF_START", "1_TRACK_OFF_END", PLAYBACK_LINEAR, true);
				break;
			}
			m_iState = kState_TracksOff;
		}
		break;
	case kState_TracksOff:
		if (rewards.ObjectAnimFinished())
		{
			rewards.HideObject("TRACKS_EARNED", true);
			m_iState = kState_GameMode;
		}
		break;
	case kState_GameMode:
		if (!GetHasEarnedGameMode())
		{
			m_iState = kState_ButtonBarOff;
			break;
		}
		Announcer::PlayAnnouncerShout(Hash("PostRace_ModeUnlocked"), 1, 0x15E, 2000);
		rewards.ShowObject("GAME_MODE_EARNED", true);
		strcpy_s(m_apTexts[0]->m_pBuffer, 0x40, GetGameModeEarnedText());
		rewards.ChangeObjectString("MODE_TITLE", m_apTexts[0]);
		rewards.SetNewTexture("MODE_ICON", GetGameModeEarnedIcon());
		rewards.PlayObjectAnim("GAME_MODE_EARNED", "MOD_ON_START", "MOD_ON_END", PLAYBACK_LINEAR, true);
		rewards.WaitObjectAnim("GAME_MODE_EARNED");
		timer.m_fLimit = 3.0f;
		timer.m_fDuration = 3.0f;
		timer.m_fElapsed = 0.0f;
		m_iState = kState_GameModeHold;
		break;
	case kState_GameModeHold:
		if ((g_ShowReward_Rewards[0].ObjectAnimFinished() && timer.HasExpired()) || InputSkip(cFrontEndManager::m_MasterPlayerDevice, 1, 1) || m_bTouchSkip != 0)
		{
			m_bTouchSkip = 0;
			rewards.PlayObjectAnim("GAME_MODE_EARNED", "MOD_OFF_START", "MOD_OFF_END", PLAYBACK_LINEAR, true);
			m_iState = kState_GameModeOff;
		}
		break;
	case kState_GameModeOff:
		if (rewards.ObjectAnimFinished())
		{
			rewards.HideObject("GAME_MODE_EARNED", true);
			m_iState = kState_ButtonBarOff;
		}
		break;
	case kState_ButtonBarOff:
		cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->TriggerOff();
		m_iState = kState_GameEnd;
		break;
	case kState_GameEnd:
	{
		if (!cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pButtonBar->HasFinished())
		{
			break;
		}
		if (!Network_IsNetworkGame())
		{
			m_iState = kState_Done;
			break;
		}
		Network_SetMyGameEnded();
		m_iState = kState_WaitForPlayers;
		HUD::HUDManager* const hud = RaceHandler::m_pWorld->m_pHUDManager;
		hud->ShowHud();
		hud->HideHudElements(0xFFFF7FFF);
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->IsHumanControlled())
			{
				const HUD::MsgParam waiting[2] = { HUD::MsgParam(static_cast<int>(Hash("WAITING_FOR_PLAYERS"))), HUD::MsgParam(-1.0f) };
				hud->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SET, racer->m_view, waiting, 2);
				hud->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SHOW, racer->m_view, 0, 0);
			}
		}
		break;
	}
	case kState_WaitForPlayers:
		if (Network_HaveAllGamesEnded() || Network_IsError())
		{
			for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
			{
				Racer* const racer = RaceHandler::GetCar(i);
				if (racer != 0 && racer->IsHumanControlled())
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_HIDE, racer->m_view, 0, 0);
				}
			}
			m_iState = kState_AllEnded;
		}
		break;
	case kState_AllEnded:
	{
		int answer = 0;
		HUD::MsgParam answerAt;
		answerAt.m_pInt = &answer;
		bool done = true;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->IsHumanControlled())
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_IS_FINISHED, racer->m_view, &answerAt, 1);
				if (*answerAt.m_pInt == 0)
				{
					done = false;
				}
			}
		}
		if (!done)
		{
			break;
		}
		const HUD::MsgParam clear[2] = { HUD::MsgParam(0), HUD::MsgParam(-1.0f) };
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->IsHumanControlled())
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_CENTRAL_TEXT_SET, racer->m_view, clear, 2);
			}
		}
		RaceHandler::m_pWorld->m_pHUDManager->HideHud();
		m_iState = kState_Done;
		break;
	}
	case kState_Done:
	case kState_Leave:
		switch (GetGameMode())
		{
		case eGameMode_WorldTour:
		case eGameMode_SingleRace:
			{
				if (!static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("GRADS")))
				{
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("GRADS"), true, 0);
					const unsigned int on = Hash("ON");
					const unsigned int off = Hash("OFF");
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), off, on, PLAYBACK_LINEAR, true);
				}
			}
			Goto(StateID_ShowFinalOptionsMenu);
			return;
		case eGameMode_Online:
		case eGameMode_PartyPlay:
			if (Network_IsNetworkGame() && Network_AmIHost())
			{
				Network_EndGame();
			}
			break;
		case eGameMode_TimeAttack:
			break;
		case eGameMode_GrandPrix:
			if (IsFinalRoundComplete() == 0)
			{
				if (!static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("GRADS")))
				{
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("GRADS"), true, 0);
					const unsigned int on = Hash("ON");
					const unsigned int off = Hash("OFF");
					static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash("GRADS\\MAINGROUP"), off, on, PLAYBACK_LINEAR, true);
				}
				Goto(StateID_ShowFinalOptionsMenu);
				return;
			}
			break;
		default:
			return;
		}
		GameManager::ms_pSE_RTTI_SINGLETON->QuitGame();
		break;
	}
}
