// The race itself. Entering starts the race (MSG_RACE_START, the viewports, RaceHandler::StartRace),
// shows the HUD unless the game manager hides it, sets the engine kill switches and the race mixing
// state, starts recording or playing the network replay (the game config's replay mode:
// EReplayMode_Recording / EReplayMode_Playing)
// and, when the config forces the race complete (a test option), ends it straight away (StateID_ManageRaceEnd,
// the race end). Every update runs the race bookkeeping (BaseUpdate), removes the countdown scene
// once its GO group has finished, and goes to the race end when the time is up (a time limit is
// set and the race time has reached it), the result is decided or anybody has finished. Leaving
// removes the countdown, saves a replay being recorded and stops cloning the HUD to the second
// screen. BaseUpdate also runs the on-screen steering stick of each racer using the tablet's
// alternative control: a touch places it, a steering button moves its knob, and a stick left
// alone goes back to its default place.
#include "Libraries/SeSumoTool/SumoTool/Siff/ObjectEntry.h"
#include "ToolSceneManager.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneEntry.h"
#include "ControlScheme.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "GameConfig.h"
#include "GameManager.h"
#include "GameStatePlayGame.h"
#include "MessageManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "RaceNetReplay.h"
#include "RaceNetworkManager.h"
#include "Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SecondaryScreenManager.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlTouchPad.h"
#include "User.h"
#include "World.h"
#include "HUDManager.h"
#include "HUDObjectNames.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "SlInput/Common/SlTouchPad.inl"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <float.h>
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	// The steering stick's messages to the view's HUD. Their parameters are arrays of values or of pointers.

	const float kSteeringResetSeconds = 0.75f;
	const double kKnobReach = 0.75;
	const double kTouchUnits = 1000.0;
	const double kQuarterTurn = 1.5707964f;
}

void GameState_PlayGame::OnEnter()
{
	SeTickRate::g_statRace = 2;  // not in the original game: the self-test log's race state (racing)
	::MessageManager::Send(MSG_RACE_START, 0, 0, 4, 1);
	m_resultState = 0;
	m_startTimeLimit = 60.0f;
	m_timeLimit = 60.0f;
	m_elapsedTime = 0.0f;
	m_steeringIdleTime = 0.0f;
	RaceHandler::SetGameViewports();
	RaceHandler::StartRace();
	if (GameManager::ms_pSE_RTTI_SINGLETON == 0 || GameManager::ms_pSE_RTTI_SINGLETON->m_hudHidden == 0)
	{
		RaceHandler::m_pWorld->m_pHUDManager->ShowHud();
	}
	RaceHandler::m_pWorld->m_pAudioManager->SetUpEngineKillSwitches();
	RaceHandler::m_pWorld->m_pAudioManager->SetMixingState(AudioState_Normal_DEFAULT);
	RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
	if (replay != 0)
	{
		if (GameManager::m_GameConfig.m_replayMode == EReplayMode_Recording)
		{
			replay->StartRecording();
		}
		else if (GameManager::m_GameConfig.m_replayMode == EReplayMode_Playing)
		{
			replay->StartPlaying();
		}
	}
	if (GameManager::m_GameConfig.m_forceRaceComplete != 0)
	{
		RaceHandler::m_pWorld->m_pHUDManager->HideHud();
		RaceHandler::ForceRaceComplete();
		GotoState(StateID_ManageRaceEnd);
	}
}

void GameState_PlayGame::OnExit()
{
	SeTickRate::g_statRace = 3;  // not in the original game: the self-test log's race state (after the race)
	if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON != 0 && EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("COUNTDOWN")))
	{
		EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hash("COUNTDOWN"));
	}
	RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
	if (replay != 0 && replay->IsRecording())
	{
		replay->Stop();
		replay->SaveReplay();
	}
	SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(0, 0xFFFFFFFF);
}

// The race bookkeeping, then the steering stick of everybody local on the tablet's alternative control.
void GameState_PlayGame::BaseUpdate()
{
	RaceHandler::UpdateTimers();
	RaceHandler::UpdateRacerInfos();
	RaceHandler::UpdateRaceCompleteStatus();
	RaceHandler::UpdateCurrentPositions();
	if (RaceHandler::m_pWorld == 0)
	{
		return;
	}
	HUD::HUDManager* const hud = RaceHandler::m_pWorld->m_pHUDManager;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer == 0 || racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI || racer->m_control == EControlType_Remote)
		{
			continue;
		}
		const unsigned int view = racer->m_view;
		const CObjectEntry* const map = ToolSceneManager()->GetSumoObject(g_HUDObjectNames[HUD::HUD_OBJ_TABLET_STEERING].m_hashes[view]);
		SlGamepad* const gamepad = racer->GetGamepad();
		if (map == 0 || racer->m_pUser == 0 || gamepad == 0 || racer->m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Touch)
		{
			continue;
		}
		const SiffTransform& size = map->m_pScene->m_transforms[3];   // name guessed
		if (racer->GetControlScheme()->GetInputAmount(eControlFunction_SteerRight, racer->GetGamepad(), eControlButtonType_Down, 0) != 0.0f ||
			racer->GetControlScheme()->GetInputAmount(eControlFunction_SteerLeft, racer->GetGamepad(), eControlButtonType_Down, 0) != 0.0f)
		{
			m_steeringIdleTime = 0.0f;
			// the knob follows the touch, kept inside three quarters of the stick's ellipse
			float stickX = -1.0f;
			float stickY = -1.0f;
			float radiusX = -1.0f;
			float radiusY = -1.0f;
			const HUD::MsgParam stick[4] = { HUD::MsgParam(&stickX), HUD::MsgParam(&stickY), HUD::MsgParam(&radiusX), HUD::MsgParam(&radiusY) };
			hud->HandleMessage(HUD::HUD_MSG_TABLET_STEERING_RANGE, view, stick, 4);
			if (stickX == -1.0f && stickY == -1.0f && radiusX == -1.0f && radiusY == -1.0f)
			{
				continue;
			}
			radiusX = static_cast<float>(radiusX * kKnobReach);
			radiusY = static_cast<float>(radiusY * kKnobReach);
			if (gamepad->m_touchConnected == 0 || gamepad->m_pTouchPads[0] == 0)
			{
				continue;
			}
			const SlTouch* touch = 0;
			{
				float least = FLT_MAX;
				for (unsigned int i = 0; i < gamepad->m_pTouchPads[0]->m_eventCounts[3]; ++i)
				{
					const SlTouch* const candidate = gamepad->m_pTouchPads[0]->GetTouch(gamepad->m_pTouchPads[0]->GetDragRange(i), 0);
					if (candidate != 0 && candidate->m_startX < least)
					{
						least = candidate->m_startX;
						touch = candidate;
					}
				}
			}
			if (touch == 0)
			{
				continue;
			}
			const float touchX = static_cast<float>(touch->m_x / kTouchUnits);
			const float touchY = static_cast<float>(touch->m_y / kTouchUnits - ((size.m_matrix[4] - 1.0f) * 0.5f * map->m_pScene->m_transforms[2].m_matrix[4]));
			const float offsetX = touchX - stickX;
			const float offsetY = touchY - stickY;
			SlSimdMath::SlVec offset(offsetX, offsetY, 0.0f, 1.0f);
			const float angle = static_cast<float>(atan2f(offsetX, offsetY) + kQuarterTurn);
			const float edgeY = sinf(angle) * radiusY;
			const float edgeX = cosf(angle) * radiusX;
			const float reach = sqrtf(edgeX * edgeX + edgeY * edgeY);
			const float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X();
			if (distance > reach)
			{
				offset = offset * SlSimdMath::SlVec::Splat(reach / distance);
			}
			SlSimdMath::SlVector4 clamped;
			offset.Store(clamped);
			const HUD::MsgParam knob[2] = { HUD::MsgParam(clamped.X() + stickX), HUD::MsgParam(clamped.Y() + stickY) };
			hud->HandleMessage(HUD::HUD_MSG_TABLET_STEERING_SET_STICK, view, knob, 2);
			continue;
		}
		if (gamepad->m_touchConnected == 0 || gamepad->m_pTouchPads[0] == 0)
		{
			continue;
		}

		// Not steering: a touch offers itself to the stick; once one has been taken and the stick has been
		// left long enough it goes back to its default place. The knob returns to the stick.
		// the touch that began furthest left, where the stick is
		const SlTouch* touch = 0;
		{
			float least = FLT_MAX;
			for (unsigned int i = 0; i < gamepad->m_pTouchPads[0]->m_eventCounts[3]; ++i)
			{
				const SlTouch* const candidate = gamepad->m_pTouchPads[0]->GetTouch(gamepad->m_pTouchPads[0]->GetDragRange(i), 0);
				if (candidate != 0 && candidate->m_startX < least)
				{
					least = candidate->m_startX;
					touch = candidate;
				}
			}
		}
		if (touch != 0)
		{
			int handled = 0;
			const HUD::MsgParam touched[3] = { HUD::MsgParam(static_cast<float>(touch->m_startX / kTouchUnits)),
				HUD::MsgParam(static_cast<float>(static_cast<float>(touch->m_startY -
				((size.m_matrix[4] - 1.0) * 0.5 * map->m_pScene->m_transforms[2].m_matrix[4])) / kTouchUnits)), HUD::MsgParam(&handled) };
			hud->HandleMessage(HUD::HUD_MSG_TABLET_STEERING_HIT_TEST, view, touched, 3);
			if (handled != 1)
			{
				m_steeringIdleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			}
			else if (m_steeringIdleTime >= kSteeringResetSeconds)
			{
				hud->HandleMessage(HUD::HUD_MSG_TABLET_DRAG_BUTTONS, view, touched, 3);
				m_steeringIdleTime = 0.0f;
			}
		}
		else
		{
			m_steeringIdleTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		}
		float stickX = -1.0f;
		float stickY = -1.0f;
		float radiusY = -1.0f;
		float radiusX = -1.0f;
		const HUD::MsgParam stick[4] = { HUD::MsgParam(&stickX), HUD::MsgParam(&stickY), HUD::MsgParam(&radiusY), HUD::MsgParam(&radiusX) };
		hud->HandleMessage(HUD::HUD_MSG_TABLET_STEERING_RANGE, view, stick, 4);
		const HUD::MsgParam knob[2] = { HUD::MsgParam(stickX), HUD::MsgParam(stickY) };
		hud->HandleMessage(HUD::HUD_MSG_TABLET_STEERING_SET_STICK, view, knob, 2);
	}
}

void GameState_PlayGame::OnUpdate()
{
	BaseUpdate();
	if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsSceneCreated(Hash("COUNTDOWN")))
	{
		if (EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->IsObjectAnimFinished(Hash("COUNTDOWN\\GO_GROUP")))
		{
			EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->KillScene(Hash("COUNTDOWN"));
			SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(0, 0xFFFFFFFF);
		}
	}
	if ((RaceHandler::m_fTimeLimit > 0.0f && RaceHandler::m_RaceTime.m_fTime >= RaceHandler::m_RaceTime.m_fEndTime) ||
		RaceHandler::m_eGameResult != 0 || RaceHandler::m_iNumFinishers > 0)
	{
		GotoState(StateID_ManageRaceEnd);
	}
}
