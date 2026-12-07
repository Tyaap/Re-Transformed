#pragma once
#include <float.h>
#include "SeCore/Common/SePtr.h"
#include "StopWatchTimer.h"
#include "RaceSituation.h"
#include "RaceType.h"
#include "Libraries/Race/Source/RaceHandlerScenicCamera.h"
#include "eFinishReason.h"
#include "Libraries/Race/Source/EControlTypes.h"
#include "Libraries/Race/Source/eGameResult.h"
#include "eCameraGroupType.h"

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
    static ::eRaceSituation m_eRaceSituation;  // 0x00BCE944
    static ::eRaceType m_eRaceType;  // 0x00BCE940
    static float m_fTimeLimit;  // 0x00BCE8A8
    static int m_iNumActiveRacers;  // 0x00BCE934
    static int m_iNumCarsInRace;  // 0x00BCE924
    static int m_iNumFinishers;  // 0x00BCE904
    static int m_iNumLaps;  // 0x00BCE908
    static EventInfo *m_pCurrentEvent;  // 0x00BCE918
    static GameInfo *m_pCurrentGame;  // 0x00BCE914
    static Race_GameTypeBase *m_pGameSecondaryType;  // 0x00BCE90C
    static Race_GameTypeBase *m_pGameType;  // 0x00BCE910
    static RaceHandlerObject *m_pRaceHandler;  // 0x00BCE95C
    static RacePosition *m_pRacePositions;  // 0x00BCE82C
    static Track *m_pTrack;  // 0x00BCE91C
    static World *m_pWorld;  // 0x00BCE92C
    static Racer **m_ppCar;  // 0x00BCE920
    static Driver **m_ppDrivers;  // 0x00BCE928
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
    static Racer *GetCar(int index) { if (m_ppCar != 0 && index >= 0 && index < m_iNumCarsInRace) { return m_ppCar[index]; } return 0; }  // 0x0044DC20 (inline: the car in a race slot, or 0 outside the race)
    // GetCar(int) static;  // 0x0044DC20
    static void PreUpdate(float);  // 0x006A7480
    static void PostUpdate(float);  // 0x006A74B0
    static void Render();  // 0x006A7510
    static void StartShake();  // 0x006A7580
    static int GetCurrentStateID();  // 0x006A75D0
    static void SetFullScreen(bool);  // 0x006A75F0
    static void SetGameViewports();  // 0x006A7640
    static int StartGame(GameConfig*);  // 0x006A7660 [fp-callees]
    static int IsGameStopped();  // 0x006A76B0 [scored]
    static void ResetGameCameras();  // 0x006A7790
    static void CreateRacer(int);  // 0x006A77F0
    static void CreateTrack();  // 0x006A78A0
    static void SetAllRacersAlternateState(unsigned int);  // 0x006A78F0 [callgraph2]
    static Racer * GetCarWithPhysicsBody(const SlBody*);  // 0x006A7950 [callgraph3]
    static void RestartRace();  // 0x006A79B0 [scored]
    static void StartRollingStart();  // 0x006A79C0 [scored]
    static void Reset();  // 0x006A7A00 [scored]
    static void SetupPositionArrays();  // 0x006A7B30 [scored]
    static void InitCarRaceStats();  // 0x006A7B80
    static void UpdateRacerInfos();  // 0x006A7BE0
    static void ResetRacerAudio();  // 0x006A7C30 [file-fp]
    static void UpdateTimers();  // 0x006A7C80 [fp-callees]
    static void UpdatePostRaceTimer();  // 0x006A7D00
    static void UpdateCurrentPositions();  // 0x006A7D20
    static int GetCurrentPosition(int);  // 0x006A7D80 [file-fp]
    static float GetDistanceBetweenPositions(int, int);  // 0x006A7DB0 [file-fp]
    static bool GetIsFinished(int);  // 0x006A7DE0 [callgraph3]
    static int GetFinishReason(int);  // 0x006A7E10
    static int GetFinalPositionForRacer(int);  // 0x006A7E40 [callgraph3]
    static int GetNumHumanFinishers();  // 0x006A7E70
    static unsigned int GetNumHumanRacers();  // 0x006A7EE0
    static int GetBestHumanRacer();  // 0x006A7F30
    static int GetBestAIRacer();  // 0x006A7FA0
    static int GetPositionAI(int, int);  // 0x006A8010
    static RacePosition * GetRacerInFront(int, unsigned int, unsigned int);  // 0x006A80A0
    static RacePosition * GetRacerBehind(int, unsigned int, unsigned int);  // 0x006A8110
    static float EstimateTime(int, float, float);  // 0x006A8190 [fp-callees]
    static void SortFinalPositions();  // 0x006A8370 [fp-callees]
    static void OnNetMessage_FillWater();  // 0x006A8470
    static void SendNetMessage_RacerFinished(Racer*, ::eFinishReason);  // 0x006A8480
    static void OnNetMessage_RacerFinished(NetMessage_RacerFinished*);  // 0x006A8500 [scored]
    static void SendNetMessage_RaceComplete(::eGameResult, unsigned int);  // 0x006A8630
    static void RaceEventInterface(int, int, int, void*);  // 0x006A8690 [callgraph3]
    static int IsLeadingHuman(Racer*);  // 0x006A86E0
    static int IsLeadingAI(Racer*);  // 0x006A8750
    static Racer* GetRacerOfControlType(EControlTypes);  // 0x006A87C0
    static Racer* GetCarForViewport(int);  // 0x006A8800
    static void ExposeVariables();  // 0x006A8890
    static void OnCreate();  // 0x006A8BE0
    static void OnDelete();  // 0x006A8D80
    static void CreateGameViewports();  // 0x006A8DF0
    static void InitCar1(Racer*, bool);  // 0x006A9070
    static void InitDriver(Racer*, Driver*, bool);  // 0x006A9110
    static void InitGridPosition(Racer*, int, int, int, unsigned int);  // 0x006A9180 [scored]
    static void SetInitialRaceState(int, int, float);  // 0x006A9480 [file-fp]
    static void AddFinisher(int, ::eFinishReason);  // 0x006A94F0 [callgraph2]
    static float GetDistanceBetweenRacers(int, int);  // 0x006A9570
    static int GetNumLocalHumanFinishers();  // 0x006A95D0
    static unsigned int GetNumLocalHumanRacers();  // 0x006A9640 [callgraph2]
    static char StartPostRaceTimer();  // 0x006A96A0
    static void PerformTimeOutAction();  // 0x006A97B0 [fp-callees]
    static void ForceRacersToFinish();  // 0x006A9820
    static void ForceRaceComplete();  // 0x006A9920 [callgraph2]
    static void UpdateRaceCompleteStatus();  // 0x006A9930
    static bool StartScenicCameras(const char*, ::eCameraGroupType, int);  // 0x006A99F0
    static void OnNetMessage_RaceComplete(NetMessage_RaceComplete*);  // 0x006A9AA0 [callers2]
    static int IsLeadingLocal(Racer*);  // 0x006A9AF0 [scored]
    static void ApplyFruitMachineEffect(Racer*, int, int);  // 0x006A9B60 [const]
    static void ProcessLapFMGifts(Racer*, int, int);  // 0x006A9E10 [const]
    static void InitStartingGrid(unsigned int);  // 0x006A9F20
    static void InitCar2(::User*, Racer*, Driver*, bool);  // 0x006AA270 [fp-callees]
    static void StopRace();  // 0x006AA340
    static int CoopInventory();  // 0x006AA6C0
    static void UpdateManualCamera();  // 0x006AA700
    static void ChangeNumberOfRacers(int);  // 0x006AAA90
    static void Update(float);  // 0x006AAE40
    static void DestroyOverlayEffectWindow();  // 0x006AB200
    static void StartRace();  // 0x006AB2E0
    static void StopScenicCameras(bool);  // 0x006AB760
    static void UpdateScenicCameras();  // 0x006ABAE0
    static void SynchronisedUpdate();  // 0x006ABDA0
    static void DestroyGameWorld();  // 0x006ABDE0 [fp-callees]
    static int PlayAnimationStream(SePtr<SeInstanceAnimationStreamNode >, bool, bool);  // 0x006ABEC0
    static void Disable3DRendering();  // 0x006AC2F0
    static void Enable3DRendering();  // 0x006AC380 [callgraph2]
    static void StopGame();  // 0x006AC770 [callers2]
    static void PreLoadCreateGameWorld();  // 0x006AC890 [const]
    static void ResetEverything(bool);  // 0x006AD530 [fp-callees]
    static int SetupGameWorld_Internal(bool);  // 0x006ADC50
    static int SetupGameWorld(bool);  // 0x006AE240

    char m_unknown0[0xB2C]; // up to the class size 0xB2C
};

void RaceHandler_TriggerNodeEmitters(SePtr<SeNodeBase > node);       // 0x006AB170
void ResetTriggers(bool restart);                                         // 0x006AC480
void HideNode(SePtr<SeNodeBase > node);                              // 0x006AD6A0
void ShowNode(SePtr<SeNodeBase > node);                              // 0x006AD760
void DisableNode(SePtr<SeNodeBase > node);                           // 0x006AD820
void EnableNode(SePtr<SeNodeBase > node);                            // 0x006AD8E0
void SetTaggedNodesActive(SePtr<SeNodeBase > node, int enable);      // 0x006AD9A0
void RaceHandler_TriggerAnimationStream(SePtr<SeNodeBase > stream);  // 0x006ADBA0
bool RaceHandler_PostRaceTimeUp();                                        // 0x0082B8B0

// a finish / best time that is not set
const float kNoTime = FLT_MAX;
// a best time shown when none is set
const float kNoBestTime = 999.99f;
