#pragma once
#include "SlCore/Common/SlColour.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/SlowdownOriginator.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "Libraries/Race/Source/ServiceList.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/StateMachine.h"
class RacerSteerHistory
{
public:
    void Clear();
    void Add(float, float);  // 0x006B56E0
    void GetAverage(float, float*);  // 0x006B5740

    float m_values[600]; // +0x0
    float m_times[600]; // +0x960
    unsigned int m_next; // +0x12C0
    unsigned int m_count; // +0x12C4
};

#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "Libraries/Race/Source/BoostType.h"
#include "Libraries/Race/Source/EControlTypes.h"
#include "Libraries/Race/Source/status_type.h"
#include "Libraries/Race/Source/kRumbleType.h"
#include "Libraries/Race/Source/GenHashTableAnimationHashes.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/MessageReceiver.h"
#include "Libraries/Race/Source/RacingGame/uAnimFlags.h"
#include "SlPhysics/Common/Car/CarControlsUpdateParams.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"
#include "SlPhysics/Common/Boat/SlBoatSetupSaveLoad.h"
namespace SlSimdMath { class SlVector4; }

#include "SlPhysics/Common/Boat/BoatControlsSetup.h"
#include "Libraries/Race/Source/RacingGame/RacerPlaneUpListener.h"
#include "Libraries/Race/Source/eRacerEvent.h"
#include "SlPhysics/Common/Boat/SlBoatWaterTest.h"
#include "SlPhysics/Common/Car/SlCarControls.h"
#include "SlPhysics/Common/Boat/SlBoatControls.h"

class Animator;
class CarCreation;
class ControlScheme;
class Driver;
class GameCamera;
class JumpAssist;
class Message;
class NearMissPlane;
class NetMessage_ChangeNavLine;
class NetMessage_RespotRacer;
class NetMessage_WeaponEffect;
class NovicePilotsAid;
class RacerAnimParams;
class RacerAudio;
class RacerHoverPlaneUpListener;
class RacerInfo;
class RacerNetworkService;
class RacerPlaneUpListener;
class RacerPlaneUserCollision;
class RacerStats;
class RacerTransformService;
class SlBody;
class SlCameraChaseParams;
class SlCameraComponentImpactDef;
class SlGamepad;
class SlowdownSeverity;
class Track;
class TriggerPhantomInstanceNode;
class User;
struct WaterSurfaceProperties;
namespace SMS { class MsgParam; }
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace SlSimdMath { class SlSimdFloat; }

// What an arena AI racer steers at (m_targetKind; BehaviourAICarArena / BehaviourAIBoatArena); Guessed: every
// name, from the behaviour (no name in either binary).
enum ArenaTargetKind
{
	ArenaTarget_None = 0,
	ArenaTarget_Point = 1,
	ArenaTarget_Racer = 2,
};

// Why a racer is respotted (RequestRespot, BehaviourRespot::m_reason, the MSG_RESPOT payload); Guessed: every
// name, from the callers (no name in either binary).
enum RespotReason
{
	RespotReason_None = 0,
	RespotReason_Hazard = 1,
	RespotReason_Crashed = 2,
	RespotReason_Inverted = 3,
	RespotReason_Grounded = 4,
	RespotReason_WrongWay = 5,
	RespotReason_OutOfBounds = 6,
	RespotReason_TransformGate = 7,
	RespotReason_Triggered = 8,
	RespotReason_OffTrack = 9,
	RespotReason_Scripted1 = 10,
	RespotReason_Scripted2 = 11,
};

class Racer : public MessageReceiver
{
public:
    // Guessed: the name. m_view of a racer with no viewport (AI and remote racers).
    enum { kNoView = 0xFFFFFFFF };
    // Guessed: the names, after the impact shake GameCameraChase picks for each (none, the weapon / event impact, the trigger phantom's shake). A new camera hit, in m_hitState.
    enum { kHitState_None = 0, kHitState_Weapon = 2, kHitState_Event = 3, kHitState_Shake = 4 };
    // Racer::DelayedTeleportSettings (Racer's teleport state): a teleport through a trigger phantom that waits
    // for a fade out, moves the racer, then fades back in before it ends.
    // The original also has its constructor, destructor, SetRacer, Start and Stop.
    class DelayedTeleportSettings
    {
    public:
    	// Guessed: the names.
    	enum
    	{
    		kState_None = 0,
    		kState_FadeOut = 1,
    		kState_FadeIn = 2
    	};

    	void Update(float dt);  // 0x006BC310

    	SlSimdMath::SlVector4 m_position;             // +0x00 where the racer is put
    	SlSimdMath::SlVector4 m_forward;              // +0x10
    	SlSimdMath::SlVector4 m_up;                   // +0x20
    	TriggerPhantomInstanceNode* m_pEntry;         // +0x30
    	SeInstanceTransformNode* m_pExit;             // +0x34
    	float m_timer;                                  // +0x38 the time left in this state
    	int m_state;                                    // +0x3C
    	Racer* m_pRacer;                              // +0x40
    	float m_fade;                                   // +0x44
    };

    virtual ~Racer(); // 0x006BFA00
    virtual void OnMsg(Message*) override; // 0x006C0030

    void AddAnimationCallback(void (*)(void *, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));
    void RemoveAnimationCallback(void (*)(void *, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));
    int IsAnyStatModified();
    SlColour<0, 1, 2, 3> GetSlipStreamColour() const;
    int IsDRCPlayer() const;
    void OnNetMessage_StopAllStar(unsigned int);
    SlGamepad *GetGamepad() const;
    int ForcesNoviceMarkers() const;  // 0x0045FC10 the folded "return 0" body, called out of line (descriptive name)
    void UpdatePlaneWrongWay();  // empty in the PC release build (calls reach the shared empty function 0x0075B850)
    void UpdateCamerChaseSpeedParams(SlCameraChaseParams *, float);  // in line at every PC site, no copy
    bool IsRemotePlayer() const { return m_control == EControlType_Remote || m_control == EControlType_RemoteAI; }  // in line at every PC site, no copy
    bool IsUnderAiControl() const { const int control = m_control; return control == EControlType_AI || control == EControlType_RemoteAI; }  // 0x0066D1B0 (inline: its COMDAT copy sits between RaceNodeManager and RaceNetworkManager, outside Racer.cpp; RaceHandler inlines it, RacerCollisionResponseVehicleVehicle calls the copy)
    int IsAIState() const;  // guessed name; defined in Racer.cpp
    int IsLocallyControlled() const { return m_control != EControlType_Remote && m_control != EControlType_RemoteAI; }  // 0x00451F80, a header inline: not one of the remote kinds (8, 9)

    int IsPlayerRacer() const;  // 0x00451C60
    int IsHumanControlled() const;  // 0x00451CA0
    // IsLocallyControlled() const;  // 0x00451F80
    SePtr<SeInstanceNode> GetShadowNode() const;  // 0x004930B0
    // IsUnderAiControl() const;  // 0x0066D1B0
    int IsUsingTiltControls() const;  // 0x006B2190
    int IsUsingTouchControls() const;  // 0x006B21B0
    static int GetWaterProperties(const SlSimdMath::SlVector4&, const SlSimdMath::SlSimdFloat&, WaterSurfaceProperties&);  // 0x006B2390
    static void GetWaterProperties2(const SlSimdMath::SlVector4*, const SlSimdMath::SlSimdFloat*, WaterSurfaceProperties**, unsigned int);  // 0x006B2480
    int GetHandlingStat() const;  // 0x006B2580 [callgraph2]
    void ApplyFMStatPerks();  // 0x006B2C30
    void SetDefaultAnimations();  // 0x006B2D70 [file-fp]
    void PreUpdate(float);  // 0x006B2DB0
    void resetSkidMarks();  // 0x006B2DD0
    void PostUpdate(float);  // 0x006B2DE0
    void RequestTransformPrompt(unsigned int);  // 0x006B2E00
    void ResetHandOfGod();  // 0x006B2E20
    int TestBoatGrounded(float);  // 0x006B2E40
    SlSimdMath::SlVector4 * GetTrackUp() const;  // 0x006B2E70
    SlBody * GetPhysicsBody();  // 0x006B2EB0 [callgraph3]
    void StartRacerSlowDown(SlowdownSeverity, unsigned int, SlowdownOriginator);  // 0x006B2ED0
    void Render();  // 0x006B2F00
    void SetTrack(Track*);  // 0x006B2F10
    void SetLinVelocity(const SlSimdMath::SlVector4&);  // 0x006B2F20 [callgraph2]
    int GetSurfaceType();  // 0x006B2F40
    unsigned int GetSurfaceFlags();  // 0x006B2FB0
    int IsDrifting() const;  // 0x006B3010 [callgraph2]
    void TriggerBoostFailEffect();  // 0x006B3080
    void TriggerWaterSplashEffect(float, const SlSimdMath::SlVector4&);  // 0x006B30B0 [file-fp]
    int GetCurrentDriftLevel() const;  // 0x006B30E0 [file-fp]
    void ForceEndDrift();  // 0x006B3100
    void ResetDriftCounterSteer();  // 0x006B3150
    int GetFailedDriftBoost();  // 0x006B31A0
    float GetTotalDriftTime() const;  // 0x006B3200
    float GetDriftDirection() const;  // 0x006B3280
    float GetLastDriftCountersteerRatio() const;  // 0x006B3350
    void UpdateInventory();  // 0x006B33C0
    void SetAIControl(::eDriveMode, bool);  // 0x006B3440
    void SwitchToAIControl();  // 0x006B35B0 [callgraph2]
    void SwitchToRemoteControl();  // 0x006B35C0
    void SwitchToHumanControl();  // 0x006B35D0 [file-fp]
    void SwitchToDefaultControl();  // 0x006B3600
    void SwitchToRollingStart();  // 0x006B3670 [fp-callees]
    bool CanBeAffectedBy(::status_type);  // 0x006B36D0
    void GetInputFlightStick(float&, float&);  // 0x006B3710
    void HandleInputGear(int);  // 0x006B3750
    void HandleInputStunt(int);  // 0x006B3790
    VehicleModel * GetVehicleModel(::eVehicleTypes);  // 0x006B3800 [callgraph3]
    RacerNetworkService * GetNetworkService();  // 0x006B3820
    void SendNetMessage_RacerEvent(int, int);  // 0x006B3830
    void OnNetMessage_RacerEvent(int, int);  // 0x006B38A0 [callers2]
    void SendNetMessage_Score(Racer*, int);  // 0x006B3B00 [callgraph2]
    void OnNetMessage_NextWeapon();  // 0x006B3B70 [scored]
    void SendNetMessage_EnableAllStar();  // 0x006B3B90
    void SendNetMessage_StopAllStar(unsigned int);  // 0x006B3BF0
    void SendNetMessage_CameoHitRacer();  // 0x006B3C60
    void SendNetMessage_Respot(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, bool, unsigned int, int, unsigned int);  // 0x006B3CC0
    void SetKeepMinimalImmunity();  // 0x006B3D60
    void SendPerformStuntMessage(int);  // 0x006B3DC0
    void SendStartBoostLevel(int);  // 0x006B3E30
    void OnNetMessage_StartBoostLevel(int);  // 0x006B3EA0
    unsigned int IsBoosting() const;  // 0x006B3EF0
    int GetLastKnownSlowdown() const;  // 0x006B3F20
    float GetTimeSinceLastKnownSlowdown() const;  // 0x006B3F40
    float GetCarClassSpeedMul() const;  // 0x006B3F70 [callgraph2]
    int HasCurrentBoostType(BoostType) const;  // 0x006B3FE0
    int GetCurrentBoostLevel() const;  // 0x006B4020
    float GetBoostTimeRemaining() const;  // 0x006B4040
    float GetBoostTimeElapsedSinceLastBoostStart() const;  // 0x006B4070
    RacerTransformService * GetRacerTransformService();  // 0x006B40A0
    int GetVehicleModelType();  // 0x006B40C0
    int GetPreviousVehicle();  // 0x006B40E0
    int GetNextVehicle();  // 0x006B4100
    int IsArmed() const;  // 0x006B4120 [file-fp]
    float GetTimeInAir() const;  // 0x006B4150
    // AddAnimationCallback(void (*)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));  // 0x006B41B0
    // RemoveAnimationCallback(void (void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int)*);  // 0x006B4210
    void RequestRacerReaction(GenHashTable_AnimationHashes, float, unsigned int);  // 0x006B4270 [callgraph3]
    unsigned int GetIsReversing() const;  // 0x006B42B0
    int GetIsBraking() const;  // 0x006B4320 [file-fp]
    void ClearNetRacingLine();  // 0x006B4400
    void ClearFixedRacingLine();  // 0x006B4410
    void StartStunt(unsigned int, float, float);  // 0x006B4430
    int GetCurrentNumberOfStunts() const;  // 0x006B44D0 [callgraph2]
    unsigned int * GetStuntsCompletedArray() const;  // 0x006B4510
    void ResetNumberOfStunts();  // 0x006B4550 [callgraph2]
    int GetIsPerformingStunt() const;  // 0x006B45A0 [callgraph2]
    int GetNumStuntsThisJump() const;  // 0x006B45E0 [scored]
    int GetCanTriggerStunt() const;  // 0x006B4620
    int GetAttemptedStunts() const;  // 0x006B4690 [callgraph2]
    void GetStuntMatrix(SlSimdMath::SlMatrix4&);  // 0x006B46D0
    void SendNetMessage_StartAllStar();  // 0x006B4CF0
    void StopAllStarPower(unsigned int);  // 0x006B4D50
    void OnStopGame();  // 0x006B4D70
    int GetEnabled();  // 0x006B4DA0
    void SetEnabled(unsigned int);  // 0x006B4DB0 [callgraph3]
    unsigned int GetEnableWeapons();  // 0x006B4DD0
    void SetEnableDrift(unsigned int);  // 0x006B4DE0
    void SetReverseSteering(unsigned int);  // 0x006B4E00
    void SetEnableWeapons(unsigned int);  // 0x006B4E20 [callgraph2]
    unsigned char GetForcePilotAidOn();  // 0x006B4E40
    unsigned char IsSpeedStatModified() const;  // 0x006B4E80
    unsigned char IsAllstarStatModified() const;  // 0x006B4EC0
    unsigned char IsAccelStatModified() const;  // 0x006B4F00
    unsigned char IsBoostStatModified() const;  // 0x006B4F40
    int IsInRollingStart() const;  // 0x006B4F80
    int IsInPreRaceState() const;  // 0x006B4FB0
    void SetOverrideWeaponLaunchDirection(unsigned int, const SlSimdMath::SlVector4&);  // 0x006B5020
    int GetOverrideWeaponLaunchDirection(SlSimdMath::SlVector4&);  // 0x006B5040
    void SetRacerCoolDown(float);  // 0x006B5060
    int IsRacerCoolDownActive();  // 0x006B5070
    void SetRespotPosition(const SlSimdMath::SlMatrix4&, unsigned int);  // 0x006B5090
    float WrapAngle(float);  // 0x006B5200
    void SetFlippyRotation(const SlSimdMath::SlVector4&);  // 0x006B5260
    float GetStuntDistanceRoll() const;  // 0x006B52A0
    float GetStuntTimeRemaining() const;  // 0x006B52E0
    void BlendVisualMatrix(const SlSimdMath::SlMatrix4&, float);  // 0x006B5320
    float GetApproxTimeToCoverDistance(float, float);  // 0x006B55C0
    void RemoveAttachedWeapons(unsigned int);  // 0x006B5640 [callgraph2]
    int IsInTeleportState(unsigned int) const;  // 0x006B5670
    int GetBigIconHash();  // 0x006B56B0
    const RacerHoverSetup::ControlSchemeSetup * GetHandlingParams() const;  // 0x006B58F0
    static int GetWaterProperties3(const SlSimdMath::SlVector4&, WaterSurfaceProperties&);  // 0x006B5920
    int SetIsAlternateVersion(unsigned int, unsigned int);  // 0x006B5960
    void SetMyDriver(Driver*);  // 0x006B5DD0
    void UpdateVehiclePositions(const SlSimdMath::SlMatrix4&);  // 0x006B5E10
    void ResetAtTransform(const SlSimdMath::SlVector4&, const SlSimdMath::SlMatrix4&, unsigned int, unsigned int, unsigned int, unsigned int);  // 0x006B6D50
    void OnPreIntegrate(float);  // 0x006B7050
    void InitialiseTransform(int);  // 0x006B70B0
    void DoRespot(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, bool, unsigned int, int, unsigned int);  // 0x006B7230
    int GetTransformState();  // 0x006B72A0
    int GetTransformVehicleType();  // 0x006B72D0
    void HandleTransformEvents();  // 0x006B7300
    void ForceVehicleTransform(::eDriveMode, unsigned int);  // 0x006B7370
    void AnimViewerSwitchVehicle(::eVehicleTypes);  // 0x006B73A0
    const SlSimdMath::SlVector4 & GetPhysPosition() const;  // 0x006B73E0 [callgraph3]
    const SlSimdMath::SlVector4 * GetPhysHeading() const;  // 0x006B7410 [file-fp]
    SeInstanceTransformNode * GetEntity(::eVehicleTypes);  // 0x006B7440 [callgraph3]
    SeInstanceTransformNode * GetVehicleBodyLocator(::eVehicleTypes);  // 0x006B74A0
    SeInstanceTransformNode * GetAttachNode(::eVehicleTypes);  // 0x006B7500
    Animator * GetVehicleAnimator();  // 0x006B7560
    SlSimdMath::SlVector4 GetLinVelocity();  // 0x006B75A0 [callgraph3]
    void RequestBoost(BoostType, unsigned int, float, unsigned int, float);  // 0x006B7640
    int IsHoldingDrift() const;  // 0x006B7680
    float GetVehicleSpeedMps() const;  // 0x006B76F0
    void HandleInputAccel(float);  // 0x006B7750 [callgraph3]
    void HandleInputBrake(float);  // 0x006B7940 [callgraph2]
    void HandleInputPitch(float);  // 0x006B7AA0 [callgraph3]
    void HandleInputSteer(float, unsigned int);  // 0x006B7B90 [callgraph3]
    void HandleInputReverse(float);  // 0x006B7CA0 [callgraph3]
    void HandleInputDrift(float);  // 0x006B7D80 [callgraph3]
    void HandleInputHandBrake(float);  // 0x006B7EF0
    void HandleInputClutch(float);  // 0x006B7FA0
    void OnNetMessage_Score(int, int);  // 0x006B8050
    void OnNetMessage_WeaponEffect(NetMessage_WeaponEffect*);  // 0x006B80C0
    void OnNetMessage_EnableAllStar();  // 0x006B8110 [scored]
    void OnNetMessage_StartAllStar();  // 0x006B8130
    void OnNetMessage_CameoHitRacer();  // 0x006B8170
    void RequestRespot(int, unsigned int, unsigned int);  // 0x006B81D0
    void SendNetMessage_ChangeNavLine(Siff::NavData::NavRacingLine*, int);  // 0x006B8250
    void OnNetMessage_ChangeNavLine(NetMessage_ChangeNavLine*);  // 0x006B82E0
    void OnNetMessage_PerformStunt(unsigned int);  // 0x006B8350
    float GetSlowdownStatMul() const;  // 0x006B83C0
    void EstimateTimeToLanding(float);  // 0x006B8510
    void PostRumbleEvent(::kRumbleType, int);  // 0x006B8590
    void HandleScoringMessage(int, const SMS::MsgParam*, unsigned int);  // 0x006B85D0 [callgraph3]
    static void ForwardScoringMessage(int, const SMS::MsgParam*, unsigned int);  // 0x006B85F0
    void HandleShunt(::uAnimFlags::eShuntDirection, ::uAnimFlags::eShuntSeverity);  // 0x006B8660
    void InvalidateCurrentStunt(unsigned int);  // 0x006B8720
    int GetAllStarDriveMode() const;  // 0x006B8790
    void SetAllStarDriveMode(::eDriveMode);  // 0x006B87B0
    unsigned int IsInAllStarIntro() const;  // 0x006B87D0
    int GetNumBoostLevels() const;  // 0x006B8800
    int TurnToTargetPoint(const SlSimdMath::SlVector4&, float&, unsigned int, unsigned int);  // 0x006B8890
    int GetDriveMode(unsigned int) const;  // 0x006B8D30 [callgraph3]
    void UpdateAccelerationHistory(float);  // 0x006B8D70
    float CalcTransformationPerc();  // 0x006B8E20
    // GetSlipStreamColour() const;  // 0x006B8F20
    void ClearRecordedInputs();  // 0x006B8F40
    void UpdateCarSetupNoRollingRoad(unsigned int);  // 0x006B91F0 [scored]
    void UpdateBoatSetup();  // 0x006B9510
    void UpdatePlaneSetup();  // 0x006B9BC0
    void UpdateCameras();  // 0x006BA390
    void SynchronisedUpdate();  // 0x006BA8B0
    void CalculateTeleportParameters(TriggerPhantomInstanceNode*, SeInstanceTransformNode*, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&, SlSimdMath::SlVector4&);  // 0x006BA900
    int FindRandomStartLocationNearNoRacers(SlSimdMath::SlMatrix4&);  // 0x006BB160
    void PickRandomSafeRacingLineForDriveMode(::eDriveMode, unsigned int, unsigned int, SlSimdMath::SlVector4*, unsigned int, unsigned int);  // 0x006BB3E0
    void PickRandomSafeRacingLineForDriveMode(unsigned int, unsigned int, SlSimdMath::SlVector4*, unsigned int);  // 0x006BB860 [callgraph2]
    void SetDefaultGameCamera(float);  // 0x006BB8C0
    int GetIsChargingDrift() const;  // 0x006BB940 [scored]
    void Audio_TriggerAudienceChant();  // 0x006BBA00
    void HandleInputFlightStick(float, float);  // 0x006BBA60
    void OnNetMessage_Respot(NetMessage_RespotRacer*);  // 0x006BBC50
    void UpdateAirborneStatus(float);  // 0x006BC1A0
    // GetGamepad() const;  // 0x006BC280
    SePtr<SeInstanceNode > GetNode() const;  // 0x006BC2E0
    // ~Racer();  // 0x006BC3F0
    void UpdateCarSetup();  // 0x006BC650
    void AddToWorld(SeInstanceNode*);  // 0x006BCB10
    void SetAlphaMul(float);  // 0x006BCC70
    int OnTestInsideTransformTrigger(TriggerPhantomInstanceNode*, unsigned int);  // 0x006BCDF0 [const]
    void PlayAudioFromTrigger(unsigned int, SePtr<SeNodeBase >*, unsigned int*);  // 0x006BD130
    void HandleRespotEvent(int, unsigned int, unsigned int);  // 0x006BD220
    void CheckIfOnDisabledRacingLine(unsigned int);  // 0x006BD550
    void InitialiseRacerServices(bool);  // 0x006BD6A0
    void UpdateRacerServices(float);  // 0x006BDDA0
    void UpdateVehicleSetups();  // 0x006BE190 [callers2]
    ControlScheme * GetControlScheme() const;  // 0x006BE970 [callgraph2]
    void UpdatePlaneCrosshair(float);  // 0x006BEA00
    void UpdateMotionSteering(float);  // 0x006BEE20
    Racer(CarCreation&, unsigned int, RacerInfo*);  // 0x006BEFB0
    void OnUpdateNodeTransform(float);  // 0x006BFA40 [scored]
    void Update(float);  // 0x006BFC30 [callers2]
    void SetDriveMode(::eDriveMode);  // 0x006C1DB0
    void OnPostIntegrate(float);  // 0x006C1E80
    // IsAnyStatModified();  // 0x008B4E30

    int m_unknown14; // +0x14
    unsigned int m_replayGhost : 1; unsigned int m_isAlternateVersion : 1; unsigned int m_useCarSkeleton : 1; unsigned int m_aiRollingRoad : 1; unsigned int m_stuntPressed : 1; unsigned int m_unknownBit5 : 1; unsigned int m_unknownBit6 : 1; unsigned int m_hitByWeapon : 1; unsigned int m_pursuitHit : 1; unsigned int m_lowLod : 1; unsigned int m_bumped : 1; unsigned int m_enabled : 1; unsigned int m_enableDrift : 1; unsigned int m_reverseSteering : 1; unsigned int m_enableWeapons : 1; unsigned int m_keepLives : 1; unsigned int m_onJumboMap : 1; unsigned int m_weaponDebounce : 1; // +0x18  Guessed: the name.
    int m_index; // +0x1C
    RacerInfo * m_pRacerInfo; // +0x20
    ::User * m_pUser; // +0x24
    Driver * m_pDriver; // +0x28
    unsigned int m_pendingEvents; // +0x2C  Guessed name: the eRacerEvent bits the racer has still to handle
    float m_modelScale; // +0x30
    unsigned int m_view; // +0x34
    unsigned int m_renderMask; // +0x38
    VehicleModel m_models[4]; // +0x40
    int m_unknownC140; // +0xC140
    int m_unknownC144; // +0xC144
    ::eDriveMode m_driveMode; // +0xC148
    int m_unknownC14C; // +0xC14C
    int m_handlingStatApplied; // +0xC150
    int m_handlingStatOverride; // +0xC154
    int m_lap; // +0xC158
    float m_boostLevelsAbove; // +0xC15C
    float m_speedMul; // +0xC160
    float m_gameTypeSpeedMul; // +0xC164
    float m_topSpeedMph; // +0xC168
    float m_topSpeed; // +0xC16C
    float m_boostSpeed; // +0xC170
    float m_classTopSpeed; // +0xC174
    float m_speedMul2; // +0xC178
    float m_gripMul; // +0xC17C
    float m_boostTuning[6]; // +0xC180
    float m_stickSensitivityX; // +0xC198
    float m_stickSensitivityY; // +0xC19C
    float m_brakeScale; // +0xC1A0
    int m_lastAttacker; // +0xC1A4
    int m_pendingAllStarAnim; // +0xC1A8
    float m_stuntRollTrim; // +0xC1AC
    float m_stuntPitchTrim; // +0xC1B0
    GameCamera * m_pGameCamera; // +0xC1B4
    RacerStats * m_pRacerStats; // +0xC1B8
    RacerAnimParams * m_pAnimationParams; // +0xC1BC
    int m_unknownC1C0; // +0xC1C0
    int m_lastShieldAttacker; // +0xC1C4
    RacerPlaneUserCollision * m_pPlaneUserCollision; // +0xC1C8
    RacerPlaneUpListener * m_pPlaneUpListener; // +0xC1CC
    RacerHoverPlaneUpListener * m_pHoverPlaneUpListener; // +0xC1D0
    RacerAudio * m_pAudio; // +0xC1D4
    SlStringT<char> m_characterName; // +0xC1D8
    SlStringT<char> m_name2; // +0xC1F8
    NearMissPlane * m_pNearMissPlane; // +0xC218
    NovicePilotsAid * m_pGhostLine; // +0xC21C
    Track * m_pTrack; // +0xC220
    SlSimdMath::SlVector4 m_respotPosition; // +0xC230
    SlSimdMath::SlVector4 m_respotAxisA; // +0xC240
    SlSimdMath::SlVector4 m_respotAxisB; // +0xC250
    float m_respotBlend; // +0xC260
    int m_respotGiven; // +0xC264
    char m_unknownC268[0x8];
    int m_unknownC270; // +0xC270
    SlCollisionRay m_collisionRay; // +0xC280
    StatusController m_statusController; // +0xC4D0
    JumpAssist * m_pJumpAssist; // +0xC5D4
    NavRacingLineTracker m_lineTracker; // +0xC5E0
    int m_targetSet; // +0xC7B0
    int m_targetChanged; // +0xC7B4
    unsigned int m_targetRacer; // +0xC7B8
    SlSimdMath::SlVector4 m_targetPoint; // +0xC7C0
    int m_targetKind; // +0xC7D0
    char m_unknownC7D4[0xC];
    StateMachine m_stateMachine; // +0xC7E0
    StateMachine m_respotStateMachine; // +0xC82C
    int m_control; // +0xC878
    Siff::NavData::NavRacingLine * m_pNetRacingLine; // +0xC87C
    ServiceList m_services; // +0xC880
    float m_unknownD70C; // +0xD70C
    float m_unknownD710; // +0xD710
    int m_unknownD714; // +0xD714
    RacerNetworkService * m_pNetworkService; // +0xD718
    int m_hitState; // +0xD71C
    float m_airTime; // +0xD720
    float m_risingTime; // +0xD724
    float m_stuntTime; // +0xD728
    float m_targetDistance; // +0xD72C
    float m_ringTimer; // +0xD730
    char m_unknownD734[0x4];
    float m_hitTimer0; // +0xD738
    float m_hitTimer1; // +0xD73C
    float m_coolDown; // +0xD740
    float m_burnTime; // +0xD744
    int m_burnAttacker; // +0xD748
    unsigned char m_unknownD74C; // +0xD74C
    const SlCameraComponentImpactDef * m_pShakeParams; // +0xD750
    char m_unknownD754[0xC];
    DelayedTeleportSettings m_teleportSettings; // +0xD760
    SlSimdMath::SlVector4 m_stuntAngles; // +0xD7B0
    SlSimdMath::SlVector4 m_stuntOffset; // +0xD7C0
    int m_controlFlip; // +0xD7D0
    float m_alphaMul; // +0xD7D4
    float m_blinkTimer; // +0xD7D8
    int m_startBoostLevel; // +0xD7DC
    SePtr<SeInstanceNode > m_pNode; // +0xD7E0
    SePtr<SeInstanceNode > m_pShadowNode; // +0xD7E8
    SlSimdMath::SlVector4 m_visualBlendStart; // +0xD7F0
    float m_hitFadeLeft; // +0xD800
    float m_hitFade; // +0xD804
    float m_hitFadeTime; // +0xD808
    float m_idleTimer; // +0xD80C
    float m_accelLockout; // +0xD810
    unsigned int m_accelHistoryLast; // +0xD814
    unsigned int m_accelHistoryNext; // +0xD818
    float m_speed; // +0xD81C
    float m_accelHistorySum; // +0xD820
    float m_acceleration; // +0xD824
    float m_accelHistory[30]; // +0xD828
    int m_triggeredLightSet; // +0xD8A0
    unsigned int m_experience; // +0xD8A4
    int m_gridSlot; // +0xD8A8
    int m_icon; // +0xD8AC
    RacerSteerHistory m_steerHistory; // +0xD8B0
    float m_steerAverage; // +0xEB78
    float m_steerWindow; // +0xEB7C
    SlSimdMath::SlVector4 m_launchDirection; // +0xEB80
    int m_launchDirectionOverride; // +0xEB90
    int m_launchSetting; // +0xEB94
    int m_replay; // +0xEB98
};

class SeGraphNode;

class RacerHelpers
{
public:
    static void REC_DisableOnWindows(const SePtr<SeGraphNode >&, const Racer*, unsigned int);  // 0x006B8E90 [file-fp]
};

class SlAeroplane;

class RacerHoverPlaneUpListener : public SlAeroplaneUpAxisListener
{
public:
    virtual void Reset(SlAeroplane&) override; // 0x006B2170
    virtual const SlSimdMath::SlVector4 * Update(float, SlAeroplane&) override; // 0x006B2180

    RacerHoverPlaneUpListener();  // in line at every PC site, no copy

    SlSimdMath::SlVector4 m_up; // +0x10
};
