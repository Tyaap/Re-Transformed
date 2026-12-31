#pragma once
#include "SeCore/Common/SeTickRate.h"
#include "SlCore/Common/SlColour.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/SlowdownOriginator.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "ServiceList.h"
#include "SlCore/Common/SlStringT.h"
#include "VehicleModel.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "StatusEffect.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "StateMachine.h"
// the speed changes of the last half second and their average (cleared as one)
struct RacerAccelHistory
{
	unsigned int m_last; // +0x0
	unsigned int m_next; // +0x4
	float m_speed; // +0x8 of the last update
	float m_sum; // +0xC
	float m_average; // +0x10
	// (the original's 30 samples, one a 60 Hz tick: one a tick here, for the same half second)
	enum { kMaxSamples = 30 * (SeTickRate::kMaxRate / SeTickRate::kBaseRate) };
	float m_samples[kMaxSamples]; // +0x14
};

class RacerSteerHistory
{
public:
	void Clear();
	void Add(float value, float time);  // 0x006B56E0
	void GetAverage(float window, float* average);  // 0x006B5740

	// (the original's 600 samples, one a 60 Hz tick: one a tick here, for the same 10 s)
	enum { kSize = 600 * (SeTickRate::kMaxRate / SeTickRate::kBaseRate) };
	float m_values[kSize]; // +0x0
	float m_times[kSize]; // +0x960
	unsigned int m_next; // +0x12C0
	unsigned int m_count; // +0x12C4
};

#include "SeCore/Common/SePtr.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "Libraries/Race/Source/RacingGame/eDriveMode.h"
#include "BoostType.h"
#include "EControlTypes.h"
#include "status_type.h"
#include "kRumbleType.h"
#include "GenHashTable_AnimationHashes.h"
#include "GameDatabase.h"
#include "MessageReceiver.h"
#include "Libraries/Race/Source/RacingGame/uAnimFlags.h"
#include "SlPhysics/Common/Car/CarControlsUpdateParams.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Shared/ePlatformControlType.h"
#include "SlPhysics/Common/Boat/SlBoatSetupSaveLoad.h"
namespace SlSimdMath { class SlVector4; }

#include "SlPhysics/Common/Boat/BoatControlsSetup.h"
#include "Libraries/Race/Source/RacingGame/RacerPlaneUpListener.h"
#include "eRacerEvent.h"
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
// name, from the behaviour.
enum ArenaTargetKind
{
	ArenaTarget_None = 0,
	ArenaTarget_Point = 1,
	ArenaTarget_Racer = 2,
};

// Why a racer is respotted (RequestRespot, BehaviourRespot::m_reason, the MSG_RESPOT payload); Guessed: every
// name, from the callers.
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
	// Guessed: the names, after the impact shake GameCameraChase picks for each (none, the weapon / event impact, the
	// trigger phantom's shake). A new camera hit, in m_hitState.
	enum { kHitState_None = 0, kHitState_Weapon = 2, kHitState_Event = 3, kHitState_Shake = 4 };
	// Racer::DelayedTeleportSettings (Racer's teleport state): a teleport through a trigger phantom that waits
	// for a fade out, moves the racer, then fades back in before it ends.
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

    	SlSimdMath::SlVector4 m_position; // +0x00 where the racer is put
    	SlSimdMath::SlVector4 m_forward; // +0x10
    	SlSimdMath::SlVector4 m_up; // +0x20
    	TriggerPhantomInstanceNode* m_pEntry; // +0x30
    	SeInstanceTransformNode* m_pExit; // +0x34
    	float m_timer; // +0x38 the time left in this state
    	int m_state; // +0x3C
    	Racer* m_pRacer; // +0x40
    	float m_fade; // +0x44
	};

	virtual ~Racer(); // 0x006BFA00
	virtual void OnMsg(Message*) override; // 0x006C0030

	void AddAnimationCallback(void (*callback)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));  // 0x006B41B0
	void RemoveAnimationCallback(void (*callback)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int));  // 0x006B4210
	int IsHandlingStatModified();  // 0x008B4E30
	SlColour<0, 1, 2, 3> GetCharacterColour() const;  // 0x006B8F20
	int IsDRCPlayer() const;
	void OnNetMessage_StopAllStar(unsigned int cancelled);
	SlGamepad* GetGamepad() const;  // 0x006BC280
	int ForcesNoviceMarkers() const;  // 0x0045FC10
	void UpdatePlaneWrongWay();  // empty
	void UpdateCamerChaseSpeedParams(SlCameraChaseParams* params, float scale);
	int IsRemotePlayer() const  // 0x00451C80
	{
		return m_control == EControlType_Remote || m_control == EControlType_RemoteAI;
	}
	int IsUnderAiControl() const  // 0x0066D1B0
	{
		const int control = m_control;
		return control == EControlType_AI || control == EControlType_RemoteAI;
	}
	int IsAIState() const;  // guessed name; defined in Racer.cpp
	int IsLocallyControlled() const  // 0x00451F80, not one of the remote kinds (8, 9)
	{
		return m_control != EControlType_Remote && m_control != EControlType_RemoteAI;
	}

	int IsPlayerRacer() const;  // 0x00451C60
	int IsHumanControlled() const;  // 0x00451CA0
	SePtr<SeInstanceNode> GetShadowNode() const;  // 0x004930B0
	int IsUsingTiltControls() const;  // 0x006B2190
	int IsUsingTouchControls() const;  // 0x006B21B0
	static int GetWaterProperties(const SlSimdMath::SlVector4& point, const SlSimdMath::SlSimdFloat& height, WaterSurfaceProperties& properties);  // 0x006B2390
	static void GetWaterProperties2(const SlSimdMath::SlVector4* points, const SlSimdMath::SlSimdFloat* heights, WaterSurfaceProperties** properties,
		unsigned int count);  // 0x006B2480
	int GetVehicleClass() const;  // 0x006B2580
	void ApplyFMStatPerks();  // 0x006B2C30
	void SetDefaultAnimations();  // 0x006B2D70
	void PreUpdate(float deltaTime);  // 0x006B2DB0
	void resetSkidMarks();  // 0x006B2DD0
	void PostUpdate(float deltaTime);  // 0x006B2DE0
	void InitialiseTransformPrompt(unsigned int prompt);  // 0x006B2E00
	void ResetHandOfGod();  // 0x006B2E20
	int TestBoatGrounded(float distance);  // 0x006B2E40
	SlSimdMath::SlVector4* GetTrackUp() const;  // 0x006B2E70
	SlBody* GetPhysicsBody();  // 0x006B2EB0
	void StartRacerSlowDown(SlowdownSeverity severity, unsigned int, SlowdownOriginator originator);  // 0x006B2ED0
	void Render();  // 0x006B2F00
	void SetTrack(Track* track);  // 0x006B2F10
	void SetLinVelocity(const SlSimdMath::SlVector4& velocity);  // 0x006B2F20
	int GetSurfaceType();  // 0x006B2F40
	unsigned int GetSurfaceFlags();  // 0x006B2FB0
	int IsDrifting() const;  // 0x006B3010
	void TriggerBoostFailEffect();  // 0x006B3080
	void TriggerWaterSplashEffect(float strength, const SlSimdMath::SlVector4& position);  // 0x006B30B0
	int GetCurrentDriftLevel() const;  // 0x006B30E0
	void ForceEndDrift();  // 0x006B3100
	void ResetDriftCounterSteer();  // 0x006B3150
	int GetFailedDriftBoost();  // 0x006B31A0
	float GetTotalDriftTime() const;  // 0x006B3200
	float GetDriftDirection() const;  // 0x006B3280
	float GetLastDriftCountersteerRatio() const;  // 0x006B3350
	void UpdateInventory();  // 0x006B33C0
	void SetAIControl(eDriveMode mode, bool force);  // 0x006B3440
	void SwitchToAIControl();  // 0x006B35B0
	void SwitchToRemoteControl();  // 0x006B35C0
	void SwitchToHumanControl();  // 0x006B35D0
	void SwitchToDefaultControl();  // 0x006B3600
	void SwitchToRollingStart();  // 0x006B3670
	bool CanBeAffectedBy(status_type status);  // 0x006B36D0
	void GetInputFlightStick(float& x, float& y);  // 0x006B3710
	void HandleInputGear(int gear);  // 0x006B3750
	void HandleInputStunt(int direction);  // 0x006B3790
	VehicleModel* GetVehicleModel(eVehicleTypes type);  // 0x006B3800
	RacerNetworkService* GetNetworkService();  // 0x006B3820
	void SendNetMessage_RacerEvent(int event, int value);  // 0x006B3830
	void OnNetMessage_RacerEvent(int event, int param);  // 0x006B38A0
	void SendNetMessage_Score(Racer* scorer, int score);  // 0x006B3B00
	void OnNetMessage_NextWeapon();  // 0x006B3B70
	void SendNetMessage_EnableAllStar();  // 0x006B3B90
	void SendNetMessage_StopAllStar(unsigned int cancelled);  // 0x006B3BF0
	void SendNetMessage_CameoHitRacer();  // 0x006B3C60
	void SendNetMessage_Respot(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& forward, const SlSimdMath::SlVector4& up, float speed,
		bool snap, unsigned int type, int line, unsigned int reason);  // 0x006B3CC0
	void SetKeepMinimalImmunity();  // 0x006B3D60
	void SendNetMessage_PerformStunt(int direction);  // 0x006B3DC0
	void SendStartBoostLevel(int level);  // 0x006B3E30
	void OnNetMessage_StartBoostLevel(int level);  // 0x006B3EA0
	unsigned int IsBoosting() const;  // 0x006B3EF0
	int GetLastKnownSlowdown() const;  // 0x006B3F20
	float GetTimeSinceLastKnownSlowdown() const;  // 0x006B3F40
	float GetCarClassSpeedMul() const;  // 0x006B3F70
	int HasCurrentBoostType(BoostType type) const;  // 0x006B3FE0
	int GetCurrentBoostLevel() const;  // 0x006B4020
	float GetBoostTimeRemaining() const;  // 0x006B4040
	float GetBoostTimeElapsedSinceLastBoostStart() const;  // 0x006B4070
	RacerTransformService* GetRacerTransformService();  // 0x006B40A0
	int GetVehicleModelType();  // 0x006B40C0
	int GetPreviousVehicle();  // 0x006B40E0
	int GetNextVehicle();  // 0x006B4100
	int IsArmed() const;  // 0x006B4120
	float GetTimeInAir() const;  // 0x006B4150
	void RequestRacerReaction(GenHashTable_AnimationHashes reaction, float delay, unsigned int flags);  // 0x006B4270
	unsigned int GetIsReversing() const;  // 0x006B42B0
	int GetIsBraking() const;  // 0x006B4320
	void ClearNetRacingLine();  // 0x006B4400
	void ClearFixedRacingLine();  // 0x006B4410
	void TriggerStunt(unsigned int direction, float time, float strength);  // 0x006B4430
	int GetCurrentNumberOfStunts() const;  // 0x006B44D0
	unsigned int* GetStuntsCompletedArray() const;  // 0x006B4510
	void ResetNumberOfStunts();  // 0x006B4550
	int GetIsPerformingStunt() const;  // 0x006B45A0
	int GetNumStuntsThisJump() const;  // 0x006B45E0
	int GetCanTriggerStunt() const;  // 0x006B4620
	int GetAttemptedStunts() const;  // 0x006B4690
	void GetStuntMatrix(SlSimdMath::SlMatrix4& matrix);  // 0x006B46D0
	void SendNetMessage_StartAllStar();  // 0x006B4CF0
	void StopAllStarPower(unsigned int cancelled);  // 0x006B4D50
	void OnStopGame();  // 0x006B4D70
	int GetEnabled();  // 0x006B4DA0
	void SetEnabled(unsigned int enabled);  // 0x006B4DB0
	unsigned int GetEnableWeapons();  // 0x006B4DD0
	void SetEnableDrift(unsigned int enabled);  // 0x006B4DE0
	void SetReverseSteering(unsigned int enabled);  // 0x006B4E00
	void SetEnableWeapons(unsigned int enabled);  // 0x006B4E20
	unsigned char GetForcePilotAidOn();  // 0x006B4E40
	unsigned char IsSpeedStatModified() const;  // 0x006B4E80
	unsigned char IsAllstarStatModified() const;  // 0x006B4EC0
	unsigned char IsAccelStatModified() const;  // 0x006B4F00
	unsigned char IsBoostStatModified() const;  // 0x006B4F40
	int IsInRollingStart() const;  // 0x006B4F80
	int IsInPreRaceState() const;  // 0x006B4FB0
	void SetOverrideWeaponLaunchDirection(unsigned int enabled, const SlSimdMath::SlVector4& direction);  // 0x006B5020
	int GetOverrideWeaponLaunchDirection(SlSimdMath::SlVector4& direction);  // 0x006B5040
	void SetRacerCoolDown(float time);  // 0x006B5060
	int IsRacerCoolDownActive();  // 0x006B5070
	void SetRespotPosition(const SlSimdMath::SlMatrix4& transform, unsigned int snap);  // 0x006B5090
	float WrapAngle(float angle);  // 0x006B5200
	void SetFlippyRotation(const SlSimdMath::SlVector4& rotation);  // 0x006B5260
	float GetStuntDistanceRoll() const;  // 0x006B52A0
	float GetStuntTimeRemaining() const;  // 0x006B52E0
	void BlendVisualMatrix(const SlSimdMath::SlMatrix4& matrix, float time);  // 0x006B5320
	float GetApproxTimeToCoverDistance(float distance, float speed);  // 0x006B55C0
	void RemoveAttachedWeapons(unsigned int kill);  // 0x006B5640
	int IsInTeleportState(unsigned int check) const;  // 0x006B5670
	int GetBigIconHash();  // 0x006B56B0
	const RacerHoverSetup::ControlSchemeSetup* GetHandlingParams() const;  // 0x006B58F0
	static int GetWaterProperties3(const SlSimdMath::SlVector4& point, WaterSurfaceProperties& properties);  // 0x006B5920
	int SetIsAlternateVersion(unsigned int alternate, unsigned int showEffect);  // 0x006B5960
	void SetMyDriver(Driver* driver);  // 0x006B5DD0
	void UpdateVehiclePositions(const SlSimdMath::SlMatrix4& transform);  // 0x006B5E10
	void ResetAtTransform(const SlSimdMath::SlVector4& position, const SlSimdMath::SlMatrix4& matrix, unsigned int flags, unsigned int validate,
		unsigned int keepBarrelRoll, unsigned int keepBoost);  // 0x006B6D50
	void OnPreIntegrate(float deltaTime);  // 0x006B7050
	void InitialiseTransform(int transformHash);  // 0x006B70B0
	void DoRespot(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& forward, const SlSimdMath::SlVector4& up, float speed, bool snap,
		unsigned int type, int line, unsigned int reason);  // 0x006B7230
	int GetTransformState();  // 0x006B72A0
	int GetTransformVehicleType();  // 0x006B72D0
	void HandleTransformEvents();  // 0x006B7300
	void ForceVehicleTransform(eDriveMode mode, unsigned int flags);  // 0x006B7370
	void AnimViewerSwitchVehicle(eVehicleTypes type);  // 0x006B73A0
	const SlSimdMath::SlVector4& GetPhysPosition() const;  // 0x006B73E0
	const SlSimdMath::SlVector4* GetPhysHeading() const;  // 0x006B7410
	SeInstanceTransformNode* GetEntity(eVehicleTypes type);  // 0x006B7440
	SeInstanceTransformNode* GetVehicleBodyLocator(eVehicleTypes type);  // 0x006B74A0
	SeInstanceTransformNode* GetAttachNode(eVehicleTypes type);  // 0x006B7500
	Animator* GetVehicleAnimator();  // 0x006B7560
	SlSimdMath::SlVector4 GetLinVelocity();  // 0x006B75A0
	void RequestBoost(BoostType type, unsigned int level, float duration, unsigned int flags, float scale);  // 0x006B7640
	int IsHoldingDrift() const;  // 0x006B7680
	float GetVehicleSpeedMps() const;  // 0x006B76F0
	void HandleInputAccel(float accel);  // 0x006B7750
	void HandleInputBrake(float brake);  // 0x006B7940
	void HandleInputPitch(float pitch);  // 0x006B7AA0
	void HandleInputSteer(float steer, unsigned int steerMode);  // 0x006B7B90
	void HandleInputReverse(float reverse);  // 0x006B7CA0
	void HandleInputDrift(float drift);  // 0x006B7D80
	void HandleInputHandBrake(float handBrake);  // 0x006B7EF0
	void HandleInputClutch(float clutch);  // 0x006B7FA0
	void OnNetMessage_Score(int racerIndex, int amount);  // 0x006B8050
	void OnNetMessage_WeaponEffect(NetMessage_WeaponEffect* message);  // 0x006B80C0
	void OnNetMessage_EnableAllStar();  // 0x006B8110
	void OnNetMessage_StartAllStar();  // 0x006B8130
	void OnNetMessage_CameoHitRacer();  // 0x006B8170
	void RequestRespot(int reason, unsigned int a, unsigned int b);  // 0x006B81D0
	void SendNetMessage_ChangeNavLine(Siff::NavData::NavRacingLine* line, int value);  // 0x006B8250
	void OnNetMessage_ChangeNavLine(NetMessage_ChangeNavLine* message);  // 0x006B82E0
	void OnNetMessage_PerformStunt(unsigned int direction);  // 0x006B8350
	float GetSlowdownStatMul() const;  // 0x006B83C0
	void EstimateTimeToLanding(float);  // 0x006B8510
	void PostRumbleEvent(kRumbleType type, int strength);  // 0x006B8590
	void HandleScoringMessage(int message, const SMS::MsgParam* params, unsigned int count);  // 0x006B85D0
	static void ForwardScoringMessage(int message, const SMS::MsgParam* params, unsigned int count);  // 0x006B85F0
	void HandleShunt(uAnimFlags::eShuntDirection direction, uAnimFlags::eShuntSeverity severity);  // 0x006B8660
	void InvalidateCurrentStunt(unsigned int reason);  // 0x006B8720
	int GetAllStarDriveMode() const;  // 0x006B8790
	void SetAllStarDriveMode(eDriveMode driveMode);  // 0x006B87B0
	unsigned int IsInAllStarIntro() const;  // 0x006B87D0
	int GetHandlingStat() const;  // 0x006B8800
	int TurnToTargetPoint(const SlSimdMath::SlVector4& target, float& angle, unsigned int vertical, unsigned int project);  // 0x006B8890
	int GetDriveMode(unsigned int allStarAware) const;  // 0x006B8D30
	void UpdateAccelerationHistory(float dt);  // 0x006B8D70
	float CalcTransformationPerc();  // 0x006B8E20
	void ClearRecordedInputs();  // 0x006B8F40
	void UpdateCarSetupNoRollingRoad(unsigned int apply);  // 0x006B91F0
	void UpdateBoatSetup();  // 0x006B9510
	void UpdatePlaneSetup();  // 0x006B9BC0
	void UpdateCameras();  // 0x006BA390
	void SynchronisedUpdate();  // 0x006BA8B0
	void CalculateTeleportParameters(TriggerPhantomInstanceNode* entry, SeInstanceTransformNode* exit, SlSimdMath::SlVector4& position,
		SlSimdMath::SlVector4& forward, SlSimdMath::SlVector4& up);  // 0x006BA900
	int FindRandomStartLocationNearNoRacers(SlSimdMath::SlMatrix4& start);  // 0x006BB160
	void PickRandomSafeRacingLineForDriveMode(eDriveMode driveMode, unsigned int force, unsigned int strict, SlSimdMath::SlVector4* near,
		unsigned int acceptDisabled, unsigned int localOnly);  // 0x006BB3E0
	void PickRandomSafeRacingLineForDriveMode(unsigned int a, unsigned int b, SlSimdMath::SlVector4* position, unsigned int c);  // 0x006BB860
	void SetDefaultGameCamera(float blendTime);  // 0x006BB8C0
	int GetIsChargingDrift() const;  // 0x006BB940
	void Audio_TriggerAudienceChant();  // 0x006BBA00
	void HandleInputFlightStick(float roll, float pitch);  // 0x006BBA60
	void OnNetMessage_Respot(NetMessage_RespotRacer* message);  // 0x006BBC50
	void UpdateAirborneStatus(float dt);  // 0x006BC1A0
	SePtr<SeInstanceNode> GetNode() const;  // 0x006BC2E0
	void UpdateCarSetup();  // 0x006BC650
	void AddToWorld(SeInstanceNode* world);  // 0x006BCB10
	void SetAlphaMul(float alpha);  // 0x006BCC70
	int OnTestInsideTransformTrigger(TriggerPhantomInstanceNode* gate, unsigned int eventIndex);  // 0x006BCDF0
	void PlayAudioFromTrigger(unsigned int event, SePtr<SeNodeBase>* node, unsigned int* played);  // 0x006BD130
	void HandleRespotEvent(int reason, unsigned int kind, unsigned int extra);  // 0x006BD220
	void CheckIfOnDisabledRacingLine(unsigned int force);  // 0x006BD550
	void InitialiseRacerServices(bool replay);  // 0x006BD6A0
	void UpdateRacerServices(float dt);  // 0x006BDDA0
	void UpdateVehicleSetups();  // 0x006BE190
	ControlScheme* GetControlScheme() const;  // 0x006BE970
	void UpdatePlaneCrosshair(float);  // 0x006BEA00
	void UpdateMotionSteering(float dt);  // 0x006BEE20
	Racer(CarCreation& creation, unsigned int index, RacerInfo* info);  // 0x006BEFB0
	void OnUpdateNodeTransform(float dt);  // 0x006BFA40
	void Update(float dt);  // 0x006BFC30
	void SetDriveMode(eDriveMode mode);  // 0x006C1DB0
	void OnPostIntegrate(float deltaTime);  // 0x006C1E80

	int m_unknown14; // +0x14
	unsigned int m_replayGhost : 1; // +0x18  Guessed: the name.
	unsigned int m_isAlternateVersion : 1;
	unsigned int m_useCarSkeleton : 1;
	unsigned int m_aiRollingRoad : 1;
	unsigned int m_stuntPressed : 1;
	unsigned int m_unknownBit5 : 1;
	unsigned int m_unknownBit6 : 1;
	unsigned int m_hitByWeapon : 1;
	unsigned int m_pursuitHit : 1;
	unsigned int m_lowLod : 1;
	unsigned int m_bumped : 1;
	unsigned int m_enabled : 1;
	unsigned int m_enableDrift : 1;
	unsigned int m_reverseSteering : 1;
	unsigned int m_enableWeapons : 1;
	unsigned int m_keepLives : 1;
	unsigned int m_onJumboMap : 1;
	unsigned int m_weaponDebounce : 1;
	int m_index; // +0x1C
	RacerInfo* m_pRacerInfo; // +0x20
	::User * m_pUser; // +0x24
	Driver* m_pDriver; // +0x28
	unsigned int m_pendingEvents; // +0x2C  Guessed name: the eRacerEvent bits the racer has still to handle
	float m_modelScale; // +0x30
	unsigned int m_view; // +0x34
	unsigned int m_renderMask; // +0x38
	VehicleModel m_models[4]; // +0x40
	int m_unknownC140; // +0xC140
	int m_unknownC144; // +0xC144
	eDriveMode m_driveMode; // +0xC148
	int m_respotDriveMode; // +0xC14C  Guessed: the name.
	int m_vehicleClassApplied; // +0xC150
	int m_vehicleClassOverride; // +0xC154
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
	GameCamera* m_pGameCamera; // +0xC1B4
	RacerStats* m_pRacerStats; // +0xC1B8
	RacerAnimParams* m_pAnimationParams; // +0xC1BC
	int m_unknownC1C0; // +0xC1C0
	int m_lastShieldAttacker; // +0xC1C4
	RacerPlaneUserCollision* m_pPlaneUserCollision; // +0xC1C8
	RacerPlaneUpListener* m_pPlaneUpListener; // +0xC1CC
	RacerHoverPlaneUpListener* m_pHoverPlaneUpListener; // +0xC1D0
	RacerAudio* m_pAudio; // +0xC1D4
	SlStringT<char> m_characterName; // +0xC1D8
	SlStringT<char> m_name2; // +0xC1F8
	NearMissPlane* m_pNearMissPlane; // +0xC218
	NovicePilotsAid* m_pGhostLine; // +0xC21C
	Track* m_pTrack; // +0xC220
	SlSimdMath::SlVector4 m_respotPosition; // +0xC230
	SlSimdMath::SlVector4 m_respotAxisA; // +0xC240
	SlSimdMath::SlVector4 m_respotAxisB; // +0xC250
	float m_respotBlend; // +0xC260
	int m_respotGiven; // +0xC264
	char m_unknownC268[0x8];
	int m_unknownC270; // +0xC270
	SlCollisionRay m_collisionRay; // +0xC280
	StatusController m_statusController; // +0xC4D0
	JumpAssist* m_pJumpAssist; // +0xC5D4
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
	Siff::NavData::NavRacingLine* m_pNetRacingLine; // +0xC87C
	ServiceList m_services; // +0xC880
	float m_unknownD70C; // +0xD70C
	float m_unknownD710; // +0xD710
	int m_unknownD714; // +0xD714
	RacerNetworkService* m_pNetworkService; // +0xD718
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
	const SlCameraComponentImpactDef* m_pShakeParams; // +0xD750
	char m_unknownD754[0xC];
	DelayedTeleportSettings m_teleportSettings; // +0xD760
	SlSimdMath::SlVector4 m_stuntAngles; // +0xD7B0
	SlSimdMath::SlVector4 m_stuntOffset; // +0xD7C0
	int m_controlFlip; // +0xD7D0
	float m_alphaMul; // +0xD7D4
	float m_blinkTimer; // +0xD7D8
	int m_startBoostLevel; // +0xD7DC
	SePtr<SeInstanceNode> m_pNode; // +0xD7E0
	SePtr<SeInstanceNode> m_pShadowNode; // +0xD7E8
	SlSimdMath::SlVector4 m_visualBlendStart; // +0xD7F0
	float m_hitFadeLeft; // +0xD800
	float m_hitFade; // +0xD804
	float m_hitFadeTime; // +0xD808
	float m_idleTimer; // +0xD80C
	float m_accelLockout; // +0xD810
	RacerAccelHistory m_accelHistory; // +0xD814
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
	static void REC_DisableOnWindows(const SePtr<SeGraphNode>& node, const Racer* racer, unsigned int invert);  // 0x006B8E90
};

class SlAeroplane;

class RacerHoverPlaneUpListener : public SlAeroplaneUpAxisListener
{
public:
	virtual void Reset(SlAeroplane&) override; // 0x006B2170
	virtual const SlSimdMath::SlVector4* Update(float, SlAeroplane&) override; // 0x006B2180

	RacerHoverPlaneUpListener();

	SlSimdMath::SlVector4 m_up; // +0x10
};
