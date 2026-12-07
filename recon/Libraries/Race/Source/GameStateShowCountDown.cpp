#include "Libraries/Race/Source/Frontend/AnnouncerShoutHashes.h"
#include "GameEventTypeHashes.h"
#include "Libraries/Race/Source/Audio_Announcer.h"
#include "CameoObjectManager.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/ST_EmSumoToolManager.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Race/Source/RacingGame/GameCameraChase.h"
#include "GameInfo.h"
#include "GameState_ShowCountdown.h"
#include "Libraries/Race/Source/ErrorHandlingManager.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SceneManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "SeCore/Common/SeClockManager.h"
#include "SecondaryScreenManager.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "SlInput/Common/SlInput.h"
#include "SlPhysics/Common/SlXML.h"
#include "SoftResetManager.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "World.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"

#include "Libraries/Race/Source/Frontend/cMouseMenuHelper.h"
#include "Libraries/Race/Source/Frontend/cTouchAreaList.h"
#include "Libraries/Race/Source/Frontend/cTouchMenuHelper.h"
#include "GenHashTableAnimationHashes.h"
#include <math.h>
#include <string.h>
#include "GameConfig.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SeCore/Common/SeMessageManagerTypes.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The "3, 2, 1, GO" state before a race: the count, the time into the current count
// and its length, and "counting". While it runs the chase camera of
// every local player does its start sweep (grid start or rolling start).

class SlXMLAttribute;

namespace
{
	const unsigned int kNumCameraStages = 10;

	enum
	{
		kStep_FadeIn = 1,
		kStep_Start = 2,
		kStep_Count = 3
	};

	const unsigned int kTouchArea_Rev = 0x100;
}

// the countdown camera tuning (one entry per count: 1, 2, 3, "Ready")
float g_Countdown_FreeCamTwist[4] = { 0.0f, 70.0f, 47.5f, 90.0f };                               // 0x00B96B68
float g_Countdown_HeightDelta[4] = { 0.0f, -0.8f, -0.7f, -1.0f };                                // 0x00B96B78
float g_Countdown_LatDelta[4] = { 0.0f, -0.5f, -0.5f, 0.0f };                                   // 0x00B96B88
float g_Countdown_LongDelta[4] = { 0.0f, 0.0f, -0.5f, 0.0f };                                  // 0x00B96B98
float g_Countdown_DistDelta[4] = { 0.0f, 2.1f, 1.6f, 2.1f };                                  // 0x00B96BA8
float g_Countdown_ElevDelta[4] = { 0.0f, -6.9f, -3.4f, -9.1f };                                  // 0x00B96BB8
float g_Countdown_FOVDelta[4] = { 0.0f, 20.0f, 20.0f, 20.0f };                                   // 0x00B96BC8
float GameState_ShowCountdown::ms_fFadeDownTime = 0.2f;                                // 0x00B96BD8
float GameState_ShowCountdown::ms_fFadeUpTime = 0.05f;                                 // 0x00B96BDC
float GameState_ShowCountdown::ms_fBlackTime = 0.1f;                                   // 0x00B96BE0
float GameState_ShowCountdown::ms_fDelayStart = 1.0f;                           // 0x00B96BE4
float GameState_ShowCountdown::ms_fPrematureFinish = 0.25f;                     // 0x00B96BE8
float GameState_ShowCountdown::ms_fPanBlendPower = 2.0f;                          // 0x00B96BEC

namespace
{
	// prefix + count suffix into the attribute name (inlined; the prefix reaches strcpy as a pointer)
	inline void MakeCountName(char* name, const char* prefix, const char* count)
	{
		strcpy(name, prefix);
		strcat(name, count);
	}
}

// the destructor body: it only resets the vtable pointers (inlined in its deleting destructor 0x00705150)
GameState_ShowCountdown::~GameState_ShowCountdown()
{
}

void GameState_ShowCountdown::OnEnter()
{
	EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 0.3f, ::eFaderOptions_OverEverything);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->AddArea(kFullScreenArea, kTouchArea_Rev, ::cTouchMenuArea::AreaType_Touch, TouchArea::kFlag_WhileShown | TouchArea::kFlag_Group);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->m_pListener = this;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->SetDefaultPadAndTracker();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Start();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->m_pAreas = 0;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseCursor->Hide();
	m_counting = 0;
	m_fading = 0;
	m_revRequest = 0;
	m_step = kStep_FadeIn;
	for (unsigned int i = 0; i < kNumCameraStages; ++i)
	{
		m_cameraStage[i] = -1;
	}
	m_flagManMoved = 0;
}

void GameState_ShowCountdown::OnExit()
{
	if (m_sceneCreated != 0 && SoftResetManager::ms_pSE_RTTI_SINGLETON->IsResetInProgress())
	{
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->KillScene(Hash("COUNTDOWN"));
	}
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Stop(true);
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchAreaList->Clear();
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pMouseHelper->Stop();
	m_sceneCreated = 0;
}

// a rolling start: the local players' chase cameras take over their start sweep
void GameState_ShowCountdown::EnableRollingStartCameras()
{
	if (RaceHandler::m_pTrack->IsRollingStart() != 1)
	{
		return;
	}
	const int count = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < count; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI &&
			racer->m_pGameCamera->m_pCameras[racer->m_pGameCamera->m_type] != 0)
		{
			racer->m_pGameCamera->m_pCameras[racer->m_pGameCamera->m_type]->m_subjectChanged = 1;
		}
	}
}

void GameState_ShowCountdown::UpdateGridStartCamera(GameCameraChase* chase, int racer)
{
	const int count = m_count;
	const int stage = (count < 5 ? count : 4) - 1;
	if (stage < 0)
	{
		return;
	}
	int& current = m_cameraStage[racer];
	if (current < 0)
	{
		// the first count: take over the camera
		chase->m_subjectChanged = 1;
		chase->m_pSubject->m_twist = -1.0f;
		chase->m_pSubject->m_twistTan =
			static_cast<float>(tan(static_cast<float>(g_Countdown_FreeCamTwist[stage] * static_cast<double>(kDegreesToRadians))));
		chase->m_params.m_vTarget.X() = g_Countdown_LatDelta[stage] + chase->m_params.m_vTarget.X();
		chase->m_params.m_vTarget.Y() = g_Countdown_HeightDelta[stage] + chase->m_params.m_vTarget.Y();
		chase->m_params.m_vTarget.Z() = g_Countdown_LongDelta[stage] + chase->m_params.m_vTarget.Z();
		chase->m_params.m_fDistanceOffset = g_Countdown_DistDelta[stage] + chase->m_params.m_fDistanceOffset;
		chase->m_params.m_fBaseElevation = g_Countdown_ElevDelta[stage] * kDegreesToRadians + chase->m_params.m_fBaseElevation;
		chase->m_params.m_fovDef.m_fFovAtMinSpeed = g_Countdown_FOVDelta[stage] + chase->m_params.m_fovDef.m_fFovAtMinSpeed;
		current = stage;
		return;
	}
	if (current != stage)
	{
		// the next count: fade up and swap the previous count's deltas for this one's
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, ms_fFadeUpTime, ::eFaderOptions_OverEverything);
		chase->m_subjectChanged = 1;
		chase->m_pSubject->m_twist = stage > 0 ? -1.0f : 0.0f;
		chase->m_pSubject->m_twistTan =
			static_cast<float>(tan(static_cast<float>(g_Countdown_FreeCamTwist[stage] * static_cast<double>(kDegreesToRadians))));
		chase->m_params.m_vTarget.X() = chase->m_params.m_vTarget.X() - g_Countdown_LatDelta[current];
		chase->m_params.m_vTarget.Y() = chase->m_params.m_vTarget.Y() - g_Countdown_HeightDelta[current];
		chase->m_params.m_vTarget.Z() = chase->m_params.m_vTarget.Z() - g_Countdown_LongDelta[current];
		chase->m_params.m_fDistanceOffset = chase->m_params.m_fDistanceOffset - g_Countdown_DistDelta[current];
		chase->m_params.m_fBaseElevation = chase->m_params.m_fBaseElevation - g_Countdown_ElevDelta[current] * kDegreesToRadians;
		chase->m_params.m_fovDef.m_fFovAtMinSpeed = chase->m_params.m_fovDef.m_fFovAtMinSpeed - g_Countdown_FOVDelta[current];
		if (stage >= 1)
		{
			chase->m_params.m_vTarget.X() = g_Countdown_LatDelta[stage] + chase->m_params.m_vTarget.X();
			chase->m_params.m_vTarget.Y() = g_Countdown_HeightDelta[stage] + chase->m_params.m_vTarget.Y();
			chase->m_params.m_vTarget.Z() = g_Countdown_LongDelta[stage] + chase->m_params.m_vTarget.Z();
			chase->m_params.m_fDistanceOffset = g_Countdown_DistDelta[stage] + chase->m_params.m_fDistanceOffset;
			chase->m_params.m_fBaseElevation = g_Countdown_ElevDelta[stage] * kDegreesToRadians + chase->m_params.m_fBaseElevation;
			chase->m_params.m_fovDef.m_fFovAtMinSpeed = g_Countdown_FOVDelta[stage] + chase->m_params.m_fovDef.m_fFovAtMinSpeed;
		}
		current = stage;
		return;
	}
	float left = m_countTimer.m_fLimit - m_countTimer.m_fElapsed;
	if (0.0f > left)
	{
		left = 0.0f;
	}
	// fade down just before the next count
	if (left <= ms_fBlackTime + ms_fFadeDownTime && count < 5 && stage > 0 && !EmSumoToolNode::IsFadeActive())
	{
		EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, ms_fFadeDownTime, ::eFaderOptions_OverEverything);
		m_fading = 1;
	}
}

void GameState_ShowCountdown::TriggerCountDownAnim()
{
	if (m_sceneCreated == 0)
	{
		return;
	}
	const bool rollingStart = RaceHandler::m_pTrack->IsRollingStart() != 0;
	const unsigned int autoBoostStart = RaceHandler::m_pCurrentGame->m_allowAutoBoostStart;
	const char* group;
	const char* start;
	const char* end;
	switch (m_count)
	{
	case 0:
		CameoObjectManager::ms_pSE_RTTI_SINGLETON->WaveFlagMan();
		Announcer::PlayAnnouncerShout(HASH_Count_Go, 0, 0, 2000);
		RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_Gen_RaceStart, 0x80, 0xFFFFFFFF, false);
		group = "COUNTDOWN\\GO_GROUP";
		start = "GO_ANIM_START";
		end = "GO_ANIM_OFF_END";
		break;
	case 1:
		if (!rollingStart)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySingleStartLineBlip();
		}
		Announcer::PlayAnnouncerShout(HASH_Count_1, 0, 0, 2000);
		group = "COUNTDOWN\\1_GROUP";
		start = "1_ANIM_START";
		end = "1_ANIM_OFF_END";
		break;
	case 2:
		if (!rollingStart)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySingleStartLineBlip();
		}
		Announcer::PlayAnnouncerShout(HASH_Count_2, 0, 0, 2000);
		group = "COUNTDOWN\\2_GROUP";
		start = "2_ANIM_START";
		end = "2_ANIM_OFF_END";
		break;
	case 3:
		if (!rollingStart)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySingleStartLineBlip();
		}
		Announcer::PlayAnnouncerShout(HASH_Count_3, 0, 0, 2000);
		group = "COUNTDOWN\\3_GROUP";
		start = "3_ANIM_START";
		end = "3_ANIM_OFF_END";
		break;
	case 4:
		if (!rollingStart)
		{
			RaceHandler::m_pWorld->m_pAudioManager->PlaySingleStartLineBlip();
		}
		group = "COUNTDOWN\\TEXT_GROUP";
		start = "GO_ANIM_END";
		end = "GO_ANIM_OFF_END";
		break;
	case 5:
	{
		Announcer::PlayAnnouncerShout(HASH_GetReady, 0, 0, 2000);
		const char* text;
		if (autoBoostStart != 0)
		{
			text = "BOOST_START";
		}
		else
		{
			text = rollingStart ? "ROLLING_START" : "GET_READY";
		}
		static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->ChangeTextObjectString(Hash("COUNTDOWN\\TEXT"), Hash(text));
		group = "COUNTDOWN\\TEXT_GROUP";
		start = "GO_ANIM_START";
		end = "GO_ANIM_END";
		break;
	}
	default:
		return;
	}
	static_cast<SceneManager*>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager())->PlayObjectAnimByHash(Hash(group), Hash(start), Hash(end), PLAYBACK_LINEAR, true);
}

float GameState_ShowCountdown::GetTotalTimeRemaining()
{
	if (m_counting == 0)
	{
		return static_cast<float>(RaceHandler::m_pCurrentGame->m_countdownLength);
	}
	float remaining = m_countTimer.m_fLimit - m_countTimer.m_fElapsed;
	if (0.0f > remaining)
	{
		remaining = 0.0f;
	}
	return static_cast<float>(m_count - 1) * m_countTimer.m_fLimit + remaining;
}

void GameState_ShowCountdown::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	const char* const counts[4] = { "1", "2", "3", "Ready" };
	for (int i = 0; i < 4; ++i)
	{
		char name[40];
		MakeCountName(name, "Countdown_CameraSettings_", counts[i]);
		SlXML::AccessGap(parent, name, flags);
		MakeCountName(name, "FreeCamTwist_", counts[i]);
		SlXML::AccessF32(parent, name, &g_Countdown_FreeCamTwist[i], flags, -90.0f, 90.0f, 1.0f);
		MakeCountName(name, "HeightDelta_", counts[i]);
		SlXML::AccessF32(parent, name, &g_Countdown_HeightDelta[i], flags, -2.0f, 2.0f, 0.01f);
		MakeCountName(name, "LatDelta_", counts[i]);
		SlXML::AccessF32(parent, name, &g_Countdown_LatDelta[i], flags, -3.0f, 3.0f, 0.05f);
		MakeCountName(name, "LongDelta_", counts[i]);
		SlXML::AccessF32(parent, name, &g_Countdown_LongDelta[i], flags, -3.0f, 3.0f, 0.05f);
		MakeCountName(name, "DistDelta_", counts[i]);
		SlXML::AccessF32(parent, name, &g_Countdown_DistDelta[i], flags, -3.0f, 3.0f, 0.05f);
		MakeCountName(name, "ElevDelta_", counts[i]);
		SlXML::AccessF32(parent, name, &g_Countdown_ElevDelta[i], flags, -20.0f, 20.0f, 0.1f);
		MakeCountName(name, "FOVDelta_", counts[i]);
		SlXML::AccessF32(parent, name, &g_Countdown_FOVDelta[i], flags, -30.0f, 30.0f, 1.0f);
	}
	SlXML::AccessGap(parent, "Countdown_CameraSettings_General", flags);
	SlXML::AccessF32(parent, "FadeDownTime", &GameState_ShowCountdown::ms_fFadeDownTime, flags, 0.01f, 0.5f, 0.01f);
	SlXML::AccessF32(parent, "FadeUpTime", &GameState_ShowCountdown::ms_fFadeUpTime, flags, 0.01f, 0.5f, 0.01f);
	SlXML::AccessF32(parent, "BlackTime", &GameState_ShowCountdown::ms_fBlackTime, flags, 0.01f, 0.5f, 0.01f);
	SlXML::AccessGap(parent, "Rolling_Start", flags);
	SlXML::AccessF32(parent, "DelayStart", &GameState_ShowCountdown::ms_fDelayStart, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "PrematureFinish", &GameState_ShowCountdown::ms_fPrematureFinish, flags, 0.0f, 2.0f, 0.01f);
	SlXML::AccessF32(parent, "PanBlendPower", &GameState_ShowCountdown::ms_fPanBlendPower, flags, 1.0f, 4.0f, 0.25f);
}

void GameState_ShowCountdown::TouchMenu_AreaReleased(unsigned int area)
{
	if (area == kTouchArea_Rev)
	{
		m_revRequest = 1;
	}
}

int GameState_ShowCountdown::TakeRevRequest()
{
	const int request = m_revRequest;
	m_revRequest = 0;
	return request;
}

void GameState_ShowCountdown::UpdateRollingStartCamera(GameCameraChase* chase, int)
{
	const float length = (static_cast<float>(RaceHandler::m_pCurrentGame->m_countdownLength) - ms_fDelayStart) -
		ms_fPrematureFinish;
	float t = ((static_cast<float>(m_count) - m_countTimer.m_fElapsed) - ms_fPrematureFinish) / length;
	if (t <= 0.0f)
	{
		chase->m_pSubject->m_twist = 0.0f;
		chase->m_pSubject->m_twistTan = 0.0f;
		return;
	}
	if (1.0f < t)
	{
		t = 1.0f;
	}
	// a smooth step raised to the blend power pans the camera round by a quarter turn
	const float blend = pow(static_cast<float>(3.0f * t * t - (t + t) * t * t), ms_fPanBlendPower);
	chase->m_pSubject->m_twist = -1.0f;
	chase->m_pSubject->m_twistTan = static_cast<float>(tan(static_cast<float>((1.0f - (blend + blend)) * 1.5707953705062891)));
}

void GameState_ShowCountdown::UpdateCamera()
{
	const int numRacers = RaceHandler::m_iNumActiveRacers;
	for (int i = 0; i < numRacers; ++i)
	{
		if (RaceHandler::m_ppCar == 0 || i < 0 || i >= RaceHandler::m_iNumCarsInRace)
		{
			continue;
		}
		const Racer* const racer = RaceHandler::m_ppCar[i];
		if (racer == 0 || racer->m_control == EControlType_AI || racer->m_control == EControlType_RemoteAI)
		{
			continue;
		}

		const bool rollingStart = RaceHandler::m_pTrack->IsRollingStart() != 0;
		const GameCamera* const cameras = racer->m_pGameCamera;
		GameCameraChase* const camera = static_cast<GameCameraChase*>(cameras->m_pCameras[cameras->m_type]);
		if (!rollingStart)
		{
			UpdateGridStartCamera(camera, i);
		}
		else
		{
			UpdateRollingStartCamera(camera, i);
		}
	}
}

void GameState_ShowCountdown::OnUpdate()
{
	const float dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	cFrontEndManager::ms_pSE_RTTI_SINGLETON->m_pTouchHelperPtr->Update(false);
	switch (m_step)
	{
	case kStep_FadeIn:
		if (EmSumoToolNode::IsFadeActive())
		{
			return;
		}
		if (PopUpManager::ms_pSE_RTTI_SINGLETON->IsPopUpDisplayed())
		{
			PopUpManager::ms_pSE_RTTI_SINGLETON->SetReturnFocus(0);
		}
		else
		{
			SlInput::SetFocusChannel(0);
		}
		RaceHandler::m_eRaceSituation = ::eRaceSituation_Countdown;
		RaceHandler::StopScenicCameras(true);
		RaceHandler::SetGameViewports();
		RaceHandler::SetAllRacersAlternateState(0);
		SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetClone(0);
		m_step = kStep_Start;
		return;
	case kStep_Start:
	{
		m_sceneCreated = 0;
		m_countTimer.m_fDuration = 1.0f;
		m_countTimer.m_fElapsed = 0.0f;
		m_countTimer.m_fLimit = 1.0f;
		m_count = RaceHandler::m_pCurrentGame->m_countdownLength;
		m_counting = 1;
		RaceHandler::ResetEverything(true);
		if (RaceHandler::m_pGameType != 0)
		{
			RaceHandler::m_pGameType->OnPostResetEverything();
		}
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				racer->SetDefaultAnimations();
			}
		}
		EmSumoToolNode::FadeScreen(0, 0, 0, 0, 0.3f, ::eFaderOptions_OverEverything);
		if (m_count <= 0)
		{
			Goto(StateID_PlayGame);
		}
		else
		{
			if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
			{
				SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->SendAudioEventMessage(SeMessageKind_GameEvent, 0x27);
			}
			const unsigned int renderList = RaceHandler::m_pWorld->m_pCameraManager->m_renderList;
			if (g_GameConfig.m_secondaryScreenUser >= 0)
			{
				SecondaryScreenManager::ms_pSE_RTTI_SINGLETON->SetCloneRenderList(1, renderList);
			}
			m_sceneCreated = static_cast<char>(EmSumoToolManager::ms_pSE_RTTI_SINGLETON->GetSceneManager()->CreateScene(Hash("COUNTDOWN"), true, renderList));
			TriggerCountDownAnim();
		}
		m_step = kStep_Count;
		EnableRollingStartCameras();
		RaceHandler::StartRollingStart();
		for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			const int control = racer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
			{
				const GenHashTable_AnimationHashes reaction = HASH_Reaction_GetReadyCheer;
				racer->RequestRacerReaction(reaction, 0.25f, 1);
			}
		}
		return;
	}
	case kStep_Count:
		UpdateCamera();
		if (EmSumoToolNode::IsFadeActive() && m_fading == 0)
		{
			return;
		}
		RaceHandler::UpdateRacerInfos();
		RaceHandler::UpdateCurrentPositions();
		if (m_flagManMoved == 0)
		{
			CameoObjectManager::ms_pSE_RTTI_SINGLETON->MoveFlagManToLine(6.0f);
			m_flagManMoved = 1;
		}
		m_countTimer.m_fElapsed = m_countTimer.m_fElapsed + dt;
		if (m_countTimer.m_fLimit <= m_countTimer.m_fElapsed)
		{
			--m_count;
			m_countTimer.m_fDuration = 1.0f;
			m_countTimer.m_fElapsed = 0.0f;
			m_countTimer.m_fLimit = 1.0f;
			if (RaceHandler::m_pCurrentGame == 0 || RaceHandler::m_pCurrentGame->m_mode != HASH_Versus ||
				m_count > 0)
			{
				TriggerCountDownAnim();
			}
			if (m_count == 0)
			{
				UpdateCamera();
				Goto(StateID_PlayGame);
			}
		}
		return;
	}
}
