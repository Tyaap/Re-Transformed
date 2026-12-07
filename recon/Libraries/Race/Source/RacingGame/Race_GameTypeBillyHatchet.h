#pragma once
#include "Libraries/Race/Source/RacingGame/Race_GameTypeCaptureChao.h"
#include "BillyHatchetEventSetup.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeTArray.h"
#include "Race_GameTypeArenaBase.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SeCore/Common/SePtr.h"
#include "SlPhysics/Common/SlCollisionListener.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"

class Ball;
class CameraBase;
class RacePosition;
class Racer;
class SeNodeBase;
namespace HUD { class Minimap_Item; }

class Race_GameTypeBillyHatchet : public Race_GameTypeArenaBase
{
public:
    virtual ~Race_GameTypeBillyHatchet(); // 0x0079F710
    virtual void Init() override; // 0x0079EAD0
    virtual void LoadedInit() override; // 0x008A9F60
    virtual void OnNetMessage_Respot(Racer*) override; // 0x0079C5E0
    virtual void Reset() override; // 0x0079EB40
    virtual void StartSetupLoad() override; // 0x0079D4C0
    virtual void SetupLoadInit() override; // 0x0079D5D0
    virtual void OnPostIntegrate(float) override; // 0x0079F110
    virtual void UpdateCurrentPositions(RacePosition*) override; // 0x0079C180
    virtual int EnableGameNodes(unsigned int) override; // 0x0079FB80
    virtual void OnNetMessage_RaceModeEvent(int, int, int, int) override; // 0x0079C4F0
    virtual int GetInterestedInVehicularCollision() override; // 0x007A3F40
    virtual void ProcessVehicleTovehicleCollision(Racer*, Racer*) override; // 0x0079C370
    virtual unsigned int UpdateMiniMapIcons(HUD::Minimap_Item*, unsigned int, unsigned int) override; // 0x0079C170
    virtual void ModeUpdate(float) override; // 0x007A07D0
    virtual void Kill(); // 0x0079C110

    void DestroyArena();
    void CreateEntities(Se_TPointerArray<SeManagedNode > &nodes);

    void SetGameOver();  // 0x0079C380 [scored]
    void SetupCamera(CameraBase*);  // 0x0079C490
    void UpdateNavigationMarkers();  // 0x0079C630
    int HasBallWon();  // 0x0079C740
    void HUDUpdate(float, unsigned int);  // 0x0079CD90
    // DestroyArena();  // 0x0079D880
    // ~Race_GameTypeBillyHatchet();  // 0x0079E9D0
    void StartGame(int);  // 0x0079EDD0
    Race_GameTypeBillyHatchet();  // 0x0079F670 [fp-callees]
    // CreateEntities(Se_TPointerArray<SeManagedNode>&);  // 0x0079F750
    void SetBallScale();  // 0x0079FD40
    void ResurrectRacer(unsigned int);  // 0x007A0090
    void CaptureRacer(unsigned int);  // 0x007A0240

    Ball * m_pBall; // +0x120
    unsigned int m_savedTiltOn; // +0x124
    unsigned int m_savedInvertFlight; // +0x128
    Racer * m_pControlRacer; // +0x12C
    BillyHatchetEventSetup m_events[4]; // +0x130
    float m_clock; // +0x200
    ArenaObject m_arenaObjects[256]; // +0x210
    int m_objectShown[256]; // +0x1A210
    float m_objectRespawnTime[256]; // +0x1A610
    float m_modeTime; // +0x1AA10
    int m_unknown1AA14; // +0x1AA14
    int m_unknown1AA18; // +0x1AA18
    int m_isActive; // +0x1AA1C  Guessed: the name.
    int m_scores[5]; // +0x1AA20
    char m_unknown1AA34[0x4];
    int m_out[5]; // +0x1AA38
    float m_reviveTime[5][5]; // +0x1AA4C
    int m_startPending; // +0x1AAB0
    int m_numArenaObjects; // +0x1AAB4
    int m_bananasCreated; // +0x1AAB8
    int m_openPanel; // +0x1AABC
    int m_urgent; // +0x1AAC0
    int m_introState; // +0x1AAC4
    char m_unknown1AAC8[0x4];
    float m_captureDelay; // +0x1AACC
};

class BallCamera;
class BallPhysics;
class Race_GameTypeBase;
class SeInstanceTransformNode;
class SlBodyTimeStep;
class SlCollisionResult;
class SlCollisionResultInfo;
namespace SlSimdMath { class SlVector4; }

class Ball : public SlCollisionListener
{
public:
    virtual ~Ball(); // 0x0079F630
    virtual void OnAddResult(const SlCollisionResultInfo&) override; // 0x007A0620
    virtual void OnPreSolveSetup(SlCollisionResult*, const SlBodyTimeStep&) override; // 0x0079D440

    void CreateEntities(Race_GameTypeBase *);

    void StartRespot();  // 0x0079C830
    void Respot();  // 0x0079C900 [scored]
    void UpdateCamera(float);  // 0x0079CAA0
    void Reset(const SlSimdMath::SlVector4&);  // 0x0079DCA0
    bool init();  // 0x0079DEA0
    Ball();  // 0x0079DF00
    // ~Ball();  // 0x0079DF70
    void Move(float, float, float);  // 0x0079E050
    // CreateEntities(Race_GameTypeBase*);  // 0x0079F260

    float m_scale; // +0x8
    float m_size; // +0xC
    float m_wantedSize; // +0x10
    SlSimdMath::SlMatrix4 m_matrix; // +0x20
    SlSimdMath::SlVector4 m_spawnPosition; // +0x60
    float m_wantedHeight; // +0x70
    float m_wantedRoll; // +0x74
    float m_groundTimer; // +0x78
    SlSimdMath::SlVector4 m_viewDirection; // +0x80
    SlSimdMath::SlVector4 m_groundNormal; // +0x90
    Race_GameTypeBillyHatchet * m_pMode; // +0xA0
    SlSimdMath::SlVector4 m_up; // +0xB0
    SlSimdMath::SlVector4 m_heading; // +0xC0
    int m_respotted; // +0xD0
    float m_heightFactor; // +0xD4
    SlSimdMath::SlVector4 m_respotPosition; // +0xE0
    BallPhysics * m_pBody; // +0xF0
    BallCamera * m_pCamera; // +0xF4
    SlSimdMath::SlVector4 m_orientation; // +0x100
    char m_unknown110[0x10];
    float m_height; // +0x120
    float m_roll; // +0x124
    SePtr<SeInstanceTransformNode > m_pNode; // +0x128
    SlSimdMath::SlVector4 m_position; // +0x130
    SlSimdMath::SlVector4 m_safePosition; // +0x140
    float m_baseRoll; // +0x150
    float m_respotTimer; // +0x154
};

class BallCamera : public CameraBase
{
public:
    virtual void Update(float) override; // 0x0079D990

    BallCamera();

    // BallCamera();  // 0x0079D8E0

    SlSimdMath::SlVector4 m_position; // +0x10
    SlSimdMath::SlVector4 m_lookAt; // +0x20
    SlSimdMath::SlVector4 m_up; // +0x30
};

class SlCollShapeSphere;

class BallPhysics : public SlBody
{
public:
    virtual ~BallPhysics(); // 0x0079C030

    BallPhysics() : m_pSphere(0) {}

    void SetBall(float);  // 0x0079D130
    void InitBall();  // 0x0079D2C0 [scored]

    SlCollShapeSphere * m_pSphere; // +0x2F0
};
