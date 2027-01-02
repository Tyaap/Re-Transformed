#include "RaceHandler.h"
#include "Libraries/Race/Source/SartTestHooks.h"
#include <windows.h>
#include "SeCore/Common/SeTickRate.h"
#include <stdio.h>
#include "Libraries/Race/Source/RacerAllStarPower.h"
#include "CameraManager.h"
#include "Libraries/Race/Source/DynamicObjectManager.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/GameInfo.h"
#include "Libraries/Race/Source/Inventory.h"
#include "Libraries/Race/Source/NetMessage_GenericRacer.h"
#include "Libraries/Race/Source/NetMessage_RaceComplete.h"
#include "Libraries/Race/Source/NetMessage_RaceModeEvent0.h"
#include "Libraries/Race/Source/NetMessage_RacerFinished.h"
#include "Libraries/Race/Source/RaceNetMessageFactory.h"
#include "Libraries/Race/Source/RaceNetworkManager.h"
#include "Race_GameTypeBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacerAudio.h"
#include "Libraries/Race/Source/RacerCompressedPosition.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeRender/Common/SeCamera.h"
#include "SeCore/Common/SeNodeBase.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"
#include "CameraApprovalViewerSubject.h"
#include "SlInput/Common/SlGamepad.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "SlInput/Common/SlKeyboard_Platform.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlPhysics/Common/Shared/SlStuntDirection.h"
#include "Libraries/Race/Source/ControlScheme.h"
#include "Libraries/Race/Source/RacingGame/BehaviourHuman.h"
#include "SlRender/Common/SlRenderer.h"
#include "Libraries/Race/Source/StateBase.h"
#include "Libraries/Race/Source/StateMachine.h"
#include "Track.h"
#include "Libraries/Race/Source/User.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/Frontend/cASNProfile.h"
#include "Libraries/Race/Source/GenHashTable_GameHashes.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "Libraries/Race/Source/MiniMapManager.h"
#include "RacePosition.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include <stdlib.h>
#include <string.h>
#include "Libraries/Race/Source/GenHashTable_FruitMachineAwardHashes.h"
#include "RaceHandlerObject.h"
#include "Libraries/Race/Source/Finisher.h"
#include "Libraries/Race/Source/RaceHandlerScenicCamera.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeParticle/Common/SeParticleManager.h"
#include "GameEffectsManager.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Race/Source/UserManager.h"
#include "Libraries/Race/Source/GameDataLoader.h"
#include "Libraries/SeSumoTool/SumoToolEm/EmSumoToolNode.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/HUDInstance.h"
#include "HudMsgParam.h"
#include "GameAudioManager.h"
#include "Libraries/Race/Source/MotionFXRumble.h"
#include "RacerTransformService.h"
#include "Libraries/Race/Source/RaceNetReplay.h"
#include "Libraries/Race/Source/GameManager.h"
#include "SeRender/Common/SeWindowManager.inl"
#include "SlPhysics/Common/Shared/SlRcListener.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "cFrontEndManager.h"
#include "GameCamera.h"
#include "SlInput/Common/SlInputDevice.h"
#include "TrackSideCamera.h"
#include "SlInput/Common/SlInput.h"
#include "Libraries/Race/Source/MessageManager.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Race/Source/MessageReceiver.h"
#include <new>
#include "Race_GameTypeTrackBase.h"
#include "SlParticle/Common/SlParticleEmitter.h"
#include "Libraries/Race/Source/Race_GameTypeTimeTrial.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "Libraries/Race/Source/TrackSideObjects.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "SeCore/Common/SeRTTI.h"
#include "Libraries/WeaponPodManager/Common/Source/WeaponPodManager.h"
#include "SeUtils/Common/SeTimeLineManager.h"
#include "Libraries/Race/Source/CameoObjectManager.h"
#include "SeAnimation/Common/SeAnimationManager.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include <vector>
#include "SlMemory/Common/SlMemory.h"
#include "Libraries/Race/Source/RaceNodeManager.h"
#include "SeSceneGraph/Common/SeFolder.h"
#include "SeCore/Common/SeApp.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeGraphNodeVisit.h"
#include "SeAnimation/Common/SeAnimationNodes.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/ScoringMoveSetup.h"
#include "Libraries/StatManager/Common/Source/StatManager.h"
#include "Libraries/StatManager/Common/Source/StatTimer.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "ScoringMove.h"
#include "Libraries/Race/Source/Experience.h"
#include "Libraries/StatManager/Common/Source/StatSimple.h"
#include "Libraries/Race/Source/PauseHandler.h"
#include "Libraries/Race/Source/RaceDirector.h"
#include "Libraries/Race/Source/TickerMessage.h"
#include "Libraries/Race/Source/Race_GameType_HotLap.h"
#include "Libraries/Race/Source/Race_GameType_GrandPrixRace.h"
#include "Libraries/Race/Source/Race_GameTypeBarriers.h"
#include "Libraries/Race/Source/Race_GameTypePanza.h"
#include "Libraries/Race/Source/Race_GameTypeRace.h"
#include "Libraries/Race/Source/Race_GameTypeItemCollect.h"
#include "Libraries/Race/Source/Race_GameTypeBattle.h"
#include "Race_GameTypeAllStarsMechanic.h"
#include "Race_GameTypeBillyHatchet.h"
#include "Race_GameType_DeRez.h"
#include "Libraries/Race/Source/Race_GameTypeTargetSmash.h"
#include "Race_GameTypeShinobi.h"
#include "Race_GameTypeJetSetTag.h"
#include "Race_GameTypeTilt.h"
#include "Race_GameType_Overtake.h"
#include "Race_GameType_Pursuit.h"
#include "Race_GameTypeConga.h"
#include "Race_GameType_RingRace.h"
#include "Race_GameType_Knockout.h"
#include "Libraries/Race/Source/Race_GameTypeCheckpointChallenge.h"
#include "Libraries/Race/Source/Race_GameTypeDestruction.h"
#include "Race_GameTypeCaptureChao.h"
#include "Race_GameType_Versus.h"
#include "Libraries/Race/Source/Race_GameTypeFree.h"
#include "Libraries/Race/Source/Race_GameTypeBoostChallenge.h"
#include "Race_GameTypeDriftChallenge.h"
#include "Libraries/Race/Source/CarManager.h"
#include "Libraries/Race/Source/DriverManager.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/RacerAnimParams.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "Libraries/Race/Source/ResourceName.h"
#include "SeCore/Common/SePtr.h"
#include "SeRender/Common/SeWindow.h"
#include "SeCore/Common/SeManagerBase.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "Libraries/Race/Source/TrackManager.h"
#include "Libraries/Race/Source/RacerEffects.h"
#include "WeaponLaunchProperties.h"
#include "SlSceneManager/Common/SlSceneSSAOTask.h"
#include "SlSceneManager/Common/SlSceneTonalBloomColourGradingTask.h"
#include "Libraries/Race/Source/GameModeInformation.h"
#include "Libraries/Race/Source/NetworkFEHelpers.h"
#include "SlCore/Common/SlDebug.h"
#include "Libraries/Race/Source/NetworkLogFileEvent.h"
#include "SlCore/Common/SlMemoryFunctions.h"
#include "Libraries/Race/Source/GenHashTable_ServiceHashes.h"
#include "Libraries/Race/Source/RacerStunt.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "SlPhysics/Common/Shared/SlPhysicsManager.h"
#include <float.h>
#include "SeCore/Common/SeMessageManagerTypes.h"
#include "WeaponType.h"
#include "WeaponObject.h"
#include "WeaponObject_Rocket.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SlRender/PcDx9/SlFrameProfile.h"

struct tempEntityEnableState
{
	bool m_isOff;
	unsigned int m_uid;
};

typedef std::vector<tempEntityEnableState> tempEntityEnableStates;

namespace
{
	// Guessed: the names (what each step of SetupGameWorld_Internal creates). The setup step, in m_SetupState.
	enum
	{
		kSetupState_Tables = 0,
		kSetupState_Racers = 1,
		kSetupState_Track = 2,
		kSetupState_Effects = 3,
		kSetupState_Cars = 4,
		kSetupState_WaitForLoad = 5,
		kSetupState_Views = 6,
		kSetupState_Ready = 0xFF
	};

	const float kNoEstimate = FLT_MAX;
	const double kNoEstimateLimit = static_cast<double>(FLT_MAX);

	const unsigned int kItem_AllStar = FM_FULLALLSTAR;

	const unsigned int kNumScoringMoves = sizeof(static_cast<Experience*>(0)->m_moveCounts) / sizeof(int);

	// the qsort comparator of SortFinalPositions.
	int __cdecl sort_final_positions_by_time(const void* left, const void* right)
	{
		const Finisher& a = *static_cast<const Finisher*>(left);
		const Finisher& b = *static_cast<const Finisher*>(right);
		const Racer* const ra = RaceHandler::GetCar(a.m_racer);
		const RacerStats* const sa = ra != 0 ? ra->m_pRacerStats : 0;
		const Racer* const rb = RaceHandler::GetCar(b.m_racer);
		const RacerStats* const sb = rb != 0 ? rb->m_pRacerStats : 0;
		if ((a.m_reason == eFinishReason_Beaten || a.m_reason == eFinishReason_TimeOver) && (b.m_reason == eFinishReason_Beaten || b.m_reason == eFinishReason_TimeOver))
		{
			if (sa->m_position > sb->m_position)
			{
				return 1;
			}
			if (sa->m_position < sb->m_position)
			{
				return -1;
			}
			return 0;
		}
		if (sa->m_finishTime > sb->m_finishTime)
		{
			return 1;
		}
		if (sa->m_finishTime < sb->m_finishTime)
		{
			return -1;
		}
		return 0;
	}
}

Driver** RaceHandler::m_ppDrivers;  // 0x00BCE928
int RaceHandler::m_iNumFinishers;  // 0x00BCE904
Race_GameTypeBase* RaceHandler::m_pGameSecondaryType; // 0x00BCE90C
EventInfo* RaceHandler::m_pCurrentEvent;  // 0x00BCE918
GameInfo* RaceHandler::m_pCurrentGame;  // 0x00BCE914
RaceHandlerObject* RaceHandler::m_pRaceHandler;  // 0x00BCE95C
RacePosition* RaceHandler::m_pRacePositions;  // 0x00BCE82C
RacePosition RaceHandler::m_PreviousRacePositions[kMaxRacers];  // 0x00BCE830

Finisher RaceHandler::m_FinalPositions[kMaxRacers];  // 0x00BCE8B0
unsigned int RaceHandler::m_EliminatedRacers[kMaxRacers];  // 0x00BCE880
unsigned int RaceHandler::m_SetupState;  // 0x00BCE948
int RaceHandler::m_eGameResult;  // 0x00BCE930
char RaceHandler::m_bIsRaceTimerActive;  // 0x00BCE939
char RaceHandler::m_bInPostRaceTimer;  // 0x00BCE958
int RaceHandler::m_iNumLaps;  // 0x00BCE908
int RaceHandler::m_iNumEliminated;  // 0x00BCE900
float RaceHandler::m_fTimeLimit;  // 0x00BCE8A8
StopWatchTimer RaceHandler::m_RaceTime;  // 0x00BCE97C
StopWatchTimer RaceHandler::m_PostRaceTimer;  // 0x00BCE988
int RaceHandler::m_bPauseAsSoonAsReady;  // 0x00BCE968
int RaceHandler::m_bDontEstimateTimes;  // 0x00BCE964

RaceHandlerScenicCamera RaceHandler::m_CameraRequest = { 0, 1, -1 };  // 0x00B67B18
RaceHandlerScenicCamera RaceHandler::m_CurrentCamera = { 0, 1, -1 };  // 0x00B67B24

void* m_QaGroupHandle;  // 0x00BCE96C

tempEntityEnableStates* spEnableStates;  // 0x00BCE970
tempEntityEnableStates* spRenderStates;  // 0x00BCE974
tempEntityEnableStates* spAnimStates;  // 0x00BCE978

// Creation: the race handler object's constructor clears the k_MESHFLAGS block and the QA group handle, makes
// the state machine and resets the race state. OnCreate makes that object once, allocates the driver, car (ten
// pointers each) and race position (ten entries) arrays, names the state machine "GameManager", flushes it,
// notes the "trackpreview" command line switch and resets. ExposeVariables clears k_MESHFLAGS too and, with the
// connection listener and no "QA Helpers" group yet, adds the switches of that group.

unsigned int k_MESHFLAGS[32];  // 0x00BCE7A0
int RaceHandler::m_bCmdLineTrackPreview;  // 0x00BCE960

RaceDirector RaceHandler::m_RaceDirector;  // 0x00BCE9D8
Ticker::MessageManager RaceHandler::m_TickerManager;  // 0x00BCF070

int RaceHandler::m_bUpdateVehicles;  // 0x00BCE94C
float RaceHandler::m_fUpdateVehicleTimer;  // 0x00BCE950
int RaceHandler::m_bUpdateCameras;  // 0x00BCE954

int RaceHandler::m_eTeamType;  // 0x00BCE8AC
int RaceHandler::m_eTeamResult;  // 0x00BCE93C
unsigned char RaceHandler::m_sIndividualResult;  // 0x00BCE938

Race_GameTypeBase* RaceHandler::m_pGameType;  // 0x00BCE910
Racer** RaceHandler::m_ppCar;  // 0x00BCE920
Track* RaceHandler::m_pTrack;  // 0x00BCE91C
World* RaceHandler::m_pWorld;  // 0x00BCE92C
eRaceSituation RaceHandler::m_eRaceSituation;  // 0x00BCE944
eRaceType RaceHandler::m_eRaceType;  // 0x00BCE940
int RaceHandler::m_iNumActiveRacers;  // 0x00BCE934
int RaceHandler::m_iNumCarsInRace;  // 0x00BCE924

void RaceHandler::PreUpdate(float deltaTime)
{
	if (m_SetupState == kSetupState_Ready && m_pWorld != 0)
	{
		m_pWorld->PreUpdate(deltaTime);
	}
}

// not in the original game: a test run's camera path (SeTickRate::g_testPathPoint)
static bool RaceHandler_TestPathPoint(float metres, float point[3])
{
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0 || navigation->m_lineCount == 0 || navigation->m_pRacingLines[0].m_count < 2)
	{
		return false;
	}
	const Siff::NavData::NavRacingLine& line = navigation->m_pRacingLines[0];
	for (unsigned int i = 0;; i = (i + 1) % line.m_count)
	{
		const SlSimdMath::SlVector4& from = line.m_pSegments[i].m_position;
		const SlSimdMath::SlVector4& to = line.m_pSegments[(i + 1) % line.m_count].m_position;
		const float x = to[0] - from[0], y = to[1] - from[1], z = to[2] - from[2];
		const float length = sqrtf(x * x + y * y + z * z);
		if (metres <= length || (i == 0 && metres > 1e5f))
		{
			const float along = length > 0.0f ? metres / length : 0.0f;
			point[0] = from[0] + x * along;
			point[1] = from[1] + y * along;
			point[2] = from[2] + z * along;
			return true;
		}
		metres -= length > 0.01f ? length : 0.01f;
	}
}

void RaceHandler::PostUpdate(float dt)
{
	// not in the original game: the self-test log's race state, 1 once a race is set up (GameState_PlayGame sets 2 and 3)
	if (m_SetupState == kSetupState_Ready && SeTickRate::g_statRace == 0)
	{
		SeTickRate::g_statRace = 1;
		SeTickRate::g_testPathPoint = &RaceHandler_TestPathPoint;
	}
	if (m_SetupState != kSetupState_Ready)
	{
		return;
	}
	if (m_pWorld != 0)
	{
		m_pWorld->PostUpdate(dt);
	}
	if (m_pGameType != 0)
	{
		m_pGameType->PostUpdate(dt);
		if (m_pGameSecondaryType != 0)
		{
			m_pGameSecondaryType->PostUpdate(dt);
		}
	}
}

void RaceHandler::Render()
{
	if (m_SetupState == kSetupState_Ready)
	{
		for (int i = 0; i < m_iNumCarsInRace; ++i)
		{
			if (m_ppCar[i] != 0)
			{
				m_ppCar[i]->Render();
			}
		}
		if (m_pGameType != 0)
		{
			m_pGameType->Render();
		}
	}
	if (m_pRaceHandler != 0 && m_pRaceHandler->m_stateMachine != 0)
	{
		StateMachine* const machine = m_pRaceHandler->m_stateMachine;
		machine->OnRender();
	}
}

// start a shake: every active racer's hit state is set to kHitState_Event.
void RaceHandler::ApplyEventCameraShake()
{
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		if (m_ppCar != 0 && i >= 0 && i < m_iNumCarsInRace)
		{
			Racer* const racer = m_ppCar[i];
			if (racer != 0)
			{
				racer->m_hitState = Racer::kHitState_Event;
			}
		}
	}
}

int RaceHandler::GetCurrentStateID()
{
	const StateBase* const state = m_pRaceHandler->m_stateMachine->m_pCurrent;
	if (state != 0)
	{
		return state->m_id;
	}
	return 0;
}

void RaceHandler::SetFullScreen(bool useGameCamera)
{
	if (m_pWorld != 0)
	{
		m_pWorld->m_pCameraManager->SetFullScreen();
		if (useGameCamera)
		{
			m_pWorld->m_pCameraManager->SetFullscreenCameraToGameCamera(0);
		}
	}
}

int RaceHandler::IsFullScreen()
{
	if (m_pWorld != 0)
	{
		return m_pWorld->m_pCameraManager->m_isFullScreen;
	}
	return 1;
}

void RaceHandler::SetGameViewports()
{
	if (m_pWorld != 0)
	{
		RaceHandler::m_pWorld->m_pCameraManager->SetGameViewports();
	}
}

int RaceHandler::StartGame(GameConfig* config)
{
	int started = 0;
	m_pCurrentEvent = config->m_pEvent;
	if (m_pCurrentEvent != 0)
	{
		m_pCurrentGame = GameDatabase::GetGame(m_pCurrentEvent->m_round1);
		if (m_pCurrentGame != 0)
		{
			m_pRaceHandler->m_stateMachine->Flush();
			m_pRaceHandler->m_stateMachine->ReqGoto(StateID_LoadGameData);
			started = 1;
		}
	}
	return started;
}

int RaceHandler::IsGameStopped()
{
	if (m_pWorld == 0)
	{
		return 1;
	}
	if (m_pWorld->m_pHUDManager->m_running == 0 &&
		m_pWorld->m_pMiniMapManager->IsRunning() == 0)
	{
		if (m_pWorld != 0 && RaceHandler::m_pWorld->m_pCameraManager->IsRunning() != 0)
		{
			return 0;
		}
		return 1;
	}
	return 0;
}

// every racer on a viewport in use gets its default game camera back
void RaceHandler::ResetGameCameras()
{
	const int views = m_pWorld->m_pCameraManager->m_numViewsInUse;
	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		if (m_ppCar[i] != 0)
		{
			const int view = static_cast<int>(m_ppCar[i]->m_view);
			if (view >= 0 && view < views)
			{
				m_ppCar[i]->SetDefaultGameCamera(0.0f);
			}
		}
	}
}

void RaceHandler::CreateRacer(int index)
{
	const int type = GameManager::m_GameConfig.m_driverTypes[index];
	RacerInfo* const info = GameManager::m_GameConfig.m_pRacerInfo[index];
	if (type != EControlType_AI && type != EControlType_RemoteAI && GameManager::m_GameConfig.m_carFlags[index] != 0)
	{
		m_ppCar[index] = m_pWorld->m_pCarManager->CreateNonRacerCar(info, GameDataLoader::m_carPath[index]);
		m_ppDrivers[index] = 0;
		return;
	}
	m_ppCar[index] = m_pWorld->m_pCarManager->CreateCar(info, GameDataLoader::m_carPath[index]);
	m_ppDrivers[index] = m_pWorld->m_pDriverManager->CreateDriver(info, GameDataLoader::m_DriverPath[index].name);
}

// the track with its navigation file, added to the world; the compressed position range and the
// weapons' default launch position follow its centre
void RaceHandler::CreateTrack()
{
	m_pTrack = m_pWorld->m_pTrackManager->CreateTrack(GameManager::m_GameConfig.m_pTrack, GameDataLoader::m_NavData);
	m_pTrack->AddToWorld();
	RacerCompressedPosition::OnTrackSetup(m_pTrack);
	WeaponLaunchProperties::ms_DefaultPosition = RacerCompressedPosition::ms_absoluteBox.m_centre;
}

void RaceHandler::SetAllRacersAlternateState(unsigned int alternate)
{
	// not in the animation viewer event
	if (GameManager::m_GameConfig.m_pEvent != 0 && GameManager::m_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer)
	{
		return;
	}
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		if (m_ppCar[i] != 0)
		{
			m_ppCar[i]->SetIsAlternateVersion(alternate, 1);
		}
	}
}

Racer* RaceHandler::GetCarWithPhysicsBody(const SlBody* body)
{
	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && racer->GetPhysicsBody() == body)
		{
			return racer;
		}
	}
	return 0;
}

void RaceHandler::RestartRace()
{
	m_pRaceHandler->m_stateMachine->ReqGoto(StateID_RestartRace);
}

void RaceHandler::StartRollingStart()
{
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			racer->SwitchToRollingStart();
		}
	}
}

namespace
{
	// not in the original game: the test hooks' and the frame profile's state for the race (RaceHandler::Update), made
	// new for each race and restart
	struct RaceHandlerTestState
	{
		unsigned int m_racingTicks;  // the ticks in eRaceSituation_Racing
		int m_driveMode;             // the first car's drive mode at the last update (-1: none yet)
		unsigned int m_transforms;   // its drive mode changes
		bool m_haveCamera;           // m_lastCamera is set
		SlSimdMath::SlVector4 m_lastCamera;  // the first car's camera at the last feel line
	};
	RaceHandlerTestState g_RaceHandler_test = { 0, -1, 0, false };

	// SART_STUNTTEST (SartTestHooks.h): the first car takes its stunts from a keyboard key held by a timed pattern and
	// read as a local player's stunt buttons are (Racer), its AI's stunt choices dropped (Racer::HandleInputStunt). The key
	// is one the keyboard's virtual pad and the car's control scheme read as a stunt, found by trying each (one for each drive mode's
	// scheme). A press is made only while the car could start a stunt (in the air, its stunt stick let go, no stunt
	// running), at a random time within the next 1/60 s from the read that saw it could (so presses fall at every
	// phase of a tick), alternately held 45 ms and a 10 ms flick (shorter than 1/60 s), at least half a second
	// apart; a stunt's start is timed from the latest press, once.
	const double kStuntTestTick = 1.0 / 60.0;
	const double kStuntTestHold[2] = { 0.045, 0.010 };
	const double kStuntTestGap = 0.5;

	struct StuntTestState
	{
		Racer* m_car;                       // while racing
		SlGamepadVirtual_Platform* m_pad;   // the keyboard's pad (0: none found)
		int m_keys[3];                      // a stunt key for the car, boat and plane schemes, -1 none
		int m_searched;
		__int64 m_start;                    // no press before this (counter)
		__int64 m_frequency;
		unsigned int m_presses;             // presses made
		__int64 m_lastPress;                // the latest press's time
		__int64 m_pressEnd;                 // its release (0: none held or due)
		int m_lastKind;
		int m_lastStarted;                  // a stunt started from it
		unsigned int m_random;
	};
	StuntTestState g_RaceHandler_stuntTest = { 0, 0, { -1, -1, -1 }, 0, 0, 0, 0, 0, 0, 0, 0, 12345u };

	// the car could start a stunt now (RacerStunt::UpdateService's test, the stunt stick let go)
	bool RaceHandler_StuntTestReady(const Racer* car)
	{
		const RacerStunt* const stunt = static_cast<const RacerStunt*>(car->m_services.GetService(ServiceHash_RACERSTUNT));
		return stunt != 0 && stunt->m_inAir != 0 && stunt->m_active != 0 && stunt->m_stickReleased != 0 &&
			car->GetIsPerformingStunt() == 0 && car->GetCanTriggerStunt() != 0;
	}

	int RaceHandler_StuntTestScheme(const Racer* car)
	{
		return car->m_driveMode == eDriveMode_Plane ? 2 : (car->m_driveMode == eDriveMode_Boat ? 1 : 0);
	}

	// SlKeyboard_Platform's test key: the pattern's (counting presses as they begin)
	int RaceHandler_StuntTestKey()
	{
		StuntTestState& test = g_RaceHandler_stuntTest;
		if (test.m_car == 0 || test.m_pad == 0 || test.m_start == 0)
		{
			return -1;
		}
		LARGE_INTEGER now;
		QueryPerformanceCounter(&now);
		const double frequency = static_cast<double>(test.m_frequency);
		if (test.m_pressEnd != 0 && now.QuadPart >= test.m_pressEnd)
		{
			test.m_pressEnd = 0;
			test.m_start = now.QuadPart + static_cast<__int64>(kStuntTestGap * frequency);
		}
		if (test.m_pressEnd == 0 && now.QuadPart >= test.m_start && RaceHandler_StuntTestReady(test.m_car))
		{
			test.m_random = test.m_random * 1103515245u + 12345u;
			const double offset = static_cast<double>((test.m_random >> 8) & 0xFFFF) / 65536.0 * kStuntTestTick;
			test.m_lastKind = static_cast<int>(test.m_presses & 1);
			test.m_lastPress = now.QuadPart + static_cast<__int64>(offset * frequency);
			test.m_pressEnd = test.m_lastPress + static_cast<__int64>(kStuntTestHold[test.m_lastKind] * frequency);
			test.m_lastStarted = 0;
			++SeTickRate::g_statStuntPresses[test.m_lastKind];
			++test.m_presses;
		}
		const bool held = test.m_pressEnd != 0 && now.QuadPart >= test.m_lastPress;
		return held ? test.m_keys[RaceHandler_StuntTestScheme(test.m_car)] : -1;
	}

	// the keyboard's virtual pad and a stunt key for each scheme, found by holding every key in turn
	void RaceHandler_StuntTestSearch(Racer* car)
	{
		StuntTestState& test = g_RaceHandler_stuntTest;
		test.m_searched = 1;
		g_SlKeyboard_Platform_testHeldKey = &RaceHandler_StuntTestKey;
		const SlInputDeviceVector* const devices = SlInput::m_Gamepad;
		const unsigned int count = devices != 0 ? static_cast<unsigned int>(devices->size()) : 0;
		for (unsigned int i = 0; i < count && test.m_pad == 0; ++i)
		{
			SlInputDevice* const device = (*devices)[i];
			if (device == 0 || strcmp(device->GetClassName(), "SlGamepadVirtual_Platform") != 0)
			{
				continue;
			}
			SlGamepadVirtual_Platform* const pad = static_cast<SlGamepadVirtual_Platform*>(device);
			SlKeyboard* keyboard = 0;
			for (unsigned int m = 0; m < pad->m_analogConfigs.size(); ++m)
			{
				SlInputDevice* const source = pad->m_analogConfigs[m].m_device;
				if (source != 0 && source->GetType() == SlInputDeviceType_Keyboard)
				{
					keyboard = static_cast<SlKeyboard*>(source);
				}
			}
			for (unsigned int m = 0; m < pad->m_analogMappings.size(); ++m)
			{
				SlInputDevice* const source = pad->m_analogMappings[m].m_device;
				if (source != 0 && source->GetType() == SlInputDeviceType_Keyboard)
				{
					keyboard = static_cast<SlKeyboard*>(source);
				}
			}
			if (keyboard == 0)
			{
				continue;
			}
			// each key held for a rebuild of the pad's state
			SlKeyboardRecord& records = keyboard->m_pKeyboardRecords[keyboard->GetCleanedFocusChannelRead(10)];
			for (int scheme = 0; scheme < 3; ++scheme)
			{
				const ControlScheme* const controls = &ControlSchemeList::GetPadSchemeList(pad, car->m_pUser)->m_schemes[scheme];
				for (int key = 0; key < 256 && test.m_keys[scheme] < 0; ++key)
				{
					const unsigned int down = records.m_down[key];
					records.m_down[key] = 1;
					pad->ProcessState();
					if (BehaviourHuman::ReadStuntButtons(controls, pad, 0) != eStuntDirection_None)
					{
						test.m_keys[scheme] = key;
					}
					records.m_down[key] = down;
				}
				pad->ProcessState();
				SeTickRate::g_statStuntKeys[scheme] = test.m_keys[scheme];
			}
			if (test.m_keys[0] >= 0)
			{
				test.m_pad = pad;
			}
			else
			{
				test.m_keys[0] = test.m_keys[1] = test.m_keys[2] = -1;
			}
		}
		LARGE_INTEGER now;
		LARGE_INTEGER frequency;
		QueryPerformanceCounter(&now);
		QueryPerformanceFrequency(&frequency);
		test.m_frequency = frequency.QuadPart;
		// no press for a second
		test.m_start = now.QuadPart + frequency.QuadPart;
	}

	// at each update: the car while racing, searched for once
	void RaceHandler_StuntTestUpdate(Racer* car)
	{
		StuntTestState& test = g_RaceHandler_stuntTest;
		test.m_car = car;
		if (car != 0 && test.m_searched == 0)
		{
			RaceHandler_StuntTestSearch(car);
		}
	}

	void RaceHandler_ResetTestState()
	{
		g_RaceHandler_test.m_racingTicks = 0;
		g_RaceHandler_test.m_driveMode = -1;
		g_RaceHandler_test.m_transforms = 0;
		g_RaceHandler_test.m_haveCamera = false;
	}

	// a test weapon (SART_MACHINEGUN, SART_WEAPON) made the racer's current one, any other thrown away; its launcher, or
	// 0 when the racer cannot hold it
	WeaponLauncherBase* RaceHandler_HoldTestWeapon(Racer* racer, int type)
	{
		Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
		if (inventory == 0)
		{
			return 0;
		}
		WeaponLauncherBase* launcher = inventory->GetCurrentWeaponLauncher();
		if (launcher == 0 || launcher->GetWeaponType(0) != type)
		{
			const int context = inventory->m_context;
			for (int slot = 0; slot < inventory->m_totalSlots[context]; ++slot)
			{
				if (inventory->m_slots[context][slot].m_weapon >= 0 && inventory->m_slots[context][slot].m_weapon != type)
				{
					inventory->RemoveWeapon(slot);
				}
			}
			inventory->AddWeapon(static_cast<WeaponType>(type), 0, 0, 0, 0);
			for (int slot = 0; slot < inventory->m_totalSlots[context]; ++slot)
			{
				if (inventory->m_slots[context][slot].m_weapon == type)
				{
					inventory->m_selectedSlot[context] = slot;
				}
			}
			launcher = inventory->GetCurrentWeaponLauncher();
		}
		return launcher != 0 && launcher->GetWeaponType(0) == type ? launcher : 0;
	}

	// SART_WEAPON (SartTestHooks.h): the first car fires the listed weapon types in turn, one every four seconds, and
	// every weapon in the race is written to SART_WEAPONLOG at each tick
	void RaceHandler_WeaponTestUpdate(Racer* racer, unsigned int racingTicks)
	{
		const char* const types = getenv("SART_WEAPON");
		const char* const path = getenv("SART_WEAPONLOG");
		if (types == 0 || types[0] == 0 || path == 0 || path[0] == 0 || racer == 0)
		{
			return;
		}
		static FILE* s_log = 0;
		if (s_log == 0)
		{
			s_log = fopen(path, "w");
			if (s_log == 0)
			{
				return;
			}
		}
		WeaponManager* const weapons = RaceHandler::m_pWorld->m_pWeaponManager;
		const unsigned int turn = 4 * SeTickRate::g_rate;
		if (racingTicks % turn == 0)
		{
			unsigned int count = 1;
			for (const char* c = types; *c != 0; ++c)
			{
				count += *c == ',' ? 1 : 0;
			}
			const char* type = types;
			for (unsigned int skip = (racingTicks / turn - 1) % count; skip != 0; --skip)
			{
				type = strchr(type, ',') + 1;
			}
			if (RaceHandler_HoldTestWeapon(racer, atoi(type)) != 0)
			{
				weapons->m_launchers.UpdateLauncher(racer, 1, 0, 1, 0, 0);
			}
		}
		// "<racing seconds> <weapon> <type> <surface> <owner> <age> <x> <y> <z> <the owner's speed> <its target, a rocket's> <metres from
		// the owner to the next car ahead, 0: none>"
		unsigned int index = 0;
		for (WeaponObject* weapon = weapons->GetFirstActiveWeapon(index); weapon != 0; weapon = weapons->GetNextActiveWeapon(index))
		{
			const Racer* const owner = weapon->m_pOwnerRacer;
			const SlSimdMath::SlVector4& at = weapon->m_model.row[3];
			const Racer* const target = WeaponObject::IsTypeRocket(weapon->m_type) != 0 ? weapon->m_pRocket->m_pTarget : 0;
			float ahead = 0.0f;
			for (int i = 0; owner != 0 && i < RaceHandler::m_iNumCarsInRace; ++i)
			{
				Racer* const other = RaceHandler::m_ppCar[i];
				const float metres = other != owner ? owner->m_lineTracker.GetTrackDistToMetres(&other->m_lineTracker) : 0.0f;
				ahead = metres > 0.0f && (ahead == 0.0f || metres < ahead) ? metres : ahead;
			}
			fprintf(s_log, "%.4f %u %d %d %d %.3f %.3f %.3f %.3f %.2f %d %.1f\n",
				static_cast<double>(racingTicks) / SeTickRate::g_rate, index, static_cast<int>(weapon->m_type),
				static_cast<int>(weapon->m_surfaceType), owner != 0 ? owner->m_index : -1, weapon->m_age, at.X(), at.Y(), at.Z(),
				owner != 0 ? owner->m_accelHistory.m_speed : 0.0f, target != 0 ? target->m_index : -1, ahead);
		}
		if (racingTicks % SeTickRate::g_rate == 0)
		{
			fflush(s_log);
		}
	}
}

Racer* RaceHandler_StuntTestCar()
{
	return g_RaceHandler_stuntTest.m_car;
}

SlGamepadVirtual_Platform* RaceHandler_StuntTestPad(const Racer* car, const ControlScheme** scheme)
{
	StuntTestState& test = g_RaceHandler_stuntTest;
	if (test.m_pad == 0 || car != test.m_car)
	{
		return 0;
	}
	*scheme = &ControlSchemeList::GetPadSchemeList(test.m_pad, car->m_pUser)->m_schemes[RaceHandler_StuntTestScheme(car)];
	return test.m_pad;
}

// a stunt's start: timed from the latest press, the first start after it
void RaceHandler_StuntTestStarted(const Racer* racer)
{
	StuntTestState& test = g_RaceHandler_stuntTest;
	if (racer == 0 || racer != test.m_car || test.m_pad == 0)
	{
		return;
	}
	if (test.m_presses == 0 || test.m_lastStarted != 0)
	{
		++SeTickRate::g_statStuntExtra;
		return;
	}
	test.m_lastStarted = 1;
	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	const float ms = static_cast<float>(static_cast<double>(now.QuadPart - test.m_lastPress) * 1000.0 / static_cast<double>(test.m_frequency));
	++SeTickRate::g_statStuntStarts[test.m_lastKind];
	SeTickRate::g_statStuntLatency[test.m_lastKind] += ms;
	if (SeTickRate::g_statStuntLatencyMax[test.m_lastKind] < ms)
	{
		SeTickRate::g_statStuntLatencyMax[test.m_lastKind] = ms;
	}
}

void RaceHandler::Reset()
{
	RaceHandler_ResetTestState();
	m_fTimeLimit = 0.0f;
	m_SetupState = kSetupState_Tables;
	m_eRaceSituation = eRaceSituation_None;
	m_bIsRaceTimerActive = 0;
	m_bInPostRaceTimer = 0;
	m_eGameResult = 0;
	m_iNumLaps = 0;
	m_iNumActiveRacers = 0;
	m_iNumFinishers = 0;
	m_iNumEliminated = 0;
	for (int i = 0; i < kMaxRacers; ++i)
	{
		m_EliminatedRacers[i] = 0;
	}
	memset(m_FinalPositions, 0, sizeof(m_FinalPositions));
	memset(m_PreviousRacePositions, 0, sizeof(m_PreviousRacePositions));
	m_RaceTime.m_fTime = 0.0f;
	m_PostRaceTimer.m_fTime = 0.0f;
	m_CameraRequest.m_pGroup = 0;
	m_CameraRequest.m_type = eCameraGroupType_Sequence;
	m_CameraRequest.m_index = -1;
	m_CurrentCamera.m_pGroup = 0;
	m_CurrentCamera.m_type = eCameraGroupType_Sequence;
	m_CurrentCamera.m_index = -1;

	if (m_pGameType != 0)
	{
		m_pGameType->Reset();
		m_pGameType->OnRestart();
	}
	if (m_pGameSecondaryType != 0)
	{
		m_pGameSecondaryType->Reset();
		m_pGameSecondaryType->OnRestart();
	}
	if (DynamicObjectManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		DynamicObjectManager::ms_pSE_RTTI_SINGLETON->Enable(1);
	}
	m_bPauseAsSoonAsReady = 0;
	m_bDontEstimateTimes = 0;
}

void RaceHandler::SetupPositionArrays()
{
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		m_pRacePositions[i].m_key = 0.0f;
		m_pRacePositions[i].m_racer = i;
		m_FinalPositions[i].m_racer = 0xFF;
		m_FinalPositions[i].m_reason = 0;
	}
}

// every active racer's stats restart on the race's laps, the racers' starting order
// counted from the back
void RaceHandler::InitCarRaceStats()
{
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		Racer* const car = GetCar(i);
		RacerStats* const stats = car != 0 ? car->m_pRacerStats : 0;
		if (stats != 0)
		{
			stats->Init(m_iNumActiveRacers - i - 1, m_iNumLaps);
		}
	}
}

void RaceHandler::UpdateRacerInfos()
{
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0)
			{
				stats->Update();
			}
		}
	}
}

void RaceHandler::ResetRacerAudio()
{
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			RacerAudio* const audio = static_cast<RacerAudio*>(
				racer->m_services.GetService(ServiceHash_RACERAUDIO));
			if (audio != 0)
			{
				audio->ResetDriverMode();
			}
		}
	}
}

void RaceHandler::UpdateTimers()
{
	if (m_bIsRaceTimerActive == 0)
	{
		return;
	}

	m_RaceTime.m_fTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			RacerStats* const stats = racer->m_pRacerStats;
			if (stats != 0)
			{
				stats->UpdateLapTime(m_RaceTime.m_fTime);
			}
		}
	}
}

void RaceHandler::UpdatePostRaceTimer()
{
	m_PostRaceTimer.m_fTime += SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
}

void RaceHandler::UpdateCurrentPositions()
{
	memset(m_pRacePositions, 0, m_iNumActiveRacers * sizeof(RacePosition));

	// the secondary game type may take over the ordering
	if (m_pGameSecondaryType != 0)
	{
		if (m_pGameSecondaryType->OverridePositionsAsSecondary() != 0)
		{
			m_pGameSecondaryType->UpdateCurrentPositions(
				m_pRacePositions);
			return;
		}
	}
	if (m_pGameType != 0)
	{
		m_pGameType->UpdateCurrentPositions(m_pRacePositions);
	}
}

int RaceHandler::GetCurrentPosition(int racerIndex)
{
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		if (m_pRacePositions[i].m_racer == racerIndex)
		{
			return i;
		}
	}
	return -1;
}

float RaceHandler::GetDistanceBetweenPositions(int first, int second)
{
	if (first < m_iNumActiveRacers && second < m_iNumActiveRacers)
	{
		return m_pRacePositions[first].m_key - m_pRacePositions[second].m_key;
	}
	return 0.0f;
}

bool RaceHandler::GetIsFinished(int racer)
{
	for (int i = 0; i < m_iNumFinishers; ++i)
	{
		if (m_FinalPositions[i].m_racer == racer)
		{
			return true;
		}
	}
	return false;
}

int RaceHandler::GetFinishReason(int racerIndex)
{
	for (int i = 0; i < m_iNumFinishers; ++i)
	{
		if (m_FinalPositions[i].m_racer == racerIndex)
		{
			return m_FinalPositions[i].m_reason;
		}
	}
	return 0;
}

int RaceHandler::GetFinalPositionForRacer(int racerIndex)
{
	for (int i = 0; i < m_iNumFinishers; ++i)
	{
		if (m_FinalPositions[i].m_racer == racerIndex)
		{
			return i;
		}
	}
	return -1;
}

int RaceHandler::GetNumHumanFinishers()
{
	int count = 0;
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (GetIsFinished(i) && !racer->IsUnderAiControl())
		{
			++count;
		}
	}
	return count;
}

unsigned int RaceHandler::GetNumHumanRacers()
{
	int count = 0;
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0 && !racer->IsUnderAiControl())
		{
			++count;
		}
	}
	return count;
}

int RaceHandler::GetBestHumanRacer()
{
	int best = -1;
	int bestPosition = 9999;
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			const int position = racer->m_pRacerStats->m_position;
			if (!racer->IsUnderAiControl() && position < bestPosition)
			{
				best = i;
				bestPosition = position;
			}
		}
	}
	return best;
}

int RaceHandler::GetBestAIRacer()
{
	int best = -1;
	int bestPosition = 9999;
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			const int position = racer->m_pRacerStats->m_position;
			if (racer->IsUnderAiControl() && position < bestPosition)
			{
				best = i;
				bestPosition = position;
			}
		}
	}
	return best;
}

// A racer's position counting only the other racers that are neither AI (EControlType_AI) nor remote AI
// (EControlType_RemoteAI) and not the racer with the given id: its position less the number of such racers ahead of it.
int RaceHandler::GetPositionAI(int index, int id)
{
	int ahead = 0;
	const Racer* const racer = RaceHandler::GetCar(index);
	const int position = racer->m_pRacerStats->m_position;
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const other = RaceHandler::GetCar(i);
		const int control = other->m_control;
		if (control == EControlType_AI || control == EControlType_RemoteAI || other->m_index == id)
		{
			continue;
		}
		if (position > other->m_pRacerStats->m_position)
		{
			++ahead;
		}
	}
	return position - ahead;
}

RacePosition* RaceHandler::GetRacerInFront(int place, unsigned int humans, unsigned int ai)
{
	for (int i = place - 1; i >= 0; --i)
	{
		const Racer* const racer = GetCar(m_pRacePositions[i].m_racer);
		if (racer != 0 && (racer->IsUnderAiControl() ? ai != 0 : humans != 0))
		{
			return &RaceHandler::m_pRacePositions[i];
		}
	}
	return 0;
}

RacePosition* RaceHandler::GetRacerBehind(int place, unsigned int humans, unsigned int ai)
{
	for (int i = place + 1; i < m_iNumCarsInRace; ++i)
	{
		const Racer* const racer = GetCar(m_pRacePositions[i].m_racer);
		if (racer != 0 && (racer->IsUnderAiControl() ? ai != 0 : humans != 0))
		{
			return &RaceHandler::m_pRacePositions[i];
		}
	}
	return 0;
}

float RaceHandler::EstimateTime(int racerIndex, float leaderTime, float leaderDistance)
{
	const Racer* const racer = RaceHandler::GetCar(racerIndex);
	RacerStats* const stats = racer != 0 ? racer->m_pRacerStats : 0;

	if (m_bDontEstimateTimes != 0)
	{
		if (racer != 0 && (racer->m_statusController.m_activeStatusMask & status_Eliminated) != 0)
		{
			return kNoTime;
		}
		return 0.0f;
	}

	if (stats == 0)
	{
		return kNoTime;
	}
	if (leaderTime >= kNoTime)
	{
		stats->m_finishTime = leaderTime;
		return kNoTime;
	}

	// a human in a one lap (elimination style) event gets no time
	if (!RaceHandler::GetCar(racerIndex)->IsUnderAiControl() && m_pCurrentEvent->m_numRounds == 1)
	{
		stats->m_finishTime = kNoTime;
		return kNoTime;
	}

	if (leaderDistance < 1.0f)
	{
		leaderDistance = 1.0f;
	}
	const float fraction = stats->GetCurrentTrackDistance(1) / leaderDistance;
	float scale = 1.0f;
	if (!(fraction > 1.0f))
	{
		scale = fraction;
		if (fraction < 0.75f)
		{
			scale = fraction / 3.0f + 0.5f;
		}
	}
	const float estimate = leaderTime / scale;
	stats->m_finishTime = estimate;
	return estimate;
}

// The final order: the finishers sorted by race time, or by position between two racers that both finished
// without completing the race (TimeOver, Beaten); the game type (the secondary one when there is one) may
// reorder them; every finisher then takes its place as its position. A forced position for racer 0
// (1-based) swaps racer 0's entry into that place.

void RaceHandler::SortFinalPositions()
{
	qsort(m_FinalPositions, m_iNumFinishers, sizeof(Finisher), sort_final_positions_by_time);
	if (m_pGameSecondaryType != 0)
	{
		m_pGameSecondaryType->SortFinalPositions(m_FinalPositions, m_iNumFinishers);
	}
	else
	{
		m_pGameType->SortFinalPositions(m_FinalPositions, m_iNumFinishers);
	}
	for (int i = 0; i < m_iNumFinishers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(m_FinalPositions[i].m_racer);
		RacerStats* const stats = racer != 0 ? racer->m_pRacerStats : 0;
		stats->m_position = i;
	}
	const int forced = GameManager::m_GameConfig.m_forcedPlayerPosition - 1;
	if (forced < 0 || forced >= m_iNumFinishers || m_iNumFinishers <= 0)
	{
		return;
	}
	for (int i = 0; i < m_iNumFinishers; ++i)
	{
		if (m_FinalPositions[i].m_racer == 0)
		{
			const Finisher swapped = m_FinalPositions[forced];
			m_FinalPositions[forced] = m_FinalPositions[i];
			m_FinalPositions[i] = swapped;
		}
	}
}

void RaceHandler::OnNetMessage_FillWater()
{
	WaterManager::ms_pSE_RTTI_SINGLETON->FillAllWater(false);
}

// the racer's finish (its time and why) goes to every peer
void RaceHandler::SendNetMessage_RacerFinished(Racer* racer, eFinishReason reason)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	NetMessage_RacerFinished* const message = static_cast<NetMessage_RacerFinished*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_RacerFinished));
	if (message == 0)
	{
		return;
	}
	const RacerStats* const stats = racer->m_pRacerStats;
	message->SetRacerIndex(racer->m_index);
	message->SetFinishTime(stats->m_finishTime);
	message->SetReason(reason);
	RaceNetDebugPrintf("Sending racer %d finished message (Reason: %d)...\n", racer->m_index, static_cast<int>(reason));
	sender->SendMessage(message, 0);
}

void RaceHandler::OnNetMessage_RacerFinished(NetMessage_RacerFinished* message)
{
	const int index = message->GetRacerIndex();
	const eFinishReason reason = message->GetReason();
	const float finishTime = message->GetFinishTime();
	Racer* const racer = RaceHandler::GetCar(index);
	if (racer == 0)  // not in the original: the test
	{
		return;
	}
	switch (reason)
	{
	case eFinishReason_Finished:
		::MessageManager::Send(MSG_RACE_COMPLETED, 0, racer, 0, 1);
		break;
	case eFinishReason_TimeOver:
		::MessageManager::Send(MSG_RACE_TIMEUP, 0, racer, 0, 1);
		break;
	case eFinishReason_Eliminated:
		::MessageManager::Send(MSG_RACE_ELIMINATED, 0, racer, 0, 1);
		break;
	case eFinishReason_Failed:
		::MessageManager::Send(MSG_RACE_FAILED, 0, racer, 0, 1);
		break;
	case eFinishReason_Beaten:
		::MessageManager::Send(MSG_RACE_DNF, 0, racer, 0, 1);
		break;
	default:
		break;
	}
	// not in the original: a racer is listed once, so the list cannot overflow
	bool listed = false;
	for (int i = 0; i < m_iNumFinishers; ++i)
	{
		listed = listed || m_FinalPositions[i].m_racer == index;
	}
	if (!listed && m_iNumFinishers < kMaxRacers)
	{
		m_FinalPositions[m_iNumFinishers].m_racer = index;
		m_FinalPositions[m_iNumFinishers].m_reason = reason;
		++m_iNumFinishers;
	}
	const unsigned int viewport = racer->m_view;
	if (viewport != Racer::kNoView)
	{
		HUD::MsgParam mask(static_cast<int>(0xFFFFDFFF));
		m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_HIDE_ELEMENTS, viewport,
			&mask, 1);
		HUD::MsgParam off(0);
		m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_MODS_ENABLE_GROUP, racer->m_view,
			&off, 1);
	}
	racer->m_pRacerStats->m_finishTime = finishTime;
	SortFinalPositions();
	racer->StopAllStarPower(0);
}

void RaceHandler::SendNetMessage_RaceComplete(eGameResult result, unsigned int all)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	NetMessage_RaceComplete* const message = static_cast<NetMessage_RaceComplete*>(factory->CreateMessage(RaceNetMessageFactory::kMessage_RaceComplete));
	if (message == 0)
	{
		return;
	}
	message->SetParameters(result, all);
	RaceNetDebugPrintf("Sending race complete message...\n");
	sender->SendMessage(message, 0);
}

void RaceHandler::RaceEventInterface(int racerIndex, int event, int param, void* data)
{
	if (m_pGameType != 0)
	{
		m_pGameType->RaceEventInterface(racerIndex, event, param, data);
		if (m_pGameSecondaryType != 0)
		{
			m_pGameSecondaryType->RaceEventInterface(racerIndex, event, param, data);
		}
	}
}

// the first human in the positions
int RaceHandler::IsLeadingHuman(Racer* racer)
{
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const car = RaceHandler::GetCar(m_pRacePositions[i].m_racer);
		if (!(car->IsUnderAiControl()))
		{
			return car == racer;
		}
	}
	return 0;
}

// the first AI racer in the positions
int RaceHandler::IsLeadingAI(Racer* racer)
{
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const car = RaceHandler::GetCar(m_pRacePositions[i].m_racer);
		if (car->IsUnderAiControl())
		{
			return car == racer;
		}
	}
	return 0;
}

Racer* RaceHandler::GetRacerOfControlType(EControlTypes type)
{
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		Racer* const racer = m_ppCar[i];
		if (racer != 0 && static_cast<unsigned int>(racer->m_control) == static_cast<unsigned int>(type))
		{
			return racer;
		}
	}
	return 0;
}

// the racer that a viewport shows
Racer* RaceHandler::GetCarForViewport(int viewport)
{
	if (m_ppCar != 0)
	{
		for (int i = 0; i < m_iNumCarsInRace; ++i)
		{
			if (m_ppCar[i] != 0 && static_cast<int>(m_ppCar[i]->m_view) == viewport)
			{
				return m_ppCar[i];
			}
		}
	}
	return 0;
}

// the data pointer is the new state (1 on, 0 off).
void SeWindowNode::SetUseSceneManagerTasks(SlRenderContext& context, void* data)
{
	if (m_bUseSceneManagerTasks && data == 0)
	{
		OnDeactivateTaskList(context, 0);
	}
	SetWindowFlag(WindowFlag_UseSceneManagerTasks, (reinterpret_cast<size_t>(data) & 1) != 0);
}

void RaceHandler::ExposeVariables()
{
	for (int i = 0; i < 32; ++i)
	{
		k_MESHFLAGS[i] = 0;
	}
	SlRcListener* const listener = SlPhysicsManager::ms_pConnectionListener;
	if (listener == 0 || m_QaGroupHandle != 0)
	{
		return;
	}
	m_QaGroupHandle = listener->AddGroup("QA Helpers", 0, 0, 0, 7);
	listener->AddGap(m_QaGroupHandle, "Set Before Next Race");
	listener->AddExposedBool(m_QaGroupHandle, "Instant_Finish", &GameManager::m_GameConfig.m_forceRaceComplete, 1, 0);
	listener->AddExposedBool(m_QaGroupHandle, "One Lap Race", &GameManager::m_GameConfig.m_debugOneLapRace, 1, 0);
	listener->AddExposedInt(m_QaGroupHandle, "Fruit_Machine_Gift", &GameManager::m_GameConfig.m_debugFruitMachineAward, 0, 44, 1, 0);
	listener->AddGap(m_QaGroupHandle, "Set During Race");
	listener->AddExposedInt(m_QaGroupHandle, "Finish Position", &GameManager::m_GameConfig.m_forcedPlayerPosition, 0, 10, 1, 0);
	listener->AddExposedFloat(m_QaGroupHandle, "Scoring Move Multiplier", &ScoringMoveSetup::globalScoreMultiplier, 1.0f, 10.0f, 1.0f, 1, 0);
	listener->AddExposedBool(m_QaGroupHandle, "Pass_WT_Event", &GameManager::m_GameConfig.m_allEventsSucceed, 1, 0);
	listener->AddGap(m_QaGroupHandle, "Debug Rendering");
	listener->AddExposedBool(m_QaGroupHandle, "Show SignIn Status", &g_SignInDebugDrawEnabled, 1, 0);
	listener->AddExposedBool(m_QaGroupHandle, "Show Rich Presence", &g_PresenceDebugDrawEnabled, 1, 0);
	listener->AddExposedBool(m_QaGroupHandle, "Show Trigger Phantoms", &g_bShowTriggerPhantoms, 1, 0);
}

RaceHandlerObject::RaceHandlerObject()
{
	for (int i = 0; i < 32; ++i)
	{
		k_MESHFLAGS[i] = 0;
	}
	m_QaGroupHandle = 0;
	m_stateMachine = new StateMachine();
	RaceHandler::Reset();
}

void RaceHandler::OnCreate()
{
	if (m_pRaceHandler == 0)
	{
		m_pRaceHandler = new RaceHandlerObject();
	}
	m_pWorld = 0;
	m_pTrack = 0;
	m_pCurrentEvent = 0;
	m_pCurrentGame = 0;
	m_pGameType = 0;
	m_pGameSecondaryType = 0;
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	m_ppDrivers = static_cast<Driver**>(g_pGlobalAllocator->Alloc(10 * sizeof(Driver*), 4, 1, 0));
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	m_ppCar = static_cast<Racer**>(g_pGlobalAllocator->Alloc(10 * sizeof(Racer*), 4, 1, 0));
	if (g_pGlobalAllocator == 0)
	{
		g_pGlobalAllocator = GetGlobalAllocator();
	}
	m_pRacePositions = static_cast<RacePosition*>(g_pGlobalAllocator->Alloc(10 * sizeof(RacePosition), 4, 1, 0));
	m_iNumCarsInRace = 10;
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		m_ppDrivers[i] = 0;
		m_ppCar[i] = 0;
		m_pRacePositions[i].m_racer = 0;
		m_pRacePositions[i].m_key = 0.0f;
	}
	m_pRaceHandler->m_stateMachine->m_pOwnerObject = 0;
	m_pRaceHandler->m_stateMachine->SetDebugName("GameManager");
	m_pRaceHandler->m_stateMachine->Flush();
	m_bCmdLineTrackPreview = SeApp::ms_pSingleton->FindCommandLineArg("trackpreview") != 0;
	Reset();
}

// Shutting the race handler down: the "QA Helpers" debug variables leave the physics manager's
// connection listener (RemoveGroup) and the race handler object goes.
void RaceHandler::OnDelete()
{
	if (SlPhysicsManager::ms_pConnectionListener != 0 && m_QaGroupHandle != 0)
	{
		SlPhysicsManager::ms_pConnectionListener->RemoveGroup("QA Helpers", 0);
		m_QaGroupHandle = 0;
	}
	SeTickRate::g_statRace = 0;
	RaceHandlerObject* const handler = m_pRaceHandler;
	if (handler != 0)
	{
		delete handler->m_stateMachine;
		operator delete(handler);
		m_pRaceHandler = 0;
	}
}

// one viewport per racer that has its own (at least one; four with the split screen renderer), plus one for the DRC
// player on the secondary screen unless "NoDRCViewport" is given. The racers' render masks and default cameras follow
// their viewport.
void RaceHandler::CreateGameViewports()
{
	const int secondary = GameManager::m_GameConfig.m_secondaryScreenUser;
	int numViewports = 0;
	int numAssigned = 0;
	int drcRacer = -1;
	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		m_ppCar[i]->m_view = Racer::kNoView;
		if (m_ppCar[i]->IsDRCPlayer() && secondary >= 0)
		{
			drcRacer = i;
		}
		else if (((GameManager::m_GameConfig.m_driverTypes[i] != EControlType_AI && GameManager::m_GameConfig.m_driverTypes[i] != EControlType_RemoteAI &&
			GameManager::m_GameConfig.m_driverTypes[i] != EControlType_Remote) || (GameManager::m_GameConfig.m_splitScreenRender != 0 && i < 4)))
		{
			++numViewports;
		}
		if (((GameManager::m_GameConfig.m_driverTypes[i] != EControlType_AI && GameManager::m_GameConfig.m_driverTypes[i] != EControlType_RemoteAI &&
			GameManager::m_GameConfig.m_driverTypes[i] != EControlType_Remote) || (GameManager::m_GameConfig.m_splitScreenRender != 0 && i < 4)))
		{
			m_ppCar[i]->m_view = numViewports - 1;
			++numAssigned;
		}
	}
	if (drcRacer >= 0 && SeApp::ms_pSingleton->FindCommandLineArg("NoDRCViewport") == 0)
	{
		m_ppCar[drcRacer]->m_view = numViewports;
	}
	if (numAssigned <= 0)
	{
		m_ppCar[0]->m_view = 0;
	}
	if (numViewports <= 0)
	{
		numViewports = 1;
	}
	if (GameManager::m_GameConfig.m_splitScreenRender != 0)
	{
		numViewports = 4;
	}
	m_pWorld->m_pCameraManager->CreateViewports(numViewports,
		(drcRacer >= 0 && SeApp::ms_pSingleton->FindCommandLineArg("NoDRCViewport") == 0) ? 1 : 0);

	int total = numViewports;
	int drcViewport = 0;
	if (drcRacer >= 0)
	{
		drcViewport = 1;
		++total;
	}
	SlSceneSSAOTask::s_bMultiViewportLowQualityEnabled = drcViewport;
	SlSceneTonalBloomColourGradingTask::s_bMultiViewportLowQualityEnabled = drcViewport;

	const unsigned int mask = total > 1 ? 2 : 1;
	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		if (m_ppCar[i] != 0)
		{
			Racer* const racer = m_ppCar[i];
			const int view = static_cast<int>(racer->m_view);
			if (view >= 0 && view < total)
			{
				racer->m_renderMask = mask << view;
			}
		}
	}

	for (int i = 0; i < GameManager::m_GameConfig.m_numCars; ++i)
	{
		if (m_ppCar[i] != 0)
		{
			Racer* const racer = m_ppCar[i];
			int view = static_cast<int>(racer->m_view);
			RacerEffects* const effects = static_cast<RacerEffects*>(racer->m_services.GetService(ServiceHash_RACEREFFECTS));
			if (effects != 0)
			{
				effects->InitForViewport();
			}
			if (view >= 0 && view < total)
			{
				GameCamera* const camera = racer->m_pGameCamera;
				if (GameManager::m_GameConfig.m_splitScreenRender != 0 && GameManager::m_GameConfig.m_numCars == 1)
				{
					m_pWorld->m_pCameraManager->SetDefaultGameCameraForViewport(0, camera);
					m_pWorld->m_pCameraManager->SetDefaultGameCameraForViewport(1, camera);
					m_pWorld->m_pCameraManager->SetDefaultGameCameraForViewport(2, camera);
					view = 3;
				}
				m_pWorld->m_pCameraManager->SetDefaultGameCameraForViewport(view, camera);
			}
		}
	}
}

// the car's drive mode from its vehicle model (car, plane or boat, else any) and the car in the track's
// world; a replay only forces the vehicle transform of that model
void RaceHandler::InitCar1(Racer* racer, bool replay)
{
	Track* const track = m_pTrack;
	if (!replay)
	{
		eDriveMode mode = eDriveMode_Any;
		switch (racer->GetRacerTransformService()->m_model)
		{
		case eVehicleType_Car:
			mode = eDriveMode_Car;
			break;
		case eVehicleType_Plane:
			mode = eDriveMode_Plane;
			break;
		case eVehicleType_Boat:
			mode = eDriveMode_Boat;
			break;
		}
		racer->SetDriveMode(mode);
		racer->AddToWorld(track->m_pRoot.Get());
		return;
	}
	switch (racer->GetRacerTransformService()->m_model)
	{
	case eVehicleType_Plane:
		racer->ForceVehicleTransform(eDriveMode_Plane, 0);
		return;
	case eVehicleType_Boat:
		racer->ForceVehicleTransform(eDriveMode_Boat, 0);
		return;
	}
	racer->ForceVehicleTransform(eDriveMode_Car, 0);
}

// the driver and the racer's animation parameters point at the racer; outside a replay the
// driver goes into the world on the vehicle's entity and body node
void RaceHandler::InitDriver(Racer* racer, Driver* driver, bool replay)
{
	if (driver == 0)
	{
		return;
	}
	driver->m_pRacer = racer;
	racer->m_pAnimationParams->m_pRacer = racer;
	driver->SetAnimParams(racer->m_pAnimationParams);
	if (!replay)
	{
		VehicleModel* const model = racer->GetVehicleModel(static_cast<eVehicleTypes>(racer->GetVehicleModelType()));
		driver->AddToWorld(static_cast<eVehicleTypes>(racer->GetVehicleModelType()), racer->GetEntity(eVehicleType_Current),
			static_cast<SeInstanceNode*>(model->m_pBodyNode.Get()));
	}
}

void RaceHandler::InitGridPosition(Racer* racer, int slot, int maxStarts, int columns, unsigned int variant)
{
	using namespace SlSimdMath;
	Track* const track = m_pTrack;
	SlMatrix4R rows;
	StoreIdentity(rows.AsMatrix4());
	SlMatrix4& matrix = rows.AsMatrix4();
	const int numStarts = static_cast<int>(track->m_startLocators.GetSize());
	if (numStarts != 0)
	{
		SeInstanceTransformNode* const* const locators = track->m_startLocators.m_ppItems;
		if (m_eRaceType == eRaceType_Arena)
		{
			const unsigned int last = static_cast<unsigned int>(numStarts - 1);
			CopyMatrix(matrix, locators[static_cast<unsigned int>(racer->m_index) < last ? static_cast<unsigned int>(racer->m_index) : last]->m_world);
		}
		else
		{
			const SlMat start(locators[0]->m_world);
			start.r[0].Store(matrix.row[0]);
			start.r[1].Store(matrix.row[1]);
			start.r[2].Store(matrix.row[2]);
			start.r[3].Store(matrix.row[3]);
			if ((GameManager::m_GameConfig.m_pEvent != 0 && GameManager::m_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer) || numStarts < maxStarts)
			{
				const float width = columns * 4.0f;
				const float across = width * -0.5f + 2.0f + static_cast<float>(static_cast<unsigned int>(slot % columns)) * 4.0f;
				const float back = static_cast<float>(static_cast<unsigned int>(slot / columns)) * -6.0f;
				const SlVec offset = _mm_setr_ps(across, 0.0f, back, 0.0f);
				SlVector4 position = (SplatY(offset) * start.r[1] + SplatX(offset) * start.r[0]) + (SplatZ(offset) * start.r[2] + start.r[3]);
				position.W() = 1.0f;
				matrix.row[3] = position;
			}
		}
	}
	if (track->GetNumGridPositions(static_cast<unsigned int>(racer->m_driveMode), 0) > 0)
	{
		unsigned int grid = 0;
		if (GameManager::m_GameConfig.m_replayMode == EReplayMode_Playing)
		{
			const RaceNetReplay* const match = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
			if (match != 0)
			{
				grid = match->m_racerWords[racer->m_index];
			}
		}
		else
		{
			const unsigned int position = Network_IsNetworkGame() ? (Network_GetGridPos(racer->m_index) & 0xFF) : static_cast<unsigned int>(racer->m_index);
			grid = static_cast<unsigned int>(m_iNumActiveRacers) - position - 1;
			if (racer->IsUnderAiControl())
			{
				grid = static_cast<unsigned int>(racer->m_index) + (GameManager::m_GameConfig.m_numAI - m_iNumActiveRacers);
			}
			GameManager::m_GameConfig.m_teams[racer->m_index] = grid;
		}
		racer->m_gridSlot = grid;
		SlMatrix4R slotMatrix;
		if (track->GenerateGridPosition(static_cast<int>(grid), slotMatrix.AsMatrix4(), static_cast<unsigned int>(racer->m_driveMode),
			variant, racer, static_cast<unsigned int>(track->IsRollingStart())))
		{
			CopyMatrix(matrix, slotMatrix.AsMatrix4());
		}
	}
	if (track->m_pInfo->m_nameHash == HASH_skiesofarcadia)
	{
		matrix.row[3].Y() = matrix.row[3].Y() + 3.0f;
	}
	racer->ResetAtTransform(matrix.row[3], matrix, 1, 1, 0, 0);
}

void RaceHandler::SetInitialRaceState(int numRacers, int numLaps, float timeLimit)
{
	m_iNumLaps = GameManager::m_GameConfig.m_debugOneLapRace != 0 ? 1 : numLaps;
	m_fTimeLimit = timeLimit;
	m_iNumActiveRacers = numRacers;
	m_RaceTime.m_fEndTime = timeLimit;
	m_RaceTime.m_fStartTime = timeLimit;
	m_iNumFinishers = 0;
	m_iNumEliminated = 0;
	m_RaceTime.m_fTime = 0.0f;
	m_bIsRaceTimerActive = 1;
	SetupPositionArrays();
	m_eGameResult = 0;
}

void RaceHandler::AddFinisher(int racerIndex, eFinishReason reason)
{
	int found = 0;
	for (; found < m_iNumFinishers; ++found)
	{
		if (m_FinalPositions[found].m_racer == racerIndex)
		{
			break;
		}
	}

	// not a finisher yet: announce it (the host does in a network game)
	if (found == m_iNumFinishers)
	{
		Racer* const racer = RaceHandler::GetCar(racerIndex);
		if (racer != 0 && (!Network_IsNetworkGame() || Network_AmIHost()))
		{
			SendNetMessage_RacerFinished(racer, reason);
		}
	}
}

float RaceHandler::GetDistanceBetweenRacers(int first, int second)
{
	if (first >= m_iNumActiveRacers || second >= m_iNumActiveRacers)
	{
		return 0.0f;
	}
	const int firstPlace = GetCurrentPosition(first);
	const int secondPlace = GetCurrentPosition(second);
	if (firstPlace < 0 || secondPlace < 0)
	{
		return 0.0f;
	}
	return GetDistanceBetweenPositions(firstPlace, secondPlace);
}

int RaceHandler::GetNumLocalHumanFinishers()
{
	int count = 0;
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (GetIsFinished(i))
		{
			const int control = racer->m_control;
			if (!(control == EControlType_AI || control == EControlType_RemoteAI) && control != EControlType_Remote)
			{
				++count;
			}
		}
	}
	return count;
}

unsigned int RaceHandler::GetNumLocalHumanRacers()
{
	unsigned int count = 0;
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const racer = RaceHandler::GetCar(i);
		if (racer != 0)
		{
			const int control = racer->m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
			{
				++count;
			}
		}
	}
	return count;
}

// The post-race timer (the flag says it runs): once a racer has finished for good (eFinishReason_Finished) and, offline,
// no human racer still racing has been idle for under 7.5 s, it starts with the game's post-race seconds
// (both copies of them hold the value; the elapsed time restarts). Returns whether it runs.
char RaceHandler::StartPostRaceTimer()
{
	if (m_bInPostRaceTimer != 0)
	{
		return m_bInPostRaceTimer;
	}
	int finisher = 0;
	while (true)
	{
		if (finisher >= m_iNumFinishers)
		{
			return 0;
		}
		if (m_FinalPositions[finisher].m_reason == eFinishReason_Finished)
		{
			break;
		}
		++finisher;
	}
	if (!Network_IsNetworkGame())
	{
		for (int i = 0; i < m_iNumActiveRacers; ++i)
		{
			if (m_ppCar == 0 || i < 0 || i >= m_iNumCarsInRace)
			{
				continue;
			}
			const Racer* const racer = m_ppCar[i];
			if (racer == 0)
			{
				continue;
			}
			const int control = racer->m_control;
			if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
			{
				continue;
			}
			bool finished = false;
			for (int f = 0; f < m_iNumFinishers; ++f)
			{
				if (m_FinalPositions[f].m_racer == i)
				{
					finished = true;
					break;
				}
			}
			if (!finished && racer->m_idleTimer < 7.5f)
			{
				return m_bInPostRaceTimer;
			}
		}
	}
	m_bInPostRaceTimer = 1;
	const int seconds = m_pCurrentGame->m_postRaceCountdownTime;
	if (seconds > 0)
	{
		m_PostRaceTimer.m_fEndTime = static_cast<float>(seconds);
		m_PostRaceTimer.m_fStartTime = m_PostRaceTimer.m_fEndTime;
		m_PostRaceTimer.m_fTime = 0.0f;
		return 1;
	}
	m_PostRaceTimer.m_fTime = 0.0f;
	return 0;
}

void RaceHandler::PerformTimeOutAction()
{
	// not in the original: every place is looked at (it began after as many places as there are finishers,
	// which misses a racer when a finisher's place is further back)
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		if (GetIsFinished(m_pRacePositions[i].m_racer))
		{
			continue;
		}
		const Racer* const racer = RaceHandler::GetCar(m_pRacePositions[i].m_racer);
		racer->m_pRacerStats->m_finishTime = m_fTimeLimit;
		SlDebugPrintfNoLevel("Adding Racer %u finisher. PerformTimeOutAction().\n", static_cast<unsigned int>(racer->m_index));
		AddFinisher(m_pRacePositions[i].m_racer, eFinishReason_TimeOver);
	}
}

void RaceHandler::ForceRacersToFinish()
{
	float referenceTime = 0.0f;
	float referenceDistance = 0.0f;
	if (m_iNumFinishers > 0)
	{
		const Racer* const last = RaceHandler::GetCar(m_FinalPositions[m_iNumFinishers - 1].m_racer);
		if (last != 0 && last->m_pRacerStats != 0)
		{
			referenceTime = last->m_pRacerStats->m_finishTime;
			referenceDistance = last->m_pRacerStats->GetCurrentTrackDistance(1);
		}
	}
	m_pGameType->OnCustomForceFinish();
	if (m_pGameSecondaryType != 0)
	{
		m_pGameSecondaryType->OnCustomForceFinish();
	}
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const int racer = m_pRacePositions[i].m_racer;
		if (GetIsFinished(racer))  // not in the original: as in PerformTimeOutAction
		{
			continue;
		}
		SlDebugPrintfNoLevel("Adding Racer %u finisher. ForceRacersToFinish().\n", racer);
		int reason;
		if (EstimateTime(racer, referenceTime, referenceDistance) < kNoEstimateLimit)
		{
			reason = eFinishReason_Finished;
		}
		else
		{
			referenceTime = kNoEstimate;
			reason = eFinishReason_Beaten;
		}
		AddFinisher(racer, static_cast<eFinishReason>(reason));
	}
}

void RaceHandler::ForceRaceComplete()
{
	ForceRacersToFinish();
	m_eGameResult = eGameResult_Complete;
}

void RaceHandler::UpdateRaceCompleteStatus()
{
	if (!(!Network_IsNetworkGame() || Network_AmIHost()) || m_eGameResult != 0)
	{
		return;
	}

	if (m_pGameType != 0)
	{
		m_pGameType->UpdateGameOverCheck();
	}
	if (m_pGameSecondaryType != 0)
	{
		m_pGameSecondaryType->UpdateGameOverCheck();
	}

	const int humans = GetNumHumanRacers();
	const int humanFinishers = GetNumHumanFinishers();
	if (m_fTimeLimit > 0.0f && m_RaceTime.m_fTime >= m_RaceTime.m_fEndTime)
	{
		// out of time
		SendNetMessage_RaceComplete(eGameResult_TimeOut, 0);
		return;
	}
	if (humans != 0)
	{
		if (humans == humanFinishers)
		{
			SendNetMessage_RaceComplete(eGameResult_Complete, 1);
		}
	}
	else if (m_iNumFinishers == m_iNumActiveRacers)
	{
		SendNetMessage_RaceComplete(eGameResult_Complete, 0);
	}
}

bool RaceHandler::StartScenicCameras(const char* name, eCameraGroupType type, int index)
{
	const Track* const track = m_pTrack;
	m_CameraRequest.m_pGroup = name;
	m_CameraRequest.m_type = static_cast<int>(type);
	m_CameraRequest.m_index = index;
	if (track == 0 || name == 0)
	{
		return false;
	}
	const unsigned int count = static_cast<unsigned int>(track->m_cameraGroups.size());
	for (unsigned int i = 0; i < count; ++i)
	{
		if (strcmp(track->m_cameraGroups[i]->m_name, name) == 0)
		{
			return true;
		}
	}
	return false;
}

void RaceHandler::OnNetMessage_RaceComplete(NetMessage_RaceComplete* message)
{
	eGameResult result;
	unsigned int forceFinish;
	message->GetParameters(result, forceFinish);
	if (result == eGameResult_TimeOut)
	{
		PerformTimeOutAction();
	}
	if (forceFinish != 0)
	{
		ForceRacersToFinish();
	}
	m_pWorld->m_pWeaponManager->KillAllWeapons();
	m_eGameResult = result;
}

int RaceHandler::IsLeadingLocal(Racer* racer)
{
	// the best placed racer that is controlled on this machine
	for (int i = 0; i < m_iNumActiveRacers; ++i)
	{
		const Racer* const candidate = RaceHandler::GetCar(m_pRacePositions[i].m_racer);
		const int control = candidate->m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			return candidate == racer;
		}
	}
	return 0;
}

void RaceHandler::ApplyFruitMachineEffect(Racer* racer, int item, int challenge)
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}
	if (item == -1)
	{
		item = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetFruitMachineWinItemHash(static_cast<unsigned int>(racer->m_index));
	}
	if (item == 0)
	{
		return;
	}
	const ::User* const user = racer->m_pUser;
	if (user != 0 && static_cast<int>(user->m_fruitMachine) == 1)
	{
		racer->m_pRacerStats->SetFruitMachineChallenge(item, challenge);
		racer->m_pRacerStats->m_fruitItem = -1;
		return;
	}
	Inventory* const inventory = static_cast<Inventory*>(racer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0)
	{
		racer->m_pRacerStats->m_fruitItem = -1;
		racer->m_pRacerStats->SetFruitMachineChallenge(-1, 0);
		// (a switch on the item hash; some wins add a weapon, some keep the item)
		switch (item)
		{
		case FM_BOOST:
			inventory->AddWeapon(kWPN_BOOST, 0, 0, 0, 0);
			return;
		case FM_TRIPLEICECANNON:
			inventory->AddWeapon(kWPN_NON_HOMING_ROCKET, 0, 0, 0, 0);
			break;
		case FM_SUPERGLOVE:
			inventory->AddWeapon(kWPN_SUPER_GLOVE, 0, 0, 0, 0);
			return;
		case FM_ALLSTARUPGRADE:
			return;
		case FM_GLOVE:
			inventory->AddWeapon(kWPN_SHIELD, 0, 0, 0, 0);
			return;
		case FM_TRIPLEBOOST:
			inventory->AddWeapon(kWPN_BOOST, 0, 0, 0, 0);
			break;
		case FM_RC:
			inventory->AddWeapon(KWPN_RC_HOMING_MISSILE, 0, 0, 0, 0);
			return;
		case FM_HANDLINGUPGRADE:
			return;
		case FM_ACCELERATIONUPGRADE:
			return;
		case FM_TRIPLERC:
			inventory->AddWeapon(KWPN_RC_HOMING_MISSILE, 0, 0, 0, 0);
			break;
		case FM_BLOWFISH:
			inventory->AddWeapon(kWPN_MINE, 0, 0, 0, 0);
			return;
		case FM_FLIPPY:
			inventory->AddWeapon(kWPN_FLIPPY, 0, 0, 0, 0);
			return;
		case FM_TNT:
			inventory->AddWeapon(kWPN_BLAST, 0, 0, 0, 0);
			return;
		case FM_UFO:
			inventory->AddWeapon(kWPN_WARP, 0, 0, 0, 0);
			return;
		case FM_TRIPLEBLOWFISH:
			inventory->AddWeapon(kWPN_MINE, 0, 0, 0, 0);
			break;
		case FM_TRIPLEGLOVE:
			inventory->AddWeapon(kWPN_SHIELD, 0, 0, 0, 0);
			break;
		case FM_ICECANNON:
			inventory->AddWeapon(kWPN_NON_HOMING_ROCKET, 0, 0, 0, 0);
			return;
		case FM_TOPSPEEDUPGRADE:
			return;
		default:
			break;
		}
	}
	racer->m_pRacerStats->m_fruitItem = item;
	const int control = racer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote &&
		static_cast<unsigned int>(racer->m_pRacerStats->m_fruitItem) == kItem_AllStar)
	{
		racer->SendNetMessage_EnableAllStar();
	}
	racer->UpdateInventory();
}

void RaceHandler::ProcessLapFMGifts(Racer* racer, int award, int lap)
{
	Inventory* const inventory = static_cast<Inventory*>(
		racer->m_services.GetService(ServiceHash_INVENTORY));
	if (inventory == 0)
	{
		return;
	}

	switch (award)
	{
	case FM_TRIPLERC:
		inventory->AddWeapon(KWPN_RC_HOMING_MISSILE, 0, 0, 0, 0);
		break;
	case FM_TRIPLEBOOST:
		inventory->AddWeapon(kWPN_BOOST, 0, 0, 0, 0);
		break;
	case FM_ALLSTAR:
		// an all star on the second lap
		if (lap == 2)
		{
			racer->SendNetMessage_EnableAllStar();
			AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(racer->m_services.GetService(ServiceHash_ALLSTARPOWER));
			if (allStar != 0)
			{
				allStar->m_startRequested = 1;
			}
		}
		break;
	case FM_TRIPLEICECANNON:
		inventory->AddWeapon(kWPN_NON_HOMING_ROCKET, 0, 0, 0, 0);
		break;
	case FM_TRIPLEBLOWFISH:
		inventory->AddWeapon(kWPN_MINE, 0, 0, 0, 0);
		break;
	case FM_TRIPLEGLOVE:
		inventory->AddWeapon(kWPN_SHIELD, 0, 0, 0, 0);
		break;
	default:
		break;
	}
}

Race_GameTypeTimeTrial::Race_GameTypeTimeTrial()
{
	m_sortAscending = 1;
}

// Every racer back on the start: the game type places it, or else the two-column grid does.
void RaceHandler::InitStartingGrid(unsigned int variant)
{
	for (int i = 0; i != m_iNumActiveRacers; ++i)
	{
		Racer* const racer = m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		racer->ResetHandOfGod();
		if (!m_pGameType->InitGridPosition(racer, racer->m_index, m_iNumActiveRacers))
		{
			InitGridPosition(racer, racer->m_index, m_iNumActiveRacers, 2, variant);
		}
	}
}

void RaceHandler::InitCar2(::User* user, Racer* racer, Driver* driver, bool replay)
{
	racer->m_pUser = user;
	racer->SetMyDriver(driver);
	if (!replay && g_ASNProfile != 0)
	{
		SlGamepad* const gamepad = racer->GetGamepad();
		if (user != 0 && gamepad != 0 && user->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
		{
			gamepad->m_advancedControls = user->m_controlOptions.m_advanced != 0;
		}
	}
	if (!m_pGameType->InitGridPosition(racer, racer->m_index, m_iNumActiveRacers))
	{
		InitGridPosition(racer, racer->m_index, m_iNumActiveRacers, 2, 0);
	}
	racer->SetTrack(m_pTrack);
	racer->InitialiseRacerServices(replay);
	racer->SetDefaultAnimations();
	racer->m_pendingEvents = 0;
	racer->m_statusController.ClearAllStatus();
	racer->SetEnabled(1);
	racer->resetSkidMarks();
}

// the career statistics of every local player's car (not a network, AI or remote car; its user,
// the user's statistics): the racing timer stopped, the track's "Track completed race: STAT_TRACK_<NAME>"
// count raised and every scoring move the user made (the counts, one per move of the scoring move table,
// the name, used when its id is set) added to its "Scoring move: <NAME>" count.
// Then the race is finished (eRaceSituation_Finished), Wwise is told (game event 0x2A) and the race
// timer stops.
void RaceHandler::StopRace()
{
	for (int i = 0; i < kMaxRacers; ++i)
	{
		if (m_ppCar == 0 || i < 0 || i >= m_iNumCarsInRace)
		{
			continue;
		}
		Racer* const racer = m_ppCar[i];
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		::User* const user = racer->m_pUser;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote ||
			user == 0)
		{
			continue;
		}
		StatManager* const stats = &user->m_stats;
		StatTimer* const timer = static_cast<StatTimer*>(stats->Get(SlStringIdHash<24>::Calc("Total time spent racing", kFnvOffsetBasis), 0));
		if (timer != 0)
		{
			timer->Stop();
		}
		{
			SlStringT<char> track(racer->m_pTrack->m_pInfo->m_pTrackEntity);
			track.SetToUpper();
			SlStringT<char> trackStat("Track completed race: STAT_TRACK_");
			trackStat += track;
			StatSimple* const stat = static_cast<StatSimple*>(stats->Get(trackStat.GetHash(), 0));
			if (stat != 0)
			{
				stat->m_params.m_value += 1;
			}
		}
		for (unsigned int move = 0; move < kNumScoringMoves; ++move)
		{
			const ScoringMove& record = ScoringMoveSetup::scoringMoves[move];
			if (record.m_id == 0)
			{
				continue;
			}
			const int count = racer->m_pUser->m_experience.m_moveCounts[move];
			SlStringT<char> moveStat("Scoring move: ");
			SlStringT<char> name(record.m_text);
			name.SetToUpper();
			moveStat += name.AsChar();
			StatSimple* const stat2 = static_cast<StatSimple*>(stats->Get(moveStat.GetHash(), 0));
			if (stat2 != 0)
			{
				stat2->m_params.m_value += count;
			}
		}
	}
	m_eRaceSituation = eRaceSituation_Finished;
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->SendAudioEventMessage(SeMessageKind_GameEvent, 42);
	}
	m_bIsRaceTimerActive = 0;
}

int RaceHandler::CoopInventory()
{
	// local multiplayer shares the items in the games that allow it
	if (m_pCurrentGame->m_coopInventory != 0 && !Network_IsNetworkGame() && GetNumLocalHumanRacers() > 1 &&
		GetGameMode() != eGameMode_Online && GetGameMode() != eGameMode_TimeAttack)
	{
		return 1;
	}
	return 0;
}

void RaceHandler::UpdateManualCamera()
{
	static int iCurrentRacer;  // 0x00BCF45C
	static bool bPause;  // 0x00BCF460
	if (m_iNumActiveRacers - 1 <= RaceNetReplay::ms_ReplayCamCurrentRacer)
	{
		RaceNetReplay::ms_ReplayCamCurrentRacer = m_iNumActiveRacers - 1;
	}
	if (m_eRaceSituation != eRaceSituation_Racing)
	{
		RaceNetReplay::ms_ReplayCamCurrentRacer = 0;
		bPause = false;
		return;
	}
	SlInputDevice* const device = SlInput::m_Gamepad->empty() ? 0 : (*SlInput::m_Gamepad)[0];
	RaceNetReplay* const replay = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pReplay;
	if (device == 0)
	{
		return;
	}
	World* const world = m_pWorld;
	CameraManager* const cameras = world->m_pCameraManager;
	Racer* const current = RaceHandler::GetCar(RaceNetReplay::ms_ReplayCamCurrentRacer);
	if (GameManager::ms_pSE_RTTI_SINGLETON->m_manualCameraMode != 0 &&
		((device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_held & SlGamepadButton_LeftShoulder) == 0 ||
			(device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_held & SlGamepadButton_RightShoulder) == 0))
	{
		world->m_pHUDManager->ShowHud();
		return;
	}
	if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_pressed & SlGamepadButton_LeftThumb) != 0)
	{
		++RaceNetReplay::ms_ReplayCamCurrentRacer;
		if (m_iNumActiveRacers - 1 < RaceNetReplay::ms_ReplayCamCurrentRacer)
		{
			RaceNetReplay::ms_ReplayCamCurrentRacer = 0;
		}
	}
	if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_pressed) & SlGamepadButton_A) != 0)
	{
		GameCamera* const camera = current->m_pGameCamera;
		const unsigned int type = camera->m_type;
		TrackSideCamera* const trackSide = static_cast<TrackSideCamera*>(camera->m_pCameras[GameCamera::kCamera_TrackSide]);
		if (type == GameCamera::kCamera_TrackSide)
		{
			trackSide->SetParameters(5.0f, 2.0f, 2.0f, 50.0f);
			camera->SwitchTo(GameCamera::kCamera_Replay);
		}
		else if (type == GameCamera::kCamera_Replay)
		{
			camera->SwitchTo(GameCamera::kCamera_Free);
		}
		else if (type == GameCamera::kCamera_Free)
		{
			current->SetDefaultGameCamera(0.0f);
		}
		else
		{
			camera->SwitchTo(GameCamera::kCamera_TrackSide);
			trackSide->SetParameters(60.0f, 10.0f, 20.0f, 150.0f);
		}
	}
	float zoom = RaceNetReplay::ms_ReplayFov;
	GameCamera* const camera = current->m_pGameCamera;
	if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_repeating) & SlGamepadButton_DPadUp) != 0)
	{
		zoom = zoom - 0.1f;
	}
	if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_repeating) & SlGamepadButton_DPadDown) != 0)
	{
		zoom = zoom + 0.1f;
	}
	RaceNetReplay::ms_ReplayFov = zoom;
	camera->m_pCameras[static_cast<int>(camera->m_type)]->m_info.m_fov = zoom;
	if (iCurrentRacer != RaceNetReplay::ms_ReplayCamCurrentRacer)
	{
		iCurrentRacer = RaceNetReplay::ms_ReplayCamCurrentRacer;
		Racer* const next = RaceHandler::GetCar(RaceNetReplay::ms_ReplayCamCurrentRacer);
		if (next != 0)
		{
			next->SetDefaultGameCamera(0.0f);
			cameras->SetDefaultGameCameraForViewport(0, next->m_pGameCamera);
			cameras->ResetViewportToDefaultCamera(0);
			current->m_view = Racer::kNoView;
			next->m_view = 0;
		}
	}
	world->m_pHUDManager->HideHud();
	if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_pressed & SlGamepadButton_Back) != 0)
	{
		if (replay != 0)
		{
			const bool paused = !bPause;
			SlPhysicsManager* const physics = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager;
			bPause = paused;
			physics->m_singleStep = paused ? 1 : 0;
			physics->m_running = 1;
			replay->Pause(paused);
		}
	}
	else if ((static_cast<unsigned char>(device->m_pPadChannels[device->GetCleanedFocusChannelRead(0)].m_pressed) & SlGamepadButton_DPadLeft) != 0 &&
		replay != 0 && replay->IsPaused() != 0)
	{
		replay->Rewind();
	}
}

// The field resized: racers past the new count leave the world, new ones are copies of racer 0
// using the first character's files, driving what the first model slot's vehicle says.
void RaceHandler::ChangeNumberOfRacers(int count)
{
	if (count == 0 || count == m_iNumActiveRacers)
	{
		return;
	}
	Racer** const cars = new Racer * [count];
	Driver** const drivers = new Driver * [count];
	memset(cars, 0, count * sizeof(Racer*));
	memset(drivers, 0, count * sizeof(Driver*));
	const int previous = m_iNumActiveRacers;
	const int kept = count < previous ? count : previous;
	m_iNumActiveRacers = 0;
	int i = 0;
	for (; i != kept; ++i)
	{
		cars[i] = m_ppCar[i];
		drivers[i] = m_ppDrivers[i];
		if (cars[i] != 0)
		{
			++m_iNumActiveRacers;
		}
	}
	for (; i < previous; ++i)
	{
		m_pWorld->m_pCarManager->DestroyCar(m_ppCar[i]);
		m_ppCar[i] = 0;
		m_pWorld->m_pDriverManager->RemoveDriver(m_ppDrivers[i]);
		m_ppDrivers[i] = 0;
	}
	delete[] m_ppCar;
	delete[] m_ppDrivers;
	m_ppCar = cars;
	m_ppDrivers = drivers;
	for (; i < count; ++i)
	{
		m_ppCar[i] = m_pWorld->m_pCarManager->CreateCar(m_ppCar[0]->m_pRacerInfo, GameDataLoader::m_carPath[0]);
		m_ppDrivers[i] = m_pWorld->m_pDriverManager->CreateDriver(m_ppCar[0]->m_pRacerInfo, GameDataLoader::m_DriverPath[0].name);
		Racer* const racer = m_ppCar[i];
		eDriveMode mode = eDriveMode_Any;
		switch (racer->GetRacerTransformService()->m_model)
		{
		case eVehicleType_Car:
			mode = eDriveMode_Car;
			break;
		case eVehicleType_Plane:
			mode = eDriveMode_Plane;
			break;
		case eVehicleType_Boat:
			mode = eDriveMode_Boat;
			break;
		}
		racer->SetDriveMode(mode);
		racer->AddToWorld(m_pTrack->m_pRoot.Get());
		Driver* const driver = m_ppDrivers[i];
		if (driver != 0)
		{
			driver->m_pRacer = racer;
			racer->m_pAnimationParams->m_pRacer = racer;
			driver->SetAnimParams(racer->m_pAnimationParams);
			VehicleModel* const model = racer->GetVehicleModel(static_cast<eVehicleTypes>(racer->GetVehicleModelType()));
			driver->AddToWorld(static_cast<eVehicleTypes>(racer->GetVehicleModelType()), racer->GetEntity(eVehicleType_Current),
				static_cast<SeInstanceNode*>(model->m_pBodyNode.Get()));
		}
		InitCar2(m_ppCar[0]->m_pUser, m_ppCar[i], m_ppDrivers[i], false);
		if (m_ppCar[i] != 0)
		{
			++m_iNumActiveRacers;
		}
	}
	m_iNumCarsInRace = m_iNumActiveRacers;
	delete[] m_pRacePositions;
	m_pRacePositions = new RacePosition[m_iNumCarsInRace];
	for (i = 0; i != m_iNumCarsInRace; ++i)
	{
		m_pRacePositions[i].m_racer = i;
		m_pRacePositions[i].m_key = 0.0f;
	}
}

// In the race (eRaceSituation_Racing) the profile's play time grows and a pause asked for before the race was
// ready starts for the master player's racer; once set up (kSetupState_Ready) the world and the game modes update; then
// the race state machine (of the handler), the director, the navigation, a pending setup refresh of every
// racer (after a second) and their cameras, the manual camera (replays, all-AI races, the free camera), the
// track preview camera toggle (the A button on pad channel 10) and the ticker messages.
void RaceHandler::Update(float dt)
{
	// Not in the original: at every tick (GameManager::OnUpdate; SeTickRate.h, the whole update at the tick rate),
	// dt the tick's. The world's update runs at each, and so does the rest of the race: the play time, the game types, the state machine (its
	// states time on the clock's frame time and count their waits in ticks converted), the
	// director (dt), the navigation (search counters and the 3D racing lines' build steps: done sooner), the vehicle
	// setups' timer, the cameras and tickers (dt).
	// the test hooks (SartTestHooks.h)
	if (m_eRaceSituation != eRaceSituation_Racing && SartTestHooks::StuntTest())
	{
		RaceHandler_StuntTestUpdate(0);
	}
	if (m_eRaceSituation == eRaceSituation_Racing)
	{
		// a test run's respots (SartTestHooks.h, SART_RESPOT; not in the original game): the first car 6 m back
		RaceHandlerTestState& test = g_RaceHandler_test;
		const unsigned int racingTicks = ++test.m_racingTicks;
		// the stunt test's car (SART_STUNTTEST)
		if (SartTestHooks::StuntTest())
		{
			RaceHandler_StuntTestUpdate(m_ppCar != 0 && m_iNumCarsInRace > 0 ? m_ppCar[0] : 0);
		}
		// and the all star power (SART_ALLSTAR), which the first car's driver (or the AI that took it over) then uses
		if (SartTestHooks::AllStarDue(racingTicks) && m_ppCar != 0 && m_iNumCarsInRace > 0 && m_ppCar[0] != 0)
		{
			AllStar::RacerAllStarPower* const power =
				static_cast<AllStar::RacerAllStarPower*>(m_ppCar[0]->m_services.GetService(ServiceHash_ALLSTARPOWER));
			if (power != 0)
			{
				power->Enable();
			}
		}
		// and the machine gun (SART_MACHINEGUN): while the first car flies (idle, not transforming) it holds the
		// machine gun as its current weapon and fires it (the AI never fires one), for the tracer sweep test
		if (SartTestHooks::ReadEnv("SART_MACHINEGUN", 0) != 0 && m_ppCar != 0 && m_iNumCarsInRace > 0 && m_ppCar[0] != 0 &&
			m_ppCar[0]->m_driveMode == eDriveMode_Plane)
		{
			Racer* const racer = m_ppCar[0];
			if (RaceHandler_HoldTestWeapon(racer, kWPN_AIR_MACHINEGUN) != 0)
			{
				++SeTickRate::g_statGunHeld;
				RaceHandler::m_pWorld->m_pWeaponManager->m_launchers.UpdateLauncher(racer, 0, 1, 0, 0, 0);
			}
		}
		RaceHandler_WeaponTestUpdate(m_ppCar != 0 && m_iNumCarsInRace > 0 ? m_ppCar[0] : 0, racingTicks);
		if (SartTestHooks::RespotDue(racingTicks) && m_ppCar != 0 && m_iNumCarsInRace > 0 && m_ppCar[0] != 0 &&
			m_ppCar[0]->GetPhysicsBody() != 0)
		{
			Racer* const racer = m_ppCar[0];
			const SlSimdMath::SlMatrix4& world = racer->GetPhysicsBody()->m_worldTransform;
			SlSimdMath::SlMatrix4 rotation = world;
			SlSimdMath::SlVector4 position = world.row[3];
			position.X() -= 6.0f * world.row[2].X();
			position.Y() -= 6.0f * world.row[2].Y();
			position.Z() -= 6.0f * world.row[2].Z();
			racer->ResetAtTransform(position, rotation, 1, 1, 1, 1);
		}
		// the frame profile's mark (not in the original game): the first car's race distance and its transforms (drive
		// mode changes) and whether a car has finished, for the benchmark window
		if (m_ppCar != 0 && m_iNumCarsInRace > 0 && m_ppCar[0] != 0 && m_ppCar[0]->m_pRacerStats != 0)
		{
			const int driveMode = static_cast<int>(m_ppCar[0]->m_driveMode);
			if (test.m_driveMode >= 0 && driveMode != test.m_driveMode)
			{
				++test.m_transforms;
			}
			test.m_driveMode = driveMode;
			SlFrameProfile_SetMark(m_ppCar[0]->m_pRacerStats->m_raceDistance, test.m_transforms, m_iNumFinishers > 0 ? 1u : 0u);
		}
		// the self-test log's feel line (not in the original game), once a second of racing: each car's speed, race
		// distance, laps done, position and last lap time, for comparing simulation rates (tests\feel_compare.ps1)
		if (racingTicks % SeTickRate::g_rate == 0 && m_ppCar != 0 && SartTestHooks::SelfTestLog())
		{
			char* out = SeTickRate::g_statFeel;
			const char* const end = out + sizeof(SeTickRate::g_statFeel) - 64;
			out += sprintf(out, "%u", racingTicks / SeTickRate::g_rate);
			for (int i = 0; i < m_iNumCarsInRace && out < end; ++i)
			{
				const Racer* const car = m_ppCar[i];
				const RacerStats* const stats = car != 0 ? car->m_pRacerStats : 0;
				if (stats == 0)
				{
					continue;
				}
				out += sprintf(out, " %d:%.2f,%.1f,%d,%d,%.3f", i, car->m_accelHistory.m_speed, stats->m_raceDistance, stats->m_lapsDone,
					stats->m_position, stats->m_lastLapTime);
			}
			// the first car's camera: "cam:<drive mode>,<camera type>,<previous type>,<blend left>,<armed>,<state>,<camera to
			// car m>,<camera moved m since the last line>"
			const Racer* const first = m_iNumCarsInRace > 0 ? m_ppCar[0] : 0;
			if (first != 0 && first->m_pGameCamera != 0 && first->m_pGameCamera->m_pInfo != 0 &&
				const_cast<Racer*>(first)->GetPhysicsBody() != 0 && out < end)
			{
				const GameCamera* const camera = first->m_pGameCamera;
				const SlSimdMath::SlVector4 at = camera->m_pInfo->m_position;
				const SlSimdMath::SlVector4 car = const_cast<Racer*>(first)->GetPhysicsBody()->m_worldTransform.row[3];
				if (!test.m_haveCamera)
				{
					test.m_lastCamera = at;
					test.m_haveCamera = true;
				}
				const SlSimdMath::SlVector4 last = test.m_lastCamera;
				const float dx = at.X() - car.X(), dy = at.Y() - car.Y(), dz = at.Z() - car.Z();
				const float mx = at.X() - last.X(), my = at.Y() - last.Y(), mz = at.Z() - last.Z();
				test.m_lastCamera = at;
				const StateBase* const state = first->m_stateMachine.m_pCurrent;
				out += sprintf(out, " cam:%d,%u,%u,%.2f,%d,%d,%.1f,%.1f", static_cast<int>(first->m_driveMode), camera->m_type,
					camera->m_previousType, camera->m_blendTime, static_cast<int>(camera->m_armed), state != 0 ? static_cast<int>(state->m_id) : -1,
					sqrtf(dx * dx + dy * dy + dz * dz), sqrtf(mx * mx + my * my + mz * mz));
			}
		}
	}
	if (m_eRaceSituation == eRaceSituation_Racing)
	{
		if (g_ASNProfile != 0)
		{
			// not in the original, which added dt to the float itself (PlayTimeCounter.h)
			cASNProfile::ms_playTime.Add(g_ASNProfile->m_totalPlayTime, dt);
		}
		if (m_bPauseAsSoonAsReady == 1)
		{
			m_bPauseAsSoonAsReady = 0;
			for (int i = 0; i < m_iNumActiveRacers; ++i)
			{
				if (RaceHandler::GetCar(i)->m_control == cFrontEndManager::m_MasterPlayerDevice)
				{
					PauseHandler* const pause = &GameManager::ms_pSE_RTTI_SINGLETON->m_pauseHandler;
					if (!pause->IsPaused())
					{
						pause->StartPause(i, 1, 1);
					}
					break;
				}
			}
		}
	}
	if (m_SetupState == kSetupState_Ready)
	{
		if (m_pWorld != 0)
		{
			m_pWorld->Update(dt);
		}
		// the game type's rules (their timers on dt and the clock's frame time, counts of updates
		// converted)
		if (m_pGameType != 0)
		{
			m_pGameType->Update(dt);
			if (m_pGameSecondaryType != 0)
			{
				m_pGameSecondaryType->Update(dt);
			}
		}
	}
	// the race's state machine, director and navigation, the vehicle setups' timer, the manual cameras and tickers
	m_pRaceHandler->m_stateMachine->OnUpdate();
	m_RaceDirector.OnUpdate(dt);
	Siff::NavData::Navigation::Update();
	bool cameras = false;
	if (m_bUpdateVehicles != 0 && (m_fUpdateVehicleTimer += dt, m_fUpdateVehicleTimer > 1.0f))
	{
		for (int i = 0; i < m_iNumCarsInRace; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				racer->UpdateCarSetup();
				racer->UpdateBoatSetup();
				racer->UpdatePlaneSetup();
			}
		}
		m_bUpdateVehicles = 0;
		m_fUpdateVehicleTimer = 0.0f;
		m_bUpdateCameras = 1;
		cameras = true;
	}
	else if (m_bUpdateCameras != 0)
	{
		cameras = true;
	}
	if (cameras)
	{
		for (int i = 0; i < m_iNumCarsInRace; ++i)
		{
			Racer* const racer = RaceHandler::GetCar(i);
			if (racer != 0)
			{
				racer->UpdateCameras();
			}
		}
		m_bUpdateCameras = 0;
	}
	if (GameManager::m_GameConfig.m_replayMode == EReplayMode_Playing || GameManager::m_GameConfig.IsAllAI() != 0 || GameManager::ms_pSE_RTTI_SINGLETON->m_manualCameraMode != 0)
	{
		UpdateManualCamera();
	}
	if (m_bCmdLineTrackPreview != 0)
	{
		Racer* const racer = m_ppCar != 0 && m_iNumCarsInRace > 0 ? m_ppCar[0] : 0;
		SlInputDevice* const pad = SlInput::m_Gamepad->empty() ? 0 : (*SlInput::m_Gamepad)[0];
		if (racer != 0 && pad != 0)
		{
			GameCamera* const camera = racer->m_pGameCamera;
			if (camera != 0 && (static_cast<unsigned char>(pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_pressed) & SlGamepadButton_A) != 0)
			{
				if (static_cast<int>(camera->m_type) == GameCamera::kCamera_TrackPreview)
				{
					racer->SetDefaultGameCamera(0.0f);
					racer->GetEntity(eVehicleType_Current)->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
				}
				else
				{
					camera->SwitchTo(GameCamera::kCamera_TrackPreview);
					racer->GetEntity(eVehicleType_Current)->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
				}
			}
		}
	}
	if (m_eRaceSituation >= eRaceSituation_PreGame && m_eRaceSituation <= eRaceSituation_Finished)
	{
		m_TickerManager.Update(dt);
	}
}

void RaceHandler_TriggerNodeEmitters(SePtr<SeNodeBase> node)
{
	SeInstanceParticleSystemNode* const owner = static_cast<SeInstanceParticleSystemNode*>(node.Get());
	const SlInstanceParticleSystem* const system = owner->m_pSystem;
	if (system == 0)
	{
		return;
	}
	const unsigned int count = system->m_emitters.m_uCount;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlInstanceParticleEmitter* const emitter = static_cast<SlInstanceParticleEmitter*>(owner->m_pSystem->m_emitters.m_ppData[i]);
		if (emitter != 0)
		{
			emitter->m_bOn = 1;
			emitter->Trigger();
		}
	}
}

// The overlay effect window ("OverlayEffectWindow", found by its name's hash among the window manager's
// instances) is taken out of the active windows.
void RaceHandler::DestroyOverlayEffectWindow()
{
	const SeManagerBase* const windows = static_cast<const SeManagerBase*>(SeWindowManager::ms_pSE_RTTI_SINGLETON);
	const SePtr<SeInstanceNode> window(windows->FindInstance(SlStringIdHash<20>::Calc("OverlayEffectWindow", kFnvOffsetBasis)).Get());
	if (window.Get() != 0)
	{
		SeWindowManager::RemoveActiveWindow(SePtr<SeWindowNode>(static_cast<SeWindowNode*>(window.Get())));
	}
}

void RaceHandler::StartRace()
{
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		Racer* const racer = (m_ppCar != 0 && i >= 0 && i < m_iNumCarsInRace) ? m_ppCar[i] : 0;
		if (racer == 0)
		{
			continue;
		}
		const int control = racer->m_control;
		::User* const user = racer->m_pUser;
		if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote ||
			user == 0)
		{
			continue;
		}
		Stat_Base* const timer = user->m_stats.Get(SlStringIdHash<24>::Calc("Total time spent racing", kFnvOffsetBasis), 0);
		if (timer != 0)
		{
			static_cast<StatTimer*>(timer)->Start();
		}
		if (racer->m_pDriver != 0)
		{
			SlStringT<char> character(racer->m_pDriver->m_modelPath);
			character.SetToUpper();
			SlStringT<char> key("Character Selection: STAT_CHAR_");
			key += character;
			Stat_Base* const stat = racer->m_pUser->m_stats.Get(key.GetHash(), 0);
			if (stat != 0)
			{
				static_cast<StatSimple*>(stat)->m_params.m_value += 1;
			}
		}
		SlStringT<char> track(racer->m_pTrack->m_pInfo->m_pTrackEntity);
		track.SetToUpper();
		SlStringT<char> key("Track Selection: STAT_TRACK_");
		key += track;
		Stat_Base* const stat2 = racer->m_pUser->m_stats.Get(key.GetHash(), 0);
		if (stat2 != 0)
		{
			static_cast<StatSimple*>(stat2)->m_params.m_value += 1;
		}
	}
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		Racer* const racer = (m_ppCar != 0 && i >= 0 && i < m_iNumCarsInRace) ? m_ppCar[i] : 0;
		if (racer == 0)
		{
			continue;
		}
		racer->SwitchToDefaultControl();
		if (racer->IsInRollingStart() == 0)
		{
			racer->PickRandomSafeRacingLineForDriveMode(1, 1, 0, 0);
		}
		::User* const user = racer->m_pUser;
		if (user != 0)
		{
			user->m_experience.StartRace(racer);
		}
		const int index = racer->m_index;
		if (m_pGameType != 0)
		{
			m_pGameType->RaceEventInterface(index, static_cast<int>(HASH_StartRace), 0, 0);
			if (m_pGameSecondaryType != 0)
			{
				m_pGameSecondaryType->RaceEventInterface(index, static_cast<int>(HASH_StartRace), 0, 0);
			}
		}
		AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(racer->m_services.GetService(ServiceHash_ALLSTARPOWER));
		if (power != 0)
		{
			power->StartRace(user != 0 ? user->m_allStarPoints : 0);
		}
	}
	m_eRaceSituation = eRaceSituation_Racing;
	if (SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON != 0)
	{
		SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->SendAudioEventMessage(SeMessageKind_GameEvent, 41);
	}
	if (m_pGameType != 0)
	{
		m_pGameType->Start();
	}
	if (m_pGameSecondaryType != 0)
	{
		m_pGameSecondaryType->Start();
	}
	m_bIsRaceTimerActive = 1;
	if (SeApp::ms_pSingleton->FindCommandLineArg("notrackfurniture") != 0)
	{
		const SePtr<SeInstanceNode > furniture(SeFolderManager::ms_pSE_RTTI_SINGLETON->FindInstance("TrackFurniture").Get());
		if (furniture.Get() != 0)
		{
			furniture.Get()->ModifyNodeBaseFlags(0, SeNodeBaseFlag_Enabled);
		}
	}
}

// When asked and a scenic camera is playing, every camera's node loses the update flag and the first animation
// stream under its root is stopped, reset and weighted 0; then the track's camera group is cleared, the viewports
// go back to their default camera (5) and no scenic camera plays.
void RaceHandler::StopScenicCameras(bool stopAnimations)
{
	// the test is on the getter's address, not its result, so it always passes
	if (&TriggerPhantom_GetRaceTrack)
	{
		if (stopAnimations)
		{
			Track_AnimatedCameraGroup* const group = m_pTrack->m_pCameraGroup;
			if (group != 0 && m_CurrentCamera.m_index >= 0)
			{
				for (int i = 0; i < static_cast<int>(group->m_count); ++i)
				{
					Track_ScenicCamera* const entry = &group->m_pCameras[i];
					if (entry == 0)
					{
						continue;
					}
					SeNodeBase* const node = entry->m_pCamera;
					node->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
					const SePtr<SeGraphNode> stream(entry->m_pRoot->FindFirstDecendantThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI).Get());
					SeInstanceAnimationStreamNode* const animation = static_cast<SeInstanceAnimationStreamNode*>(stream.Get());
					if (animation != 0)
					{
						animation->OnStopTrigger();
						animation->OnReset();
						animation->m_weight = 0.0f;
					}
				}
			}
		}
		m_pTrack->SetCurrentCameraGroup(0);
	}
	m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(5);
	m_CurrentCamera.m_index = -1;
	m_CameraRequest.m_pGroup = 0;
}

// m_CameraRequest asks for a scenic camera group (its name, play mode and first camera); m_CurrentCamera holds the
// group playing, its mode and the camera playing (-1 none). StartScenicCamera selects the named group (when named)
// and plays one of its cameras: its node and root get SeNodeBaseFlag_EnableUpdate, the root's first animation stream
// is weighted 1 and started, and the camera is put on viewport 5 (blend -1). (Its random pick tests the camera index
// it has just cleared against 3, so it never happens.) UpdateScenicCameras takes a pending request, then when the
// playing camera's stream has finished (its playing flag cleared) moves on by the mode: Sequence the next camera or
// stop at the end, Loop the next camera looping, Single stop, Random another camera at random (three tries to differ,
// then the next one).
void StartScenicCamera(const char* group, int mode, unsigned int index)
{
	RaceHandler::m_CurrentCamera.m_index = -1;
	if (group != 0)
	{
		RaceHandler::m_pTrack->SetCurrentCameraGroup(group);
	}
	Track_AnimatedCameraGroup* const cameras = RaceHandler::m_pTrack->m_pCameraGroup;
	if (cameras == 0)
	{
		return;
	}
	const unsigned int count = cameras->m_count;
	if (static_cast<int>(count) <= 0)
	{
		return;
	}
	if (RaceHandler::m_CurrentCamera.m_index == 3)
	{
		index = RandDraw.genrand_u32() % count;
	}
	Track_ScenicCamera* const entry = &cameras->m_pCameras[index];
	if (entry == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> stream(entry->m_pRoot->FindFirstDecendantThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI).Get());
	SeInstanceAnimationStreamNode* const animation = static_cast<SeInstanceAnimationStreamNode*>(stream.Get());
	if (animation == 0)
	{
		return;
	}
	entry->m_pCamera->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
	entry->m_pRoot->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableUpdate, 0);
	animation->m_weight = 1.0f;
	animation->OnTrigger();
	RaceHandler::m_pWorld->m_pCameraManager->SetMayaCameraForViewport(5, static_cast<SeInstanceCameraNode*>(entry->m_pCamera), -1.0f, 0, 0);
	RaceHandler::m_CurrentCamera.m_index = static_cast<int>(index);
	if (mode != eCameraGroupType_None)
	{
		RaceHandler::m_CurrentCamera.m_type = mode;
	}
}

void RaceHandler::UpdateScenicCameras()
{
	if (m_pTrack == 0)
	{
		return;
	}
	if (m_CameraRequest.m_pGroup != 0)
	{
		StartScenicCamera(m_CameraRequest.m_pGroup, m_CameraRequest.m_type, static_cast<unsigned int>(m_CameraRequest.m_index));
		m_CurrentCamera.m_pGroup = m_CameraRequest.m_pGroup;
		m_CurrentCamera.m_type = m_CameraRequest.m_type;
		m_CurrentCamera.m_index = m_CameraRequest.m_index;
		m_CameraRequest.m_pGroup = 0;
	}
	const int current = m_CurrentCamera.m_index;
	Track_AnimatedCameraGroup* const cameras = RaceHandler::m_pTrack->m_pCameraGroup;
	if (cameras == 0 || current < 0)
	{
		return;
	}
	Track_ScenicCamera* const entry = &cameras->m_pCameras[current];
	if (entry == 0)
	{
		return;
	}
	const SePtr<SeGraphNode> stream(entry->m_pRoot->FindFirstDecendantThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI).Get());
	const SeInstanceAnimationStreamNode* const animation = static_cast<const SeInstanceAnimationStreamNode*>(stream.Get());
	if (animation == 0 || animation->m_playing != 0)
	{
		return;
	}
	const int count = static_cast<int>(cameras->m_count);
	int next = current;
	bool stop = false;
	switch (m_CurrentCamera.m_type)
	{
	case eCameraGroupType_Sequence:
		next = current + 1;
		stop = count <= next;
		break;
	case eCameraGroupType_Loop:
		next = current + 1;
		if (count <= next)
		{
			next = 0;
		}
		break;
	case eCameraGroupType_Single:
		stop = true;
		break;
	case eCameraGroupType_Random:
	{
		unsigned int pick;
		int tries = 3;
		for (;;)
		{
			pick = RandDraw.genrand_u32() % cameras->m_count;
			if (--tries < 0)
			{
				if (pick == static_cast<unsigned int>(current))
				{
					++pick;
				}
				break;
			}
			if (pick != static_cast<unsigned int>(current))
			{
				break;
			}
		}
		next = static_cast<int>(pick);
		if (count <= next)
		{
			next = 0;
		}
		break;
	}
	default:
		break;
	}
	if (stop || next < 0)
	{
		StopScenicCameras(false);
		return;
	}
	Track_ScenicCamera* const last = &cameras->m_pCameras[current];
	if (last != 0)
	{
		last->m_pCamera->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
		last->m_pRoot->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableUpdate);
	}
	StartScenicCamera(0, 0, static_cast<unsigned int>(next));
}

void RaceHandler::SynchronisedUpdate()
{
	if (m_SetupState != kSetupState_Ready)
	{
		return;
	}

	// the state machine's update.
	StateMachine* const machine = m_pRaceHandler->m_stateMachine;
	machine->OnSynchronisedUpdate();

	if (m_pWorld != 0)
	{
		m_pWorld->SynchronisedUpdate();
		if (m_pGameType != 0)
		{
			m_pGameType->SynchronisedUpdate();
		}
	}
	UpdateScenicCameras();
}

void RaceHandler::DestroyGameWorld()
{
	DestroyOverlayEffectWindow();
	if (m_pWorld != 0)
	{
		m_pWorld->m_pMiniMapManager->Destroy();
	}

	g_RaceHandler_stuntTest.m_car = 0;  // not in the original: the stunt test reads its car at every keyboard update
	m_pTrack = 0;
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		m_ppDrivers[i] = 0;
		m_ppCar[i] = 0;
	}

	if (m_pGameType != 0)
	{
		m_pGameType->DestroyGameModeUI();
		m_pGameType->Stop();
		delete m_pGameType;
		m_pGameType = 0;
	}
	if (m_pGameSecondaryType != 0)
	{
		m_pGameSecondaryType->Stop();
		delete m_pGameSecondaryType;
		m_pGameSecondaryType = 0;
	}
	if (m_pWorld != 0)
	{
		delete m_pWorld;
		m_pWorld = 0;
	}

	m_pCurrentEvent = 0;
	m_pCurrentGame = 0;
	m_pGameType = 0;
	m_pGameSecondaryType = 0;
}

// Makes an animation stream under an animator node (its parent) the one that plays. Every animation stream among
// the animator's descendants is gathered. With several of them and keepVisible set, they are all reset and given a
// weight of 1 when enabled, else 0; if any is enabled their number is returned. Otherwise the other streams are
// stopped with weight 0, and this one gets speed and weight 1 and is triggered; 0 is returned. A node whose parent
// is not an animator is left alone (0).
int RaceHandler::PlayAnimationStream(SePtr<SeInstanceAnimationStreamNode> stream, bool, bool keepVisible)
{
	SeInstanceAnimationStreamNode* const node = stream.Get();
	if (node == 0)
	{
		return 0;
	}
	const SePtr<SeNodeBase> parent(node->GetParent().Get());
	if (parent.Get() == 0 || !parent->IsA(SeInstanceAnimatorNode::m_SE_RTTI))  // not in the original: the null test
	{
		return 0;
	}
	const SePtr<SeNodeBase> animator(parent.Get());
	Se_TPointerArray<SeGraphNode> streams;
	SeGraphNodeFindVisitor visitor = { &streams };
	static_cast<SeGraphNode*>(animator.Get())->VisitDecendantsThatDeriveFrom(SeInstanceAnimationStreamNode::m_SE_RTTI, visitor, 0);
	if (1 < streams.GetSize() && keepVisible)
	{
		int visible = 0;
		for (unsigned int i = 0; i < streams.GetSize(); ++i)
		{
			const SePtr<SeNodeBase> held(streams[i]);
			SeInstanceAnimationStreamNode* const other = static_cast<SeInstanceAnimationStreamNode*>(held.Get());
			other->OnReset();
			if ((other->m_nodeFlags & SeNodeBaseFlag_Enabled) != 0)
			{
				other->m_weight = 1.0f;
				++visible;
			}
			else
			{
				other->m_weight = 0.0f;
			}
		}
		if (visible != 0)
		{
			return visible;
		}
	}
	for (unsigned int i = 0; i < streams.GetSize(); ++i)
	{
		const SePtr<SeNodeBase> held(streams[i]);
		SeInstanceAnimationStreamNode* const other = static_cast<SeInstanceAnimationStreamNode*>(held.Get());
		if (other != node)
		{
			other->OnStopTrigger();
			other->m_weight = 0.0f;
		}
	}
	node->m_speed = 1.0f;
	node->m_weight = 1.0f;
	node->OnTrigger();
	return 0;
}

// 3D rendering on and off: the default window's flag is changed on the render thread
// (SeWindowNode::SetUseSceneManagerTasks, queued with SlRenderer::AddRenderTask, which takes the address of the
// member function; the new state rides as the data pointer).
void RaceHandler::Disable3DRendering()
{
	SlRenderer::AddRenderTask(SeWindowManager::GetDefaultWindow().Get(), &SeWindowNode::SetUseSceneManagerTasks, reinterpret_cast<const void*>(0), 0);
}

void RaceHandler::Enable3DRendering()
{
	SlRenderer::AddRenderTask(SeWindowManager::GetDefaultWindow().Get(), &SeWindowNode::SetUseSceneManagerTasks, reinterpret_cast<const void*>(1), 0);
}

// On a restart the water is emptied, the dynamic objects and time lines reset, and the three lists of things the
// race set off are unwound from the back: the scene nodes of the first two (found by uid through SeApp) are reset,
// between them the trigger phantoms; the animation stream instances of the third are played again through
// PlayAnimationStream (keeping a visible one) and paused when it returns 0.
void ResetTriggers(bool restart)
{
	if (!restart)
	{
		return;
	}
	WaterManager::ms_pSE_RTTI_SINGLETON->EmptyAllWater(true);
	DynamicObjectManager::ms_pSE_RTTI_SINGLETON->OnReset();
	SeTimeLineManager::ms_pSE_RTTI_SINGLETON->OnReset();
	tempEntityEnableStates* const nodes = spEnableStates;
	if (nodes != 0)
	{
		while (!nodes->empty())
		{
			const tempEntityEnableState entry = nodes->back();
			const unsigned int uid = entry.m_uid;
			const SePtr<SeNodeBase> node(SeApp::ms_pSingleton->FindNodeByUid(uid, 1, 1).Get());
			if (node.Get() != 0)
			{
				node.Get()->OnReset();
			}
			nodes->pop_back();
		}
	}
	tempEntityEnableStates* const lateNodes = spRenderStates;
	if (lateNodes != 0)
	{
		while (!lateNodes->empty())
		{
			const tempEntityEnableState entry = lateNodes->back();
			const unsigned int uid = entry.m_uid;
			const SePtr<SeNodeBase> node(SeApp::ms_pSingleton->FindNodeByUid(uid, 1, 1).Get());
			if (node.Get() != 0)
			{
				node.Get()->OnReset();
			}
			lateNodes->pop_back();
		}
	}
	TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->OnReset();
	tempEntityEnableStates* const animations = spAnimStates;
	if (animations == 0)
	{
		return;
	}
	while (!animations->empty())
	{
		const tempEntityEnableState entry = animations->back();
		const unsigned int uid = entry.m_uid;
		const SePtr<SeInstanceNode> node(SeAnimationManager::ms_pSE_RTTI_SINGLETON->FindInstance(uid).Get());
		if (node.Get() != 0 && RaceHandler::PlayAnimationStream(SePtr<SeInstanceAnimationStreamNode>(static_cast<SeInstanceAnimationStreamNode*>(node.Get())), false, true) == 0)
		{
			static_cast<SeInstanceAnimationStreamNode*>(node.Get())->Pause();
		}
		animations->pop_back();
	}
}

void RaceHandler::StopGame()
{
	if (m_pWorld != 0)
	{
		m_pWorld->m_pAudioManager->QuitFromRace();
		RaceHandler::m_pWorld->m_pCameraManager->ResetViewports();
	}
	m_pRaceHandler->m_stateMachine->Flush();
	m_pRaceHandler->m_stateMachine->ReqGoto(StateID_Idle);
	m_RaceDirector.OnStop();
	RaceHandler::Reset();
	if (m_pWorld != 0)
	{
		RaceHandler::m_pWorld->m_pCameraManager->ResetViewportToDefaultCamera(-1);
		m_pWorld->m_pMiniMapManager->Stop();
		m_pWorld->StopGame();
	}
	tempEntityEnableStates** const lists[] = { &spEnableStates, &spRenderStates, &spAnimStates };
	for (unsigned int i = 0; i < 3; ++i)
	{
		delete *lists[i];
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		*lists[i] = 0;
	}
	DynamicObjectManager::ms_pSE_RTTI_SINGLETON->Enable(0);
	SeWindowManager::GetDefaultWindow().Get()->SetWindowFlag(SeWindowNode::WindowFlag_ClearColourRGBA, true);
}

// The race starts from nothing (no game types, race type none, no racers or drivers) with a new world and the game
// type of the current game's mode (its hash): each mode news its game type (16-byte aligned) and sets the race type
// (challenge, race, arena or free play); the race-and-battle mode (HASH_BattleRace) also makes a battle type as the
// secondary, and the Pursuit modes set their vehicle's RC mode (0 or 1); an unknown mode is free play. The types are
// set up and the three triggered node lists made, each given room for 0x200 entries.
void RaceHandler::PreLoadCreateGameWorld()
{
	m_pGameType = 0;
	m_pGameSecondaryType = 0;
	m_eRaceType = eRaceType_None;
	m_eTeamType = 1;
	m_eTeamResult = 0;
	m_sIndividualResult = 0xFF;
	for (int i = 0; i < m_iNumCarsInRace; ++i)
	{
		m_ppDrivers[i] = 0;
		m_ppCar[i] = 0;
	}
	m_pWorld = new World();
	const unsigned int mode = m_pCurrentGame->m_mode;
	void* memory;
	switch (mode)
	{
	case HASH_HotLapWT:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypeHotLap();
		break;
	case HASH_HotLap:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypeHotLap), 16);
		m_pGameType = new (memory) Race_GameTypeHotLap();
		break;
	case HASH_BattleArena:
		m_eRaceType = eRaceType_Arena;
		m_pGameType = new (16) Race_GameTypeBattle();
		break;
	case HASH_TimeTrial:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAlloc(sizeof(Race_GameTypeTimeTrial));
		m_pGameType = new (memory) Race_GameTypeTimeTrial();
		break;
	case HASH_GrandPrixRace:
		m_eRaceType = eRaceType_Race;
		memory = MemAllocAligned(sizeof(Race_GameTypeGrandPrixRace), 16);
		m_pGameType = new (memory) Race_GameTypeGrandPrixRace();
		break;
	case HASH_Barriers:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypeBarriers), 16);
		m_pGameType = new (memory) Race_GameTypeBarriers();
		break;
	case HASH_AllStarsMechanic:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypeAllStarsMechanic), 16);
		m_pGameType = new (memory) Race_GameTypeAllStarsMechanic();
		break;
	case HASH_BoostChallenge:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypeBoostChallenge();
		break;
	case HASH_Panza:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypePanza), 16);
		m_pGameType = new (memory) Race_GameTypePanza();
		break;
	case HASH_BoostRace:
		m_eRaceType = eRaceType_Race;
		m_pGameType = new (16) Race_GameTypeRace();
		break;
	case HASH_ItemCollect:
		m_eRaceType = eRaceType_Arena;
		m_pGameType = new (16) Race_GameTypeItemCollect();
		break;
	case HASH_Race:
		m_eRaceType = eRaceType_Race;
		memory = MemAllocAligned(sizeof(Race_GameTypeRace), 16);
		m_pGameType = new (memory) Race_GameTypeRace();
		break;
	case HASH_BillyHatcher:
		m_eRaceType = eRaceType_Arena;
		m_pGameType = new (16) Race_GameTypeBillyHatchet();
		break;
	case HASH_DeRez:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypeDeRez();
		break;
	case HASH_TargetSmash:
		m_eRaceType = eRaceType_Arena;
		m_pGameType = new (16) Race_GameTypeTargetSmash();
		break;
	case HASH_Shinobi:
		m_eRaceType = eRaceType_Arena;
		m_pGameType = new (16) Race_GameTypeShinobi();
		break;
	case HASH_Tilt:
		m_eRaceType = eRaceType_Arena;
		memory = MemAllocAligned(sizeof(Race_GameTypeTilt), 16);
		m_pGameType = new (memory) Race_GameTypeTilt();
		break;
	case HASH_Knockout:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypeKnockout), 16);
		m_pGameType = new (memory) Race_GameTypeKnockout();
		break;
	case HASH_Overtake:
	case HASH_OvertakeDestruction:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypeOvertake), 16);
		m_pGameType = new (memory) Race_GameTypeOvertake();
		break;
	case HASH_Pursuit:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypePursuit();
		static_cast<Race_GameTypePursuit*>(m_pGameType)->m_vehicle.m_dRCMode = 0;
		break;
	case HASH_WiiUPursuit:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypePursuit();
		static_cast<Race_GameTypePursuit*>(m_pGameType)->m_vehicle.m_dRCMode = 1;
		break;
	case HASH_CrazyConga:
		m_eRaceType = eRaceType_Arena;
		m_pGameType = new (16) Race_GameTypeConga();
		break;
	case HASH_RingRace:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypeRingRace), 16);
		m_pGameType = new (memory) Race_GameTypeRingRace();
		break;
	case HASH_DriftChallenge:
		m_eRaceType = eRaceType_Challenge;
		memory = MemAllocAligned(sizeof(Race_GameTypeDriftChallenge), 16);
		m_pGameType = new (memory) Race_GameTypeDriftChallenge();
		break;
	case HASH_CheckpointChallenge:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypeCheckpointChallenge();
		break;
	case HASH_CaptureTheChao:
		m_eRaceType = eRaceType_Arena;
		m_pGameType = new (16) Race_GameTypeCaptureChao();
		break;
	case HASH_JetSetTag:
		m_eRaceType = eRaceType_Arena;
		memory = MemAllocAligned(sizeof(Race_GameTypeJetSetTag), 16);
		m_pGameType = new (memory) Race_GameTypeJetSetTag();
		break;
	case HASH_Destruction:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypeDestruction();
		break;
	case HASH_BattleRace:
		m_eRaceType = eRaceType_Race;
		m_pGameType = new (16) Race_GameTypeRace();
		m_pGameSecondaryType = new (16) Race_GameTypeBattle();
		break;
	case HASH_Versus:
		m_eRaceType = eRaceType_Challenge;
		m_pGameType = new (16) Race_GameTypeVersus();
		break;
	default:
		m_eRaceType = eRaceType_Free;
		m_pGameType = new (16) Race_GameTypeFree();
		break;
	}
	if (m_pGameType != 0)
	{
		m_pGameType->Init();
		m_pGameType->LoadResources();
	}
	if (m_pGameSecondaryType != 0)
	{
		m_pGameSecondaryType->Init();
		m_pGameSecondaryType->LoadResources();
	}
	if (spEnableStates == 0)
	{
		spEnableStates = new tempEntityEnableStates();
	}
	if (spRenderStates == 0)
	{
		spRenderStates = new tempEntityEnableStates();
	}
	if (spAnimStates == 0)
	{
		spAnimStates = new tempEntityEnableStates();
	}
	spEnableStates->reserve(512);
	spRenderStates->reserve(512);
	spAnimStates->reserve(512);
}

// the world and the scene managers reset (OnReset: water, time lines, folders, trigger
// phantoms, cameo objects, weapon pods and the manager), every animation stream instance of the animation
// manager (instances deriving from SeInstanceAnimationStreamNode) reset, the triggers reset, the track's
// furniture set 1 put back and its light blends shown, the on-load triggers fired and the race audio
// restarted.
void RaceHandler::ResetEverything(bool restart)
{
	RaceHandler_ResetTestState();
	m_pWorld->OnReset();
	WaterManager::ms_pSE_RTTI_SINGLETON->OnReset();
	SeTimeLineManager::ms_pSE_RTTI_SINGLETON->OnReset();
	SeFolderManager::ms_pSE_RTTI_SINGLETON->OnReset();
	TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->OnReset();
	CameoObjectManager::ms_pSE_RTTI_SINGLETON->OnReset();
	WeaponPodManager::ms_pSE_RTTI_SINGLETON->OnReset();
	RaceNodeManager::ms_pSE_RTTI_SINGLETON->OnReset();
	SeAnimationManager* const animations = SeAnimationManager::ms_pSE_RTTI_SINGLETON;
	animations->m_instanceLock.Lock();
	++animations->m_instanceWalks;
	for (SeManagedNodeMap::const_iterator entry = animations->m_pInstances->begin(); entry != animations->m_pInstances->end(); ++entry)
	{
		SeNodeBase* const instance = entry->second;
		if (instance->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0)
		{
			instance->OnReset();
		}
	}
	--animations->m_instanceWalks;
	animations->m_instanceLock.Unlock();
	ResetTriggers(restart);
	if (m_pTrack != 0)
	{
		m_pWorld->m_pTrackSideObjectManager->UseFurnitureSet(static_cast<eFurnitureSet>(1), m_pTrack->m_pRoot.Get());
		m_pTrack->ResetLightBlendVisible();
	}
	static_cast<TriggerPhantomManager*>(TriggerPhantomManager::ms_pSE_RTTI_SINGLETON)->TriggerOnLoads();
	m_pWorld->m_pAudioManager->RestartAudio(1);
}

// a node's state before its change, added to a list (ResetTriggers puts it back)
static inline void StoreEntityState(tempEntityEnableStates* states, unsigned int uid, bool isOff)
{
	if (states != 0)
	{
		tempEntityEnableState entry;
		entry.m_isOff = isOff;
		entry.m_uid = uid;
		states->push_back(entry);
	}
}

// Guessed: name. Sets or clears one node flag; a change is recorded in the list (ResetTriggers undoes it).
static inline void SetNodeFlag(const SePtr<SeNodeBase>& node, unsigned int flag, bool on, tempEntityEnableStates* triggered)
{
	const bool wasOn = (static_cast<unsigned char>(node.Get()->m_nodeFlags) & flag) != 0;
	if (wasOn != on)
	{
		StoreEntityState(triggered, node.Get()->m_uid, !on);
	}
	if (on)
	{
		node.Get()->ModifyNodeBaseFlags(flag, 0);
	}
	else
	{
		node.Get()->ModifyNodeBaseFlags(0, flag);
	}
}

void HideNode(SePtr<SeNodeBase> node)
{
	SetNodeFlag(node, SeNodeBaseFlag_EnableRender, false, spRenderStates);
}

void ShowNode(SePtr<SeNodeBase> node)
{
	SetNodeFlag(node, SeNodeBaseFlag_EnableRender, true, spRenderStates);
}

void DisableNode(SePtr<SeNodeBase> node)
{
	SetNodeFlag(node, SeNodeBaseFlag_Enabled, false, spEnableStates);
}

void EnableNode(SePtr<SeNodeBase> node)
{
	SetNodeFlag(node, SeNodeBaseFlag_Enabled, true, spEnableStates);
}

void SetTaggedNodesActive(SePtr<SeNodeBase> node, int enable)
{
	const char* tag = node.Get()->m_pTag;
	if (tag == 0)
	{
		tag = "NoTag";
	}
	for (SeManagerBase* manager = SeApp::ms_pSingleton->m_pManagers; manager != 0; manager = manager->m_pNextManager)
	{
		Se_TPointerArray<SeManagedNode> found;
		manager->FindInstancesByTag(tag, found);
		for (unsigned int i = 0; i < found.GetSize(); ++i)
		{
			if (enable == 0)
			{
				DisableNode(SePtr<SeNodeBase>(found[i]));
			}
			else
			{
				EnableNode(SePtr<SeNodeBase>(found[i]));
			}
		}
	}
}

// a time line or racer message starts an animation stream: its uid is remembered for the reset (an entry pushed
// on spAnimStates) and the stream is made the one that plays.
void RaceHandler_PlayLinkedAnimation(SePtr<SeNodeBase> stream)
{
	if (stream.Get() == 0)
	{
		return;
	}
	StoreEntityState(spAnimStates, stream->m_uid, true);
	RaceHandler::PlayAnimationStream(SePtr<SeInstanceAnimationStreamNode>(static_cast<SeInstanceAnimationStreamNode*>(stream.Get())), false, false);
}

// One step of the race world setup (all the remaining steps from kSetupState_Effects when immediately): the
// racer tables, the racers one per call, the track, the effects / weapons / racing lines and a full
// reset, each car's control and vehicle, then (once loaded) the fade out, and finally the cameras,
// mini map, HUD, game mode UI, screen effects, audio and rumble. Returns 1 once the world is ready
// (kSetupState_Ready); every call prints its time.
int RaceHandler::SetupGameWorld_Internal(bool immediately)
{
	static int setup_car_idx;
	static int total_setup_time;
	const DWORD start = GetTickCount();
	int result = 0;
	switch (m_SetupState)
	{
	case kSetupState_Tables:
		if (!immediately)
		{
			if (m_ppCar == 0 || m_iNumCarsInRace != kMaxRacers)
			{
				MemFreeTemp(m_ppDrivers);
				MemFreeTemp(m_ppCar);
				MemFreeTemp(m_pRacePositions);
				m_ppDrivers = new Driver * [kMaxRacers];
				m_ppCar = new Racer * [kMaxRacers];
				m_pRacePositions = new RacePosition[kMaxRacers];
				m_iNumCarsInRace = kMaxRacers;
				for (int i = 0; i < m_iNumCarsInRace; ++i)
				{
					m_ppDrivers[i] = 0;
					m_ppCar[i] = 0;
					m_pRacePositions[i].m_racer = 0;
					m_pRacePositions[i].m_key = 0.0f;
				}
			}
			setup_car_idx = 0;
			total_setup_time = 0;
			m_SetupState = kSetupState_Racers;
		}
		// fall through
	case kSetupState_Racers:
		if (!immediately)
		{
			CreateRacer(setup_car_idx++);
			if (setup_car_idx >= GameManager::m_GameConfig.m_numCars)
			{
				m_SetupState = kSetupState_Track;
			}
			break;
		}
		// fall through
	case kSetupState_Track:
		if (!immediately)
		{
			CreateTrack();
			m_SetupState = kSetupState_Effects;
			break;
		}
		// fall through
	case kSetupState_Effects:
		if (immediately)
		{
			SeParticleManager::ms_pSE_RTTI_SINGLETON->OnReset();
		}
		m_pWorld->m_pEffectsManager->CreateEffects();
		if (!immediately)
		{
			m_pWorld->m_pEffectsManager->CreateEffectsFromDatabase(*GameDatabase::m_weaponFxDatabase);
		}
		m_pWorld->m_pWeaponManager->Create(immediately);
		if (Siff::NavData::Navigation::s_pNavigation != 0)
		{
			Siff::NavData::Navigation::s_pNavigation->EnableAllRacingLines();
		}
		ResetEverything(immediately);
		setup_car_idx = 0;
		m_SetupState = kSetupState_Cars;
		// fall through
	case kSetupState_Cars:
		if (m_ppCar[setup_car_idx] != 0)
		{
			const int control = GameManager::m_GameConfig.m_driverTypes[setup_car_idx];
			const eVehicleTypes vehicle = static_cast<eVehicleTypes>(m_pTrack->GetVehicleTypeForStartPos(setup_car_idx));
			m_ppCar[setup_car_idx]->m_control = control;
			m_ppCar[setup_car_idx]->GetRacerTransformService()->m_model = vehicle;
			InitCar1(m_ppCar[setup_car_idx], immediately);
			if (m_ppDrivers[setup_car_idx] != 0)
			{
				InitDriver(m_ppCar[setup_car_idx], m_ppDrivers[setup_car_idx], immediately);
			}
			::User* const user = GameManager::ms_pSE_RTTI_SINGLETON->m_pUserManager->AddUser(control);
			InitCar2(user, m_ppCar[setup_car_idx], m_ppDrivers[setup_car_idx], immediately);
		}
		if (++setup_car_idx >= m_iNumCarsInRace)
		{
			m_SetupState = kSetupState_WaitForLoad;
		}
		break;
	case kSetupState_WaitForLoad:
		if (GameDataLoader::IsLoadingFinished() &&
			(m_pGameType == 0 || m_pGameType->HasLoadedResources()))
		{
			if (!immediately && !GameConfig_IsApprovalsViewerEvent())
			{
				EmSumoToolNode::FadeScreen(0, 0, 0, 0xFF, 0.2f, eFaderOptions_OverEverything);
			}
			m_SetupState = kSetupState_Views;
		}
		break;
	case kSetupState_Views:
		if (immediately || !EmSumoToolNode::IsFadeActive())
		{
			SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running = 1;
			if (!immediately)
			{
				CreateGameViewports();
			}
			ResetGameCameras();
			const CameraManager* const cameras = m_pWorld->m_pCameraManager;
			const unsigned int numViews = cameras->m_numViewsInUse;
			const unsigned int secondScreen = cameras->m_secondScreen;
			if ((m_pTrack == 0 || m_pTrack->m_pInfo == 0 || m_pTrack->m_pInfo->m_arena == 0) &&
				!GameConfig_IsApprovalsViewerEvent() && numViews == 1)
			{
				m_pWorld->m_pMiniMapManager->Create();
			}
			unsigned int flags = m_pCurrentGame->m_flags;
			if (numViews > 1)
			{
				flags &= ~HUD::HUDElementFlag_MiniMap;
			}
			m_pWorld->m_pHUDManager->Setup(numViews, secondScreen, flags, immediately);
			HUD::HUDManager* const hud = m_pWorld->m_pHUDManager;
			for (int i = 0; i < m_iNumActiveRacers; ++i)
			{
				Racer* const racer = GetCar(i);
				if (racer == 0 || racer->m_pUser == 0)
				{
					continue;
				}
				HUD::HUDInstance* const instance = hud->m_instances[racer->m_view];
				if (instance == 0)
				{
					continue;
				}
				// the control layout flags of the racer's HUD
				HUD::MsgParam layout(0x70000);
				HUD::MsgParam altLayout(0);
				if (racer->m_pUser->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Touch)
				{
					altLayout.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TouchControls;
					layout.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TiltControls;
				}
				else if (racer->m_pUser->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Tilt)
				{
					altLayout.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TiltControls;
					layout.m_int = HUD::HUDElementFlag_TabletControls | HUD::HUDElementFlag_TouchControls;
				}
				::User* const user = racer->m_pUser;
				if (user->m_controlOptions.m_advanced == 0)
				{
					layout.m_int |= HUD::HUDElementFlag_TabletRearView;
				}
				else if (user->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad)
				{
					altLayout.m_int |= HUD::HUDElementFlag_TabletRearView;
				}
				instance->HandleMessage(HUD::HUD_MSG_DISABLE_ELEMENTS, &layout, 1);
				instance->HandleMessage(HUD::HUD_MSG_HIDE_ELEMENTS, &layout, 1);
				instance->HandleMessage(HUD::HUD_MSG_ENABLE_ELEMENTS, &altLayout, 1);
				instance->HandleMessage(HUD::HUD_MSG_SHOW_ELEMENTS, &altLayout, 1);
			}
			m_pGameType->SetupGameModeUI(immediately);
			if (!immediately)
			{
				m_pWorld->m_pEffectsManager->CreateScreenPortalEffect(numViews);
				m_pWorld->m_pEffectsManager->CreateScreenSplashes(numViews);
			}
			m_pWorld->m_pAudioManager->SetUpGameWorld(immediately);
			for (int i = 0; i < m_iNumCarsInRace; ++i)
			{
				if (m_ppCar[i] != 0)
				{
					ServiceBase* const service = m_ppCar[i]->m_services.GetService(ServiceHash_MOTIONFX_RUMBLE);
					if (service != 0)
					{
						static_cast<MotionFXRumble*>(service)->SetupForGame();
					}
				}
			}
			if (GameDataLoader::IsLoadingFinished())
			{
				if (m_pGameType != 0)
				{
					m_pGameType->ReadyToStart();
				}
				if (m_pGameSecondaryType != 0)
				{
					m_pGameSecondaryType->ReadyToStart();
				}
			}
			if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory != 0)
			{
				RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory->ResetBuffers();
			}
			m_SetupState = kSetupState_Ready;
		}
		break;
	case kSetupState_Ready:
		result = 1;
		break;
	}
	const int elapsed = static_cast<int>(GetTickCount() - start);
	total_setup_time += elapsed;
	SlDebugPrintfNoLevel("RaceHandler::SetupGameWorld() - Time: %d ms\n", elapsed);
	if (result != 0)
	{
		SlDebugPrintfNoLevel("RaceHandler::SetupGameWorld() - Total Time: %d ms\n", total_setup_time);
	}
	return result;
}

// all at once (looping until the internal setup reports done) or one step
int RaceHandler::SetupGameWorld(bool immediately)
{
	if (immediately)
	{
		m_SetupState = kSetupState_Effects;
		while (SetupGameWorld_Internal(immediately) == 0)
		{
		}
		return 1;
	}
	return SetupGameWorld_Internal(false);
}

// the race end timer running and past its limit
bool RaceHandler_PostRaceTimeUp()
{
	return RaceHandler::m_bInPostRaceTimer != 0 && RaceHandler::m_PostRaceTimer.m_fTime >= RaceHandler::m_PostRaceTimer.m_fEndTime;
}

// empty on PC
void RaceHandler::EmOnMessage(SeMessageBase*)
{
}
