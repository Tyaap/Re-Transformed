#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "CameraManager.h"
#include "Tools/ExcelConverter/GameFiles/Column.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "Libraries/Race/Source/Racer.h"

#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeManagerBase.h"
#include "Libraries/Race/Source/SecondaryScreenManager.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlPhysics/Common/SlXML.h"
#include "Libraries/Race/Source/StateBase.h"

#include "Libraries/Race/Source/StateMachine.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Track.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "Libraries/Race/Source/WTEventInfo.h"

#include "Tools/ExcelConverter/GameFiles/Worksheet.h"
#include "Libraries/Race/Source/World.h"
#include "cFrontEndManager.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "HudMsgParam.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/MemAllocNew.h"
#include "Libraries/Race/Source/MiniMapManager.h"
#include "RacePosition.h"
#include "RacerMarkerService.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <stdio.h>
#include "Libraries/Race/Source/ToolSceneManager.h"
#include "GameStringHashes.h"
#include "Libraries/Race/Source/GameConfig.h"
#include <math.h>
#include "GameCamera.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include <stdlib.h>
#include <new>
#include "GameEffectParticleSystem.h"
#include "GameEffectsManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/DisplayListNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeCreateNode.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "Libraries/Race/Source/ResourceList.h"
#include "Tools/ExcelConverter/GameFiles/ExcelData.inl"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/CSizedStringGen.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/Race/Source/CSizedStringGen.inl"
#include <string.h>
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoEngine/Sdk/SeSceneGraph/Common/SeLocatorManager.h"
#include "Libraries/Race/Source/GenHashTable_HUDHashes.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/RacingGame/eRaceModeEvent.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace HUD { class Minimap_Item; }

float g_Versus_OvertakeScoreTime = 2.0f;                              // 0x00B88508
float g_Versus_RacerTimerStart = 10.0f;                               // 0x00B8850C
float g_Versus_RoundTime = 30.0f;                                     // 0x00B88510
unsigned int g_Versus_RoundLimit = 6;                                 // 0x00B88514  VersusRoundLimit
float g_Versus_StartDistance[5] = { 10.0f, 20.0f, 30.0f, 40.0f, 50.0f };             // 0x00B88518  StartDistance_RoundN
float g_Versus_StartSpeed[5] = { 70.0f, 70.0f, 70.0f, 70.0f, 70.0f };                // 0x00B88540  RoundN_StartSpeed
float g_Versus_RoundIntroWaitTime = 3.0f;                             // 0x00B88568  Round_intro_wait_time
float g_Versus_RoundWarpWaitTime = 2.0f;                              // 0x00B8856C  Round_warp_wait_time
float g_Versus_OvertakeScoreDistance = 50.0f;                         // 0x00B88574
extern const char* g_Race_GameTypeVersus_overlayPackage = "ui\\frontend\\versus_overlay_screen\\versus_overlay_screen"; // 0x00B8857C  "ui\\frontend\\versus_overlay_screen\\versus_overlay_screen"
extern const char* g_Versus_OverlayPrefix = "VERSUS_OVERLAY_SCREENS\\";     // 0x00B88580  "VERSUS_OVERLAY_SCREENS\\"
float g_Versus_AIClassMultiplier = 1.0f;            // 0x00B88584  (1.0)
static float RoundWinnerWaitTime = 3.0f;                                 // 0x00B88570
static unsigned int AnnounceRoundAnimHash;                                        // 0x00C4A088
float g_Versus_RoundDuration[5];             // 0x00C4A010  Round_N_duration
int g_Versus_RoundNumberAI[5];               // 0x00C4A038  Round_N_number_AI
int g_Versus_RoundAIProfile[5];              // 0x00C4A060  Round_N_AIProfile

namespace
{
	// the round state (m_state): each one runs its Update* function from Update (guessed names, after those functions)
	enum State
	{
		kState_Start = 0,
		kState_WaitShowRacer = 1,
		kState_WaitRevealRacer = 2,
		kState_WaitSetupRound = 3,
		kState_AnnounceRound = 4,
		kState_SetupRound = 5,
		kState_WaitWarp = 6,
		kState_WinnerAnim = 7,
		kState_Racing = 8,
		kState_Over = 9
	};

	// Guessed: the names.
	enum
	{
		kModeEvent_NextRound = 2,
		kModeEvent_SetWinner = 4,
		kModeEvent_Eliminate = 8
	};

	const unsigned int kMaxRounds = 5;

	const unsigned int kColour_Ahead = 0xFF00FF00;
	const unsigned int kColour_Behind = 0xFF0000FF;

	const unsigned int kMaxAnnounced = 5;

	const unsigned int kSpawnAlignment = 0x10;
	const unsigned int kNoRacer = 0xFFFFFFFF;

	const unsigned int kMaxGates = 0x40;
	const float kGateCrossing = 0.5f;
	const double kGateRadiusSquared = 900.0;
	const double kPathSteps = 100.0;

	const unsigned int kCamera_Intro = 0xB;

	// one racer's place in the round: the round it was knocked out in (0 still racing) and its distance
	struct VersusPosition
	{
		unsigned int m_eliminated;
		float m_distance;
		unsigned int m_racer;
	};

	const unsigned int kStartSlots = 5;
	const double kSearchEnd = 2000.0;
	const double kSearchStep = 10.0;
	const double kSlotSpacing = 2.0;
	const double kStartSpeedBoost = 1.1f;
	const double kMinStartSpeed = 50.0;
	const float kMphToMetresF = 0.44707575f;
}

// The round flow: the winner's picture, the round announcement (the round racer and the players
// still in), the waits between the steps and the round set-up.
// the round racer's picture, per player count
unsigned int g_Versus_PlayerCountImages[6] =
{
	0,
	Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_1"),
	Hash("VERSUS_OVERLAY_SCREENS\\BOTTON_IMAGE_2"),
	Hash("VERSUS_OVERLAY_SCREENS\\BOTTON_IMAGE_3"),
	Hash("VERSUS_OVERLAY_SCREENS\\BOTTON_IMAGE_4"),
	Hash("VERSUS_OVERLAY_SCREENS\\BOTTON_IMAGE_5")
};    // 0x00C4A0C8
unsigned int g_Versus_PlayerImages[5][5] =
{
	{ Hash("VERSUS_OVERLAY_SCREENS\\BOTTON_IMAGE_1"), 0, 0, 0, 0 },
	{ Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_2_P1"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_2_P2"), 0, 0, 0 },
	{ Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_3_P1"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_3_P2"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_3_P3"), 0, 0 },
	{ Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_4_P1"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_4_P2"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_4_P3"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_4_P4"), 0 },
	{ Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_5_P1"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_5_P2"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_5_P3"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_5_P4"), Hash("VERSUS_OVERLAY_SCREENS\\TOP_IMAGE_5_P5") }
};                                                              // 0x00C4A158  the players' pictures, per player count (row 0 = 1 player)
unsigned int g_Versus_RoundNameTexts[6] =
{
	0,
	Hash("VERSUS_OVERLAY_SCREENS\\HEADER"),
	Hash("VERSUS_OVERLAY_SCREENS\\HEADER_2"),
	Hash("VERSUS_OVERLAY_SCREENS\\HEADER_3"),
	Hash("VERSUS_OVERLAY_SCREENS\\HEADER_4"),
	Hash("VERSUS_OVERLAY_SCREENS\\HEADER_5")
};                                                              // 0x00C4A140  the round name's text object, per player count
unsigned int g_Versus_RoundNames[5] =
{
	Hash("ROUND_1"),
	Hash("ROUND_2"),
	Hash("ROUND_3"),
	Hash("ROUND_4"),
	Hash("ROUND_5")
};      // 0x00C4A1BC

static const char* SetupSpreadsheet = "GameData\\Versus_Tuning.dat"; // 0x00B88578  "GameData\\Versus_Tuning.dat"

struct _RTL_CRITICAL_SECTION;

void Race_GameTypeVersus::SerialiseModeXmlData(SlXMLAttribute* parent, unsigned int flags)
{
	const char* sheet = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetTuningSheet();
	if (sheet == 0)
	{
		sheet = "Versus";
	}
	if (flags != 0)
	{
		SlXML::AccessAttribute(parent, sheet, flags, 1);
	}
}

// The per round values are read twice: once in a loop (which also formats an unused "Round_%d_rival" name) and once more
// one by one, as the code does.
void Race_GameTypeVersus::PopulateSetup(ExcelData* data, const char* sheet, unsigned int index)
{
	if (data == 0)
	{
		return;
	}
	Worksheet* const worksheet = data->GetWorksheet(sheet);
	if (worksheet == 0)
	{
		return;
	}
	Column* const column = worksheet->GetColumnByIndex(index);
	if (column == 0)
	{
		return;
	}
	g_Versus_RoundIntroWaitTime = column->GetFloat("Round_intro_wait_time", 0.0f);
	g_Versus_RoundWarpWaitTime = column->GetFloat("Round_warp_wait_time", 0.0f);
	RoundWinnerWaitTime = column->GetFloat("Round_winner_wait_time", 0.0f);
	g_Versus_RoundLimit = column->GetInt("Number_rounds", 0);
	if (g_Versus_RoundLimit > kMaxRounds)
	{
		g_Versus_RoundLimit = kMaxRounds;
	}
	for (int round = 0; round < static_cast<int>(kMaxRounds); ++round)
	{
		char name[64];
		sprintf_s(name, sizeof(name), "Round_%d_duration", round + 1);
		g_Versus_RoundDuration[round] = column->GetFloat(name, 0.0f);
		sprintf_s(name, sizeof(name), "Round_%d_number_AI", round + 1);
		g_Versus_RoundNumberAI[round] = column->GetInt(name, 0);
		sprintf_s(name, sizeof(name), "Round_%d_AIProfile", round + 1);
		g_Versus_RoundAIProfile[round] = column->GetInt(name, 0);
		sprintf_s(name, sizeof(name), "Round_%d_rival", round + 1);
	}
	g_Versus_RoundDuration[0] = column->GetFloat("Round_1_duration", 0.0f);
	g_Versus_RoundNumberAI[0] = column->GetInt("Round_1_number_AI", 0);
	g_Versus_RoundAIProfile[0] = column->GetInt("Round_1_AIProfile", 0);
	g_Versus_RoundDuration[1] = column->GetFloat("Round_2_duration", 0.0f);
	g_Versus_RoundNumberAI[1] = column->GetInt("Round_2_number_AI", 0);
	g_Versus_RoundAIProfile[1] = column->GetInt("Round_2_AIProfile", 0);
	g_Versus_RoundDuration[2] = column->GetFloat("Round_3_duration", 0.0f);
	g_Versus_RoundNumberAI[2] = column->GetInt("Round_3_number_AI", 0);
	g_Versus_RoundAIProfile[2] = column->GetInt("Round_3_AIProfile", 0);
	g_Versus_RoundDuration[3] = column->GetFloat("Round_4_duration", 0.0f);
	g_Versus_RoundNumberAI[3] = column->GetInt("Round_4_number_AI", 0);
	g_Versus_RoundAIProfile[3] = column->GetInt("Round_4_AIProfile", 0);
	g_Versus_RoundDuration[4] = column->GetFloat("Round_5_duration", 0.0f);
	g_Versus_RoundNumberAI[4] = column->GetInt("Round_5_number_AI", 0);
	g_Versus_RoundAIProfile[4] = column->GetInt("Round_5_AIProfile", 0);
	m_leadTimerDuration = column->GetFloat("Duration_lead_timer", 0.0f);
	m_dualTimerDuration = column->GetFloat("Duration_dual_timer", 0.0f);
	g_Versus_OvertakeScoreDistance = column->GetFloat("Win_Distance_Ahead", 0.0f);
	g_Versus_StartDistance[0] = column->GetFloat("StartDistance_Round1", 0.0f);
	g_Versus_StartDistance[1] = column->GetFloat("StartDistance_Round2", 0.0f);
	g_Versus_StartDistance[2] = column->GetFloat("StartDistance_Round3", 0.0f);
	g_Versus_StartDistance[3] = column->GetFloat("StartDistance_Round4", 0.0f);
	g_Versus_StartDistance[4] = column->GetFloat("StartDistance_Round5", 0.0f);
	g_Versus_StartSpeed[0] = column->GetFloat("Round1_StartSpeed", 0.0f);
	g_Versus_StartSpeed[1] = column->GetFloat("Round2_StartSpeed", 0.0f);
	g_Versus_StartSpeed[2] = column->GetFloat("Round3_StartSpeed", 0.0f);
	g_Versus_StartSpeed[3] = column->GetFloat("Round4_StartSpeed", 0.0f);
	g_Versus_StartSpeed[4] = column->GetFloat("Round5_StartSpeed", 0.0f);
}

namespace
{
	// racers still in first, by distance (furthest first); the knocked out ones after them, latest first (the qsort callback)
	// kept: the qsort callback, a real function of the original
	int __cdecl CompareVersusPositions(const void* left, const void* right)
	{
		const VersusPosition* const a = static_cast<const VersusPosition*>(left);
		const VersusPosition* const b = static_cast<const VersusPosition*>(right);
		if (a->m_eliminated != 0)
		{
			if (b->m_eliminated == 0)
			{
				return 1;
			}
			if (b->m_eliminated > a->m_eliminated)
			{
				return 1;
			}
			return b->m_eliminated < a->m_eliminated ? -1 : 0;
		}
		if (b->m_eliminated != 0)
		{
			return -1;
		}
		if (b->m_distance > a->m_distance)
		{
			return 1;
		}
		if (b->m_distance < a->m_distance)
		{
			return -1;
		}
		return 0;
	}
}

void Race_GameTypeVersus::GetFinishedReason(unsigned int racerIndex, unsigned int& reason)
{
	const Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (racer != 0)
	{
		// 1 finished, 3 eliminated
		reason = ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) | 0x2000000) >> 0x19;
	}
}

int Race_GameTypeVersus::GetAIOpponentIndex(int)
{
	return m_round + 1;
}

int Race_GameTypeVersus::EnableGameNodes(unsigned int enable)
{
	return Race_GameTypeBase::EnableGameNodes(enable) != 0;
}

unsigned int Race_GameTypeVersus::Succeeded(int racerIndex)
{
	if (g_GameConfig.m_allEventsSucceed != 0)
	{
		return 1;
	}
	if (racerIndex == -1)
	{
		return m_finished;
	}
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	if (racer != 0)
	{
		return (racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0;
	}
	return 0;
}

// between rounds: the HUD goes, every racer drops back to its idle state (by drive mode) and is held
void Race_GameTypeVersus::StartRoundInterval()
{
	m_roundInterval = 1;
	RaceHandler::m_pWorld->m_pHUDManager->HideHudElements(0xFFFFFFFF);
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (!racer->IsUnderAiControl())
		{
			const int mode = racer->m_driveMode;
			if (mode == ::eDriveMode_Plane)
			{
				racer->m_stateMachine.ReqGoto(StateID_BehaviourAIVersusPlaneStart);
			}
			else if (mode == ::eDriveMode_Boat)
			{
				racer->m_stateMachine.ReqGoto(StateID_BehaviourAIVersusBoatStart);
			}
			else if (mode == ::eDriveMode_Car)
			{
				racer->m_stateMachine.ReqGoto(StateID_BehaviourAIVersusCarStart);
			}
			if (racer->m_view != Racer::kNoView && RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse == 1)
			{
				RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_LETTERBOX_SHOW, racer->m_view, 0, 0);
			}
		}
		racer->m_statusController.SetStatus(::status_Shield, kStatusForever);
		racer->m_statusController.SetStatus(::status_GameModeFlag, kStatusForever);
	}
}

void Race_GameTypeVersus::EndRoundInterval()
{
	m_roundInterval = 0;
	m_countdownGone = 0;

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (!racer->IsUnderAiControl())
		{
			racer->SwitchToHumanControl();

			const int view = static_cast<int>(racer->m_view);
			if (view != -1)
			{
				if ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0)
				{
					RaceHandler::m_pWorld->m_pHUDManager->m_instances[view]->ShowElements(0xFFFFFFFF);
				}
				if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse == 1)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_LETTERBOX_HIDE, racer->m_view, 0, 0);
				}
			}

			// the first round shows the mode's tutorial to a local player who has not seen it
			::User* const user = racer->m_pUser;
			if (racer->IsLocallyControlled() && m_tutorialShown == 0 &&
				user != 0 && user->HasPassedTutorial(TUTORIAL_VERSUS_101) == 0 &&
				user->m_tutorialShown == -1)
			{
				user->ActivateTutorial(TUTORIAL_VERSUS_101, 6.0f, 1);
			}
		}

		racer->m_statusController.ClearStatus(::status_GameModeFlag);
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_NAME_TAGS_RESET, racer->m_view, 0, 0);
	}
	m_tutorialShown = 1;
}

void Race_GameTypeVersus::StartGoAnim()
{
	if (static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->IsSceneCreated(Hash("COUNTDOWN")) == 0)
	{
		const unsigned int renderList = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->CreateScene(Hash("COUNTDOWN"), true, renderList);
		if (g_GameConfig.m_secondaryScreenUser >= 0)
		{
			SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(1, renderList);
		}
	}

	ToolSceneManager()->PlayObjectAnimByHash(Hash("COUNTDOWN\\GO_GROUP"), Hash("GO_ANIM_START"), Hash("GO_ANIM_OFF_END"), PLAYBACK_LINEAR, true);
	Announcer::PlayAnnouncerShout(HASH_Count_Go, 1, 0, 2000);
}

// a racer's big icon (the Mii's own one; a free function of this TU)
static unsigned int GetBigIconHash(Racer* racer)
{
	const RacerInfo* const info = racer->m_pRacerInfo;
	unsigned int icon = static_cast<unsigned int>(info->m_charSelectBigIconHash);
	if (info->m_hash == Hash("mii"))
	{
		icon = static_cast<unsigned int>(racer->GetBigIconHash());
	}
	return icon;
}

// the winner's picture on the result screen
void Race_GameTypeVersus::StartWinnerAnim(unsigned int winner)
{
	const unsigned int image = Hash("VERSUS_OVERLAY_SCREENS\\IMAGE_WINNER");
	const unsigned int icon = GetBigIconHash(RaceHandler::GetCar(static_cast<int>(winner)));
	ToolSceneManager()->SetNewTexture(image, icon);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\RESULT"), Hash("KEYFRAME_0"), Hash("KEYFRAME_1"), PLAYBACK_LINEAR, true);
}

void Race_GameTypeVersus::KillWinnerAnim()
{
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\RESULT"), Hash("KEYFRAME_0"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
	}

	// the five round markers, each written out
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\1"), Hash("ANIM_IN_START"), Hash("ANIM_IN_START"), PLAYBACK_LINEAR, true);
	}
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\2"), Hash("ANIM_IN_START"), Hash("ANIM_IN_START"), PLAYBACK_LINEAR, true);
	}
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\3"), Hash("ANIM_IN_START"), Hash("ANIM_IN_START"), PLAYBACK_LINEAR, true);
	}
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\4"), Hash("ANIM_IN_START"), Hash("ANIM_IN_START"), PLAYBACK_LINEAR, true);
	}
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\5"), Hash("ANIM_IN_START"), Hash("ANIM_IN_START"), PLAYBACK_LINEAR, true);
	}
}
void Race_GameTypeVersus::ShowSplitLetterBox()
{
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowObject(Hash("HUD_VERSUS_OVERLAY\\LETTERBOX"), true);
	ToolSceneManager()->PlayObjectAnimByHash(Hash("HUD_VERSUS_OVERLAY\\LETTERBOX"), HUDHash_ANIM_START, HUDHash_ANIM_END, PLAYBACK_LINEAR, true);
}

void Race_GameTypeVersus::HideHUD()
{
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->HideScene(Hash("VERSUS_OVERLAY_SCREENS"));
}

void Race_GameTypeVersus::ShowHUD()
{
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ShowScene(Hash("VERSUS_OVERLAY_SCREENS"));
}

void Race_GameTypeVersus::ShowRoundTimer()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0 &&
			racer->m_view != Racer::kNoView && !racer->IsUnderAiControl())
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SHOW, racer->m_view, 0, 0);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_VERSUS_BAR_SHOW, racer->m_view, 0, 0);
		}
	}
}

void Race_GameTypeVersus::HideRoundTimer(int racerIndex)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if ((racerIndex == -1 || racerIndex == i) && racer != 0 && racer->m_view != Racer::kNoView && !racer->IsUnderAiControl())
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_HIDE, racer->m_view, 0, 0);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_VERSUS_BAR_HIDE, racer->m_view, 0, 0);
		}
	}
}

// the round's announcement: its name, the round racer and the players still in
void Race_GameTypeVersus::StartAnounceRoundAnim(unsigned int players, const int* racers)
{
	ToolSceneManager()->ShowScene(Hash("VERSUS_OVERLAY_SCREENS"));
	const unsigned int round = m_round;
	ToolSceneManager()->ChangeTextObjectString(g_Versus_RoundNameTexts[players], g_Versus_RoundNames[round]);
	char group[256];
	sprintf(group, "%s%d", g_Versus_OverlayPrefix, players);
	const unsigned int* const roundRacers = m_roundRacers;
	ToolSceneManager()->SetNewTexture(g_Versus_PlayerCountImages[players], GetBigIconHash(RaceHandler::GetCar(static_cast<int>(roundRacers[round]))));
	for (unsigned int i = 0; i < players; ++i)
	{
		const unsigned int image = g_Versus_PlayerImages[players - 1][i];
		if (image != 0)
		{
			const unsigned int icon = GetBigIconHash(RaceHandler::GetCar(racers[i]));
			ToolSceneManager()->SetNewTexture(image, icon);
		}
	}
	AnnounceRoundAnimHash = Hash(group);
	ToolSceneManager()->PlayObjectAnimByHash(AnnounceRoundAnimHash, Hash("ANIM_IN_START"), Hash("ANIM_ON_END"), PLAYBACK_LINEAR, true);
	// the round's shout
	switch (m_round)
	{
	case 0:
		Announcer::PlayAnnouncerShout(HASH_Versus_Round1, 1, 0, 2000);
		break;
	case 1:
		Announcer::PlayAnnouncerShout(HASH_Versus_Round2, 1, 0, 2000);
		break;
	case 2:
		Announcer::PlayAnnouncerShout(HASH_Versus_Round3, 1, 0, 2000);
		break;
	case 3:
		Announcer::PlayAnnouncerShout(HASH_Versus_Round4, 1, 0, 2000);
		break;
	case 4:
		Announcer::PlayAnnouncerShout(HASH_Versus_Round5, 1, 0, 2000);
		break;
	}
}

void Race_GameTypeVersus::StopAnounceRoundAnim()
{
	if (AnnounceRoundAnimHash != 0)
	{
		ToolSceneManager()->PlayObjectAnimByHash(AnnounceRoundAnimHash, Hash("ANIM_ON_END"), Hash("ANIM_IN_START"), PLAYBACK_LINEAR, true);
	}
}

// announce the round to the players still in (the last five)
void Race_GameTypeVersus::AnnounceRound()
{
	m_state = kState_AnnounceRound;
	m_stateTimer = g_Versus_RoundIntroWaitTime;
	int racers[kMaxAnnounced];
	unsigned int players = 0;
	const int* const eliminated = m_eliminatedRound;
	for (int i = RaceHandler::m_iNumActiveRacers - 1; i >= 0; --i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (eliminated[i] == 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI)
		{
			if (players < kMaxAnnounced)
			{
				racers[players] = i;
			}
			++players;
		}
	}
	StartAnounceRoundAnim(players, racers);
}

unsigned int Race_GameTypeVersus::UpdateMiniMapIcons(HUD::Minimap_Item* items, unsigned int maxItems, unsigned int view)
{
	const unsigned int count = Race_GameTypeBase::UpdateMiniMapIcons(items, maxItems, view);
	if (items != 0)
	{
		const unsigned int* const roundRacers = m_roundRacers;
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			// of the AI racers only the current round's opponent is shown
			if (RaceHandler::GetCar(i)->IsUnderAiControl() && static_cast<unsigned int>(i) != roundRacers[m_round])
			{
				RaceHandler::m_pWorld->m_pMiniMapManager->SetRacerDisplay(view, static_cast<unsigned int>(i), 0);
			}
			else
			{
				RaceHandler::m_pWorld->m_pMiniMapManager->SetRacerDisplay(view, static_cast<unsigned int>(i), 1);
			}
		}
	}
	return count;
}

// the jumbo map shows every racer but the AI ones, except the current round's racer while racing
int Race_GameTypeVersus::GetJumboMapVisibleRacers()
{
	unsigned int visible = 0xFFFFFFFF;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->IsUnderAiControl())
		{
			const bool current = static_cast<unsigned int>(i) == m_roundRacers[m_round];
			if (m_state != kState_Racing || !current)
			{
				visible &= ~(1 << i);
			}
		}
	}
	return static_cast<int>(visible);
}

void Race_GameTypeVersus::ShowRoundCount()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0 &&
			racer->m_view != Racer::kNoView && !racer->IsUnderAiControl())
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_VERSUS_SCORE_SHOW, racer->m_view, 0, 0);
		}
	}
}

void Race_GameTypeVersus::HideRoundCount(int racerIndex)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if ((racerIndex == -1 || racerIndex == i) && racer != 0 && racer->m_view != Racer::kNoView && !racer->IsUnderAiControl())
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_VERSUS_SCORE_HIDE, racer->m_view, 0, 0);
		}
	}
}

void Race_GameTypeVersus::UpdateRoundCount()
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0 &&
			racer->m_view != Racer::kNoView && !racer->IsUnderAiControl())
		{
			const HUD::MsgParam params[2] = { HUD::MsgParam(static_cast<int>(m_round)), HUD::MsgParam(static_cast<int>(g_Versus_RoundLimit)) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_VERSUS_SCORE_SET_OPPONENT, racer->m_view,
				params, 2);
		}
	}
}

void Race_GameTypeVersus::UpdateGameOverCheck()
{
	if (m_state != kState_Racing)
	{
		return;
	}

	// the mode is over once no human racer is left in
	const int* const eliminatedIn = m_eliminatedRound;
	int playersLeft = 0;
	for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer != 0 && !racer->IsUnderAiControl() && eliminatedIn[i] == 0)
		{
			++playersLeft;
		}
	}
	if (playersLeft != 0)
	{
		return;
	}
	SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
}

int Race_GameTypeVersus::GetLeadingLacer()
{
	const int* const eliminatedIn = m_eliminatedRound;
	const RacePosition* position = RaceHandler::m_pRacePositions;
	for (unsigned int i = 0; i < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++i, ++position)
	{
		const int racerIndex = position->m_racer;
		const Racer* const racer = RaceHandler::GetCar(racerIndex);
		if (eliminatedIn[racerIndex] == 0 && !racer->IsUnderAiControl())
		{
			return racerIndex;
		}
	}
	return 0;
}

// the start transform of a racer for a round: on the racing line a distance ahead, raised along the
// track's up axis (rows: up, across, along, position)
SlSimdMath::SlMatrix4 Race_GameTypeVersus::GetRoundStartPos(unsigned int racerIndex, float distance, float height)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	racer->GetPhysPosition();
	using namespace SlSimdMath;
	SlMatrix4 transform;
	SlVec(cXAxis).Store(transform.row[0]);
	SlVec(cYAxis).Store(transform.row[1]);
	SlVec(cZAxis).Store(transform.row[2]);
	SlVec(cWAxis).Store(transform.row[3]);
	NavRacingLineLocation location;
	float along;
	racer->m_lineTracker.GetPointDownRacingLine(distance, &location, &along, 0, 0);
	location.m_across = 0.5f;     // the middle of the track
	const SlVector4 surface = SlVec(location.LocalToWorldSurface()->m_position);
	SlVector4 up;
	SlVector4 dir;
	SlVector4 across;
	location.GetTrackSide(&up);
	location.GetTrackDir(&dir);
	location.GetTrackUp(&across);
	transform.row[1] = across;
	transform.row[2] = dir;
	transform.row[0] = up;
	SlVector4 start = SlVec::Splat(height) * SlVec(up) + SlVec(surface);
	start.W() = 1.0f;
	transform.row[3] = start;
	return transform;
}

// between rounds the racers run at the round's start speed (at least 50); the AI racers' class
// multiplier is a tuning value
float Race_GameTypeVersus::GetVehicleClassMul(Racer* racer, float multiplier)
{
	float scale = 1.0f;
	float speed = g_Versus_StartSpeed[m_round];
	if (speed < 50.0)
	{
		speed = 50.0f;
	}
	if (m_roundInterval != 0)
	{
		racer->m_gameTypeSpeedMul = scale;
		const float metres = static_cast<float>(racer->m_topSpeed * kMphToMetresPerSecond);
		return speed / static_cast<float>(metres / kMphToMetresPerSecond);
	}
	if (racer->IsUnderAiControl())
	{
		scale = g_Versus_AIClassMultiplier;
	}
	return scale * multiplier;
}

bool Race_GameTypeVersus::SetAIControl(Racer* racer, ::eDriveMode mode, bool)
{
	if (m_state != kState_Start)
	{
		const int driveMode = static_cast<int>(mode);
		if (driveMode == ::eDriveMode_Plane)
		{
			racer->m_stateMachine.ReqGoto(StateID_BehaviourAIVersusPlane);
		}
		else if (driveMode == ::eDriveMode_Boat)
		{
			racer->m_stateMachine.ReqGoto(StateID_BehaviourAIVersusBoat);
		}
		else if (driveMode == ::eDriveMode_Car)
		{
			racer->m_stateMachine.ReqGoto(StateID_BehaviourAIVersusCar);
		}
	}
	return true;
}

// collects the AI racers as the rounds' versus racers (repeated round robin over the ten rounds);
// each is parked out of the way, hidden and made a ghost
void Race_GameTypeVersus::InitVersusRacers()
{
	unsigned int found[10];
	unsigned int count = 0;
	m_numVersusRacers = 0;
	for (unsigned int i = 0; i < 10; ++i)
	{
		m_roundRacers[i] = kNoRacer;
		found[i] = kNoRacer;
	}
	const unsigned int racers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int i = 0; i < racers; ++i)
	{
		m_racersInitialised = 1;
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer->IsUnderAiControl())
		{
			found[count] = i;
			++count;
			VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
			if (model != 0)
			{
				SlSimdMath::SlMatrix4 identity;
				SlSimdMath::SlVec(1.0f, 0.0f, 0.0f, 0.0f).Store(identity.row[0]);
				SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f).Store(identity.row[1]);
				SlSimdMath::SlVec(0.0f, 0.0f, 1.0f, 0.0f).Store(identity.row[2]);
				SlSimdMath::SlVec(0.0f, 0.0f, 0.0f, 1.0f).Store(identity.row[3]);
				SlSimdMath::SlVector4 parked;
				SlSimdMath::SlVec(0.0f, 0.0f, -200.0f, 0.0f).Store(parked);
				racer->ResetAtTransform(parked, identity, 1, 1, 0, 0);
				model->Disable(1, 1);
			}
			racer->m_statusController.SetStatus(::status_Ghost, kStatusForever);
		}
	}
	for (unsigned int round = 0; round < 10; ++round)
	{
		m_roundRacers[round] = found[round % count];
	}
	m_numVersusRacers = count;
}

void Race_GameTypeVersus::EnableVersusRacerVisible(unsigned int round)
{
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(m_roundRacers[round]));
	VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
	if (model != 0)
	{
		model->Enable(0, 1);
	}
	const GenHashTable_AnimationHashes reaction = static_cast<GenHashTable_AnimationHashes>(HASH_React_AggressiveRevenge);
	racer->RequestRacerReaction(reaction, 0.0f, 1);
	SeInstanceNode* const entity = racer->GetEntity(::eVehicleType_Current);
	GameEffectParticleSystem* const effect = new (kSpawnAlignment) GameEffectParticleSystem();
	effect->OnInstance(entity, "SeDefinitionParticleSystem_V_SPAWN_01", 0, 1);
	RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
	effect->Start(0.0f);
	effect->m_timeLeft = 2.0f;
	effect->m_spawnTimeEnd = 2.0f;
	SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound("Play_Character_Spawn", 0, 0);
}

// the round's duration, AI count and profile, the time limit and the racers' timers
void Race_GameTypeVersus::SetupRound(unsigned int)
{
	const unsigned int round = m_round;
	if (round >= g_Versus_RoundLimit)
	{
		return;
	}
	g_Versus_RoundTime = g_Versus_RoundDuration[round];
	m_roundNumberAI = static_cast<unsigned int>(g_Versus_RoundNumberAI[round]);
	m_roundAIProfile = static_cast<unsigned int>(g_Versus_RoundAIProfile[round]);
	m_roundStart = RaceHandler::m_RaceTime.m_fTime;
	m_state = kState_SetupRound;
	for (unsigned int i = 0; i < 10; ++i)
	{
		m_racerTimers[i] = g_Versus_RacerTimerStart;
	}
}

// the cameras of every view follow the round's versus racer (intro camera); split screen goes full
// screen with the letter box, and the second screen clones the first
void Race_GameTypeVersus::SetIntroCamera()
{
	Racer* const versus = RaceHandler::GetCar(static_cast<int>(m_roundRacers[m_round]));
	if (versus == 0)
	{
		return;
	}
	GameCamera* const camera = versus->m_pGameCamera;
	camera->SwitchTo(kCamera_Intro);
	camera->Reset();
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const int view = static_cast<int>(RaceHandler::GetCar(i)->m_view);
		if (view >= 0)
		{
			CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
			cameras->SetDefaultGameCameraForViewport(view, static_cast<CameraBase*>(camera));
			cameras->ResetViewportToDefaultCamera(view);
		}
	}
	if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse != 1)
	{
		RaceHandler::SetFullScreen(true);
		ShowSplitLetterBox();
	}
	if (m_cloneSet == 0)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(1);
		m_cloneSet = 1;
	}
}

// every player's view back to its own racer's game camera; split screen leaves the letter box,
// and the second screen stops cloning
void Race_GameTypeVersus::ResetIntroCamera()
{
	bool any = false;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int view = static_cast<int>(racer->m_view);
		GameCamera* const camera = racer->m_pGameCamera;
		if (view < 0 || camera == 0)
		{
			continue;
		}
		any = true;
		CameraManager* const cameras = RaceHandler::m_pWorld->m_pCameraManager;
		racer->SetDefaultGameCamera(0.0f);
		cameras->SetDefaultGameCameraForViewport(view, static_cast<CameraBase*>(camera));
		cameras->ResetViewportToDefaultCamera(view);
		cameras->ShowViewportCamera(static_cast<unsigned int>(view));
	}
	if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse != 1 && any)
	{
		RaceHandler::SetGameViewports();
		ToolSceneManager()->PlayObjectAnimByHash(Hash("HUD_VERSUS_OVERLAY\\LETTERBOX"), HUDHash_ANIM_END, HUDHash_ANIM_START, PLAYBACK_LINEAR, true);
	}
	if (m_cloneSet != 0)
	{
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(0);
		m_cloneSet = 0;
	}
}

void Race_GameTypeVersus::EliminateRacer(unsigned int racerIndex)
{
	m_eliminatedRound[racerIndex] = m_round + 1;

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			RacerMarkers::RacerMarkerService* const markers =
				static_cast<RacerMarkers::RacerMarkerService*>(racer->m_services.GetService(ServiceHash_RACERMARKERSERVICE));
			if (markers != 0)
			{
				markers->m_canTarget[racerIndex] = 0;
			}
		}
	}

	HideRoundTimer(static_cast<int>(racerIndex));
	HideRoundCount(static_cast<int>(racerIndex));
	PlayerEliminated(racerIndex, ::eFinishReason_Eliminated);
}

void Race_GameTypeVersus::SetWinner(unsigned int racerIndex)
{
	++m_wins[racerIndex];

	const GenHashTable_AnimationHashes celebrate = HASH_React_Finish1st;
	RaceHandler::GetCar(static_cast<int>(racerIndex))->RequestRacerReaction(celebrate, 0.0f, 1);
	m_lastWinner = racerIndex;
}

void Race_GameTypeVersus::StartNextRound(unsigned int winner)
{
	m_winnerAnimTimer = RoundWinnerWaitTime;
	m_state = kState_WinnerAnim;

	// the beaten opponent disappears
	Racer* const opponent = RaceHandler::GetCar(static_cast<int>(m_roundRacers[m_round]));
	VehicleModel* const model = opponent->GetVehicleModel(static_cast<::eVehicleTypes>(opponent->GetVehicleModelType()));
	if (model != 0)
	{
		model->Disable(1, 1);
		opponent->m_statusController.SetStatus(::status_Ghost, kStatusForever);
	}

	++m_round;
	if (m_round < g_Versus_RoundLimit)
	{
		StartWinnerAnim(winner);
	}
	m_roundWinner = winner;
	StartRoundInterval();
}

int Race_GameTypeVersus::GetWTCriteria(int racerIndex)
{
	const int* const eliminatedIn = m_eliminatedRound;
	if (racerIndex != -1 && eliminatedIn[racerIndex] != 0)
	{
		return eliminatedIn[racerIndex] - 1;
	}
	return m_round;
}

int Race_GameTypeVersus::IsRacerImmuneInGamMode(unsigned int attacker, unsigned int victim)
{
	// in split screen the human players cannot hit each other
	if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse > 1)
	{
		const Racer* const first = RaceHandler::GetCar(static_cast<int>(attacker));
		const Racer* const second = RaceHandler::GetCar(static_cast<int>(victim));
		if (first != 0 && second != 0 && !first->IsUnderAiControl() && !second->IsUnderAiControl())
		{
			return 1;
		}
	}
	return 0;
}
void Race_GameTypeVersus::ResetState()
{
	m_roundStart = RaceHandler::m_RaceTime.m_fTime;
	m_round = 0;
	m_state = kState_Start;
	m_lastTimeRemaining = 0.0f;
	m_leader = 0;
	m_racersInitialised = 0;
	m_gameOverSent = 0;
	m_unknown1A0 = 0;
	m_trackCurrent = 0;
	m_allRoundsOvertaken = 1;
	m_overtakeScored = 0;
	m_unknown240 = 1;
	m_finished = 0;
	m_roundAnnounced = 0;
	m_roundInterval = 0;
	m_tutorialShown = 0;
	m_countdownGone = 0;
	m_roundWinner = 0xFFFFFFFF;
	m_unknown19C = 0xFFFFFFFF;

	int* const eliminatedIn = m_eliminatedRound;
	float* const roundValues = m_behindTimers;
	unsigned int* const wins = m_wins;
	for (int i = 0; i < 10; ++i)
	{
		roundValues[i] = 0.0f;
		eliminatedIn[i] = 0;
		wins[i] = 0;
	}

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		racer->m_statusController.ClearStatus(::status_Shield);
		racer->m_statusController.ClearStatus(::status_Eliminated);
		if (racer->m_view != Racer::kNoView)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_LETTERBOX_HIDE_NOW, racer->m_view, 0, 0);
		}
	}

	HideAllEliminatedSwipes();
	m_lastWinner = 0;
	ResetIntroCamera();
	HideRoundTimer(-1);
	KillWinnerAnim();

	ToolSceneManager()->PlayObjectAnimByHash(Hash("COUNTDOWN\\GO_GROUP"), Hash("GO_ANIM_OFF_END"), Hash("GO_ANIM_OFF_END"), PLAYBACK_LINEAR, true);
}

void Race_GameTypeVersus::Completed(int)
{
	if (m_allRoundsOvertaken != 0 && RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0)
	{
		Racer* const car = RaceHandler::m_ppCar[0];
		if (car != 0)
		{
			// every round was won by an overtake
			car->HandleScoringMessage(HASH_Score_EndingVersusPerfectwin, 0, 1);
		}
	}
	HideRoundCount(-1);
	HideRoundTimer(-1);
	m_gameOverSent = 1;
}

void Race_GameTypeVersus::UpdateWaitShowRacer(float dt)
{
	if (m_stateTimer > 0.0f)
	{
		m_stateTimer -= dt;
		return;
	}
	EnableVersusRacerVisible(m_round);
	m_stateTimer = g_Versus_RoundIntroWaitTime;
	m_state = kState_AnnounceRound;
}

void Race_GameTypeVersus::UpdateWaitRevealRacer(float dt)
{
	if (m_stateTimer > 0.0f)
	{
		m_stateTimer -= dt;
		return;
	}
	m_stateTimer = 2.0f;
	EnableVersusRacerVisible(m_round);
	m_state = kState_WaitSetupRound;
}

void Race_GameTypeVersus::UpdateWaitSetupRound(float dt)
{
	if (m_stateTimer > 0.0f)
	{
		m_stateTimer -= dt;
		return;
	}
	m_state = kState_SetupRound;
	SetupRound(m_round);
	ResetIntroCamera();
}

// the first round: the round interval starts and the round count shows round one
void Race_GameTypeVersus::StartFirstRound()
{
	StartRoundInterval();
	m_trackCurrent = 1;
	HideRoundTimer(-1);
	HideRoundCount(-1);
	UpdateRoundCount();
}

void Race_GameTypeVersus::UpdateWaitWarp(float deltaTime)
{
	if (m_stateTimer > 0.0f)
	{
		m_stateTimer -= deltaTime;
		return;
	}

	StartGoAnim();
	ShowRoundCount();
	UpdateRoundCount();
	m_state = kState_Racing;
	EndRoundInterval();
	ShowRoundTimer();

	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		m_behindTimers[i] = 0.0f;
	}
}

// the start state: at the start line the first round (once) and the announcement
void Race_GameTypeVersus::UpdateStart(float)
{
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		if (m_trackCurrent == 0)
		{
			StartFirstRound();
		}
		AnnounceRound();
		m_roundAnnounced = 1;
		return;
	}
	HideRoundTimer(-1);
	HideRoundCount(-1);
	m_roundAnnounced = 1;
}

// the winner's picture goes once its time is up, then the next round is announced
void Race_GameTypeVersus::StopWinnerAnim(float dt)
{
	if (m_winnerAnimTimer > 0.0f)
	{
		m_winnerAnimTimer -= dt;
	}
	if (m_winnerAnimTimer <= 0.0f)
	{
		ToolSceneManager()->PlayObjectAnimByHash(Hash("VERSUS_OVERLAY_SCREENS\\RESULT"), Hash("KEYFRAME_1"), Hash("KEYFRAME_0"), PLAYBACK_LINEAR, true);
		AnnounceRound();
	}
}

float Race_GameTypeVersus::GetCurrentTrackDist(Racer* racer)
{
	Track* const track = RaceHandler::m_pTrack;
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	const unsigned int driveMode = static_cast<unsigned int>(racer->m_driveMode);
	const float racerDistance = racer->m_lineTracker.GetTrackDist();

	// the distance from the start line, wrapped into the lap
	float distance = racerDistance - track->GetStartlineTrackDist(driveMode, 0);
	if (trackLength > 0.0f)
	{
		while (distance < 0.0f)
		{
			distance += trackLength;
		}
	}
	return distance;
}

float Race_GameTypeVersus::GetNormalisedTrackDist(Racer* racer, float reference)
{
	const float trackLength = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	float difference = GetCurrentTrackDist(racer) - reference;
	if (difference < -(trackLength * 0.5f))
	{
		difference = trackLength + difference;
	}
	if (trackLength * 0.5f < difference)
	{
		difference -= trackLength;
	}
	return difference;
}

// 0x0076A780: forwards to Race_GameTypeVersus::InitVersusRacers (0x007698E0)
void Race_GameTypeVersus::OnPostResetEverything()
{
	this->::Race_GameTypeVersus::InitVersusRacers();
}

int Race_GameTypeVersus::GetJumboMapNumRacers()
{
	return 0;
}

// 0x0077AE30 folded on PC with Race_GameTypeAllStarsMechanic::LoadedInit
void Race_GameTypeVersus::LoadedInit()
{
	this->::Race_GameTypeBase::LoadedInit();
}

void Race_GameTypeVersus::StartSetupLoad()
{
	Race_GameTypeBase::m_GameModeResourcesReload.AddResource(SlStringT<char>(SetupSpreadsheet));
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>(g_Race_GameTypeVersus_overlayPackage), ::eResourceType_SumoTool, false);
	Race_GameTypeBase::m_GameModeResources.AddResource(SlStringT<char>("Versus.bnk"), ::eResourceType_SoundBank, false);
}

void Race_GameTypeVersus::SetupLoadInit()
{
	ExcelData excel;
	void* const data = Race_GameTypeBase::m_GameModeResourcesReload.GetResourceData(SlStringT<char>(SetupSpreadsheet));
	if (data != 0)
	{
		const char* sheet = "Versus_1_Tuning";
		const int event = GetWTEventId();
		if (event != -1)
		{
			sheet = GameDatabase::m_pWTEventsInfo[event].m_modeSetupSheet;
		}
		const unsigned int difficulty = static_cast<unsigned int>(GetWtEventDiff());
		excel.InitHashes();
		excel.m_base = static_cast<ExcelDataHeader*>(data);
		excel.FixupData();
		PopulateSetup(&excel, sheet, difficulty);
		ResetState();
	}
	Race_GameTypeTrackBase::SetupLoadInit();
}

// no round racers yet, the first round's settings
void Race_GameTypeVersus::Init()
{
	for (unsigned int round = 0; round < 10; ++round)
	{
		m_roundRacers[round] = kNoRacer;
	}
	m_nodeRef = 0;
	g_Versus_RoundTime = g_Versus_RoundDuration[0];
	m_roundNumberAI = static_cast<unsigned int>(g_Versus_RoundNumberAI[0]);
	m_roundAIProfile = static_cast<unsigned int>(g_Versus_RoundAIProfile[0]);
	m_leadTimerDuration = 0.0f;
	m_dualTimerDuration = 0.0f;
	ResetState();
}

void Race_GameTypeVersus::Reset()
{
	Race_GameTypeBase::Reset();
	ResetState();
}

// the places: racers still in by distance relative to the round's versus racer (when it is tracked),
// knocked out racers behind by round; the score of place n is 100 - n
void Race_GameTypeVersus::UpdateCurrentPositions(RacePosition* positions)
{
	Racer* const versus = RaceHandler::GetCar(static_cast<int>(m_roundRacers[m_round]));
	if (versus == 0)
	{
		return;
	}
	const float versusDistance = GetCurrentTrackDist(versus);
	if (positions == 0)
	{
		return;
	}
	VersusPosition places[10];
	const int racers = RaceHandler::m_iNumActiveRacers;
	int count = 0;
	for (int i = 0; i < racers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		const bool current = m_trackCurrent != 0 && static_cast<unsigned int>(i) == m_roundRacers[m_round];
		float distance = versusDistance;
		if (racer->IsUnderAiControl() && !current)
		{
			places[i].m_eliminated = 1;
			distance = 0.0f;
		}
		else
		{
			if (!current)
			{
				distance = versusDistance + GetNormalisedTrackDist(racer, versusDistance);
			}
			places[i].m_eliminated = m_eliminatedRound[i];
		}
		++count;
		places[i].m_distance = distance;
		places[i].m_racer = static_cast<unsigned int>(i);
	}
	qsort(places, count, sizeof(VersusPosition), CompareVersusPositions);
	for (int place = 0; place < count; ++place)
	{
		positions[place].m_racer = static_cast<int>(places[place].m_racer);
		positions[place].m_key = 100.0f - static_cast<float>(place);
	}
	for (int place = 0; place < count; ++place)
	{
		Racer* const racer = RaceHandler::GetCar(positions[place].m_racer);
		if (racer != 0 && racer->m_pRacerStats != 0)
		{
			racer->m_pRacerStats->m_position = place;
		}
	}
}

void Race_GameTypeVersus::OnNetMessage_RaceModeEvent(int racerIndex, int event, int value, int extra)
{
	switch (event)
	{
	case ::eRaceModeEvent_GameWon:
		Completed(racerIndex);
		break;
	case kModeEvent_NextRound:
		StartNextRound(static_cast<unsigned int>(racerIndex));
		break;
	case kModeEvent_SetWinner:
		SetWinner(static_cast<unsigned int>(racerIndex));
		break;
	case kModeEvent_Eliminate:
		EliminateRacer(static_cast<unsigned int>(racerIndex));
		break;
	default:
		break;
	}
	Race_GameTypeBase::OnNetMessage_RaceModeEvent(racerIndex, event, value, extra);
}

void Race_GameTypeVersus::UpdateRoundTimer()
{
	float remaining = (m_roundStart + g_Versus_RoundTime) - RaceHandler::m_RaceTime.m_fTime;
	if (remaining < 0.0f)
	{
		remaining = 0.0f;
	}
	const unsigned int leaderIndex = m_roundRacers[m_round];
	Racer* const leader = RaceHandler::GetCar(static_cast<int>(leaderIndex));
	if (m_state != kState_Racing)
	{
		return;
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->IsUnderAiControl())
		{
			continue;
		}
		const float roundTime = g_Versus_RoundTime;
		float ahead = GetNormalisedTrackDist(racer, GetCurrentTrackDist(leader));
		HUD::MsgParam colour(static_cast<int>(kColour_Ahead));
		if (!(ahead < 0.0f))
		{
			::User* const user = racer->m_pUser;
			if (racer->IsLocallyControlled() && user != 0 &&
				user->HasPassedTutorial(TUTORIAL_VERSUS_BEAT_PLAYER) == 0 && user->m_tutorialShown == -1)
			{
				user->ActivateTutorial(TUTORIAL_VERSUS_BEAT_PLAYER, 6.0f, 1);
			}
		}
		else
		{
			colour.m_int = kColour_Behind;
		}
		const unsigned int view = racer->m_view;
		if (view != Racer::kNoView)
		{
			const HUD::MsgParam timer[4] = { HUD::MsgParam(remaining), HUD::MsgParam(roundTime), HUD::MsgParam(1), HUD::MsgParam(HUD::TimerFormat_Floor) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_SIZE, view, timer, 4);
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_TIMER_SET_RGB, view, &colour, 1);
			const HUD::MsgParam leaderParams[3] = { HUD::MsgParam(0), HUD::MsgParam(static_cast<int>(leaderIndex)), HUD::MsgParam(0) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_VERSUS_BAR_SET_RACER_INFO, view, leaderParams, 3);
		}
		ahead = ahead / g_Versus_OvertakeScoreDistance;
		for (int j = 0; j < RaceHandler::m_iNumActiveRacers; ++j)
		{
			const Racer* const other = RaceHandler::GetCar(j);
			if (other == 0 || other->IsUnderAiControl() || other->m_view == Racer::kNoView)
			{
				continue;
			}
			if ((racer->m_statusController.m_activeStatusMask & ::status_Eliminated) != 0)
			{
				ahead = 1000.0f;
			}
			const HUD::MsgParam params[3] = { HUD::MsgParam(i + 1), HUD::MsgParam(i), HUD::MsgParam(ahead) };
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_VERSUS_BAR_SET_RACER_INFO, other->m_view, params, 3);
		}
	}
	const float previous = m_lastTimeRemaining;
	m_lastTimeRemaining = remaining;
	int tick;
	if (remaining <= 6.0f)
	{
		tick = 3;
	}
	else if (remaining <= 11.0f)
	{
		tick = 2;
	}
	else
	{
		return;
	}
	if (static_cast<float>(floor(remaining)) != static_cast<float>(floor(previous)))
	{
		if (tick == 2)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT, 0, 0, 0);
			return;
		}
		RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SOUND_TIMER_COUNT_FINAL, 0, 0, 0);
	}
}

unsigned char Race_GameTypeVersus::EliminateLastRacer()
{
	const float versusDistance = GetCurrentTrackDist(RaceHandler::GetCar(static_cast<int>(m_roundRacers[m_round])));
	const int leaderIndex = GetLeadingLacer();
	Racer* const leader = RaceHandler::GetCar(leaderIndex);
	unsigned char won = 1;
	const char* sound;
	if (GetNormalisedTrackDist(leader, versusDistance) > 0.0f)
	{
		if (!Network_IsNetworkGame() || Network_AmIHost())
		{
			SendNetMessage_RaceModeEvent(leaderIndex, kModeEvent_SetWinner, 0, 0);
		}
		sound = 0;
		if (m_round >= g_Versus_RoundLimit - 1)
		{
			SlDebugPrintfNoLevel("Adding Racer %u finisher. EliminateLastRacer().\n", static_cast<unsigned int>(leader->m_index));
			RaceHandler::AddFinisher(leader->m_index, ::eFinishReason_Finished);
			m_finished = 1;
		}
		else
		{
			leader->HandleScoringMessage(HASH_Score_VsBeatai, 0, 1);
			sound = "Play_Success";
		}
	}
	else
	{
		if (!Network_IsNetworkGame() || Network_AmIHost())
		{
			SendNetMessage_RaceModeEvent(leaderIndex, kModeEvent_Eliminate, 0, 0);
		}
		won = 0;
		sound = "Play_Fail";
	}
	if (sound != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(sound, 0, 0);
	}
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (m_eliminatedRound[i] != 0 || i == leaderIndex || racer->IsUnderAiControl())
		{
			continue;
		}
		if (GetNormalisedTrackDist(racer, versusDistance) < 0.0f)
		{
			if (!Network_IsNetworkGame() || Network_AmIHost())
			{
				SendNetMessage_RaceModeEvent(i, kModeEvent_Eliminate, 0, 0);
			}
		}
		else if (m_round >= g_Versus_RoundLimit - 1)
		{
			SlDebugPrintfNoLevel("Adding Racer %u finisher. EliminateLastRacer().\n", static_cast<unsigned int>(racer->m_index));
			RaceHandler::AddFinisher(racer->m_index, ::eFinishReason_Finished);
		}
	}
	return static_cast<unsigned char>(m_round < g_Versus_RoundLimit - 1 ? won : 0);
}

bool Race_GameTypeVersus::TriggerNextRound()
{
	const float timeLeft = (m_roundStart + g_Versus_RoundTime) - RaceHandler::m_RaceTime.m_fTime;

	const int leaderIndex = GetLeadingLacer();
	Racer* const leader = RaceHandler::GetCar(leaderIndex);
	if (!leader->IsUnderAiControl())
	{
		// the leading player is far enough ahead of the round's opponent, for long enough
		Racer* const opponent = RaceHandler::GetCar(static_cast<int>(m_roundRacers[m_round]));
		const float lead = GetNormalisedTrackDist(leader, GetCurrentTrackDist(opponent));
		if (lead > g_Versus_OvertakeScoreDistance &&
			m_behindTimers[leaderIndex] > g_Versus_OvertakeScoreTime && m_overtakeScored == 0)
		{
			m_overtakeScored = 1;
			leader->HandleScoringMessage(HASH_Score_VsDominated, 0, 1);
		}
	}

	if (m_overtakeScored == 0 && !(timeLeft <= 0.0f))
	{
		return 0;
	}
	if (m_overtakeScored == 0)
	{
		// out of time: no perfect run any more
		m_allRoundsOvertaken = 0;
	}

	m_roundResults[m_round] = m_overtakeScored == 1;
	m_overtakeScored = 0;

	if (EliminateLastRacer() != 0)
	{
		return 1;
	}

	if (m_gameOverSent == 0)
	{
		if (!leader->IsUnderAiControl())
		{
			++m_round;
		}
		SendNetMessage_RaceModeEvent(0, ::eRaceModeEvent_GameWon, 0, 0);
	}
	m_state = kState_Over;
	return 0;
}

// Racing (state 8): each player not eliminated is timed while far enough behind the round racer
// (by the normalised track distance) and is knocked out once the time passes the limit; ahead
// of it (past the distance) the time keeps running, level with it the time resets. The leader's
// place is kept; when the round is over the next one starts. Two seconds into the round
// the countdown goes and the players' frozen status clears.
void Race_GameTypeVersus::UpdateRacing(float dt)
{
	const float versusDistance = GetCurrentTrackDist(RaceHandler::GetCar(static_cast<int>(m_roundRacers[m_round])));
	const unsigned int racers = static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers);
	for (unsigned int i = 0; i < racers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(static_cast<int>(i));
		if (racer->IsUnderAiControl())
		{
			continue;
		}
		const StateBase* const state = racer->m_stateMachine.m_pCurrent;
		if (state == 0 || state->m_id != StateID_BehaviourHuman)
		{
			racer->SwitchToHumanControl();
		}
		if (m_eliminatedRound[i] != 0)
		{
			continue;
		}
		const float distance = GetNormalisedTrackDist(racer, versusDistance);
		float& timer = m_behindTimers[i];
		if (distance < -g_Versus_OvertakeScoreDistance)
		{
			timer += dt;
			if (timer > g_Versus_OvertakeScoreTime && (!Network_IsNetworkGame() || Network_AmIHost()))
			{
				SendNetMessage_RaceModeEvent(static_cast<int>(i), kModeEvent_Eliminate, 0, 0);
			}
		}
		else
		{
			timer = distance > g_Versus_OvertakeScoreDistance ? timer + dt : 0.0f;
		}
	}
	Racer* const leader = RaceHandler::GetCar(GetLeadingLacer());
	const unsigned int place = static_cast<unsigned int>(leader->m_pRacerStats->m_currentLap);
	if (TriggerNextRound())
	{
		HideRoundTimer(-1);
		HideRoundCount(-1);
		const unsigned int id = static_cast<unsigned int>(leader->m_index);
		if (!Network_IsNetworkGame() || Network_AmIHost())
		{
			SendNetMessage_RaceModeEvent(static_cast<int>(id), kModeEvent_NextRound, 0, 0);
		}
	}
	m_leader = place;
	const float elapsed = RaceHandler::m_RaceTime.m_fTime - m_roundStart;
	if (m_countdownGone != 0 || !(elapsed > 2.0f))
	{
		return;
	}
	m_countdownGone = 1;
	if (ToolSceneManager()->IsSceneCreated(Hash("COUNTDOWN")) != 0)
	{
		ToolSceneManager()->KillScene(Hash("COUNTDOWN"));
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(0, 0xFFFFFFFF);
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0)
		{
			continue;
		}
		const int view = static_cast<int>(racer->m_view);
		if (view >= 0 && (racer->m_statusController.m_activeStatusMask & ::status_Eliminated) != 0)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_ELIMINATED_SHOW, static_cast<unsigned int>(view), 0, 0);
		}
		racer->m_statusController.ClearStatus(::status_Shield);
	}
}

void Race_GameTypeVersus::ResetHumanTrackPositions()
{
	if (m_round == 0)
	{
		return;
	}
	const unsigned int leaderIndex = static_cast<unsigned int>(GetLeadingLacer());
	Se_TPointerArray<SeManagedNode > locators;
	SeLocatorManager::ms_pSE_RTTI_SINGLETON->FindInstancesByTagPrefix("VersusRoundLocator", locators);
	const unsigned int count = locators.GetSize();

	// the players still in (other than the round racer): odd or even
	unsigned int players = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (!racer->IsUnderAiControl() && static_cast<unsigned int>(i) != m_roundRacers[m_round] && m_eliminatedRound[i] == 0)
		{
			++players;
		}
	}
	const unsigned int pattern = (players & 1) != 0;

	SlSimdMath::SlMatrix4 slots[kStartSlots];
	int found = -1;
	int water = 0;
	float radius = 400.0f;
	const SlSimdMath::SlVec radiusSquared = _mm_load_ss(&radius);
	float along = static_cast<float>(kSearchStep + 0.0f);
	// the lateral offsets of the start slots, by the parity of the players
	const float offsets[2][kStartSlots] = { { 3.0f, -3.0f, 8.0f, -8.0f, -10.0f },{ 0.0f, 6.0f, -6.0f, 10.0f, -10.0f } };
	do
	{
		if (!(along < kSearchEnd))
		{
			break;
		}
		const SlSimdMath::SlMatrix4 sample = GetRoundStartPos(leaderIndex, along + 0.0f, offsets[pattern][0]);
		for (unsigned int i = 0; i < count; ++i)
		{
			const SeInstanceTransformNode* const locator = i < locators.GetSize() ? static_cast<SeInstanceTransformNode*>(locators[i]) : 0;
			const SlSimdMath::SlVec d = SlSimdMath::SlVec(locator->m_world.row[3]) - sample.row[3];
			if (radiusSquared.X() > SlSimdMath::Dot3(d, d).X())
			{
				found = static_cast<int>(i);
				SlSimdMath::SlMat(sample).Store(slots[0]);
				SlSimdMath::SlMat(GetRoundStartPos(leaderIndex, static_cast<float>(along - kSlotSpacing), offsets[pattern][1])).Store(slots[1]);
				SlSimdMath::SlMat(GetRoundStartPos(leaderIndex, static_cast<float>(along - kSlotSpacing * 2.0f), offsets[pattern][2])).Store(slots[2]);
				SlSimdMath::SlMat(GetRoundStartPos(leaderIndex, static_cast<float>(along - kSlotSpacing * 3.0f), offsets[pattern][3])).Store(slots[3]);
				SlSimdMath::SlMat(GetRoundStartPos(leaderIndex, static_cast<float>(along - kSlotSpacing * 4.0f), offsets[pattern][4])).Store(slots[4]);
				const char* tag = locator->m_pTag;
				if (tag == 0)
				{
					tag = "NoTag";
				}
				if (strstr(tag, "Water") != 0)
				{
					water = 1;
				}
				break;
			}
		}
		along = static_cast<float>(along + kSearchStep);
	} while (found < 0);

	if (found >= 0)
	{
		unsigned int slot = 0;
		const int racers = RaceHandler::m_iNumActiveRacers;
		for (int place = 0; place < racers; ++place)
		{
			Racer* const racer = RaceHandler::GetCar(RaceHandler::m_pRacePositions[place].m_racer);
			const unsigned int id = static_cast<unsigned int>(racer->m_index);
			if (racer->IsUnderAiControl() || id == m_roundRacers[m_round] || m_eliminatedRound[id] != 0)
			{
				continue;
			}
			SlSimdMath::SlMatrix4R transform;
			SlSimdMath::SlMat(slots[slot]).Store(transform);
			const SlSimdMath::SlVector4 position = SlSimdMath::SlVec(slots[slot].row[3]);
			racer->ResetAtTransform(position, transform.AsMatrix4(), 1, 1, 0, 0);
			float speed = static_cast<float>(g_Versus_StartSpeed[m_round] * kStartSpeedBoost);
			if (speed < kMinStartSpeed)
			{
				speed = static_cast<float>(kMinStartSpeed);
			}
			const float metres = speed * kMphToMetresF;
			const SlSimdMath::SlVector4 velocity = SlSimdMath::SlVec(transform.row[2]) * SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_load_ss(&metres)));
			racer->SetLinVelocity(velocity);
			racer->ForceVehicleTransform(static_cast<::eDriveMode>(water != 0 ? 2 : 0), 0);
			++slot;
		}
	}
}

Race_GameTypeVersus::Race_GameTypeVersus()
{
	m_pText = new CSizedStringGen(10);
	m_overlayCreated = 0;
	m_unknown23F = 0;
	m_pDisplayList = 0;
	m_cloneSet = 0;
}

Race_GameTypeVersus::~Race_GameTypeVersus()
{
	if (m_pText != 0)
	{
		delete m_pText;
		m_pText = 0;
	}
	if (ToolSceneManager()->IsSceneCreated(Hash("COUNTDOWN")) != 0)
	{
		ToolSceneManager()->KillScene(Hash("COUNTDOWN"));
	}
	if (ToolSceneManager()->IsSceneCreated(Hash("VERSUS_OVERLAY_SCREENS")) != 0)
	{
		ToolSceneManager()->KillScene(Hash("VERSUS_OVERLAY_SCREENS"));
	}
	if (ToolSceneManager()->IsSceneCreated(Hash("HUD_VERSUS_OVERLAY")) != 0)
	{
		ToolSceneManager()->KillScene(Hash("HUD_VERSUS_OVERLAY"));
	}
	m_nodeRef = 0;
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(0, 0xFFFFFFFF);
	SePtr<HUD::DisplayListNode >& displayList = m_pDisplayList;
	if (displayList.Get() != 0)
	{
		displayList->RemoveDisplayList();
		displayList = 0;
	}
}

::eDriveMode Race_GameTypeVersus::HandlePreRoundEvents(unsigned int leaderIndex, unsigned int racerIndex, float distance)
{
	const Racer* const leader = RaceHandler::GetCar(static_cast<int>(leaderIndex));
	const Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	if (leader == 0 || racer == 0)
	{
		return ::eDriveMode_Car;
	}
	// the transform gates
	SeManagerBase* const manager = TriggerPhantomManager::ms_pSE_RTTI_SINGLETON;
	manager->m_instanceLock.Lock();
	++manager->m_instanceWalks;
	const TriggerPhantomInstanceNode* gates[kMaxGates];
	int gateModes[kMaxGates];
	unsigned int count = 0;
	for (SeManagedNodeMap::const_iterator tree = manager->m_pInstances->begin(); tree != manager->m_pInstances->end(); ++tree)
	{
		const TriggerPhantomInstanceNode* const phantom = static_cast<const TriggerPhantomInstanceNode*>(tree->second);
		const SE_RTTI* const rtti = phantom->GetSE_RTTIPtr();
		if (!rtti->IsA(TriggerPhantomInstanceNode::m_SE_RTTI))
		{
			continue;
		}
		for (unsigned int group = 0; group < 2; ++group)
		{
			for (unsigned int slot = 0; slot < 4 && count < kMaxGates; ++slot)
			{
				const unsigned int event = phantom->m_messageHashes[group * 4 + slot];
				if (event == HASH_TransformPlane)
				{
					gateModes[count] = ::eDriveMode_Plane;
				}
				else if (event == HASH_TransformBoat)
				{
					gateModes[count] = ::eDriveMode_Boat;
				}
				else if (event == HASH_TransformCar)
				{
					gateModes[count] = ::eDriveMode_Car;
				}
				else
				{
					continue;
				}
				gates[count] = phantom;
				++count;
			}
		}
	}
	--manager->m_instanceWalks;
	manager->m_instanceLock.Unlock();

	// along the path from the leader
	int mode = leader->m_driveMode;
	const float step = static_cast<float>(distance / kPathSteps);
	SlSimdMath::SlVector4 previous(GetRoundStartPos(leaderIndex, 0.0f, 0.0f).row[3]);
	for (float along = step + 0.0f; along < distance; along += step)
	{
		const SlSimdMath::SlVec position(GetRoundStartPos(leaderIndex, along, 0.0f).row[3]);
		const SlSimdMath::SlVec moved = position - SlSimdMath::SlVec(previous);
		for (unsigned int i = 0; i < count; ++i)
		{
			if (SlSimdMath::Dot3(SlSimdMath::SlVec(gates[i]->m_local.row[2]), moved).X() > kGateCrossing)
			{
				if (SlSimdMath::LengthSq3(SlSimdMath::SlVec(gates[i]->m_local.row[3]) - position).X() < kGateRadiusSquared)
				{
					mode = gateModes[i];
				}
			}
		}
		previous = position;
	}
	return static_cast<::eDriveMode>(mode);
}

void Race_GameTypeVersus::EnableVersusRacer(unsigned int round)
{
	const float startDistance = g_Versus_StartDistance[m_round];
	const SlSimdMath::SlMatrix4 start = GetRoundStartPos(static_cast<unsigned int>(GetLeadingLacer()), startDistance, 0.0f);
	const SlSimdMath::SlVector4 position = start.row[3];
	const int leaderIndex = GetLeadingLacer();
	Racer* const leader = RaceHandler::GetCar(leaderIndex);
	const SlSimdMath::SlVector4 velocity = leader->GetLinVelocity();
	float speed;
	_mm_store_ss(&speed, SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(velocity))).m);
	const unsigned int racerIndex = m_roundRacers[round];
	Racer* const racer = RaceHandler::GetCar(static_cast<int>(racerIndex));
	const ::eDriveMode mode = HandlePreRoundEvents(static_cast<unsigned int>(leaderIndex), racerIndex, g_Versus_StartDistance[m_round]);
	racer->ForceVehicleTransform(mode, 0);
	racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
	racer->m_statusController.ClearStatus(::status_Ghost);
	SetAIControl(racer, mode, true);
	racer->ResetAtTransform(position, start, 1, 1, 0, 0);
	SlSimdMath::SlVector4 velocityOut;
	// the start speed is clamped to the leader's speed, which is the same value (the compare is kept after ResetAtTransform)
	float startSpeed = speed;
	if (startSpeed > speed)
	{
		startSpeed = speed;
	}
	(SlSimdMath::SlVec::Splat(startSpeed) * SlSimdMath::SlVec(start.row[2])).Store(velocityOut);
	racer->SetLinVelocity(velocityOut);
	racer->m_pRacerStats->SetCurrentLap(leader->m_pRacerStats->m_currentLap, 1);
	VehicleModel* const model = racer->GetVehicleModel(static_cast<::eVehicleTypes>(racer->GetVehicleModelType()));
	if (model != 0)
	{
		model->Enable(1, 0);
		model->Disable(0, 1);
	}
}
void Race_GameTypeVersus::UpdateAnounceRound(float deltaTime)
{
	if (m_stateTimer > 0.0f)
	{
		m_stateTimer -= deltaTime;
		return;
	}

	m_state = kState_WaitRevealRacer;
	ResetHumanTrackPositions();
	EnableVersusRacer(m_round);
	m_stateTimer = 1.0f;
	SetIntroCamera();
	StopAnounceRoundAnim();
}

// the overlay scenes (once), the HUD hidden between rounds, then the state's step
void Race_GameTypeVersus::ModeUpdate(float dt)
{
	if (m_overlayCreated == 0)
	{
		const unsigned int renderList = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
		m_overlayCreated = static_cast<char>(ToolSceneManager()->CreateScene(Hash("VERSUS_OVERLAY_SCREENS"), true, renderList));
		if (g_GameConfig.m_secondaryScreenUser >= 0)
		{
			SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(1, renderList);
		}
		SePtr<HUD::DisplayListNode >& displayList = m_pDisplayList;
		displayList = SeCreateNode<HUD::DisplayListNode>();
		displayList->CreateDisplayList("versusoverlay", 0, 1);
		const unsigned int overlayList = displayList->m_renderList;
		ToolSceneManager()->CreateScene(Hash("HUD_VERSUS_OVERLAY"), true, overlayList);
	}
	if (m_roundInterval != 0)
	{
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			const Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0 && racer->m_view != Racer::kNoView &&
				(racer->m_statusController.m_activeStatusMask & ::status_Eliminated) == 0)
			{
				RaceHandler::m_pWorld->m_pHUDManager->m_instances[static_cast<int>(racer->m_view)]->HideElements(0xFFFFFFFF);
			}
		}
		if (RaceHandler::m_pWorld->m_pCameraManager->m_numViewsInUse == 1)
		{
			RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_LETTERBOX_SHOW_NOW, 0, 0, 0);
		}
	}
	Race_GameTypeTrackBase::ModeUpdate(dt);
	if (m_racersInitialised == 0)
	{
		InitVersusRacers();
	}
	RaceHandler::m_pWorld->m_pHUDManager->HideHudElements(2);
	RaceHandler::m_pWorld->m_pHUDManager->HideHudElements(8);
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Racing)
	{
		UpdateRoundTimer();
	}
	if (m_gameOverSent != 0)
	{
		return;
	}
	switch (m_state)
	{
	case kState_Start:
		UpdateStart(dt);
		return;
	case kState_WaitShowRacer:
		UpdateWaitShowRacer(dt);
		return;
	case kState_WaitRevealRacer:
		UpdateWaitRevealRacer(dt);
		return;
	case kState_WaitSetupRound:
		UpdateWaitSetupRound(dt);
		return;
	case kState_AnnounceRound:
		UpdateAnounceRound(dt);
		return;
	case kState_SetupRound:
		m_stateTimer = g_Versus_RoundWarpWaitTime;
		m_state = kState_WaitWarp;
		return;
	case kState_WaitWarp:
		UpdateWaitWarp(dt);
		return;
	case kState_WinnerAnim:
		StopWinnerAnim(dt);
		return;
	case kState_Racing:
		UpdateRacing(dt);
		return;
	case kState_Over:  // nothing more to do
		return;
	}
}
