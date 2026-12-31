#pragma once
#include "SeCore/Common/SePtr.h"
#include "StopWatchTimer.h"
#include "RaceSituation.h"
#include "RaceType.h"
#include "Libraries/Race/Source/RaceHandlerScenicCamera.h"
#include "eFinishReason.h"
#include "Libraries/Race/Source/EControlTypes.h"
#include "Libraries/Race/Source/eGameResult.h"
#include "eCameraGroupType.h"
#include <float.h>

namespace Ticker { class MessageManager; }

class Driver;
class EventInfo;
class Finisher;
class GameConfig;
class GameInfo;
class MessageManager;
class NetMessage_RaceComplete;
class NetMessage_RacerFinished;
class RaceDirector;
class SeMessageBase;
class RacePosition;
class Race_GameTypeBase;
class Racer;
class SeInstanceAnimationStreamNode;
class SlBody;
class Track;
class User;
class World;
struct RaceHandlerObject;

class RaceHandler
{
public:
	// the most racers in a race; a racer id travels in the network messages as 0..kMaxRacers, kMaxRacers
	// meaning no racer (Guessed: the name)
	enum
	{
		kMaxRacers = 10
	};

	static unsigned int m_EliminatedRacers[kMaxRacers];  // 0x00BCE880
	static Finisher m_FinalPositions[kMaxRacers];  // 0x00BCE8B0
	static StopWatchTimer m_RaceTime;  // 0x00BCE97C
	static StopWatchTimer m_PostRaceTimer;  // 0x00BCE988
	static unsigned int m_SetupState;  // 0x00BCE948
	static int m_bCmdLineTrackPreview;  // 0x00BCE960
	static char m_bIsRaceTimerActive;  // 0x00BCE939
	static int m_bPauseAsSoonAsReady;  // 0x00BCE968
	static int m_eGameResult;  // 0x00BCE930
	static eRaceSituation m_eRaceSituation;  // 0x00BCE944
	static eRaceType m_eRaceType;  // 0x00BCE940
	static float m_fTimeLimit;  // 0x00BCE8A8
	static int m_iNumActiveRacers;  // 0x00BCE934
	static int m_iNumCarsInRace;  // 0x00BCE924
	static int m_iNumFinishers;  // 0x00BCE904
	static int m_iNumLaps;  // 0x00BCE908
	static EventInfo* m_pCurrentEvent;  // 0x00BCE918
	static GameInfo* m_pCurrentGame;  // 0x00BCE914
	static Race_GameTypeBase* m_pGameSecondaryType;  // 0x00BCE90C
	static Race_GameTypeBase* m_pGameType;  // 0x00BCE910
	static RaceHandlerObject* m_pRaceHandler;  // 0x00BCE95C
	static RacePosition* m_pRacePositions;  // 0x00BCE82C
	static Track* m_pTrack;  // 0x00BCE91C
	static World* m_pWorld;  // 0x00BCE92C
	static Racer** m_ppCar;  // 0x00BCE920
	static Driver** m_ppDrivers;  // 0x00BCE928
	static RaceHandlerScenicCamera m_CameraRequest;  // 0x00B67B18
	static RaceHandlerScenicCamera m_CurrentCamera;  // 0x00B67B24
	static Ticker::MessageManager m_TickerManager;  // 0x00BCF070
	static RaceDirector m_RaceDirector;  // 0x00BCE9D8
	static char m_bInPostRaceTimer;  // 0x00BCE958
	static RacePosition m_PreviousRacePositions[kMaxRacers];  // 0x00BCE830
	static int m_bDontEstimateTimes;  // 0x00BCE964
	static int m_bUpdateVehicles;  // 0x00BCE94C
	static float m_fUpdateVehicleTimer;  // 0x00BCE950
	static int m_bUpdateCameras;  // 0x00BCE954
	static unsigned char m_sIndividualResult;  // 0x00BCE938
	static int m_eTeamType;  // 0x00BCE8AC
	static int m_iNumEliminated;  // 0x00BCE900
	static int m_eTeamResult;  // 0x00BCE93C
	static Racer *GetCar(int index)  // 0x0044DC20 the car in a race slot, or 0 outside the race
	{
		if (m_ppCar != 0 && index >= 0 && index < m_iNumCarsInRace)
		{
			return m_ppCar[index];
		}
		return 0;
	}
	static void PreUpdate(float deltaTime);  // 0x006A7480
	static void PostUpdate(float dt);  // 0x006A74B0
	static void Render();  // 0x006A7510
	static void ApplyEventCameraShake();  // 0x006A7580
	static int GetCurrentStateID();  // 0x006A75D0
	static void SetFullScreen(bool useGameCamera);  // 0x006A75F0
	static int IsFullScreen();  // 0x006A7620
	static void EmOnMessage(SeMessageBase*);  // 0x0075B850
	static void SetGameViewports();  // 0x006A7640
	static int StartGame(GameConfig* config);  // 0x006A7660
	static int IsGameStopped();  // 0x006A76B0
	static void ResetGameCameras();  // 0x006A7790
	static void CreateRacer(int index);  // 0x006A77F0
	static void CreateTrack();  // 0x006A78A0
	static void SetAllRacersAlternateState(unsigned int alternate);  // 0x006A78F0
	static Racer* GetCarWithPhysicsBody(const SlBody* body);  // 0x006A7950
	static void RestartRace();  // 0x006A79B0
	static void StartRollingStart();  // 0x006A79C0
	static void Reset();  // 0x006A7A00
	static void SetupPositionArrays();  // 0x006A7B30
	static void InitCarRaceStats();  // 0x006A7B80
	static void UpdateRacerInfos();  // 0x006A7BE0
	static void ResetRacerAudio();  // 0x006A7C30
	static void UpdateTimers();  // 0x006A7C80
	static void UpdatePostRaceTimer();  // 0x006A7D00
	static void UpdateCurrentPositions();  // 0x006A7D20
	static int GetCurrentPosition(int racerIndex);  // 0x006A7D80
	static float GetDistanceBetweenPositions(int first, int second);  // 0x006A7DB0
	static bool GetIsFinished(int racer);  // 0x006A7DE0
	static int GetFinishReason(int racerIndex);  // 0x006A7E10
	static int GetFinalPositionForRacer(int racerIndex);  // 0x006A7E40
	static int GetNumHumanFinishers();  // 0x006A7E70
	static unsigned int GetNumHumanRacers();  // 0x006A7EE0
	static int GetBestHumanRacer();  // 0x006A7F30
	static int GetBestAIRacer();  // 0x006A7FA0
	static int GetPositionAI(int index, int id);  // 0x006A8010
	static RacePosition* GetRacerInFront(int place, unsigned int humans, unsigned int ai);  // 0x006A80A0
	static RacePosition* GetRacerBehind(int place, unsigned int humans, unsigned int ai);  // 0x006A8110
	static float EstimateTime(int racerIndex, float leaderTime, float leaderDistance);  // 0x006A8190
	static void SortFinalPositions();  // 0x006A8370
	static void OnNetMessage_FillWater();  // 0x006A8470
	static void SendNetMessage_RacerFinished(Racer* racer, eFinishReason reason);  // 0x006A8480
	static void OnNetMessage_RacerFinished(NetMessage_RacerFinished* message);  // 0x006A8500
	static void SendNetMessage_RaceComplete(eGameResult result, unsigned int all);  // 0x006A8630
	static void RaceEventInterface(int racerIndex, int event, int param, void* data);  // 0x006A8690
	static int IsLeadingHuman(Racer* racer);  // 0x006A86E0
	static int IsLeadingAI(Racer* racer);  // 0x006A8750
	static Racer* GetRacerOfControlType(EControlTypes type);  // 0x006A87C0
	static Racer* GetCarForViewport(int viewport);  // 0x006A8800
	static void ExposeVariables();  // 0x006A8890
	static void OnCreate();  // 0x006A8BE0
	static void OnDelete();  // 0x006A8D80
	static void CreateGameViewports();  // 0x006A8DF0
	static void InitCar1(Racer* racer, bool replay);  // 0x006A9070
	static void InitDriver(Racer* racer, Driver* driver, bool replay);  // 0x006A9110
	static void InitGridPosition(Racer* racer, int slot, int maxStarts, int columns, unsigned int variant);  // 0x006A9180
	static void SetInitialRaceState(int numRacers, int numLaps, float timeLimit);  // 0x006A9480
	static void AddFinisher(int racerIndex, eFinishReason reason);  // 0x006A94F0
	static float GetDistanceBetweenRacers(int first, int second);  // 0x006A9570
	static int GetNumLocalHumanFinishers();  // 0x006A95D0
	static unsigned int GetNumLocalHumanRacers();  // 0x006A9640
	static char StartPostRaceTimer();  // 0x006A96A0
	static void PerformTimeOutAction();  // 0x006A97B0
	static void ForceRacersToFinish();  // 0x006A9820
	static void ForceRaceComplete();  // 0x006A9920
	static void UpdateRaceCompleteStatus();  // 0x006A9930
	static bool StartScenicCameras(const char* name, eCameraGroupType type, int index);  // 0x006A99F0
	static void OnNetMessage_RaceComplete(NetMessage_RaceComplete* message);  // 0x006A9AA0
	static int IsLeadingLocal(Racer* racer);  // 0x006A9AF0
	static void ApplyFruitMachineEffect(Racer* racer, int item, int challenge);  // 0x006A9B60
	static void ProcessLapFMGifts(Racer* racer, int award, int lap);  // 0x006A9E10
	static void InitStartingGrid(unsigned int variant);  // 0x006A9F20
	static void InitCar2(::User* user, Racer* racer, Driver* driver, bool replay);  // 0x006AA270
	static void StopRace();  // 0x006AA340
	static int CoopInventory();  // 0x006AA6C0
	static void UpdateManualCamera();  // 0x006AA700
	static void ChangeNumberOfRacers(int count);  // 0x006AAA90
	static void Update(float dt);  // 0x006AAE40
	static void DestroyOverlayEffectWindow();  // 0x006AB200
	static void StartRace();  // 0x006AB2E0
	static void StopScenicCameras(bool stopAnimations);  // 0x006AB760
	static void UpdateScenicCameras();  // 0x006ABAE0
	static void SynchronisedUpdate();  // 0x006ABDA0
	static void DestroyGameWorld();  // 0x006ABDE0
	static int PlayAnimationStream(SePtr<SeInstanceAnimationStreamNode> stream, bool, bool keepVisible);  // 0x006ABEC0
	static void Disable3DRendering();  // 0x006AC2F0
	static void Enable3DRendering();  // 0x006AC380
	static void StopGame();  // 0x006AC770
	static void PreLoadCreateGameWorld();  // 0x006AC890
	static void ResetEverything(bool restart);  // 0x006AD530
	static int SetupGameWorld_Internal(bool immediately);  // 0x006ADC50
	static int SetupGameWorld(bool immediately);  // 0x006AE240

	char m_unknown0[0xB2C]; // up to the class size 0xB2C
};

void RaceHandler_TriggerNodeEmitters(SePtr<SeNodeBase> node);  // 0x006AB170
void ResetTriggers(bool restart);  // 0x006AC480
void HideNode(SePtr<SeNodeBase> node);  // 0x006AD6A0
void ShowNode(SePtr<SeNodeBase> node);  // 0x006AD760
void DisableNode(SePtr<SeNodeBase> node);  // 0x006AD820
void EnableNode(SePtr<SeNodeBase> node);  // 0x006AD8E0
void SetTaggedNodesActive(SePtr<SeNodeBase> node, int enable);  // 0x006AD9A0
void RaceHandler_PlayLinkedAnimation(SePtr<SeNodeBase> stream);  // 0x006ADBA0
bool RaceHandler_PostRaceTimeUp();  // 0x0082B8B0

// Not in the original: the stunt test (SART_STUNTTEST, RaceHandler.cpp): its car while racing (else 0), the keyboard's
// pad it reads with the control scheme for the car's drive mode (0 until a key is found), and a stunt's start
class Racer;
class ControlScheme;
class SlGamepadVirtual_Platform;
Racer* RaceHandler_StuntTestCar();
SlGamepadVirtual_Platform* RaceHandler_StuntTestPad(const Racer* car, const ControlScheme** scheme);
void RaceHandler_StuntTestStarted(const Racer* racer);

// a finish / best time that is not set
const float kNoTime = FLT_MAX;
// a best time shown when none is set
const float kNoBestTime = 999.99f;
