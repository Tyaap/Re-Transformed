#include "SeCore/Common/SePtrBase.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlSceneManager/Common/SlSceneEntity.h"
#include "Libraries/Race/Source/HUDInstance.h"
#include "Libraries/Race/Source/RacingGame/CollisionMaterial.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "GenHashTable_GameHashes.h"
#include "AllStarSetup.h"
#include "RacerAllStarPower.h"
#include "AnimationControllerStream.h"
#include "AnimationState.h"
#include "Animator.h"
#include "BehaviourBase.h"
#include "BehaviourRespot.h"
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Shared/BoatDrift.h"
#include "SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "BoostService.h"
#include "SlPhysics/Common/Car/CarAerodynamics.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"
#include "CarManager.h"
#include "SlPhysics/Common/Car/CarDriveDifferential.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/CarGearbox.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Shared/CarWeightTransfer.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "DriftBoostService.h"
#include "Driver.h"
#include "Libraries/Race/Source/RacingGame/GameAudioManager.h"
#include "Libraries/Race/Source/RacingGame/GameCamera.h"
#include "Libraries/Race/Source/RacingGame/GameCameraChase.h"
#include "Libraries/Race/Source/RacingGame/GameEffectsManager.h"
#include "Inventory.h"
#include "Libraries/Race/Source/RacingGame/Message.h"
#include "MessageManager.h"
#include "MotionFXRumble.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "NearMissPlane.h"
#include "NetMessage_ChangeNavLine.h"
#include "NetMessage_GenericRacer.h"
#include "NetMessage_PerformStunt.h"
#include "NetMessage_RaceModeEvent0.h"
#include "NetMessage_RaceModeEvent1.h"
#include "NetMessage_RacerFinished.h"
#include "NetMessage_RespotRacer.h"
#include "NetMessage_StartBoostLevel.h"
#include "NetworkMethodBase.h"
#include "Libraries/Race/Source/RacingGame/NovicePilotsAid.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/BehaviourHuman.h"
#include "SlInput/Common/SlGamepadVirtual_Platform.h"
#include "RaceNetMessageFactory.h"
#include "RaceNetworkManager.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeBase.h"
#include "Libraries/Race/Source/RacingGame/Race_GameTypeTilt.h"
#include "Racer.h"
#include "Libraries/Race/Source/RacingGame/RacerAnimation.h"
#include "RacerAudio.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionListener.h"
#include "RacerCollisionResponsePlane.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionSphere.h"
#include "RacerEffects.h"
#include "Libraries/Race/Source/RacingGame/RacerGhost.h"
#include "Libraries/Race/Source/RacingGame/RacerHandOfGod.h"
#include "Libraries/Race/Source/RacingGame/RacerLives.h"
#include "Libraries/Race/Source/RacingGame/RacerPlaneUpListener.h"
#include "Libraries/Race/Source/RacingGame/RacerReactions.h"
#include "RacerSlowdownService.h"
#include "RacerStunt.h"
#include "Libraries/Race/Source/RacingGame/RacerTransformService.h"
#include "Libraries/Race/Source/RacingGame/ScoringMoveService.h"
#include "GameEffectScreenPortal.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeRender/Common/SeCamera.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "SeCore/Common/SeNodeBase.h"
#include "SeRender/Common/SeWindow.h"
#include "ServiceList.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneDrift.h"
#include "SlPhysics/Common/Shared/SlArcadeDriftBase.h"
#include "SlFile/Common/SlFileAsyncJob.h"
#include "SlPhysics/Common/Shared/SlBarrelRoll.h"
#include "SlPhysics/Common/Shared/SlCameraTrackSide.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlInput/Common/SlGamepadTouchTilt_Platform.h"
#include "StateBase.h"
#include "StateMachine.h"
#include "StatusEffect.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomNode.h"
#include "User.h"
#include "VehicleModel.h"
#include "WeaponManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject.h"
#include "Libraries/Race/Source/RacingGame/cFrontEndManager.h"
#include "GenHashTable_AnimationHashes.h"
#include "Libraries/Race/Source/RacingGame/HudMsgParam.h"
#include "Libraries/Race/Source/RacingGame/NavRacingLineRef.h"
#include "Libraries/Race/Source/RacingGame/RacerParamsClasses.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlQuaternionSimd.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlCore/Common/SlStringT.h"
#include "Libraries/SumoNet/SumoNet/NetMessage.h"
#include "Libraries/SumoNet/SumoNet/NetMessageManager.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlColourf.h"
#include "SlCore/Common/SlColour.h"
#include "SlPhysics/Common/Car/WheelSurface.h"
#include "GenHashTable_FruitMachineAwardHashes.h"
#include "SlPhysics/Common/Car/SlCarInAir.h"
#include "GameDatabase.h"
#include "RacerNetworkService.h"
#include "RacerParams.h"
#include "CarRaceStats.h"
#include "World.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/RacingGame/SlowdownSeverity.h"
#include "GameConfig.h"
#include "AnimSequenceManager.h"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/Water/Common/WaterManager.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "BoostSetup.h"
#include "SeRender/Common/SeEntity.h"
#include "SlPhysics/Common/SlCoreDataCurve.h"
#include "NetMessage_DestroyWeapon.h"
#include "NetMessage_RacerWeaponPodCollision.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponsePlaneHover.h"
#include "Libraries/Race/Source/RacingGame/RacerNavMarker.h"
#include "SlPhysics/Common/Shared/SlArcadeDriftBaseClass.h"
#include "GameManager.h"
#include "Libraries/Navigation/Game/Source/NavObjectInfo.h"
#include "GameInfo.h"
#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SeCore/Common/SeMessageManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "SuMTRand.h"
#include "Libraries/Race/Source/RacingGame/JumpAssist.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"
#include "ControlScheme.h"
#include "Libraries/Race/Source/RacingGame/CameraManager.h"
#include "HUDManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponLauncherManager.h"
#include "Libraries/Race/Source/RacingGame/WeaponObject_MachineGun.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "VehicleScalingService.h"
#include "AnimationManager.h"
#include "SeCore/Common/SeCreateNode.h"
#include "NetMessage_WeaponEffect.h"
#include "Libraries/Water/Common/Water13Node.h"
#include "Libraries/Race/Source/RacingGame/CameoObject.h"
#include "Libraries/TriggerPhantom/Common/Source/TriggerPhantomManager.h"
#include "TransformButton.h"
#include "WeaponEffect_Flippy.h"
#include "GameEffectAnimation.h"
#include "Libraries/Race/Source/RacingGame/WeaponLaunchProperties.h"
#include "NetCollisionManager.h"
#include "SlCore/Common/MemAllocNew.h"
#include "RaceDirector.h"
#include "SlCore/Common/FnvHashLiteral.h"
#include "SeAnimation/Common/SeAnimationStreamNode.h"
#include "SeSceneGraph/Common/SeInstanceFolderNode.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "SeCore/Common/SeNodeBase.inl"
#include "GameModeInformation.h"
#include "NetworkFEHelpers.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "SlCore/Common/SlDebug.h"
#include "NetworkLogFileEvent.h"
#include "GenHashTable_ServiceHashes.h"
#include "SlPhysics/Common/Shared/SlStuntDirection.h"
#include "Libraries/SumoNet/SumoNet/SumoNetFloatCompress.h"
#include "Libraries/Race/Source/RacingGame/WeaponType.h"
#include "Libraries/Race/Source/RacingGame/AnimationProcNode.h"
#include "Libraries/Race/Source/RacingGame/RacerMarkerService.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "VehicleAudioTweaks.h"
#include <math.h>
#include <string.h>
#include <malloc.h>
#include <new>
#include <float.h>

// GetTickCount without <windows.h>: its SendMessage macro would rename NetMessageManager::SendMessage
extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount(void);

// not in the original: set while the stunt test writes its car's stunt (Racer_StuntTestRead; Racer::HandleInputStunt)
static int s_Racer_stuntTestWriting = 0;

namespace
{
	const float kFullWeight = 1.0f;

	const unsigned char kAudienceChantPriority = 128;

	const double kRadToDeg = 57.29578f;

	const unsigned int kWaterMask_Racer = 0x100000;

	const float kInputDeadZone = 0.05f;

	const int kHandlingStat_Alternate = 4;

	const float kBlinkPeriod = 0.15f;

	const unsigned int kSteerHistory_Size = 600;

	float kLockTolerance = 0.025f;  // 0x00B687E0

	const unsigned int kCameoFlag_StopSpline = 0x20;

	// the boost system's current (top) record, or null; looked up again at each use (name guessed)
	const BoostLevelSetup* TopBoostLevel()
	{
		const unsigned int levels = g_pBoostSystemSetup->m_numLevels;
		return levels != 0 ? &g_pBoostSystemSetup->m_levels[levels - 1] : 0;
	}
}

float g_BoostFailEffectTime = 1.6f;  // 0x00B687A0

unsigned int g_EMANIMATORWATEREXPAnimMineExpANIM01Hash = FnvHashString("EM_ANIMATOR_WATER_EXP_Anim_Mine_Exp_ANIM_01");  // 0x00BCF68C

void WaterSurfaceProperties::Reset()
{
	SlSimdMath::SlVec::Zero().Store(m_flow);
	SlSimdMath::SlVec::Zero().Store(m_surface);
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(m_surfaceNormal);
	m_density = 1000.0f;
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(m_normal);
	m_flags = 0;
	m_surfaceType = 0;
	m_found = 0;
	ResetOwn();
}

void PlaneControls::SetThrottle(float value)
{
	m_throttle = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
}

void PlaneControls::SetRoll(float value)
{
	m_roll = value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value);
}

void PlaneControls::SetBrake(float value)
{
	m_brake = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
}

void PlaneControls::SetDrift(float value)
{
	m_drift = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
}

void CarControls::SetSteer(float steer)
{
	m_steer = steer;
	m_steer = m_steer < -1.0f ? -1.0f : (m_steer > 1.0f ? 1.0f : m_steer);                               // stored raw, then clamped in place
}

// The car's drift setter (RacerTransformService copies the old vehicle's inputs into the new
// vehicle's controls with it, as with the boat's setters below).
void CarControls::SetDrift(float drift)
{
	m_drift = drift < 0.0f ? 0.0f : (drift > 1.0f ? 1.0f : drift);
}

void BoatControls::SetThrottle(float throttle)
{
	m_throttle = throttle < -1.0f ? -1.0f : (throttle > 1.0f ? 1.0f : throttle);
}

void BoatControls::SetBrake(float brake)
{
	m_brake = brake < -1.0f ? -1.0f : (brake > 1.0f ? 1.0f : brake);
}

void BoatControls::SetSteer(float steer)
{
	m_steer = steer < -1.0f ? -1.0f : (steer > 1.0f ? 1.0f : steer);
}

void BoatControls::SetDrift(float drift)
{
	m_drift = drift < 0.0f ? 0.0f : (drift > 1.0f ? 1.0f : drift);
}

void RacerHoverPlaneUpListener::Reset(SlAeroplane&)
{
	SlSimdMath::SlVec(g_SlVector4_YAxis).Store(m_up);
}

const SlSimdMath::SlVector4* RacerHoverPlaneUpListener::Update(float, SlAeroplane&)
{
	return &m_up;
}

// Controls, net messages and small accessors.
int Racer::IsUsingTiltControls() const
{
	::User* const user = m_pUser;
	if (user == 0)
	{
		return 0;
	}
	return user->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Tilt;
}

int Racer::IsUsingTouchControls() const
{
	::User* const user = m_pUser;
	return user != 0 && user->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Touch;
}

// 0x006B21D0
static float SurfaceWaveHeight(unsigned int surfaceFlags, float* phase, float travel, float scale, float speed, float position)
{
	float height = 0.0f;
	float wavelength = 0.0f;
	float offset = 0.0f;
	float waveSpeed = 1.0f;
	static const unsigned int s_flags[3] = { 0x2000, 0x4000, 0x8000 };
	for (unsigned int i = 0; i < 3; ++i)
	{
		// the light, medium and heavy bump definitions follow each other
		const RacerParamsBumpySurfaces::sBumpDef* const params = &GameDatabase::m_pRacerParams->m_bumpySurfaces.m_light + i;
		if ((surfaceFlags & s_flags[i]) != 0 || params->m_force != 0)
		{
			height = params->m_amplitude;
			wavelength = params->m_waveLength;
			offset = params->m_heightAdjust;
			waveSpeed = params->m_maxTimePerCycle;
		}
	}
	const float frequency = wavelength > 0.0f ? 1.0f / (wavelength + wavelength) : 0.0f;
	float limit = waveSpeed > 0.0f ? wavelength / waveSpeed : 3.4028235e37f;
	if (travel < limit)
	{
		limit = travel;
	}
	*phase = limit * scale * speed + *phase;
	return (1.0f - cosf(position * kTwoPi * frequency)) * height + offset;
}

// 0x006B2340: the car's wheel surface callback (the phase advances through the bump wave of the
// surface; full friction)
static void CarSurfaceFunction(const WheelSurfaceInput& input, WheelSurfaceResult& result)
{
	result.m_phase = input.m_phase;
	result.m_height = SurfaceWaveHeight(input.m_surface, &result.m_phase, input.m_speed, input.m_phaseRate, input.m_dt, input.m_phase);
	result.m_friction = 1.0f;
	result.m_reserved = 0.0f;
}

// Guessed: FinishWaterProperties (GetWaterProperties and GetWaterProperties2 share it; the original's name is
// unknown): the used normal, the depth below the surface and the flow split along / across the normal.
static inline void FinishWaterProperties(const SlSimdMath::SlVector4& point, WaterSurfaceProperties& properties)
{
	const SlSimdMath::SlVector4* const normal = (static_cast<unsigned char>(properties.m_flags) & WaterSurfacePropertiesBase::kWaterFlag_HasNormal) != 0
		? &properties.m_normal : &g_SlVector4_YAxis;
	const SlSimdMath::SlVec used(*normal);
	used.Store(properties.m_usedNormal);
	const float depth = SlSimdMath::Dot3(SlSimdMath::SlVec(properties.m_surface) - SlSimdMath::SlVec(point), used).X();
	properties.m_depth = depth;
	if (properties.m_noFlow != 0)
	{
		return;
	}
	SlSimdMath::SlVec along;
	// (NaN: only water above the point flows; a NaN depth stops it)
	if (0.0f < depth)
	{
		const SlSimdMath::SlVec flow(properties.m_flow);
		along = SlSimdMath::SplatX(SlSimdMath::Dot3(flow, SlSimdMath::SlVec(properties.m_normal))) * SlSimdMath::SlVec(properties.m_normal);
		(flow - along).Store(properties.m_flowAcross);
	}
	else
	{
		along = _mm_setzero_ps();
		along.Store(properties.m_flowAcross);
	}
	along.Store(properties.m_flowAlong);
	(SlSimdMath::SlVec(properties.m_flowAlong) + SlSimdMath::SlVec(properties.m_flowAcross)).Store(properties.m_flow);
}

int Racer::GetWaterProperties(const SlSimdMath::SlVector4& point, const SlSimdMath::SlSimdFloat& height, WaterSurfaceProperties& properties)
{
	properties.Reset();
	WaterManager::ms_pSE_RTTI_SINGLETON->GetWaterProperties(point, height, &properties, kWaterMask_Racer);
	const int found = properties.m_found;
	if (found == 0)
	{
		return found;
	}
	FinishWaterProperties(point, properties);
	return found;
}

void Racer::GetWaterProperties2(const SlSimdMath::SlVector4* points, const SlSimdMath::SlSimdFloat* heights, WaterSurfaceProperties** properties, unsigned int count)
{
	WaterManager::ms_pSE_RTTI_SINGLETON->GetWaterProperties(points, heights, reinterpret_cast<WaterSurfacePropertiesBase**>(properties), count, kWaterMask_Racer);
	for (unsigned int i = 0; i < count; ++i)
	{
		const SlSimdMath::SlVector4& point = points[i];
		WaterSurfaceProperties* const entry = properties[i];
		const int found = entry->m_found;
		if (found == 0)
		{
			continue;
		}
		FinishWaterProperties(point, *entry);
	}
}

int Racer::GetHandlingStat() const
{
	const int forced = m_handlingStatOverride;
	if (forced != -1)
	{
		return forced;
	}
	if (RaceHandler::m_eRaceType != eRaceType_Arena)
	{
		const RacerParams* const params = GameDatabase::m_pRacerParams;
		if (params->m_classSettings.m_forceClassAllStar != 0)
		{
			return 3;
		}
		if (params->m_classSettings.m_forceClassA != 0)
		{
			return 2;
		}
		if (params->m_classSettings.m_forceClassB != 0)
		{
			return 1;
		}
		if (params->m_classSettings.m_forceClassC != 0)
		{
			return 0;
		}
		if (params->m_classSettings.m_forceArena == 0)
		{
			return g_GameConfig.m_aiDifficulty;
		}
	}
	return 4;
}

void Racer::ApplyFMStatPerks()
{
	if (cFrontEndManager::ms_pSE_RTTI_SINGLETON == 0)
	{
		return;
	}

	int award = cFrontEndManager::ms_pSE_RTTI_SINGLETON->GetFruitMachineWinItemHash(static_cast<unsigned int>(m_index));
	if (g_GameConfig.m_debugFruitMachineAward != 0 && g_GameConfig.m_debugFruitMachineAward <= 44)
	{
		award = GameDatabase::m_pFruitMachineAwardsInfo[g_GameConfig.m_debugFruitMachineAward - 1].m_nameHash;
	}

	// one of the racer record's stat perk words is switched on
	RacerInfo* const record = m_pRacerInfo;
	switch (award)
	{
	case FM_ACCELERATIONUPGRADE:
		record->m_accelerationBonus = 1;
		break;
	case FM_ALLSTARUPGRADE:
		record->m_allStarBonus = 1;
		break;
	case FM_HANDLINGUPGRADE:
		record->m_handlingBonus = 1;
		break;
	case FM_TOPSPEEDUPGRADE:
		record->m_speedBonus = 1;
		break;
	default:
		break;
	}
}

void Racer::SetDefaultAnimations()
{
	if (m_pDriver != 0)
	{
		m_pDriver->SetDefaultAnimation();
	}

	for (int i = 0; i < 4; ++i)
	{
		if (m_models[i].m_pAnimator != 0)
		{
			m_models[i].m_pAnimator->Reset();
			const GenHashTable_AnimationHashes idle = HASH_AnimStateDriving;
			m_models[i].m_pAnimator->RequestAnimState(idle, true, false);
		}
	}
}

void Racer::PreUpdate(float deltaTime)
{
	m_brakeScale = 0.0f;
	m_services.PreUpdateServices(deltaTime);
}

void Racer::resetSkidMarks()
{
	m_models[eVehicleType_Car].resetSkidMarks();
}

void Racer::PostUpdate(float deltaTime)
{
	m_services.PostUpdateServices(deltaTime);
}

// a transform prompt trigger: the transform button shows the prompt for that vehicle
void Racer::RequestTransformPrompt(unsigned int prompt)
{
	if (TransformButton* const button = static_cast<TransformButton*>(m_services.GetService(ServiceHash_TRANSFORMBUTTON)))
	{
		button->RequestPrompt(prompt);
	}
}

void Racer::ResetHandOfGod()
{
	RacerHandOfGod* const service = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD));
	if (service != 0)
	{
		service->Reset();
	}
}

int Racer::TestBoatGrounded(float distance)
{
	RacerHandOfGod* const service = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD));
	if (service != 0)
	{
		return service->TestBoatGrounded(distance);
	}
	return 0;
}

SlSimdMath::SlVector4* Racer::GetTrackUp() const
{
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
		return &static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_trackFrame.row[1];
	case eDriveMode_Boat:
	{
		BoatPhysics* const boat = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody);
		if (boat->m_waterSurface.m_found == 0)
		{
			return const_cast<SlSimdMath::SlVector4*>(&g_SlVector4_YAxis);
		}
		return &boat->m_waterSurface.m_normal;
	}
	default:
		return &static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_trackUp;
	}
}

SlBody* Racer::GetPhysicsBody()
{
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
		return m_models[eVehicleType_Plane].m_pBody;
	case eDriveMode_Boat:
		return m_models[eVehicleType_Boat].m_pBody;
	default:
		return m_models[eVehicleType_Car].m_pBody;
	}
}

void Racer::StartRacerSlowDown(SlowdownSeverity severity, unsigned int, SlowdownOriginator originator)
{
	RacerSlowdownService* const service = static_cast<RacerSlowdownService*>(m_services.GetService(ServiceHash_RACERSLOWDOWNSERVICE));
	if (service != 0)
	{
		service->ActivateSlowdown(severity, originator);
	}
}

void Racer::Render()
{
	m_services.Render();
}

void Racer::SetTrack(Track* track)
{
	m_pTrack = track;
}

// The velocity goes to the vehicle model of the current drive mode.
void Racer::SetLinVelocity(const SlSimdMath::SlVector4& velocity)
{
	m_models[m_driveMode].SetLinVelocity(velocity);
}

int Racer::GetSurfaceType()
{
	const int mode = m_driveMode;
	switch (mode)
	{
	case eDriveMode_Car:
	{
		// the first wheel that touches something
		CarPhysics* const car = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody);
		for (unsigned int i = 0; i < 4; ++i)
		{
			if (car->m_pWheels[i]->m_surface != 0 && car->m_pWheels[i]->m_surfaceAssumed == 0)
			{
				return static_cast<int>(car->m_pWheels[i]->m_surfaceType);
			}
		}
		break;
	}
	case eDriveMode_Boat:
	{
		const BoatPhysics* const boat = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody);
		if (boat->m_waterSurface.m_found != 0)
		{
			return boat->m_waterSurface.m_surfaceType;
		}
		break;
	}
	}
	return 0;
}

unsigned int Racer::GetSurfaceFlags()
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		const CarPhysics* const car = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody);
		return car->m_pWheels[3]->m_surface | car->m_pWheels[2]->m_surface |
			car->m_pWheels[1]->m_surface | car->m_pWheels[0]->m_surface;
	}
	if (mode == eDriveMode_Boat)
	{
		const BoatPhysics* const boat = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody);
		if (boat->m_waterSurface.m_found != 0)
		{
			return boat->m_waterSurface.m_flags;
		}
	}
	return 0;
}

int Racer::IsDrifting() const
{
	const int mode = m_driveMode;
	int drifting = 0;
	if (mode == eDriveMode_Car && static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state >= 2 &&
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state <= 4)
	{
		drifting = 1;
	}
	if (mode == eDriveMode_Boat)
	{
		const int state = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift->m_state;
		if (state != BoatDriftState_None && state != BoatDriftState_WaitingForWater)
		{
			drifting = 1;
		}
	}
	if (mode == eDriveMode_Plane && static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_state != AeroplaneDriftState_None)
	{
		drifting = 1;
	}
	return drifting;
}

void Racer::TriggerBoostFailEffect()
{
	RacerEffects* const effects = static_cast<RacerEffects*>(m_services.GetService(ServiceHash_RACEREFFECTS));
	if (effects != 0)
	{
		effects->TriggerBoostFailEffect(g_BoostFailEffectTime);
	}
}

void Racer::TriggerWaterSplashEffect(float strength, const SlSimdMath::SlVector4& position)
{
	RacerEffects* const effects = static_cast<RacerEffects*>(m_services.GetService(ServiceHash_RACEREFFECTS));
	if (effects != 0)
	{
		effects->TriggerWaterSplashEffect(strength, position);
	}
}

int Racer::GetCurrentDriftLevel() const
{
	const DriftBoostService* const drift = static_cast<DriftBoostService*>(m_services.GetService(ServiceHash_DRIFTBOOSTSERVICE));
	if (drift != 0)
	{
		return drift->m_driftState;
	}
	return 0;
}

void Racer::ForceEndDrift()
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->ForceEndDrift(2);
		break;
	case eDriveMode_Plane:
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.ForceEndDrift(2);
		break;
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift->ForceEndDrift(2);
		break;
	}
}

void Racer::ResetDriftCounterSteer()
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_extraRate.Reset();
		break;
	case eDriveMode_Plane:
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_extraRate.Reset();
		break;
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift->m_extraRate.Reset();
		break;
	}
}

int Racer::GetFailedDriftBoost()
{
	int failed = 0;
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		failed = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_exitReason != 0;
		break;
	case eDriveMode_Plane:
		failed = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_exitReason != 0;
		break;
	case eDriveMode_Boat:
		failed = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift->m_exitReason != 0;
		break;
	default:
		return 0;
	}
	if (failed != 0)
	{
		++m_pRacerStats->m_failedDriftBoosts;
	}
	return failed;
}

float Racer::GetTotalDriftTime() const
{
	const int mode = m_driveMode;
	float time = 0.0f;
	if (mode == eDriveMode_Car && static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state >= 2 &&
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state <= 4)
	{
		time = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_totalDriftTime;
	}
	if (mode == eDriveMode_Boat)
	{
		const BoatDrift* const drift = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift;
		const int state = drift->m_state;
		if (state != BoatDriftState_None && state != BoatDriftState_WaitingForWater)
		{
			time = drift->m_totalDriftTime;
		}
	}
	if (mode == eDriveMode_Plane && static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_state != AeroplaneDriftState_None)
	{
		time = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_totalDriftTime;
	}
	return time;
}

float Racer::GetDriftDirection() const
{
	float direction = 0.0f;
	if (IsDrifting() == 0)
	{
		return direction;
	}
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car && m_models[eVehicleType_Car].m_pBody != 0)
	{
		direction = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_driftDirection < 0.0f ? -1.0f : 1.0f;
	}
	if (mode == eDriveMode_Boat && m_models[eVehicleType_Boat].m_pBody != 0)
	{
		direction = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift->m_driftDirection < 0.0f ? -1.0f : 1.0f;
	}
	if (mode == eDriveMode_Plane && m_models[eVehicleType_Plane].m_pBody != 0)
	{
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_driftDirection < 0.0f ? -1.0f : 1.0f;
	}
	return direction;
}

float Racer::GetLastDriftCountersteerRatio() const
{
	float ratio = 0.0f;
	if (IsDrifting() != 0)
	{
		const int mode = m_driveMode;
		if (mode == eDriveMode_Car)
		{
			ratio = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_stickRate.m_ratios[0];
		}
		else if (mode == eDriveMode_Boat)
		{
			ratio = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift->m_stickRate.m_ratios[0];
		}
		else if (mode == eDriveMode_Plane)
		{
			ratio = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_stickRate.m_ratios[0];
		}
	}
	return ratio;
}

void Racer::UpdateInventory()
{
	Inventory* const inventory = static_cast<Inventory*>(m_services.GetService(ServiceHash_INVENTORY));
	if (inventory == 0)
	{
		return;
	}

	const bool wasAllStar = inventory->m_context == inventory_context_AllStar;
	switch (m_driveMode)
	{
	case eDriveMode_Car:
	default:
		inventory->SetActiveContext(inventory_context_Car);
		inventory->SetTotalSlots(inventory_context_Car, 1);
		break;
	case eDriveMode_Plane:
		inventory->SetActiveContext(inventory_context_Plane);
		inventory->SetTotalSlots(inventory_context_Plane, 1);
		break;
	case eDriveMode_Boat:
		inventory->SetActiveContext(inventory_context_Boat);
		inventory->SetTotalSlots(inventory_context_Boat, 1);
		break;
	}
	if (wasAllStar)
	{
		// the all star context stays selected
		inventory->SetActiveContext(inventory_context_AllStar);
	}
}

// Under AI control in a vehicle (3: the current one): unless the racer is in the human or remote
// state (BehaviourHuman / BehaviourRemote) and this is not forced, the game type may take it (its SetAIControl);
// otherwise the AI state of the vehicle (the alternate form's when flag 0x200 is set) unless the
// racer is already in it; in race type 4 BehaviourDisabled.
void Racer::SetAIControl(eDriveMode mode, bool force)
{
	const StateBase* const state = m_stateMachine.m_pCurrent;
	if (state != 0 && (state->m_id == StateID_BehaviourHuman || state->m_id == StateID_BehaviourRemote) && !force)
	{
		return;
	}
	int vehicle = static_cast<int>(mode);
	if (vehicle == eDriveMode_Any)
	{
		vehicle = m_driveMode;
	}
	if (RaceHandler::m_pGameType->SetAIControl(this, static_cast<eDriveMode>(vehicle), force))
	{
		return;
	}
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		m_stateMachine.ReqGoto(StateID_BehaviourDisabled);
		return;
	}
	const StateBase* const current = m_stateMachine.m_pCurrent;
	const StateID currentId = current == 0 ? StateID_None : current->m_id;
	// (each vehicle tested in turn, the low detail flag read at each test)
	if (vehicle == eDriveMode_Plane)
	{
		if ((currentId != StateID_BehaviourAIPlaneTrack && m_lowLod == 0) || (currentId != StateID_BehaviourAIPlaneTrackLowLod && m_lowLod != 0))
		{
			m_stateMachine.ReqGoto(m_lowLod != 0 ? StateID_BehaviourAIPlaneTrackLowLod : StateID_BehaviourAIPlaneTrack);
		}
	}
	else if (vehicle == eDriveMode_Boat)
	{
		if ((currentId != StateID_BehaviourAIBoatTrack && m_lowLod == 0) || (currentId != StateID_BehaviourAIBoatTrackLowLod && m_lowLod != 0))
		{
			m_stateMachine.ReqGoto(m_lowLod != 0 ? StateID_BehaviourAIBoatTrackLowLod : StateID_BehaviourAIBoatTrack);
		}
	}
	else if (vehicle == eDriveMode_Car)
	{
		if ((currentId != StateID_BehaviourAICarTrack && m_lowLod == 0) || (currentId != StateID_BehaviourAICarTrackLowLod && m_lowLod != 0))
		{
			m_stateMachine.ReqGoto(m_lowLod != 0 ? StateID_BehaviourAICarTrackLowLod : StateID_BehaviourAICarTrack);
		}
	}
}

void Racer::SwitchToAIControl()
{
	SetAIControl(eDriveMode_Any, true);
}

void Racer::SwitchToRemoteControl()
{
	m_stateMachine.ReqGoto(StateID_BehaviourRemote);
}

void Racer::SwitchToHumanControl()
{
	// the game type may keep the racer under its own control
	if (!RaceHandler::m_pGameType->SetHumanControl(this))
	{
		m_stateMachine.ReqGoto(StateID_BehaviourHuman);
	}
}

// back to the control the racer's kind normally has (AI, remote or human)
void Racer::SwitchToDefaultControl()
{
	m_statusController.ClearStatus(status_AutoPilot);
	const int control = m_control;
	if (control == EControlType_Remote || control == EControlType_RemoteAI)
	{
		m_stateMachine.ReqGoto(StateID_BehaviourRemote);
		return;
	}
	if (control == EControlType_AI)
	{
		SetAIControl(eDriveMode_Any, true);
		return;
	}
	if (!RaceHandler::m_pGameType->SetHumanControl(this))
	{
		m_stateMachine.ReqGoto(StateID_BehaviourHuman);
	}
}

void Racer::SwitchToRollingStart()
{
	if (!RaceHandler::m_pTrack->IsRollingStart())
	{
		m_stateMachine.ReqGoto(StateID_BehaviourGrid);
		return;
	}
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
		m_stateMachine.ReqGoto(StateID_BehaviourRollingStartPlane);
		break;
	case eDriveMode_Boat:
		m_stateMachine.ReqGoto(StateID_BehaviourRollingStartBoat);
		break;
	default:
		m_stateMachine.ReqGoto(StateID_BehaviourRollingStart);
		break;
	}
}

bool Racer::CanBeAffectedBy(status_type status)
{
	// the mask re-read for each test
	if ((status & status_WeaponEffects) != 0 && (m_statusController.m_activeStatusMask & (status_Shield | status_AllStar)) != 0)
	{
		return false;
	}
	if ((status & status_Explosion) != 0 && (m_statusController.m_activeStatusMask & status_Explosion) != 0)
	{
		return false;
	}
	return true;
}

// the plane's stick input; zero in the other drive modes
void Racer::GetInputFlightStick(float& x, float& y)
{
	x = 0.0f;
	y = 0.0f;
	if (m_driveMode == eDriveMode_Plane)
	{
		y = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_pitch;
		x = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_roll;
	}
}

void Racer::HandleInputGear(int gear)
{
	RacerNetworkService* const net = m_pNetworkService;
	if (net != 0 && !IsRemotePlayer())
	{
		net->m_gear = gear;
	}
	if (m_driveMode == eDriveMode_Car)
	{
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_gear = gear;
	}
}

void Racer::HandleInputStunt(int direction)
{
	// not in the original: a test run's stunt car takes its stunts from the test's key only (its AI's are dropped)
	if (s_Racer_stuntTestWriting == 0 && this == RaceHandler_StuntTestCar())
	{
		return;
	}
	const int control = m_control;
	if (m_controlFlip > -1 && control != EControlType_AI && control != EControlType_RemoteAI)
	{
		// mirrored controls swap the stunt directions in pairs
		if (direction == eStuntDirection_Left)
		{
			direction = eStuntDirection_Right;
		}
		else if (direction == eStuntDirection_Right)
		{
			direction = eStuntDirection_Left;
		}
		else if (direction == eStuntDirection_Back)
		{
			direction = eStuntDirection_Forward;
		}
		else if (direction == eStuntDirection_Forward)
		{
			direction = eStuntDirection_Back;
		}
	}

	RacerStunt* const stunt = static_cast<RacerStunt*>(m_services.GetService(ServiceHash_RACERSTUNT));
	if (stunt != 0)
	{
		// not in the original: the self test counts the AI's stunt requests (SeTickRate::g_statAIStunts)
		if (direction >= 0 && direction < 4 && stunt->m_direction != direction &&
			(control == EControlType_AI || control == EControlType_RemoteAI))
		{
			++SeTickRate::g_statAIStunts[direction];
		}
		stunt->m_direction = direction;
	}
}

VehicleModel* Racer::GetVehicleModel(eVehicleTypes type)
{
	if (static_cast<int>(type) < 4)
	{
		return &m_models[type];
	}
	return 0;
}

RacerNetworkService* Racer::GetNetworkService()
{
	return m_pNetworkService;
}

void Racer::SendNetMessage_RacerEvent(int event, int value)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_RacerEvent);
	if (message == 0)
	{
		return;
	}
	static_cast<NetMessage_RaceModeEvent1*>(message)->NetMessage_RaceModeEvent1::SetParameters(m_index, event, value);
	RaceNetDebugPrintf("Sending racer event...\n");
	sender->SendMessage(message, 0);
}

void Racer::OnNetMessage_RacerEvent(int event, int param)
{
	m_pendingEvents |= static_cast<unsigned int>(event);

	RacerStats* const stats = m_pRacerStats;
	if (stats == 0)
	{
		return;
	}

	switch (event)
	{
	case eRacerEvent_Eliminated:
		m_statusController.SetStatus(status_Eliminated, kStatusForever);
		if (m_keepLives == 0)
		{
			stats->m_finished = 1;
		}
		RaceHandler::RaceEventInterface(m_index, eRacerEvent_Eliminated, 0, 0);
		break;

	case eRacerEvent_GhostHittable:
	{
		RacerCollisionSphere* const sphere = static_cast<RacerCollisionSphere*>(m_services.GetService(ServiceHash_RACERCOLLISIONSPHERE));
		if (sphere != 0 && RaceHandler::m_pGameType != 0)
		{
			sphere->Enable(static_cast<float>(RaceHandler::m_pGameType->m_ghostHitRadius));
		}
	}
	// fall through: the racer also becomes a ghost
	case eRacerEvent_Ghost:
	{
		m_statusController.SetStatus(status_Immune, 1.5f);
		m_statusController.SetStatus(status_NoFlash, 1.5f);
		m_statusController.SetStatus(status_Ghost, kStatusForever);
		Inventory* const inventory = static_cast<Inventory*>(m_services.GetService(ServiceHash_INVENTORY));
		if (inventory != 0)
		{
			inventory->Reset();
		}
		RacerGhost* const ghost = static_cast<RacerGhost*>(m_services.GetService(ServiceHash_RACERGHOST));
		if (ghost != 0 && RaceHandler::m_pGameType != 0)
		{
			ghost->Enable(RaceHandler::m_pGameType->m_ghostLives);
		}
		RaceHandler::RaceEventInterface(m_index, event, 0, 0);
		break;
	}

	case eRacerEvent_LoseLife:
		if ((m_statusController.m_activeStatusMask & status_AllStar) == 0)
		{
			RacerLives* const lives = static_cast<RacerLives*>(m_services.GetService(ServiceHash_RACERLIVES));
			if (lives != 0)
			{
				lives->OnNetMessage_LoseLife();
			}
			RaceHandler::RaceEventInterface(m_index, eRacerEvent_LoseLife, param, 0);
		}
		break;

	case eRacerEvent_GainLife:
	{
		m_statusController.ClearStatus(status_Ghost);
		m_statusController.SetStatus(status_Immune, GameDatabase::m_pRacerParams->m_handOfGod.m_fArenaImmunityRespot);
		RacerGhost* const ghost = static_cast<RacerGhost*>(m_services.GetService(ServiceHash_RACERGHOST));
		if (ghost != 0)
		{
			ghost->Disable();
		}
		RacerCollisionSphere* const sphere = static_cast<RacerCollisionSphere*>(m_services.GetService(ServiceHash_RACERCOLLISIONSPHERE));
		if (sphere != 0)
		{
			sphere->Disable();
		}
		RacerLives* const lives = static_cast<RacerLives*>(m_services.GetService(ServiceHash_RACERLIVES));
		if (lives != 0)
		{
			lives->GainLife();
		}
		RaceHandler::RaceEventInterface(m_index, eRacerEvent_GainLife, 0, 0);
		break;
	}

	default:
		break;
	}
}

void Racer::SendNetMessage_Score(Racer* scorer, int score)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_Score);
	if (message == 0)
	{
		return;
	}
	const int id = scorer != 0 ? scorer->m_index : m_index;
	static_cast<NetMessage_RaceModeEvent0*>(message)->NetMessage_RaceModeEvent0::SetParameters(id, score);
	RaceNetDebugPrintf("Sending score event...\n");
	sender->SendMessage(message, 0);
}

void Racer::OnNetMessage_NextWeapon()
{
	Inventory* const inventory = static_cast<Inventory*>(m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0)
	{
		inventory->NextFilledSlot();
	}
}

void Racer::SendNetMessage_EnableAllStar()
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_EnableAllStar);
	if (message != 0)
	{
		static_cast<NetMessage_GenericRacer*>(message)->SetRacerIndex(m_index);
		RaceNetDebugPrintf("Sending enable all star message...\n");
		sender->SendMessage(message, 0);
	}
}

void Racer::SendNetMessage_StopAllStar(unsigned int cancelled)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(static_cast<unsigned char>(RaceNetMessageFactory::kMessage_StopAllStar + (cancelled == 1)));
	if (message != 0)
	{
		static_cast<NetMessage_GenericRacer*>(message)->SetRacerIndex(m_index);
		RaceNetDebugPrintf("Sending stop all star message...\n");
		sender->SendMessage(message, 0);
	}
}

void Racer::SendNetMessage_CameoHitRacer()
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_CameoHitRacer);
	if (message != 0)
	{
		static_cast<NetMessage_GenericRacer*>(message)->SetRacerIndex(m_index);
		RaceNetDebugPrintf("Sending cameo hit racer message...\n");
		sender->SendMessage(message, 0);
	}
}

void Racer::SendNetMessage_Respot(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& forward,
	const SlSimdMath::SlVector4& up, float speed, bool snap, unsigned int type, int line,
	unsigned int reason)
{
	if (g_AnimSequence.m_entered != 0)
	{
		return;
	}
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_RespotRacer);
	if (message != 0)
	{
		static_cast<NetMessage_RespotRacer*>(message)->SetRacerIndex(m_index);
		static_cast<NetMessage_RespotRacer*>(message)->SetParameters(position, forward, up, speed, snap, type, line, reason);
		RaceNetDebugPrintf("Sending respot message for racer %i...\n", m_index);
		sender->SendMessage(message, 0);
	}
}

void Racer::SetKeepMinimalImmunity()
{
	if ((m_statusController.m_activeStatusMask & status_Immune) != 0)
	{
		float timeLeft = m_statusController.GetTimeLeft(status_Immune);
		if (1.0f > timeLeft)
		{
			timeLeft = 1.0f;
		}
		m_statusController.SetStatus(status_Immune, timeLeft);
	}
}

void Racer::SendPerformStuntMessage(int direction)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_PerformStunt);
	if (message != 0)
	{
		static_cast<NetMessage_PerformStunt*>(message)->SetRacerIndex(m_index);
		static_cast<NetMessage_PerformStunt*>(message)->SetDirection(direction);
		RaceNetDebugPrintf("Sending perform stunt message...\n");
		sender->SendMessage(message, 0);
	}
}

void Racer::SendStartBoostLevel(int level)
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_StartBoostLevel);
	if (message != 0)
	{
		static_cast<NetMessage_StartBoostLevel*>(message)->SetRacerIndex(m_index);
		static_cast<NetMessage_StartBoostLevel*>(message)->SetBoostLevel(level);
		RaceNetDebugPrintf("Sending start boost level (%d) message...\n", level);
		sender->SendMessage(message, 0);
	}
}

// remote racers keep the start boost level they were sent; -1 is a failed start boost
void Racer::OnNetMessage_StartBoostLevel(int level)
{
	if (IsRemotePlayer())
	{
		if (level == -1)
		{
			RacerEffects* const effects = static_cast<RacerEffects*>(m_services.GetService(ServiceHash_RACEREFFECTS));
			if (effects != 0)
			{
				effects->TriggerBoostFailEffect(g_BoostFailEffectTime);
			}
			level = 0;
		}
		m_startBoostLevel = level;
	}
}

unsigned int Racer::IsBoosting() const
{
	const BoostService* const boost = static_cast<BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
	if (boost != 0)
	{
		return boost->m_boostLevel > 0;
	}
	return false;
}

// not one of the computer (7), remote (8) or remote AI (9) kinds of racer
int Racer::IsHumanControlled() const
{
	const int control = m_control;
	return control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote;
}

int Racer::GetLastKnownSlowdown() const
{
	const RacerSlowdownService* const slowdown = static_cast<RacerSlowdownService*>(m_services.GetService(ServiceHash_RACERSLOWDOWNSERVICE));
	if (slowdown != 0)
	{
		return slowdown->m_lastSeverity;
	}
	return -1;
}

float Racer::GetTimeSinceLastKnownSlowdown() const
{
	const RacerSlowdownService* const slowdown = static_cast<RacerSlowdownService*>(m_services.GetService(ServiceHash_RACERSLOWDOWNSERVICE));
	float time;
	if (slowdown != 0)
	{
		time = slowdown->m_timeSinceSlowdown;
	}
	else
	{
		time = 0.0f;
	}
	return time;
}

float Racer::GetCarClassSpeedMul() const
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		return GameDatabase::m_pRacerParams->m_classSettings.m_carClass[GetHandlingStat()];
	case eDriveMode_Plane:
		return GameDatabase::m_pRacerParams->m_classSettings.m_planeClass[GetHandlingStat()];
	case eDriveMode_Boat:
		return GameDatabase::m_pRacerParams->m_classSettings.m_boatClass[GetHandlingStat()];
	}
	return 1.0f;
}

// the boost service keeps a bit per boost type it is running
int Racer::HasCurrentBoostType(BoostType type) const
{
	const BoostService* const boost = static_cast<BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
	if (boost != 0)
	{
		return (boost->m_boostFlags & 1 << type) != 0;
	}
	return 0;
}

int Racer::GetCurrentBoostLevel() const
{
	const BoostService* const boost = static_cast<BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
	if (boost != 0)
	{
		return boost->m_boostLevel;
	}
	return 0;
}

float Racer::GetBoostTimeRemaining() const
{
	float remaining = 0.0f;
	const BoostService* const boost = static_cast<BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
	if (boost != 0)
	{
		remaining = boost->GetBoostTimeRemaining();
	}
	return remaining;
}

float Racer::GetBoostTimeElapsedSinceLastBoostStart() const
{
	const BoostService* const boost = static_cast<BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
	float time;
	if (boost != 0)
	{
		time = boost->m_boostTime;
	}
	else
	{
		time = 0.0f;
	}
	return time;
}

RacerTransformService* Racer::GetRacerTransformService()
{
	return static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE));
}

int Racer::GetVehicleModelType()
{
	return static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current;
}

int Racer::GetPreviousVehicle()
{
	return static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_previous;
}

int Racer::GetNextVehicle()
{
	return static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_targetVehicle;
}

int Racer::IsArmed() const
{
	Inventory* const inventory = static_cast<Inventory*>(m_services.GetService(ServiceHash_INVENTORY));
	if (inventory != 0)
	{
		return inventory->GetCurrentWeaponLauncher() != 0;
	}
	return 0;
}

float Racer::GetTimeInAir() const
{
	float time = 0.0f;
	switch (m_driveMode)
	{
	case eDriveMode_Car:
	{
		const CarInAir* const air = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pInAir;
		if (!(air->m_groundTimer > 0.0f))
		{
			time = air->m_airTime;
		}
		break;
	}
	case eDriveMode_Boat:
		time = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pInAir->m_airborneTime;
		break;
	}
	return time;
}

// The callback goes to the animators of the four drive mode blocks and to the driver's animator.
void Racer::AddAnimationCallback(void (*callback)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int))
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		Animator* const animator = m_models[i].m_pAnimator;
		if (animator != 0)
		{
			animator->AddAnimationCallback(callback);
		}
	}
	if (m_pDriver != 0 && m_pDriver->GetMyAnimator() != 0)
	{
		m_pDriver->GetMyAnimator()->AddAnimationCallback(callback);
	}
}

// A racer is never this kind of player: always 0.
int Racer::IsDRCPlayer() const
{
	return 0;
}

// A remote racer's all-star power stopped (cancelled or run out).
void Racer::OnNetMessage_StopAllStar(unsigned int cancelled)
{
	AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
	if (power != 0)
	{
		power->Stop(cancelled);
	}
}

void Racer::RemoveAnimationCallback(void (*callback)(void*, GenHashTable_AnimationHashes, GenHashTable_AnimationHashes, unsigned int))
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		Animator* const animator = m_models[i].m_pAnimator;
		if (animator != 0)
		{
			animator->RemoveAnimationCallback(callback);
		}
	}
	if (m_pDriver != 0 && m_pDriver->GetMyAnimator() != 0)
	{
		m_pDriver->GetMyAnimator()->RemoveAnimationCallback(callback);
	}
}

void Racer::RequestRacerReaction(GenHashTable_AnimationHashes reaction, float delay, unsigned int flags)
{
	RacerReactionService* const service = static_cast<RacerReactionService*>(m_services.GetService(ServiceHash_RACER_REACTIONS));
	if (service != 0)
	{
		service->RequestReaction(reaction, this, delay, flags);
	}
}

unsigned int Racer::GetIsReversing() const
{
	const int mode = m_driveMode;
	unsigned int reversing = 0;
	if (mode == eDriveMode_Car)
	{
		// gear 0 of the car's gearbox
		reversing = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pDriveLine->m_pGearbox->m_gear == 0;
	}
	else if (mode == eDriveMode_Boat)
	{
		reversing = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pMotor->m_braking;
	}
	if (mode != eDriveMode_Plane && m_controlFlip > -1)
	{
		reversing = reversing == 0;
	}
	return m_enabled != 0 ? reversing : 0;
}

int Racer::GetIsBraking() const
{
	if (m_enabled == 0)
	{
		return 1;
	}

	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		if (GetIsReversing() == 0 && IsDrifting() == 0)
		{
			const CarControls* const controls = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls;
			if (controls->m_brakeAxis > 0.25f || controls->m_handbrakeAxis > 0.25f)
			{
				return 1;
			}
		}
	}
	else if (mode == eDriveMode_Boat)
	{
		if (GetIsReversing() == 0 && IsDrifting() == 0 && static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->m_brakeAxis > 0.25f)
		{
			return 1;
		}
	}
	else if (mode == eDriveMode_Plane)
	{
		if (GetIsReversing() == 0 && IsDrifting() == 0 && static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_brakeAxis > 0.25f)
		{
			return 1;
		}
	}
	return 0;
}

void Racer::ClearNetRacingLine()
{
	m_pNetRacingLine = 0;
}

void Racer::ClearFixedRacingLine()
{
	m_lineTracker.SetFixedRacingLine(0, 0xFFFFFFFF, 0);
}

void Racer::StartStunt(unsigned int direction, float time, float strength)
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->TriggerBarrelRoll(static_cast<int>(direction), time, strength);
	}
	else if (mode == eDriveMode_Boat)
	{
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->StartStunt(static_cast<int>(direction), time, strength);
	}
	else if (mode == eDriveMode_Plane)
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->StartStunt(static_cast<int>(direction), time, strength);
		m_pNearMissPlane->Check(0);
	}
}

int Racer::GetCurrentNumberOfStunts() const
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_stuntsInARow;
	}
	if (mode == eDriveMode_Boat)
	{
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_stuntsInARow;
	}
	if (mode == eDriveMode_Plane)
	{
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_stuntsInARow;
	}
	return 0;
}

unsigned int* Racer::GetStuntsCompletedArray() const
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Boat)
	{
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_stuntsCompleted;
	}
	if (mode == eDriveMode_Plane)
	{
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_stuntsCompleted;
	}
	return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_stuntsCompleted;
}

void Racer::ResetNumberOfStunts()
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.ResetNumStunts();
	}
	else if (mode == eDriveMode_Boat)
	{
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.ResetNumStunts();
	}
	else if (mode == eDriveMode_Plane)
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.ResetNumStunts();
	}
}

int Racer::GetIsPerformingStunt() const
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_performingStunt;
	}
	if (mode == eDriveMode_Boat)
	{
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_performingStunt;
	}
	if (mode == eDriveMode_Plane)
	{
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_performingStunt;
	}
	return 0;
}

// Stunts this jump: the stunt service's count for the car and the boat, the near miss count for
// the plane.
int Racer::GetNumStuntsThisJump() const
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car || mode == eDriveMode_Boat)
	{
		return static_cast<RacerStunt*>(m_services.GetService(ServiceHash_RACERSTUNT))->GetNumStuntsThisJump();
	}
	if (mode == eDriveMode_Plane)
	{
		return m_pNearMissPlane->m_nextChainCount;
	}
	return 0;
}

int Racer::GetCanTriggerStunt() const
{
	const float okRatio = GameDatabase::m_pRacerParams->m_stunt.m_stuntRatioForOKTrigger;
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.GetCanTriggerStunt(okRatio);
	}
	if (mode == eDriveMode_Boat)
	{
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.GetCanTriggerStunt(okRatio);
	}
	if (mode == eDriveMode_Plane)
	{
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.GetCanTriggerStunt(okRatio);
	}
	return 0;
}

int Racer::GetAttemptedStunts() const
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_numStunts;
	}
	if (mode == eDriveMode_Boat)
	{
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_numStunts;
	}
	if (mode == eDriveMode_Plane)
	{
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_numStunts;
	}
	return 0;
}

void Racer::GetStuntMatrix(SlSimdMath::SlMatrix4& matrix)
{
	using namespace SlSimdMath;
	const SlVec t0 = SlVec(cXAxis);
	t0.Store(matrix.row[0]);
	const SlVec t1 = SlVec(cYAxis);
	t1.Store(matrix.row[1]);
	const SlVec t2 = SlVec(cZAxis);
	t2.Store(matrix.row[2]);
	const SlVec t3 = SlVec(cWAxis);
	t3.Store(matrix.row[3]);
	float pitchLean = 0.0f;
	float rollLean = 0.0f;
	float yaw = static_cast<float>(m_stuntAngles.Y() * kRadToDeg + 0.0f);
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		const CarPhysics* const car = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody);
		pitchLean = car->m_barrelRoll.m_pitchLean;
		rollLean = car->m_barrelRoll.m_rollLean;
	}
	else if (mode == eDriveMode_Boat)
	{
		const BoatPhysics* const boat = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody);
		pitchLean = boat->m_barrelRoll.m_pitchLean;
		rollLean = boat->m_barrelRoll.m_rollLean;
		m_stuntRollTrim = boat->m_extraRoll;
	}
	else if (mode == eDriveMode_Plane)
	{
		const SlAeroplane* const plane = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody);
		pitchLean = plane->m_barrelRoll.m_pitchLean;
		rollLean = plane->m_barrelRoll.m_rollLean;
		m_stuntPitchTrim = plane->m_drift.m_pitchTrim;
	}
	rollLean = m_stuntRollTrim + rollLean;
	rollLean = static_cast<float>(rollLean - m_stuntAngles.Z() * kRadToDeg);
	rollLean = static_cast<float>(-rollLean * static_cast<double>(kDegreesToRadians));
	rollLean = rollLean * 0.5f;
	SlVector4 q = QuaternionAxisAngle(SlVec(g_SlVector4_ZAxis), rollLean);
	float pitch = m_stuntPitchTrim + pitchLean;
	pitch = static_cast<float>(pitch + m_stuntAngles.X() * kRadToDeg);
	pitch = static_cast<float>(-pitch * static_cast<double>(kDegreesToRadians));
	pitch = pitch * 0.5f;
	q = QuaternionProduct(QuaternionAxisAngle(SlVec(g_SlVector4_XAxis), pitch), SlVec(q));
	yaw = static_cast<float>(-yaw * static_cast<double>(kDegreesToRadians));
	yaw = yaw * 0.5f;
	q = QuaternionProduct(QuaternionAxisAngle(SlVec(g_SlVector4_YAxis), yaw), SlVec(q));
	QuaternionStoreRows(q, matrix);
	t3.Store(matrix.row[3]);
	// times the translation
	const SlMatN translation(t0, t1, t2, SetW(SlVec(m_stuntOffset), t3));
	TransformN(SlVec(matrix.row[0]), translation).Store(matrix.row[0]);
	TransformN(SlVec(matrix.row[1]), translation).Store(matrix.row[1]);
	TransformN(SlVec(matrix.row[2]), translation).Store(matrix.row[2]);
	TransformN(SlVec(matrix.row[3]), translation).Store(matrix.row[3]);
}

void Racer::SendNetMessage_StartAllStar()
{
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	SumoNet::NetMessageManager* const sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_StartAllStar);
	if (message != 0)
	{
		static_cast<NetMessage_GenericRacer*>(message)->SetRacerIndex(m_index);
		RaceNetDebugPrintf("Sending start all star message...\n");
		sender->SendMessage(message, 0);
	}
}

void Racer::StopAllStarPower(unsigned int cancelled)
{
	if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		SendNetMessage_StopAllStar(cancelled);
	}
}

void Racer::OnStopGame()
{
	m_services.OnGameStop();
	m_stateMachine.Flush();
	m_respotStateMachine.Flush();
}

int Racer::GetEnabled()
{
	return m_enabled;
}

void Racer::SetEnabled(unsigned int enabled)
{
	m_enabled = enabled;
}

unsigned int Racer::GetEnableWeapons()
{
	return m_enableWeapons;
}

void Racer::SetEnableDrift(unsigned int enabled)
{
	m_enableDrift = enabled;
}

void Racer::SetReverseSteering(unsigned int enabled)
{
	m_reverseSteering = enabled;
}

void Racer::SetEnableWeapons(unsigned int enabled)
{
	m_enableWeapons = enabled;
}

// Guessed: GetStatLevel (the stat level: the racer stat override's, else the racer info's bonus + base; the
// original's name is unknown).
static inline unsigned int GetStatLevel(const unsigned int& overrideLevel, const RacerInfo* const& info,
	int RacerInfo::* bonus, int RacerInfo::* base)
{
	if (GameDatabase::m_pRacerParams->m_statOverride.m_overrideStats != 0)
	{
		return overrideLevel;
	}
	return info->*bonus + info->*base;
}

// Guessed: IsStatModified (GetForcePilotAidOn and the four Is*StatModified share it; the original's name is
// unknown). The racer stat override makes a stat modified above level 3; otherwise the racer info's bonus
// (its low byte) decides.
static inline int IsStatModified(const unsigned int& level, const RacerInfo* const& info, int RacerInfo::* bonus)
{
	if (GameDatabase::m_pRacerParams->m_statOverride.m_overrideStats != 0)
	{
		return 3 < level;
	}
	if (0 < info->*bonus)
	{
		return static_cast<unsigned char>(info->*bonus);
	}
	return 0;
}

unsigned char Racer::GetForcePilotAidOn()
{
	return IsStatModified(GameDatabase::m_pRacerParams->m_statOverride.m_handling, m_pRacerInfo, &RacerInfo::m_handlingBonus);
}

unsigned char Racer::IsSpeedStatModified() const
{
	return IsStatModified(GameDatabase::m_pRacerParams->m_statOverride.m_speed, m_pRacerInfo, &RacerInfo::m_speedBonus);
}

unsigned char Racer::IsAllstarStatModified() const
{
	return IsStatModified(GameDatabase::m_pRacerParams->m_statOverride.m_allStar, m_pRacerInfo, &RacerInfo::m_allStarBonus);
}

unsigned char Racer::IsAccelStatModified() const
{
	return IsStatModified(GameDatabase::m_pRacerParams->m_statOverride.m_acceleration, m_pRacerInfo, &RacerInfo::m_accelerationBonus);
}

unsigned char Racer::IsBoostStatModified() const
{
	return IsStatModified(GameDatabase::m_pRacerParams->m_statOverride.m_boost, m_pRacerInfo, &RacerInfo::m_boostBonus);
}

int Racer::IsInRollingStart() const
{
	const StateBase* const state = m_stateMachine.m_pCurrent;
	if (state == 0)
	{
		return 0;
	}
	const StateID id = state->m_id;
	return id == StateID_BehaviourGrid || (id > StateID_BehaviourAIVersusPlaneStart && id <= StateID_BehaviourRollingStartPlane);
}

int Racer::IsInPreRaceState() const
{
	if (IsUnderAiControl())
	{
		return 1;
	}
	const StateBase* const state = m_stateMachine.m_pCurrent;
	switch (state != 0 ? state->m_id : StateID_None)
	{
	case StateID_BehaviourAICarBase:
	case StateID_BehaviourAICarTrack:
	case StateID_BehaviourAICarTrackLowLod:
	case StateID_BehaviourAICarArena:
	case StateID_BehaviourAIBoatBase:
	case StateID_BehaviourAIBoatTrackLowLod:
	case StateID_BehaviourAIBoatTrack:
	case StateID_BehaviourAIBoatArena:
	case StateID_BehaviourAIPlaneBase:
	case StateID_BehaviourAIPlaneTrackLowLod:
	case StateID_BehaviourAIPlaneTrack:
	case StateID_BehaviourAIPlaneArena:
	case StateID_BehaviourAIPlanePanza:
	case StateID_BehaviourAIPlaneNights:
	case StateID_BehaviourAIVersusCar:
	case StateID_BehaviourAIVersusCarStart:
	case StateID_BehaviourAIVersusBoat:
	case StateID_BehaviourAIVersusBoatStart:
	case StateID_BehaviourAIVersusPlane:
	case StateID_BehaviourAIVersusPlaneStart:
	case StateID_BehaviourRollingStart:
	case StateID_BehaviourRollingStartBoat:
	case StateID_BehaviourRollingStartPlane:
		return 1;
	}
	return 0;
}

void Racer::SetOverrideWeaponLaunchDirection(unsigned int enabled, const SlSimdMath::SlVector4& direction)
{
	m_launchDirectionOverride = enabled;
	m_launchDirection = direction;
}

int Racer::GetOverrideWeaponLaunchDirection(SlSimdMath::SlVector4& direction)
{
	if (m_launchDirectionOverride != 0)
	{
		direction = m_launchDirection;
	}
	return m_launchDirectionOverride;
}

void Racer::SetRacerCoolDown(float time)
{
	m_coolDown = time;
}

int Racer::IsRacerCoolDownActive()
{
	return m_coolDown > 0.0f;
}

void Racer::SetRespotPosition(const SlSimdMath::SlMatrix4& transform, unsigned int snap)
{
	using namespace SlSimdMath;
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		m_respotGiven = 1;
		SlVec(transform.row[2]).Store(m_respotAxisB);
		Normalise3(SlVec(m_respotAxisB)).Store(m_respotAxisB);
		SlVec(transform.row[1]).Store(m_respotAxisA);
		Normalise3(SlVec(m_respotAxisA)).Store(m_respotAxisA);
		m_respotBlend = 1.0f;
		SlVec(transform.row[3]).Store(m_respotPosition);
		return;
	}
	m_lineTracker.m_respotPending = 0;
	SlVector4 position = transform.row[3];
	m_lineTracker.SetRespotPosition(position, snap);
}

float Racer::WrapAngle(float angle)
{
	if (kTwoPi <= angle)
	{
		do
		{
			angle -= kTwoPi;
		} while (kTwoPi <= angle);
	}
	if (angle < 0.0f)
	{
		do
		{
			angle += kTwoPi;
		} while (angle < 0.0f);
	}
	return angle;
}

void Racer::SetFlippyRotation(const SlSimdMath::SlVector4& rotation)
{
	const SlSimdMath::SlVector4& angles = rotation;
	m_stuntAngles.X() = WrapAngle(angles[0]);
	m_stuntAngles.Y() = WrapAngle(angles[1]);
	m_stuntAngles.Z() = WrapAngle(angles[2]);
}

float Racer::GetStuntDistanceRoll() const
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_stuntDistanceRoll;
	case eDriveMode_Plane:
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_stuntDistanceRoll;
	case eDriveMode_Boat:
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_stuntDistanceRoll;
	}
	return 0.0f;
}

float Racer::GetStuntTimeRemaining() const
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_stuntTimeRemaining;
	case eDriveMode_Plane:
		return static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_stuntTimeRemaining;
	case eDriveMode_Boat:
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_stuntTimeRemaining;
	}
	return 0.0f;
}

void Racer::BlendVisualMatrix(const SlSimdMath::SlMatrix4& matrix, float time)
{
	m_hitFadeLeft = time;
	const float m00 = matrix.row[0].X(), m01 = matrix.row[0].Y(), m02 = matrix.row[0].Z();
	const float m10 = matrix.row[1].X(), m11 = matrix.row[1].Y(), m12 = matrix.row[1].Z();
	const float m20 = matrix.row[2].X(), m21 = matrix.row[2].Y(), m22 = matrix.row[2].Z();
	float x, y, z, w;
	const float trace = m00 + m11 + m22;
	if (trace > 0.0f)
	{
		const float s = sqrtf(trace + 1.0f);
		const float f = 0.5f / s;
		x = f * (m12 - m21);
		y = (m20 - m02) * f;
		z = (m01 - m10) * f;
		w = 0.5f * s;
	}
	else if (m00 > m11 && m00 > m22)
	{
		const float s = sqrtf(1.0f + m00 - m11 - m22);
		const float f = 0.5f / s;
		x = s * 0.5f;
		y = f * (m10 + m01);
		z = (m02 + m20) * f;
		w = (m12 - m21) * f;
	}
	else if (m11 > m22)
	{
		const float s = sqrtf(1.0f + m11 - m00 - m22);
		const float f = 0.5f / s;
		x = f * (m10 + m01);
		y = s * 0.5f;
		z = (m21 + m12) * f;
		w = (m20 - m02) * f;
	}
	else
	{
		const float s = sqrtf(1.0f + m22 - m00 - m11);
		const float f = 0.5f / s;
		x = f * (m02 + m20);
		y = (m21 + m12) * f;
		z = s * 0.5f;
		w = (m01 - m10) * f;
	}
	m_hitFadeTime = time;
	m_visualBlendStart.X() = x;
	m_visualBlendStart.Y() = y;
	m_visualBlendStart.Z() = z;
	m_visualBlendStart.W() = w;
}

// the time to cover "distance" from "speed" under the racer's acceleration; FLT_MAX
// when it is never covered
float Racer::GetApproxTimeToCoverDistance(float distance, float speed)
{
	float time = FLT_MAX;
	const float half = m_accelHistory.m_average * 0.5f;
	const float discriminant = speed * speed - half * 4.0f * -distance;
	if (discriminant >= 0.0f)
	{
		time = (sqrtf(discriminant) - speed) / (half + half);
	}
	return time;
}

void Racer::RemoveAttachedWeapons(unsigned int kill)
{
	WeaponObject* const weapon = RaceHandler::m_pWorld->m_pWeaponManager->FindExistingWeapon(this, kWPN_BLAST);
	if (weapon != 0)
	{
		weapon->SetKill(kill);
	}
}

// the respot state machine is in the respot (teleport) state; with the check, also before
// its third stage
int Racer::IsInTeleportState(unsigned int check) const
{
	const StateBase* const current = m_respotStateMachine.m_pCurrent;
	int teleporting = 0;
	if (current != 0 && current->m_id == StateID_BehaviourRespot)
	{
		teleporting = 1;
		if (check != 0)
		{
			teleporting = static_cast<const BehaviourRespot*>(current)->m_subState <= 2;
		}
	}
	return teleporting;
}

// the racer's big icon: an override hash or its RacerInfo's icon for the costume
int Racer::GetBigIconHash()
{
	const int icon = m_icon;
	if (icon != 0)
	{
		return icon;
	}
	RacerInfo* const info = m_pRacerInfo;
	if (info == 0)
	{
		return 0;
	}
	return static_cast<int>(info->GetMiniMapIcon(m_driveMode));
}

// 0x006B56E0
void RacerSteerHistory::Add(float value, float time)
{
	m_values[m_next] = value;
	m_times[m_next] = time;
	++m_next;
	if (m_next >= kSteerHistory_Size)
	{
		m_next = 0;
	}
	if (m_count < kSteerHistory_Size)
	{
		++m_count;
	}
}

// 0x006B5740: the mean of the newest entries covering the given time
void RacerSteerHistory::GetAverage(float window, float* average)
{
	const unsigned int count = m_count;
	if (count == 0 || window < 0.0f)
	{
		*average = 0.0f;
		return;
	}
	float sum = 0.0f;
	unsigned int index = m_next - 1;
	if (m_next == 0)
	{
		index = count - 1;
	}
	unsigned int used = 0;
	// (NaN: the history is summed while the window is >= 0, so a NaN window sums none)
	for (unsigned int i = 0; i < count && window >= 0.0f && used < count; ++i)
	{
		sum = m_values[index] + sum;
		window = window - m_times[index];
		index = index != 0 ? index - 1 : count - 1;
		++used;
	}
	*average = sum / static_cast<float>(used);
}

// The hover setup's control scheme for the racer's user: scheme 6 with touch controls,
// otherwise scheme 5.
const RacerHoverSetup::ControlSchemeSetup* Racer::GetHandlingParams() const
{
	const RacerHoverSetup& hover = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_hoverSetup;
	::User* const user = m_pUser;
	if (user != 0 && user->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Touch)
	{
		return &hover.m_controlSchemes[6];
	}
	return &hover.m_controlSchemes[5];
}

// A racer never forces the novice flight markers.
int Racer::ForcesNoviceMarkers() const
{
	return 0;
}

int Racer::GetWaterProperties3(const SlSimdMath::SlVector4& point, WaterSurfaceProperties& properties)
{
	static const SlSimdMath::SlVector4 vDepth0 = SlSimdMath::SimdFloat(0.0f);  // 0x00BCF630, guard bit 0 of 0x00BCF640
	return GetWaterProperties(point, SlSimdMath::SimdFloatArg(vDepth0), properties);
}

int Racer::SetIsAlternateVersion(unsigned int alternate, unsigned int showEffect)
{
	// only NiGHTS and Reala have a second form
	const unsigned int racerHash = m_pRacerInfo->m_hash;
	if (racerHash != Hash("reala") && racerHash != Hash("nights"))
	{
		m_isAlternateVersion = 0;
		return 0;
	}

	const int currentModel = static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current;
	m_isAlternateVersion = alternate;

	unsigned int showDriver = 0;
	unsigned int showAlternate = 0;
	if (alternate == 1)
	{
		// the driver flies alone: every vehicle is hidden
		m_models[eVehicleType_Car].Disable(0, 1);
		m_models[eVehicleType_Boat].Disable(0, 1);
		m_models[eVehicleType_Plane].Disable(0, 1);
		m_models[eVehicleType_Transform].Disable(0, 1);
		if (m_pDriver == 0)
		{
			return 1;
		}
		m_pDriver->Disable(1, 0);
		showAlternate = 1;
		showDriver = 0;
	}
	else
	{
		m_models[currentModel].Enable(0, 1);
		if (m_pDriver == 0)
		{
			return 1;
		}
		m_pDriver->Disable(0, 1);
		showAlternate = 0;
		showDriver = 1;
	}
	m_pDriver->Enable(showDriver, showAlternate);

	if (showEffect != 0)
	{
		RacerEffects* const effects = static_cast<RacerEffects*>(m_services.GetService(ServiceHash_RACEREFFECTS));
		if (effects != 0)
		{
			effects->StartTransformEffect(eDriveMode_Car, eDriveMode_Boat);
		}
	}
	return 1;
}

void Racer::SetMyDriver(Driver* driver)
{
	m_pDriver = driver;
	if (driver != 0)
	{
		const eVehicleTypes model = static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_model;
		m_pDriver->LinkDriverAnimatorToVehicleAnimator(
			m_models[model].m_pAnimator);
	}
}

void Racer::UpdateVehiclePositions(const SlSimdMath::SlMatrix4& transform)
{
	const int index = static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current;
	VehicleModel* const model = &m_models[index];
	if (model->m_pEntity == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	SlMatrix4A placed;
	placed.r0 = transform.row[0];
	placed.r1 = transform.row[1];
	placed.r2 = transform.row[2];
	placed.r3 = transform.row[3];
	if (m_hitFade < 1.0f)
	{
		const float m00 = placed.r0.X(), m01 = placed.r0.Y(), m02 = placed.r0.Z();
		const float m10 = placed.r1.X(), m11 = placed.r1.Y(), m12 = placed.r1.Z();
		const float m20 = placed.r2.X(), m21 = placed.r2.Y(), m22 = placed.r2.Z();
		float qx, qy, qz, qw;
		const float trace = m11 + m00 + m22;
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f);
			const float f = 0.5f / s;
			qx = f * (m12 - m21);
			qy = (m20 - m02) * f;
			qz = (m01 - m10) * f;
			qw = 0.5f * s;
		}
		else if (m00 > m11 && m00 > m22)
		{
			const float s = sqrtf(m00 + 1.0f - m11 - m22);
			const float f = 0.5f / s;
			qx = 0.5f * s;
			qy = f * (m10 + m01);
			qz = (m20 + m02) * f;
			qw = (m12 - m21) * f;
		}
		else if (m11 > m22)
		{
			const float s = sqrtf(m11 + 1.0f - m00 - m22);
			const float f = 0.5f / s;
			qx = f * (m10 + m01);
			qy = 0.5f * s;
			qz = (m21 + m12) * f;
			qw = (m20 - m02) * f;
		}
		else
		{
			const float s = sqrtf(m22 + 1.0f - m00 - m11);
			const float f = 0.5f / s;
			qx = f * (m20 + m02);
			qy = (m21 + m12) * f;
			qz = 0.5f * s;
			qw = (m01 - m10) * f;
		}
		const SlVec target = SlVec(qx, qy, qz, qw);
		SlVec start = SlVec(m_visualBlendStart);
		const float t = m_hitFade;
		float cosine = Dot4(start, target).X();
		if (!(0.0f <= cosine))
		{
			cosine = -cosine;
			start = SlVec::Zero() - start;
		}
		float to;
		float from;
		if (cosine < static_cast<double>(kSlerpLimit))
		{
			const float angle = acosf(cosine);
			const float inverse = 1.0f / sinf(angle);
			from = sinf((1.0f - t) * angle) * inverse;
			to = sinf(angle * t) * inverse;
		}
		else
		{
			from = 1.0f - t;
			to = t;
		}
		const SlVector4 blended = SlVec::Splat(to) * target + SlVec::Splat(from) * start;
		QuaternionStoreRows(blended, placed.AsMatrix4());
	}
	SlMatrix4A stunt;
	GetStuntMatrix(stunt.AsMatrix4());
	SlVector4 pivot;
	model->GetPivotOffset(pivot);
	const SlVec px = SplatX(SlVec(pivot));
	const SlVec py = SplatY(SlVec(pivot));
	const SlVec pz = SplatZ(SlVec(pivot));
	const SlVec p0 = SlVec(placed.r0);
	const SlVec p1 = SlVec(placed.r1);
	const SlVec p2 = SlVec(placed.r2);
	const SlVec p3 = p0 * px + p1 * py + p2 * pz + SlVec(placed.r3);
	const SlVec t1 = (SplatX(SlVec(stunt.r1)) * p0 + SplatZ(SlVec(stunt.r1)) * p2) + (SplatY(SlVec(stunt.r1)) * p1 + SplatW(SlVec(stunt.r1)) * p3);
	const SlVec t2 = (SplatX(SlVec(stunt.r2)) * p0 + SplatZ(SlVec(stunt.r2)) * p2) + (SplatY(SlVec(stunt.r2)) * p1 + SplatW(SlVec(stunt.r2)) * p3);
	const SlVec t3 = (SplatX(SlVec(stunt.r3)) * p0 + SplatZ(SlVec(stunt.r3)) * p2) + (SplatY(SlVec(stunt.r3)) * p1 + SplatW(SlVec(stunt.r3)) * p3);
	const SlVec t0 = (SplatX(SlVec(stunt.r0)) * p0 + SplatZ(SlVec(stunt.r0)) * p2) + (SplatY(SlVec(stunt.r0)) * p1 + SplatW(SlVec(stunt.r0)) * p3);
	const SlVec t3b = t3 - (t0 * px + t1 * py + t2 * pz);
	const float scale = m_modelScale;
	const SlVec s0 = SlVec(scale, 0.0f, 0.0f, 0.0f);
	const SlVec s1 = SlVec(0.0f, scale, 0.0f, 0.0f);
	const SlVec s2 = SlVec(0.0f, 0.0f, scale, 0.0f);
	const SlVec s3 = SlVec(cWAxis);
	SlMatrix4A final;
	((SplatY(s0) * t1 + SplatW(s0) * t3b) + (SplatZ(s0) * t2 + SplatX(s0) * t0)).Store(final.r0);
	((SplatY(s1) * t1 + SplatW(s1) * t3b) + (SplatZ(s1) * t2 + SplatX(s1) * t0)).Store(final.r1);
	((SplatY(s2) * t1 + SplatW(s2) * t3b) + (SplatZ(s2) * t2 + SplatX(s2) * t0)).Store(final.r2);
	((SplatY(s3) * t1 + SplatW(s3) * t3b) + (SplatZ(s3) * t2 + SplatX(s3) * t0)).Store(final.r3);
	VehicleScalingService* const scaling = static_cast<VehicleScalingService*>(m_services.GetService(ServiceHash_VEHICLESCALINGSERVICE));
	if (scaling != 0)
	{
		scaling->ApplyScale(final.AsMatrix4());
	}
	if (m_driveMode == eDriveMode_Car)
	{
		CarPhysics* body = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody);
		const CarInAir* const contact = body->m_pInAir;
		if (0.0f < contact->m_groundTimer || contact->m_airTime == 0.0f)
		{
			const CarWeightTransfer* const geometry = body->m_pWeightTransfer;
			const float inverseWheelBase = 0.0f < geometry->m_wheelBase ? 1.0f / geometry->m_wheelBase : 0.0f;
			const float inverseTrack = 0.0f < geometry->m_track ? 1.0f / geometry->m_track : 0.0f;
			const CarWheel* const w0 = body->m_pWheels[0];
			const CarWheel* const w1 = body->m_pWheels[1];
			const CarWheel* const w2 = body->m_pWheels[2];
			const CarWheel* const w3 = body->m_pWheels[3];
			const float rollFront = atanf((w1->m_surfaceHeight - w0->m_surfaceHeight) * inverseTrack);
			const float rollRear = atanf((w3->m_surfaceHeight - w2->m_surfaceHeight) * inverseTrack);
			const float pitchRight = atanf((w1->m_surfaceHeight - w3->m_surfaceHeight) * inverseWheelBase);
			const float pitchLeft = atanf((w0->m_surfaceHeight - w2->m_surfaceHeight) * inverseWheelBase);
			body = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody);
			const float average = (body->m_pWheels[1]->m_surfaceHeight + body->m_pWheels[0]->m_surfaceHeight +
				body->m_pWheels[3]->m_surfaceHeight + body->m_pWheels[2]->m_surfaceHeight) * 0.25f;
			const unsigned int surface = GetSurfaceFlags();
			const RacerParamsBumpySurfaces& bumps = GameDatabase::m_pRacerParams->m_bumpySurfaces;
			float lean = 1.0f;
			if ((surface & CollisionMaterial_BumpyLight) != 0 || bumps.m_light.m_force != 0)
			{
				lean = bumps.m_light.m_bodyVisualMul;
			}
			if ((surface & CollisionMaterial_BumpyMedium) != 0 || bumps.m_medium.m_force != 0)
			{
				lean = bumps.m_medium.m_bodyVisualMul;
			}
			if ((surface & CollisionMaterial_BumpyHeavy) != 0 || bumps.m_heavy.m_force != 0)
			{
				lean = bumps.m_heavy.m_bodyVisualMul;
			}
			const float lift = lean * average;
			const float halfPitch = (pitchLeft + pitchRight) * 0.25f * lean;
			const float halfRoll = (rollRear + rollFront) * 0.25f * lean;
			const float cosRoll = cosf(halfRoll);
			const float cosPitch = cosf(halfPitch);
			const float sinRoll = sinf(halfRoll);
			const float sinPitch = sinf(halfPitch);
			const SlVector4 tilt = Normalise4(SlVec(sinPitch * cosRoll, sinPitch * sinRoll, sinRoll * cosPitch, cosRoll * cosPitch));
			SlVec l0, l1, l2;
			QuaternionRows(tilt, l0, l1, l2);
			const SlVec l3 = SlVec(0.0f, lift, 0.0f, 0.0f) + SlVec(cWAxis);
			const SlVec f0 = SlVec(final.r0);
			const SlVec f1 = SlVec(final.r1);
			const SlVec f2 = SlVec(final.r2);
			const SlVec f3 = SlVec(final.r3);
			const SlVec n1 = (SplatX(l1) * f0 + SplatZ(l1) * f2) + (SplatY(l1) * f1 + SplatW(l1) * f3);
			const SlVec n2 = (SplatX(l2) * f0 + SplatZ(l2) * f2) + (SplatY(l2) * f1 + SplatW(l2) * f3);
			const SlVec n3 = (SplatX(l3) * f0 + SplatZ(l3) * f2) + (SplatY(l3) * f1 + SplatW(l3) * f3);
			const SlVec n0 = (SplatX(l0) * f0 + SplatZ(l0) * f2) + (SplatY(l0) * f1 + SplatW(l0) * f3);
			n0.Store(final.r0);
			n1.Store(final.r1);
			n2.Store(final.r2);
			n3.Store(final.r3);
		}
	}
	if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		const AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
		if (power != 0)
		{
			power->ApplyModelOffset(final.AsMatrix4());
		}
	}
	model->SetTransform(final.AsMatrix4());
}

void Racer::ResetAtTransform(const SlSimdMath::SlVector4& position, const SlSimdMath::SlMatrix4& matrix, unsigned int flags, unsigned int validate,
	unsigned int keepBarrelRoll, unsigned int keepBoost)
{
	m_lineTracker.UpdatePosition(position, 0);
	RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD));
	if (handOfGod != 0)
	{
		handOfGod->Reset();
	}
	for (int vehicle = 0; vehicle < 4; ++vehicle)
	{
		SlBarrelRoll saved(GetPhysicsBody());
		if (keepBarrelRoll != 0)
		{
			if (vehicle == eDriveMode_Car)
			{
				saved.CopyFrom(&static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll);
			}
			else if (vehicle == eDriveMode_Boat)
			{
				saved.CopyFrom(&static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll);
			}
			else if (vehicle == eDriveMode_Plane)
			{
				saved.CopyFrom(&static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll);
			}
		}
		m_models[vehicle].ResetAtTransform(position, matrix, flags, validate);
		if (keepBarrelRoll != 0)
		{
			if (vehicle == eDriveMode_Car)
			{
				static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.CopyFrom(&saved);
			}
			else if (vehicle == eDriveMode_Boat)
			{
				static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.CopyFrom(&saved);
			}
			else if (vehicle == eDriveMode_Plane)
			{
				static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.CopyFrom(&saved);
			}
		}
	}
	RacerNavMarker* const marker = static_cast<RacerNavMarker*>(m_services.GetService(ServiceHash_RACERNAVMARKER));
	if (marker != 0)
	{
		marker->Reset();
	}
	if (keepBoost == 0)
	{
		DriftBoostService* const drift = static_cast<DriftBoostService*>(m_services.GetService(ServiceHash_DRIFTBOOSTSERVICE));
		if (drift != 0)
		{
			drift->Reset();
		}
	}
	if (keepBarrelRoll == 0)
	{
		RacerStunt* const stunt = static_cast<RacerStunt*>(m_services.GetService(ServiceHash_RACERSTUNT));
		if (stunt != 0)
		{
			stunt->InvalidateStunt(1, 1);
		}
	}
	if (keepBoost == 0)
	{
		BoostService* const boost = static_cast<BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
		if (boost != 0)
		{
			boost->Reset();
		}
	}
	// the identity rotation (no turn about y)
	SlSimdMath::QuaternionAxisAngle(SlSimdMath::SlVec(g_SlVector4_YAxis), 0.0f * 0.5f).Store(m_visualBlendStart);
	m_hitFadeLeft = 0.0f;
	m_hitFadeTime = 0.0f;
	m_hitFade = 1.0f;
	m_stuntRollTrim = 0.0f;
	m_stuntPitchTrim = 0.0f;
	m_pGameCamera->Reset();
	// uncapped (not in the original game): the racer and its camera are drawn at the new place at once
	++SeTickRate::g_statRespots;
	SeWindowManager_SnapTree(m_pNode.Get());
	SeWindowManager_SnapCameraNode(m_pGameCamera->m_pCameraNode.Get());
	RacerCollisionResponsePlane* const response = m_models[eVehicleType_Plane].m_pListener->GetPlaneResponse();
	if (response == 0)
	{
		return;
	}
	const SlSimdMath::SlVector4* up;
	const int mode = m_driveMode;
	switch (mode)
	{
	case eDriveMode_Plane:
		up = &static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_trackFrame.row[1];
		break;
	case eDriveMode_Boat:
	{
		up = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_waterSurface.m_found == 0 ? &g_SlVector4_YAxis
			: &static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_waterSurface.m_normal;
		break;
	}
	default:
		up = &static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_trackUp;
		break;
	}
	response->m_hover.InitialiseForUse(*up);
}

static void Racer_StepServices(Racer* racer, float dt);
static int Racer_StuntTestRead(Racer* racer, int side);

void Racer::OnPreIntegrate(float deltaTime)
{
	// the current model's collision listener
	VehicleModel* model;
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
		model = &m_models[eVehicleType_Plane];
		break;
	case eDriveMode_Boat:
		model = &m_models[eVehicleType_Boat];
		break;
	default:
		model = &m_models[eVehicleType_Car];
		break;
	}
	if (model != 0 && model->m_pListener != 0)
	{
		model->m_pListener->OnPreIntegrate(deltaTime);
	}
	m_services.UpdateServicesPreIntegrate(deltaTime);
}

void Racer::InitialiseTransform(int transformHash)
{
	const unsigned int hash = static_cast<unsigned int>(transformHash);
	if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
		if (power == 0)
		{
			return;
		}
		switch (hash)
		{
		case HASH_TransformCar:
			power->SetCurrentDriveMode(eDriveMode_Car);
			break;
		case HASH_TransformPlane:
		{
			power->SetCurrentDriveMode(eDriveMode_Plane);
			break;
		}
		case HASH_TransformBoat:
			power->SetCurrentDriveMode(eDriveMode_Boat);
			break;
		}
		return;
	}
	switch (hash)
	{
	case HASH_TransformCar:
		if (m_driveMode != eDriveMode_Car)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\Racer.cpp", 2297);
			SlDebugPrintf(SlDebugLevel_Info, " TransformCar");
			m_pendingEvents |= eRacerEvent_TransformCar;
			if (static_cast<int>(m_view) >= 0)
			{
				::MessageManager::Send(MSG_TRANSFORM_CAR, this, 0, 16, 1);
			}
		}
		break;
	case HASH_TransformPlane:
	{
		if (m_driveMode != eDriveMode_Plane)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\Racer.cpp", 2310);
			SlDebugPrintf(SlDebugLevel_Info, " TransformPlane");
			m_pendingEvents |= eRacerEvent_TransformPlane;
			if (static_cast<int>(m_view) >= 0)
			{
				::MessageManager::Send(MSG_TRANSFORM_PLANE, this, 0, 16, 1);
			}
		}
		break;
	}
	case HASH_TransformBoat:
		if (m_driveMode != eDriveMode_Boat)
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Libraries\\Race\\Source\\Racer.cpp", 2323);
			SlDebugPrintf(SlDebugLevel_Info, " TransformBoat");
			m_pendingEvents |= eRacerEvent_TransformBoat;
			if (static_cast<int>(m_view) >= 0)
			{
				::MessageManager::Send(MSG_TRANSFORM_BOAT, this, 0, 16, 1);
			}
		}
		break;
	}
}

void Racer::DoRespot(const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& forward,
	const SlSimdMath::SlVector4& up, float speed, bool snap, unsigned int type, int line,
	unsigned int reason)
{
	if (IsRemotePlayer())
	{
		return;
	}
	RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD));
	if (handOfGod != 0)
	{
		handOfGod->Reset();
	}
	if (g_AnimSequence.m_entered == 0)
	{
		SendNetMessage_Respot(position, forward, up, speed, snap, type, line, reason);
	}
}

int Racer::GetTransformState()
{
	if (m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE) == 0)
	{
		return 0;
	}
	return static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_state;
}

int Racer::GetTransformVehicleType()
{
	if (m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE) != 0)
	{
		return static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_targetVehicle;
	}
	return 0;
}

void Racer::HandleTransformEvents()
{
	if ((m_statusController.m_activeStatusMask & status_Eliminated) != 0)
	{
		m_pendingEvents &= ~eRacerEvent_TransformAll;
		return;
	}
	if (static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_state != RacerTransformState_Idle)
	{
		return;
	}
	const unsigned int requests = m_pendingEvents;
	int mode = -1;
	if ((requests & eRacerEvent_TransformBoat) != 0)
	{
		mode = eDriveMode_Boat;
	}
	else if ((requests & eRacerEvent_TransformPlane) != 0)
	{
		mode = eDriveMode_Plane;
	}
	else if ((requests & eRacerEvent_TransformCar) != 0)
	{
		mode = eDriveMode_Car;
	}
	if (mode >= 0)
	{
		static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->StartVehicleTransform(static_cast<eDriveMode>(mode), 1, 0);
	}
	m_pendingEvents &= ~eRacerEvent_TransformAll;
}

void Racer::ForceVehicleTransform(eDriveMode mode, unsigned int flags)
{
	static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->StartVehicleTransform(mode, flags, 1);
}

void Racer::AnimViewerSwitchVehicle(eVehicleTypes type)
{
	// only in the animation viewer event
	if (g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer)
	{
		static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->AnimViewerSwitchVehicle(type);
	}
}

const SlSimdMath::SlVector4& Racer::GetPhysPosition() const
{
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
		return m_models[eVehicleType_Plane].m_pBody->m_shapeTransform.row[3];
	case eDriveMode_Boat:
		return m_models[eVehicleType_Boat].m_pBody->m_shapeTransform.row[3];
	default:
		return m_models[eVehicleType_Car].m_pBody->m_shapeTransform.row[3];
	}
}

const SlSimdMath::SlVector4* Racer::GetPhysHeading() const
{
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
		return &m_models[eVehicleType_Plane].m_pBody->m_shapeTransform.row[2];
	case eDriveMode_Boat:
		return &m_models[eVehicleType_Boat].m_pBody->m_shapeTransform.row[2];
	default:
		return &m_models[eVehicleType_Car].m_pBody->m_shapeTransform.row[2];
	}
}

// Guessed: ResolveVehicleIndex, ModelFor (the four drive-mode getters share them; the original's names are unknown).
static inline int ResolveVehicleIndex(ServiceList& services, eVehicleTypes type)
{
	int index = static_cast<int>(type);
	if (index == eVehicleType_Current)
	{
		const RacerTransformService* const transform = static_cast<RacerTransformService*>(services.GetService(ServiceHash_RACERTRANSFORMSERVICE));
		if (transform != 0)
		{
			index = transform->m_current;
		}
	}
	return index;
}

static inline VehicleModel& ModelFor(VehicleModel* models, int index)
{
	switch (index)
	{
	case eVehicleType_Plane:
		return models[eVehicleType_Plane];
	case eVehicleType_Boat:
		return models[eVehicleType_Boat];
	case eVehicleType_Transform:
		return models[eVehicleType_Transform];
	default:
		return models[eVehicleType_Car];
	}
}

SeInstanceTransformNode* Racer::GetEntity(eVehicleTypes type)
{
	return ModelFor(m_models, ResolveVehicleIndex(m_services, type)).m_pEntity.Get();
}

SeInstanceTransformNode* Racer::GetVehicleBodyLocator(eVehicleTypes type)
{
	return ModelFor(m_models, ResolveVehicleIndex(m_services, type)).m_pBodyLocator.Get();
}

SeInstanceTransformNode* Racer::GetAttachNode(eVehicleTypes type)
{
	return ModelFor(m_models, ResolveVehicleIndex(m_services, type)).m_pTransformNode.Get();
}

Animator* Racer::GetVehicleAnimator()
{
	return ModelFor(m_models, static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current).m_pAnimator;
}

SlSimdMath::SlVector4 Racer::GetLinVelocity()
{
	SlSimdMath::SlVector4 velocity;
	velocity = SlSimdMath::SlVec(SlSimdMath::cZero);
	const SlBody* const body = GetPhysicsBody();
	if (body != 0)
	{
		const SlSimdMath::SlVec linear(body->m_velocity.m_linear);
		velocity = SlSimdMath::SlVec(linear.X(), linear.Y(), linear.Z(), 0.0f);
	}
	return velocity;
}

void Racer::RequestBoost(BoostType type, unsigned int level, float duration, unsigned int flags, float scale)
{
	BoostService* const service = static_cast<BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
	if (service != 0)
	{
		service->RequestBoost(type, level, duration, flags, scale);
	}
}

int Racer::IsHoldingDrift() const
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		const CarArcadeDrift* const drift = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift;
		if (static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state >= 2 &&
			static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state <= 4 && drift->m_driftPhase == 0)
		{
			return 1;
		}
	}
	if (mode == eDriveMode_Boat)
	{
		const int state = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pDrift->m_state;
		if (state == BoatDriftState_Entering || state == BoatDriftState_Sliding)
		{
			return 1;
		}
	}
	if (mode == eDriveMode_Plane)
	{
		const int state = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_drift.m_state;
		if (state == AeroplaneDriftState_Entering || state == AeroplaneDriftState_Drifting)
		{
			return 1;
		}
	}
	return 0;
}

float Racer::GetVehicleSpeedMps() const
{
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		return static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_speed;
	case eDriveMode_Plane:
		return SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_velocity.m_linear))).X();
	case eDriveMode_Boat:
		return static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_speed;
	}
	return 0.0f;
}

// Guessed: CompressNetInput (the eight HandleInput* functions share it; the original's name is unknown).
static inline void CompressNetInput(const Racer& racer, RacerNetworkService* const net, int control, float value)
{
	if (net != 0 && !racer.IsRemotePlayer())
	{
		RacerNetInputChannel& channel = net->m_inputs[control];
		channel.m_code = SumoNet::NetFloatCompress(channel.m_bits, value, static_cast<float>(channel.m_minimum),
			static_cast<float>(channel.m_maximum));
	}
}

void Racer::HandleInputAccel(float accel)
{
	if (accel > kInputDeadZone)
	{
		m_idleTimer = 0.0f;
	}
	if (m_enabled == 0 || m_accelLockout > 0.0f)
	{
		accel = 0.0f;
	}
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_Accel, accel);
	float assist = 0.0f;
	const BoostService* const boost = static_cast<const BoostService*>(m_services.GetService(ServiceHash_BOOSTSERVICE));
	if (boost != 0 && boost->m_boostLevel != 0)
	{
		const float topSpeed = static_cast<float>(m_topSpeed * kMphToMetresPerSecond);
		if (topSpeed > 0.0f)
		{
			const float fraction = GetVehicleSpeedMps() / topSpeed;
			if (fraction < g_pBoostSystemSetup->m_assistCutOff)
			{
				assist = 1.0f;
			}
		}
	}
	const int mode = m_driveMode;
	switch (mode)
	{
	case eDriveMode_Car:
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_throttleTarget = accel < 0.0f ? 0.0f : (accel > 1.0f ? 1.0f : accel);
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_throttleAssist = assist;
		break;
	case eDriveMode_Plane:
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_throttle = accel < 0.0f ? 0.0f : (accel > 1.0f ? 1.0f : accel);
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_throttleAssist = assist;
		break;
	}
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetThrottle(accel);
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->m_throttleAssist = assist;
		break;
	}
}

void Racer::HandleInputBrake(float brake)
{
	if (brake > kInputDeadZone)
	{
		m_idleTimer = 0.0f;
	}
	if (m_enabled == 0)
	{
		brake = 0.0f;
	}
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_Brake, brake);
	const int mode = m_driveMode;
	switch (mode)
	{
	case eDriveMode_Car:
		if (static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state >= 2 &&
			static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state <= 4)
		{
			brake = 0.0f;
		}
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_brakeTarget = brake < 0.0f ? 0.0f : (brake > 1.0f ? 1.0f : brake);
		break;
	case eDriveMode_Plane:
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_brake = brake < 0.0f ? 0.0f : (brake > 1.0f ? 1.0f : brake);
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_brakeScale = m_brakeScale;
		break;
	}
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetBrake(brake);
		break;
	}
}

void Racer::HandleInputPitch(float pitch)
{
	if (fabsf(pitch) > 0.05f)
	{
		m_idleTimer = 0.0f;
	}
	const int flip = m_controlFlip;
	if (flip > -1 && flip != 0)
	{
		pitch = -pitch;
	}
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_Pitch, pitch);

	if (m_driveMode == eDriveMode_Boat)
	{
		float clamped = pitch;
		if (pitch < -1.0f)
		{
			clamped = -1.0f;
		}
		else if (pitch > 1.0f)
		{
			clamped = 1.0f;
		}
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->m_pitch = clamped;
	}
}

void Racer::HandleInputSteer(float steer, unsigned int steerMode)
{
	if (fabsf(steer) > kInputDeadZone)
	{
		m_idleTimer = 0.0f;
	}
	const int flip = m_controlFlip;
	if (m_reverseSteering != 0 || (flip > -1 && flip != 1))
	{
		steer = -steer;
	}
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_Steer, steer);
	const int mode = m_driveMode;
	switch (mode)
	{
	case eDriveMode_Car:
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->SetSteer(steer);
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_steerMode = steerMode;
		break;
	case eDriveMode_Plane:
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_steerMode = steerMode;
		break;
	}
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->SetSteer(steer);
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->m_steerMode = steerMode;
		break;
	}
}

void Racer::HandleInputReverse(float reverse)
{
	if (m_enabled == 0)
	{
		reverse = 0.0f;
	}
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_Reverse, reverse);

	if (m_driveMode == eDriveMode_Car)
	{
		if (static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state >= 2 &&
			static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_state <= 4)
		{
			reverse = 0.0f;
		}
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_reverse = reverse < 0.0f ? 0.0f : (reverse > 1.0f ? 1.0f : reverse);
	}
}

void Racer::HandleInputDrift(float drift)
{
	if (drift > 0.05f)
	{
		m_idleTimer = 0.0f;
	}
	if (m_enableDrift == 0)
	{
		drift = 0.0f;
	}
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_Drift, drift);

	switch (m_driveMode)
	{
	case eDriveMode_Car:
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_drift = drift < 0.0f ? 0.0f : (drift > 1.0f ? 1.0f : drift);
		break;
	case eDriveMode_Plane:
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_drift = drift < 0.0f ? 0.0f : (drift > 1.0f ? 1.0f : drift);
		break;
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->m_drift = drift < 0.0f ? 0.0f : (drift > 1.0f ? 1.0f : drift);
		break;
	}
}

void Racer::HandleInputHandBrake(float handBrake)
{
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_HandBrake, handBrake);
	if (m_driveMode == eDriveMode_Car)
	{
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_handbrake = handBrake < 0.0f ? 0.0f : (handBrake > 1.0f ? 1.0f : handBrake);
	}
}

void Racer::HandleInputClutch(float clutch)
{
	CompressNetInput(*this, m_pNetworkService, RacerNetworkService::kControl_Clutch, clutch);
	if (m_driveMode == eDriveMode_Car)
	{
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pControls->m_clutch = clutch < 0.0f ? 0.0f : (clutch > 1.0f ? 1.0f : clutch);
	}
}

// A score change: the racer's score moves by the amount, but never goes below zero.
void Racer::OnNetMessage_Score(int racerIndex, int amount)
{
	if (RaceHandler::m_ppCar == 0 || racerIndex < 0 || racerIndex >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[racerIndex] == 0)
	{
		return;
	}
	RacerStats* const stats = RaceHandler::m_ppCar[racerIndex]->m_pRacerStats;
	if (stats == 0)
	{
		return;
	}
	const float score = static_cast<float>(stats->m_score + amount);
	stats->m_score = static_cast<int>(score > 0.0f ? score : 0.0f);
}

// A weapon effect another machine applied to this racer: the message is unpacked and
// nothing is done with it.
void Racer::OnNetMessage_WeaponEffect(NetMessage_WeaponEffect* message)
{
	status_type type;
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVector4 velocity;
	unsigned int effectFlag;
	SlowdownSeverity severity;
	message->GetEffectParameters(type, position, velocity, effectFlag, severity);
}

void Racer::OnNetMessage_EnableAllStar()
{
	AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
	if (allStar != 0)
	{
		allStar->Enable();
	}
}

void Racer::OnNetMessage_StartAllStar()
{
	AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
	if (allStar != 0)
	{
		allStar->Start();
	}
}

void Racer::OnNetMessage_CameoHitRacer()
{
	SlowdownSeverity severity;
	severity.m_value = SlowdownSeverity::kSeverity_Medium;
	WeaponObject::ApplyFullWeaponEffect(this, status_SpinOut, severity, GetPhysPosition(), GetPhysPosition(), 0, 0);
}

void Racer::RequestRespot(int reason, unsigned int a, unsigned int b)
{
	const StateBase* const current = m_respotStateMachine.m_pCurrent;
	if (current != 0 && current->m_id == StateID_BehaviourRespot && reason != RespotReason_OffTrack)
	{
		return;
	}
	if (RaceHandler::m_eRaceSituation <= eRaceSituation_Countdown)
	{
		return;
	}
	BehaviourRespot* const state = static_cast<BehaviourRespot*>(m_respotStateMachine.ReqGoto(StateID_BehaviourRespot));
	if (state != 0)
	{
		state->m_reason = reason;
		state->m_driveMode = a;
		state->m_point = b;
	}
	Message* const message = ::MessageManager::Send(MSG_RESPOT, 0, this, 0, 1);
	if (message != 0)
	{
		message->m_payload[0] = static_cast<unsigned int>(reason);
		message->m_payload[1] = a;
		message->m_payload[2] = b;
	}
}

void Racer::SendNetMessage_ChangeNavLine(Siff::NavData::NavRacingLine* line, int value)
{
	SumoNet::NetMessageManager* sender = 0;
	RaceNetMessageFactory* const factory = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageFactory;
	sender = RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_pMessageManager;
	if (factory == 0 || sender == 0 || line == 0)
	{
		return;
	}
	SumoNet::NetMessage* const message = factory->CreateMessage(RaceNetMessageFactory::kMessage_RacerChangeNavLine);
	if (message == 0)
	{
		return;
	}
	const int index = Siff::NavData::Navigation::s_pNavigation->GetRacingLineIndex(line);
	static_cast<NetMessage_ChangeNavLine*>(message)->SetNavLineIndex(index);
	static_cast<NetMessage_ChangeNavLine*>(message)->SetRacerIndex(m_index);
	static_cast<NetMessage_ChangeNavLine*>(message)->m_linePoint = value;
	RaceNetDebugPrintf("Sending racer change nav line message for racer %d (%d:%d)...\n", m_index, index, value);
	sender->SendMessage(message, 0);
}

void Racer::OnNetMessage_ChangeNavLine(NetMessage_ChangeNavLine* message)
{
	const int index = message->GetNavLineIndex();
	const int point = message->GetLinePoint();
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	// not in the original: the tests of the line and the point
	if (navigation == 0 || index < 0 || index >= static_cast<int>(navigation->m_lineCount))
	{
		return;
	}
	Siff::NavData::NavRacingLine* const line = &navigation->m_pRacingLines[index];
	if (point < 0 || point >= static_cast<int>(line->m_count))
	{
		return;
	}
	if (IsRemotePlayer())
	{
		RaceNetDebugPrintf("Setting net racing line for racer %d (%d:%d)..\n", m_index, index, point);
		m_lineTracker.SetFixedRacingLine(line, static_cast<unsigned int>(point), 1);
	}
	m_pNetRacingLine = line;
}

void Racer::OnNetMessage_PerformStunt(unsigned int direction)
{
	if (direction > eStuntDirection_Back)  // not in the original: the test (the stunt counts have one place for each direction)
	{
		return;
	}
	const int mode = m_driveMode;
	float time = 0.6f;
	if (mode == eDriveMode_Car)
	{
		time = GameDatabase::m_pRacerParams->m_stunt.m_stuntLengthCar;
	}
	if (mode == eDriveMode_Boat)
	{
		time = GameDatabase::m_pRacerParams->m_stunt.m_stuntLengthBoat;
	}
	if (mode == eDriveMode_Plane)
	{
		time = GameDatabase::m_pRacerParams->m_stunt.m_stuntLengthPlane;
	}
	StartStunt(direction, time, GameDatabase::m_pRacerParams->m_stunt.m_stuntRatioForNext);
}

float Racer::GetSlowdownStatMul() const
{
	const unsigned int level = GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_acceleration, m_pRacerInfo, &RacerInfo::m_accelerationBonus, &RacerInfo::m_acceleration);
	float mul = 1.0f;
	const eDriveMode mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		const RacerCarStatCurves& curves = GetHandlingStat() == kHandlingStat_Alternate
			? m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_carArenaCurves
			: m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_carRacingCurves;
		mul = curves.m_slowdown.GetValue(static_cast<float>(level));
	}
	else if (mode == eDriveMode_Boat)
	{
		const RacerBoatStatCurves& curves = GetHandlingStat() == kHandlingStat_Alternate
			? m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatArenaCurves
			: m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatRacingCurves;
		mul = curves.m_slowdown.GetValue(static_cast<float>(level));
	}
	else if (mode != eDriveMode_Plane)
	{
		const RacerPlaneStatCurves& curves = GetHandlingStat() == kHandlingStat_Alternate
			? m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_planeArenaCurves
			: m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_planeRacingCurves;
		mul = curves.m_slowdown.GetValue(static_cast<float>(level));
	}
	return mul;
}

void Racer::EstimateTimeToLanding(float)
{
	m_stuntTime = 0.0f;
	if (RacerHandOfGod::TestSurfaceVehicleInAir(*this) != 0)
	{
		NavRacingLineTracker* const tracker = &m_lineTracker;
		if (tracker != 0)
		{
			const SlSimdMath::SlVector4 velocity = GetLinVelocity();
			const SlSimdMath::SlVector4 gravity = SlSimdMath::SlVec(0.0f, -9.81f, 0.0f, 0.0f);  // 0x00A021F0
			m_stuntTime = tracker->EstimateTimeToLanding(velocity, gravity, 0.0f);
		}
	}
}

void Racer::PostRumbleEvent(kRumbleType type, int strength)
{
	const int control = m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		MotionFXRumble* const rumble = static_cast<MotionFXRumble*>(m_services.GetService(ServiceHash_MOTIONFX_RUMBLE));
		if (rumble != 0)
		{
			rumble->PostRumbleEvent(type, strength);
		}
	}
}

void Racer::HandleScoringMessage(int message, const SMS::MsgParam* params, unsigned int count)
{
	ScoringMoveService* const scoring = static_cast<ScoringMoveService*>(m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
	if (scoring != 0)
	{
		scoring->HandleMessage(message, params, count);
	}
}

void Racer::ForwardScoringMessage(int message, const SMS::MsgParam* params, unsigned int count)
{
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		if (RaceHandler::m_ppCar != 0 && i >= 0 && i < RaceHandler::m_iNumCarsInRace)
		{
			Racer* const racer = RaceHandler::m_ppCar[i];
			if (racer != 0)
			{
				ScoringMoveService* const scoring = static_cast<ScoringMoveService*>(racer->m_services.GetService(ServiceHash_SCORINGMOVESERVICE));
				if (scoring != 0)
				{
					scoring->HandleMessage(message, params, count);
				}
			}
		}
	}
}

void Racer::HandleShunt(uAnimFlags::eShuntDirection direction, uAnimFlags::eShuntSeverity severity)
{
	const int control = m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote)
	{
		return;
	}

	// the crowd reacts to the player being shunted
	switch (direction)
	{
	case uAnimFlags::eShuntDirection_Left:
	case uAnimFlags::eShuntDirection_Right:
		if (severity >= uAnimFlags::eShuntSeverity_Heavy)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlCollisionGlance, 128, 1000, true);
		}
		break;
	case uAnimFlags::eShuntDirection_Front:
		if (severity >= uAnimFlags::eShuntSeverity_Medium)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlCollisionSuddenStop, 128, 1000, true);
		}
		break;
	case uAnimFlags::eShuntDirection_Rear:
		if (severity >= uAnimFlags::eShuntSeverity_Light)
		{
			RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(GAMAE_PlCollisionOtherCar, 128, 1000, true);
		}
		break;
	default:
		break;
	}
}

void Racer::InvalidateCurrentStunt(unsigned int reason)
{
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car)
	{
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.InvalidateCurrentStunt();
	}
	else if (mode == eDriveMode_Boat)
	{
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.InvalidateCurrentStunt();
	}
	else if (mode == eDriveMode_Plane)
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.InvalidateCurrentStunt();
	}
	static_cast<RacerStunt*>(m_services.GetService(ServiceHash_RACERSTUNT))->InvalidateStunt(reason, 0);
	m_pNearMissPlane->Reset();
}

int Racer::GetAllStarDriveMode() const
{
	const AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
	if (allStar != 0)
	{
		return allStar->m_driveMode;
	}
	return eDriveMode_Any;
}

void Racer::SetAllStarDriveMode(eDriveMode driveMode)
{
	const ServiceList* const services =
		&m_services;

	AllStar::RacerAllStarPower* const allStarPower =
		static_cast<AllStar::RacerAllStarPower*>(services->GetService(ServiceHash_ALLSTARPOWER));
	if (allStarPower != 0)
	{
		allStarPower->SetCurrentDriveMode(driveMode);
	}
}

unsigned int Racer::IsInAllStarIntro() const
{
	const AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
	if (allStar != 0)
	{
		return allStar->m_state == AllStar::State_Intro;
	}
	return false;
}

int Racer::GetNumBoostLevels() const
{
	if (IsUnderAiControl())
	{
		return 5;
	}
	const StateBase* const current = m_stateMachine.m_pCurrent;
	const StateID state = current == 0 ? StateID_None : current->m_id;
	switch (state)
	{
	case StateID_BehaviourAICarBase: case StateID_BehaviourAICarTrack: case StateID_BehaviourAICarTrackLowLod: case StateID_BehaviourAICarArena: case StateID_BehaviourAIBoatBase: case StateID_BehaviourAIBoatTrackLowLod: case StateID_BehaviourAIBoatTrack:
	case StateID_BehaviourAIBoatArena: case StateID_BehaviourAIPlaneBase: case StateID_BehaviourAIPlaneTrackLowLod: case StateID_BehaviourAIPlaneTrack: case StateID_BehaviourAIPlaneArena: case StateID_BehaviourAIPlanePanza: case StateID_BehaviourAIPlaneNights:
	case StateID_BehaviourAIVersusCar: case StateID_BehaviourAIVersusCarStart: case StateID_BehaviourAIVersusBoat: case StateID_BehaviourAIVersusBoatStart: case StateID_BehaviourAIVersusPlane: case StateID_BehaviourAIVersusPlaneStart: case StateID_BehaviourRollingStart:
	case StateID_BehaviourRollingStartBoat: case StateID_BehaviourRollingStartPlane:
		return 5;
	default:
		break;
	}
	return static_cast<int>(GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_handling, m_pRacerInfo, &RacerInfo::m_handlingBonus, &RacerInfo::m_handling));
}

int Racer::TurnToTargetPoint(const SlSimdMath::SlVector4& target, float& angle, unsigned int vertical, unsigned int project)
{
	using namespace SlSimdMath;
	const SlAeroplane* const body = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody);
	const SlVec forward = SlVec(body->m_shapeTransform.row[2]);
	const int drifting = IsDrifting();
	const int swap = drifting != 0;
	SlVec side = SlVec(body->m_shapeTransform.row[swap]);
	SlVec up = SlVec(body->m_shapeTransform.row[1 - swap]);
	if (drifting != 0)
	{
		up = -GetDriftDirection() * up;
	}
	if (project != 0 && vertical != 0)
	{
		const SlVec axis = Normalise3(Cross3(SlVec(body->m_trackFrame.row[1]), forward));
		const SlVec t = SlVec(target);
		const SlVec flat = Normalise3(t - Dot3Splat(axis, t) * axis);
		const float facing = Dot3(flat, forward).X();
		float cosine = facing;
		if (cosine < -1.0f)
		{
			cosine = -1.0f;
		}
		else if (cosine > 1.0f)
		{
			cosine = 1.0f;
		}
		const float result = acosf(cosine);
		if (result > 0.0f)
		{
			const float sideSign = Dot3(flat, up).X() < 0.0f ? -1.0f : 1.0f;
			const float frontSign = facing < 0.0f ? -1.0f : 1.0f;
			angle = result * sideSign * frontSign;
			return 1;
		}
		return 0;
	}
	const SlVec direction = Normalise3(SlVec(target));
	SlVec flat = Cross3(side, Cross3(direction, side));
	if (vertical == 0)
	{
		flat = Cross3(up, Cross3(direction, up));
	}
	const SlVec unit = Normalise3(flat);
	float cosine = Dot3(unit, forward).X();
	if (cosine < -1.0f)
	{
		cosine = -1.0f;
	}
	else if (cosine > 1.0f)
	{
		cosine = 1.0f;
	}
	const float result = acosf(cosine);
	if (result > 0.0f)
	{
		SlVec product;
		if (vertical == 0)
		{
			product = unit * side;
		}
		else
		{
			product = unit * up;
		}
		const float along = Sum3(product).X();
		angle = result * (along < 0.0f ? -1.0f : 1.0f);
		return 1;
	}
	return 0;
}

int Racer::GetDriveMode(unsigned int allStarAware) const
{
	if (allStarAware != 0 && (m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		const AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
		if (allStar != 0)
		{
			return allStar->m_driveMode;
		}
		return eDriveMode_Any;
	}
	return m_driveMode;
}

// a running average of the speed change over the last 30 60 Hz ticks (a sample an update: 30 of them for each tick
// in a 60 Hz tick, so the window stays half a second).
void Racer::UpdateAccelerationHistory(float dt)
{
	if (dt == 0.0f)
	{
		return;
	}
	const float speed = GetVehicleSpeedMps();
	const unsigned int index = m_accelHistory.m_next;
	m_accelHistory.m_last = index;
	m_accelHistory.m_sum = m_accelHistory.m_sum - m_accelHistory.m_samples[index];
	m_accelHistory.m_samples[index] = (speed - m_accelHistory.m_speed) / dt;
	const float sum = m_accelHistory.m_samples[m_accelHistory.m_last] + m_accelHistory.m_sum;
	++m_accelHistory.m_next;
	m_accelHistory.m_sum = sum;
	const unsigned int count = SeTickRate::Ticks(30, SeTickRate::PartN(SeTickRate::kPart_Racer));
	m_accelHistory.m_average = sum / static_cast<float>(count);
	m_accelHistory.m_speed = speed;
	if (m_accelHistory.m_next >= count)
	{
		m_accelHistory.m_next = 0;
	}
}

float Racer::CalcTransformationPerc()
{
	float percentage = 1.0f;
	const Animator* const animator = m_models[eVehicleType_Transform].m_pAnimator;
	if (animator == 0)
	{
		return percentage;
	}
	const int current = animator->m_stateIndex;
	if (current < 0)
	{
		return percentage;
	}
	const AnimationState* const controller = animator->m_stack[current];
	if (controller->m_hash != HASH_AnimStateTransform)
	{
		return percentage;
	}
	for (int i = 0; i < controller->m_numStreams; ++i)
	{
		const AnimationControllerStream* const stream = controller->m_streamList[i];
		if (stream->GetAnimWeight() >= kFullWeight)
		{
			percentage = stream->GetAnimFraction();
			break;
		}
	}
	return percentage;
}

// hides a node in the given racer's viewport and shows it in every other active racer's (with
// "invert", the other way round): the render masks are the racers' viewport bits
void RacerHelpers::REC_DisableOnWindows(const SePtr<SeGraphNode>& node, const Racer* racer, unsigned int invert)
{
	if (node.Get() == 0 || racer == 0)
	{
		return;
	}
	unsigned int hide = 0;
	unsigned int show = 0;
	for (int i = 0; i < RaceHandler::m_iNumActiveRacers; ++i)
	{
		const Racer* const other = RaceHandler::GetCar(i);
		if (other == 0)
		{
			continue;
		}
		const unsigned int mask = other->m_renderMask;
		if (mask == 0)
		{
			continue;
		}
		if (invert == 0)
		{
			if (other != racer)
			{
				show |= mask;
			}
			else
			{
				hide |= mask;
			}
		}
		else if (other == racer)
		{
			show |= mask;
		}
		else
		{
			hide |= mask;
		}
	}
	node->ModifyRenderMask(show, hide, 1);
}

SlColour<0, 1, 2, 3> Racer::GetSlipStreamColour() const
{
	const RacerInfo* const record = m_pRacerInfo;
	SlColour<0, 1, 2, 3> colour(SlColourStatic<SlColourRGBA>::BLACK.m_packed);
	if (record != 0)
	{
		colour = record->m_colour;
	}
	return colour;
}

// every recorded steer gone
void RacerSteerHistory::Clear()
{
	memset(m_times, 0, sizeof(m_times));
	memset(m_values, 0, sizeof(m_values));
	m_next = 0;
	m_count = 0;
}

void Racer::ClearRecordedInputs()
{
	m_steerWindow = 0.0f;
	m_steerAverage = 0.0f;
	m_steerHistory.Clear();
}

// in the AI's control or in one of the AI states (name guessed)
inline int Racer::IsAIState() const
{
	if (IsUnderAiControl())
	{
		return 1;
	}
	const StateBase* const state = m_stateMachine.m_pCurrent;
	switch (state == 0 ? StateID_None : state->m_id)
	{
	case StateID_BehaviourAICarBase: case StateID_BehaviourAICarTrack: case StateID_BehaviourAICarTrackLowLod: case StateID_BehaviourAICarArena: case StateID_BehaviourAIBoatBase: case StateID_BehaviourAIBoatTrackLowLod: case StateID_BehaviourAIBoatTrack:
	case StateID_BehaviourAIBoatArena: case StateID_BehaviourAIPlaneBase: case StateID_BehaviourAIPlaneTrackLowLod: case StateID_BehaviourAIPlaneTrack: case StateID_BehaviourAIPlaneArena: case StateID_BehaviourAIPlanePanza: case StateID_BehaviourAIPlaneNights:
	case StateID_BehaviourAIVersusCar: case StateID_BehaviourAIVersusCarStart: case StateID_BehaviourAIVersusBoat: case StateID_BehaviourAIVersusBoatStart: case StateID_BehaviourAIVersusPlane: case StateID_BehaviourAIVersusPlaneStart: case StateID_BehaviourRollingStart:
	case StateID_BehaviourRollingStartBoat: case StateID_BehaviourRollingStartPlane:
		return 1;
	default:
		return 0;
	}
}

void Racer::UpdateCarSetupNoRollingRoad(unsigned int apply)
{
	static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_playerControlled = IsAIState() ? 0 : 1;
	if (GameDatabase::m_pRacerParams->m_statOverride.m_noSetupCurves == 0)
	{
		const int stat = GetHandlingStat();
		const RacerVehicleSetups* const data = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups;
		const CarSetup& base = data->m_carSetup;
		const RacerCarStatCurves* const set = stat == kHandlingStat_Alternate ? &data->m_carArenaCurves : &data->m_carRacingCurves;
		const float level = static_cast<float>(static_cast<unsigned int>(GetNumBoostLevels()));
		float curve[7];
		curve[0] = set->m_sideFrictionMul.GetValue(level);
		curve[1] = set->m_aftertouchMul.GetValue(level);
		curve[2] = set->m_restoreSpeed.GetValue(level);
		curve[3] = set->m_steerSpeed.GetValue(level);
		curve[4] = set->m_driftMul.GetValue(level);
		curve[5] = set->m_enterTimeMul.GetValue(level);
		curve[6] = set->m_stickSpeedMul.GetValue(level);
		if (IsAIState())
		{
			curve[1] = 2.0f;
		}
		CarSetup* const setup = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pSetup;
		setup->m_wheels[0].m_mFSideFrictionMul = curve[0] * base.m_wheels[0].m_mFSideFrictionMul;
		setup->m_wheels[1].m_mFSideFrictionMul = curve[0] * base.m_wheels[1].m_mFSideFrictionMul;
		setup->m_inAir.m_mFAftertouchAccelRadsPSPS = curve[1] * base.m_inAir.m_mFAftertouchAccelRadsPSPS;
		setup->m_inAir.m_mFAftertouchMaxRadsPS = curve[1] * base.m_inAir.m_mFAftertouchMaxRadsPS;
		setup->m_control.m_mFRestoreSteerSpeed = base.m_control.m_mFRestoreSteerSpeed * curve[2];
		setup->m_control.m_mFSteerSpeed = base.m_control.m_mFSteerSpeed * curve[3];
		setup->m_arcadeDrift.m_turnRateDefaultMax = curve[4] * base.m_arcadeDrift.m_turnRateDefaultMax;
		setup->m_arcadeDrift.m_turnRateExtraNoThrottle = curve[4] * base.m_arcadeDrift.m_turnRateExtraNoThrottle;
		setup->m_arcadeDrift.m_enterTime = base.m_arcadeDrift.m_enterTime * curve[5];
		setup->m_arcadeDrift.m_stickRate.m_turnRateAccelSteer = curve[6] * base.m_arcadeDrift.m_stickRate.m_turnRateAccelSteer;
		setup->m_arcadeDrift.m_stickRate.m_turnRateAccelNoSteer = base.m_arcadeDrift.m_stickRate.m_turnRateAccelNoSteer * curve[6];
		setup->m_arcadeDrift.m_stickRate.m_turnRateAccelCounterSteer = base.m_arcadeDrift.m_stickRate.m_turnRateAccelCounterSteer * curve[6];
		setup->m_arcadeDrift.m_stickRate.m_turnRateOverRateAccel = curve[6] * base.m_arcadeDrift.m_stickRate.m_turnRateOverRateAccel;
		setup->m_arcadeDrift.m_turnRateDefaultPower = SlArcadeDriftBase::GetPowerToKeepDefaultTheSame(base.m_arcadeDrift.m_turnRateDefaultMin, base.m_arcadeDrift.m_turnRateDefaultMax,
			base.m_arcadeDrift.m_turnRateDefaultPower, setup->m_arcadeDrift.m_turnRateDefaultMax);
	}
	if (apply != 0)
	{
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->UpdateSetup(0);
	}
}

void Racer::UpdateBoatSetup()
{
	BoatPhysics* const body = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody);
	*body->m_pSetup = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatSetup;
	const RacerVehicleSetups* const data = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups;
	const RacerHoverSetup::ControlSchemeSetup* steering = &data->m_hoverSetup.m_controlSchemes[5];
	::User* const options = m_pUser;
	if (options != 0 && options->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Touch)
	{
		steering = &data->m_hoverSetup.m_controlSchemes[6];
	}
	BoatSetup* setup = body->m_pSetup;
	setup->m_controls.m_mFTiltControlPower = steering->m_boatTiltControlPower;
	body->m_pSetup->m_outboardMotor.m_pControls = &body->m_pSetup->m_controls;
	body->m_pSetup->m_inAir.m_pControls = &body->m_pSetup->m_controls;
	body->m_pSetup->m_general.m_mVCollisionMax = m_pRacerInfo->m_pSetupOverrides->m_boat.m_collisionMax;
	body->m_pSetup->m_general.m_mVCollisionMin = m_pRacerInfo->m_pSetupOverrides->m_boat.m_collisionMin;
	setup = body->m_pSetup;
	setup->m_buoyancy.m_mVBuoyancyShapeMin.Y() = m_pRacerInfo->m_pSetupOverrides->m_boat.m_buoyancyOffset + setup->m_buoyancy.m_mVBuoyancyShapeMin.Y();
	setup->m_buoyancy.m_mVBuoyancyShapeMax.Y() = m_pRacerInfo->m_pSetupOverrides->m_boat.m_buoyancyOffset + setup->m_buoyancy.m_mVBuoyancyShapeMax.Y();
	setup->m_general.m_mVCenterOfMass.Y() = m_pRacerInfo->m_pSetupOverrides->m_boat.m_buoyancyOffset + setup->m_general.m_mVCenterOfMass.Y();
	setup->m_buoyancy.m_mFAntiPitch = m_pRacerInfo->m_pSetupOverrides->m_boat.m_antiPitchDelta + setup->m_buoyancy.m_mFAntiPitch;
	setup->m_buoyancy.m_mFAntiRoll = m_pRacerInfo->m_pSetupOverrides->m_boat.m_antiRollDelta + setup->m_buoyancy.m_mFAntiRoll;
	setup->m_outboardMotor.m_mFAntiPitch = m_pRacerInfo->m_pSetupOverrides->m_boat.m_antiPitchDelta + setup->m_outboardMotor.m_mFAntiPitch;
	setup->m_outboardMotor.m_mFAntiRoll = m_pRacerInfo->m_pSetupOverrides->m_boat.m_antiRollDelta + setup->m_outboardMotor.m_mFAntiRoll;
	setup->m_outboardMotor.m_mFAntiPitch = setup->m_outboardMotor.m_mFAntiPitch < 0.0f ? 0.0f
		: (setup->m_outboardMotor.m_mFAntiPitch > 1.0f ? 1.0f : setup->m_outboardMotor.m_mFAntiPitch);
	body->m_pSetup->m_outboardMotor.m_mFAntiRoll = body->m_pSetup->m_outboardMotor.m_mFAntiRoll < 0.0f ? 0.0f
		: (body->m_pSetup->m_outboardMotor.m_mFAntiRoll > 1.0f ? 1.0f : body->m_pSetup->m_outboardMotor.m_mFAntiRoll);
	body->m_pSetup->m_buoyancy.m_mFAntiRoll = body->m_pSetup->m_buoyancy.m_mFAntiRoll < 0.0f ? 0.0f
		: (body->m_pSetup->m_buoyancy.m_mFAntiRoll > 1.0f ? 1.0f : body->m_pSetup->m_buoyancy.m_mFAntiRoll);
	body->m_pSetup->m_buoyancy.m_mFAntiPitch = body->m_pSetup->m_buoyancy.m_mFAntiPitch < 0.0f ? 0.0f
		: (body->m_pSetup->m_buoyancy.m_mFAntiPitch > 1.0f ? 1.0f : body->m_pSetup->m_buoyancy.m_mFAntiPitch);
	setup = body->m_pSetup;
	setup->m_waterTest.m_mFMaxWaveHeight = m_pRacerInfo->m_pSetupOverrides->m_boat.m_smallWaveMul * setup->m_waterTest.m_mFMaxWaveHeight;
	setup->m_waterTest.m_mFMinWaveHeight = m_pRacerInfo->m_pSetupOverrides->m_boat.m_smallWaveMul * setup->m_waterTest.m_mFMinWaveHeight;

	const int control = m_control;
	const bool ai = control == EControlType_AI || control == EControlType_RemoteAI || IsAIState();
	body->m_pDrift->m_playerControlled = ai ? 0 : 1;

	if (GameDatabase::m_pRacerParams->m_statOverride.m_noSetupCurves == 0)
	{
		const unsigned int levelA = GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_acceleration, m_pRacerInfo,
			&RacerInfo::m_accelerationBonus, &RacerInfo::m_acceleration);
		const unsigned int levelB = GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_speed, m_pRacerInfo, &RacerInfo::m_speedBonus, &RacerInfo::m_speed);
		const unsigned int boostLevels = static_cast<unsigned int>(GetNumBoostLevels());
		const RacerBoatStatCurves* const curves = GetHandlingStat() == kHandlingStat_Alternate
			? &m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatArenaCurves
			: &m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatRacingCurves;
		const float boost = static_cast<float>(boostLevels);
		const float yawAngAccelRateMul = curves->m_yawAngAccelRateMul.GetValue(boost);
		const float yawMaxAngVelMul = curves->m_yawMaxAngVelMul.GetValue(boost);
		const float steerSpeedMul = curves->m_steerSpeedMul.GetValue(boost);
		const float turnAngleMul = curves->m_turnAngleMul.GetValue(boost);
		const float driftMul = curves->m_driftMul.GetValue(boost);
		const float enterTimeMul = curves->m_enterTimeMul.GetValue(boost);
		const float stickSpeedMul = curves->m_stickSpeedMul.GetValue(boost);
		const float downForceMul = curves->m_downForceMul.GetValue(boost);
		body->m_pSetup->m_outboardMotor.m_mFTopSpeed *= curves->m_speedMul.GetValue(static_cast<float>(levelB));
		body->m_pSetup->m_buoyancy.m_mFDragPower *= curves->m_dragPowerMul.GetValue(static_cast<float>(levelA));
		setup = body->m_pSetup;
		setup->m_inAir.m_mFYawAngAccelRate = setup->m_inAir.m_mFYawAngAccelRate * yawAngAccelRateMul;
		setup->m_inAir.m_mFYawMaxAngVel = setup->m_inAir.m_mFYawMaxAngVel * yawMaxAngVelMul;
		setup->m_inAir.m_mFAirDownForceCoeffDown = setup->m_inAir.m_mFAirDownForceCoeffDown * downForceMul;
		setup->m_controls.m_mFSteerSpeed = steerSpeedMul * setup->m_controls.m_mFSteerSpeed;
		setup->m_controls.m_maxTurnAngle.m_fYScale = turnAngleMul;
		setup->m_drift.m_mFRotationMaxAngleDegsPs = setup->m_drift.m_mFRotationMaxAngleDegsPs * driftMul;
		setup->m_drift.m_mFRotationNoThrottleExtraAngleDegsPs = driftMul * setup->m_drift.m_mFRotationNoThrottleExtraAngleDegsPs;
		setup->m_drift.m_mFEnterTimer = setup->m_drift.m_mFEnterTimer * enterTimeMul;
		setup->m_drift.m_stickRate.m_turnRateAccelSteer = setup->m_drift.m_stickRate.m_turnRateAccelSteer * stickSpeedMul;
		setup->m_drift.m_stickRate.m_turnRateAccelNoSteer = stickSpeedMul * setup->m_drift.m_stickRate.m_turnRateAccelNoSteer;
		setup->m_drift.m_stickRate.m_turnRateAccelCounterSteer = setup->m_drift.m_stickRate.m_turnRateAccelCounterSteer * stickSpeedMul;
		setup->m_drift.m_stickRate.m_turnRateOverRateAccel = stickSpeedMul * setup->m_drift.m_stickRate.m_turnRateOverRateAccel;
		setup->m_drift.m_mFRotationAnglePower = SlArcadeDriftBase::GetPowerToKeepDefaultTheSame(
			m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatSetup.m_drift.m_mFRotationMinAngleDegsPs,
				m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatSetup.m_drift.m_mFRotationMaxAngleDegsPs,
			m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatSetup.m_drift.m_mFRotationAnglePower, setup->m_drift.m_mFRotationMaxAngleDegsPs);
	}
	body->m_pSetup->m_nitro.m_mBAllowNitro = 0;
	body->m_pSetup->m_general.m_rayCollisionFlags = 0x10;
	body->m_pSetup->m_general.m_collisionFlags = CollisionTypes_Unknown4;
	body->m_pSetup->m_general.m_keepFlowFlags = WaterSurfacePropertiesBase::kWaterFlag_KeepFlow;
	body->m_pSetup->m_general.m_bulletCollisionFilter = 5;
	body->m_pSetup->m_waterTest.m_viscosityFlags1 = WaterSurfacePropertiesBase::kWaterFlag_Viscosity1;
	body->m_pSetup->m_waterTest.m_viscosityFlags2 = WaterSurfacePropertiesBase::kWaterFlag_Viscosity2;
	body->m_pSetup->m_waterTest.m_pGetWaterProperties = &Racer::GetWaterProperties;
	body->m_pSetup->m_waterTest.m_pGetWaterPropertiesBatch = &Racer::GetWaterProperties2;
	setup = body->m_pSetup;
	setup->m_drift.m_mFMinSpeedForDriftMph = GameDatabase::m_pRacerParams->m_classSettings.m_carClass[GetHandlingStat()] * setup->m_drift.m_mFMinSpeedForDriftMph;
	body->UpdateSetup();
}

void Racer::UpdatePlaneSetup()
{
	const unsigned int allStar = m_statusController.m_activeStatusMask & status_AllStar;
	SlAeroplane* const body = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody);
	int otherForm = 0;
	if (allStar != 0)
	{
		const AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
		otherForm = (power == 0 || static_cast<int>(power->m_driveMode) != eDriveMode_Plane);
	}
	const RacerInfo* const record = m_pRacerInfo;
	body->m_setup = record->m_pSetupOverrides->m_pVehicleSetups->m_planeSetup;

	const RacerVehicleSetups* const data = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups;
	const RacerHoverSetup::ControlSchemeSetup* steering = &data->m_hoverSetup.m_controlSchemes[5];
	::User* const options = m_pUser;
	if (options != 0 && options->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Touch)
	{
		steering = &data->m_hoverSetup.m_controlSchemes[6];
	}
	body->m_setup.m_control.m_tiltRudderPower = steering->m_planeTiltRudderPower;
	body->m_setup.m_control.m_tiltElevatorPower = steering->m_planeTiltElevatorPower;

	const PlaneHandlingMultipliersPair& pair = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_planeMultipliers;
	const PlaneHandlingMultipliers& tuning = otherForm != 0 ? pair.m_hoverPlane : pair.m_normalPlane;
	if (allStar != 0)
	{
		body->m_setup.m_main.m_maxSpeed = body->m_setup.m_main.m_maxSpeed * tuning.m_speedMul;
		body->m_setup.m_main.m_maxSpeedDownHill = body->m_setup.m_main.m_maxSpeedDownHill * tuning.m_speedMul;
		body->m_setup.m_main.m_thrust = body->m_setup.m_main.m_thrust * tuning.m_accelMul;
		body->m_setup.m_main.m_gravityMul = body->m_setup.m_main.m_gravityMul * tuning.m_gravityMul;
		body->m_setup.m_drift.m_maxRudder = body->m_setup.m_drift.m_maxRudder * tuning.m_driftMul;
		body->m_setup.m_drift.m_extraRate.m_stickAdjust = 0.0f;
		body->m_setup.m_drift.m_enterTurnRatePower = 1.0f;
	}
	if (otherForm != 0)
	{
		body->m_setup.m_main.m_rollRate = body->m_setup.m_main.m_rollRate * tuning.m_rollMul;
		body->m_setup.m_main.m_yawRate = body->m_setup.m_main.m_yawRate * tuning.m_yawMul;
		body->m_setup.m_main.m_pitchRate = body->m_setup.m_main.m_pitchRate * tuning.m_pitchMul;
		body->m_setup.m_control.m_rudderSpeed = body->m_setup.m_control.m_rudderSpeed * tuning.m_rudderSpeedMul;
		body->m_setup.m_control.m_elevatorSpeed = body->m_setup.m_control.m_elevatorSpeed * tuning.m_elevatorSpeedMul;
		// the restore speed multipliers go crosswise (rudder's to the elevator and back).
		body->m_setup.m_control.m_elevatorRestoreSpeed = body->m_setup.m_control.m_elevatorRestoreSpeed * tuning.m_rudderRestoreSpeedMul;
		body->m_setup.m_control.m_rudderRestoreSpeed = body->m_setup.m_control.m_rudderRestoreSpeed * tuning.m_elevatorRestoreSpeedMul;
		for (unsigned int i = 0; i < 7; ++i)
		{
			body->m_setup.m_control.m_rudderControlPowers[i] = body->m_setup.m_control.m_rudderControlPowers[i] * tuning.m_rudderPowerMul;
			body->m_setup.m_control.m_elevatorControlPowers[i] = body->m_setup.m_control.m_elevatorControlPowers[i] * tuning.m_elevatorPowerMul;
		}
		body->m_setup.m_control.m_tiltRudderPower = body->m_setup.m_control.m_tiltRudderPower * tuning.m_rudderPowerMul;
		body->m_setup.m_control.m_tiltElevatorPower = body->m_setup.m_control.m_tiltElevatorPower * tuning.m_elevatorPowerMul;
		body->m_setup.m_main.m_rollLimitDegs = body->m_setup.m_main.m_rollLimitDegs * tuning.m_rollLimitDegsMul;
		body->m_setup.m_drift.m_rollAngleDegs = body->m_setup.m_drift.m_rollAngleDegs * tuning.m_driftRollLimitDegsMul;
		body->m_pUserCollisionListener = m_pPlaneUserCollision;
		body->m_pUpAxisListener = m_pHoverPlaneUpListener;
	}
	else
	{
		body->m_pUserCollisionListener = 0;
		body->m_pUpAxisListener = m_pPlaneUpListener;
	}

	const RacerSetupOverrides* const handling = m_pRacerInfo->m_pSetupOverrides;
	if (allStar != 0 && handling->m_allStarPlane.m_useOverrides != 0)
	{
		body->m_setup.m_general.m_collisionBodyMax = handling->m_allStarPlane.m_collisionBodyMax;
		body->m_setup.m_general.m_collisionBodyMin = handling->m_allStarPlane.m_collisionBodyMin;
		body->m_setup.m_general.m_collisionWingMax = handling->m_allStarPlane.m_collisionWingMax;
		body->m_setup.m_general.m_collisionWingMin = handling->m_allStarPlane.m_collisionWingMin;
	}
	else if (handling->m_plane.m_useOverrides != 0)
	{
		body->m_setup.m_general.m_collisionBodyMax = handling->m_plane.m_collisionBodyMax;
		body->m_setup.m_general.m_collisionBodyMin = handling->m_plane.m_collisionBodyMin;
		body->m_setup.m_general.m_collisionWingMax = handling->m_plane.m_collisionWingMax;
		body->m_setup.m_general.m_collisionWingMin = handling->m_plane.m_collisionWingMin;
	}

	body->m_drift.m_playerControlled = IsAIState() ? 0 : 1;

	if (otherForm == 0 && GameDatabase::m_pRacerParams->m_statOverride.m_noSetupCurves == 0)
	{
		const unsigned int levelA = GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_acceleration, record, &RacerInfo::m_accelerationBonus, &RacerInfo::m_acceleration);
		const unsigned int levelB = GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_speed, record, &RacerInfo::m_speedBonus, &RacerInfo::m_speed);
		const unsigned int boostLevels = static_cast<unsigned int>(GetNumBoostLevels());
		const RacerPlaneStatCurves* const curves = GetHandlingStat() == kHandlingStat_Alternate ? &data->m_planeArenaCurves : &data->m_planeRacingCurves;
		const float speed = curves->m_speedMul.GetValue(static_cast<float>(levelB));
		body->m_setup.m_main.m_maxSpeed = body->m_setup.m_main.m_maxSpeed * speed;
		body->m_setup.m_main.m_maxSpeedDownHill = speed * body->m_setup.m_main.m_maxSpeedDownHill;
		const float a = static_cast<float>(levelA);
		body->m_setup.m_main.m_thrust = curves->m_thrustMul.GetValue(a) * body->m_setup.m_main.m_thrust;
		body->m_setup.m_main.m_gravityMul = curves->m_gravityMul.GetValue(a) * body->m_setup.m_main.m_gravityMul;
		if (!IsAIState() && allStar == 0)
		{
			const float boost = static_cast<float>(boostLevels);
			body->m_setup.m_control.m_rudderSpeed = curves->m_rudderSpeedMul.GetValue(boost) * body->m_setup.m_control.m_rudderSpeed;
			body->m_setup.m_control.m_elevatorSpeed = curves->m_elevatorSpeedMul.GetValue(boost) * body->m_setup.m_control.m_elevatorSpeed;
			body->m_setup.m_main.m_yawRate = curves->m_yawRateMul.GetValue(boost) * body->m_setup.m_main.m_yawRate;
			body->m_setup.m_main.m_pitchRate = curves->m_pitchRateMul.GetValue(boost) * body->m_setup.m_main.m_pitchRate;
			const float driftMul = curves->m_driftMul.GetValue(boost);
			const float enterTimeMul = curves->m_enterTimeMul.GetValue(boost);
			const float stickSpeedMul = curves->m_stickSpeedMul.GetValue(boost);
			const float previous = body->m_setup.m_drift.m_maxRudder;
			body->m_setup.m_drift.m_maxRudder = body->m_setup.m_drift.m_maxRudder * driftMul;
			body->m_setup.m_drift.m_noThrottleExtraRudder = driftMul * body->m_setup.m_drift.m_noThrottleExtraRudder;
			body->m_setup.m_drift.m_enterTime = enterTimeMul * body->m_setup.m_drift.m_enterTime;
			body->m_setup.m_drift.m_stickRate.m_turnRateAccelSteer = body->m_setup.m_drift.m_stickRate.m_turnRateAccelSteer * stickSpeedMul;
			body->m_setup.m_drift.m_stickRate.m_turnRateAccelNoSteer = body->m_setup.m_drift.m_stickRate.m_turnRateAccelNoSteer * stickSpeedMul;
			body->m_setup.m_drift.m_stickRate.m_turnRateAccelCounterSteer = stickSpeedMul * body->m_setup.m_drift.m_stickRate.m_turnRateAccelCounterSteer;
			body->m_setup.m_drift.m_stickRate.m_turnRateOverRateAccel = stickSpeedMul * body->m_setup.m_drift.m_stickRate.m_turnRateOverRateAccel;
			body->m_setup.m_drift.m_rudderPower = SlArcadeDriftBase::GetPowerToKeepDefaultTheSame(body->m_setup.m_drift.m_minRudder, previous,
				body->m_setup.m_drift.m_rudderPower, body->m_setup.m_drift.m_maxRudder);
		}
	}
	body->m_setup.m_general.m_collisionFilter74 = 0x10;
	body->m_setup.m_general.m_collisionFilter70 = -1;
	body->m_setup.m_general.m_collisionFilter94 = 4;
	body->m_setup.m_general.m_collisionFilter90 = 0x208;
	body->m_setup.m_general.m_collisionFilter78 = 8;
	body->m_setup.m_pGetWaterPropertiesBatch = &Racer::GetWaterProperties2;
	body->UpdateSetup();
}

// the game camera's chase cameras (0 car, 1 plane, 2 boat, 3 transform, 7 weapon;
// each its chase parameters and its game definition) are refilled from the racer's camera setups,
// the look-back camera (4) gets the trackside settings (mode 6), the per-handling-stat speed scales
// apply, the transform camera takes the plane setup with the all-star zoom; then for the alternate
// handling stat the arena setups replace the car, boat and plane values, otherwise the record's
// camera deltas are added to (and the last two scale) all four blocks.
void Racer::UpdateCameras()
{
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Weapon])->m_params = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_weaponChase;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Weapon])->m_chaseDef = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_weaponChaseDef;
	static_cast<SlCameraTrackSide*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_TrackSide])->m_def = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_trackside;
	static_cast<SlCameraTrackSide*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_TrackSide])->m_def.m_rayCollisionFlags = 6;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Chase])->m_params = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_carChase;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Chase])->m_chaseDef = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_carChaseDef;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Boat])->m_params = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_boatChase;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Boat])->m_chaseDef = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_boatChaseDef;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Plane])->m_params = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_planeChase;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Plane])->m_chaseDef = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_planeChaseDef;

	const int stat = GetHandlingStat();
	const float carScale = GameDatabase::m_pRacerParams->m_classSettings.m_carClass[stat];
	const float boatScale = GameDatabase::m_pRacerParams->m_classSettings.m_boatClass[stat];
	const float planeScale = GameDatabase::m_pRacerParams->m_classSettings.m_planeClass[stat];
	UpdateCamerChaseSpeedParams(&static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Chase])->m_params, carScale);
	UpdateCamerChaseSpeedParams(&static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Boat])->m_params, boatScale);
	UpdateCamerChaseSpeedParams(&static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Plane])->m_params, planeScale);

	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_planeChase;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_chaseDef = m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_planeChaseDef;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_eulerDef.m_fVelocityBlend =
		m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_allStarZoom.m_velocityBlendDelta;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_fovDef.m_fFovAtMinSpeed =
		m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_allStarZoom.m_fovDegs;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_fovDef.m_fFovAtMaxSpeed =
		m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_allStarZoom.m_fovDegs;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_fDistanceOffset =
		m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_allStarZoom.m_distanceOffsetDelta +
		static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_fDistanceOffset;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_impactDef.m_bEnabled = 0;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_shakeDef.m_bEnabled = 0;
	static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params.m_collisionDef.m_bEnabled = 0;

	SlCameraChaseParams* blocks[4] = { &static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Chase])->m_params,
		&static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Boat])->m_params,
		&static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_Plane])->m_params,
										 &static_cast<GameCameraChase*>(m_pGameCamera->m_pCameras[GameCamera::kCamera_AllStar])->m_params };
	if (GetHandlingStat() == kHandlingStat_Alternate)
	{
		const RacerCameraSetup* const fixed[3] = { &m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_carArena,
			&m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_boatArena,
			&m_pRacerInfo->m_pSetupOverrides->m_pCameraSetups->m_planeArena };
		for (unsigned int i = 0; i < 3; ++i)
		{
			SlCameraChaseParams* const block = blocks[i];
			const RacerCameraSetup* const source = fixed[i];
			block->m_fDistanceOffset = source->m_distanceOffset;
			block->m_fBaseElevation = source->m_baseElevation;
			block->m_vTarget.Y() = source->m_targetY;
			block->m_eulerDef.m_fVelocityBlend = source->m_velocityBlend;
			block->m_fovDef.m_fFovAtMinSpeed = source->m_fovDegs;
			block->m_fovDef.m_fFovAtMaxSpeed = source->m_fovDegs;
			block->m_eulerDef.m_fRollFraction = source->m_rollMul * block->m_eulerDef.m_fRollFraction;
			block->m_shakeDef.m_fSpeedMaxSpeed = block->m_shakeDef.m_fSpeedMaxSpeed * source->m_speedShakeMul;
			block->m_shakeDef.m_fSpeedMinSpeed = block->m_shakeDef.m_fSpeedMinSpeed * source->m_speedShakeMul;
			block->m_boostDef.m_boostLevelMulCurve.m_fYScale = source->m_boostMul;
		}
		return;
	}
	const RacerCameraDelta* const offsets[4] = { &m_pRacerInfo->m_pSetupOverrides->m_carCameraDelta,
		&m_pRacerInfo->m_pSetupOverrides->m_boatCameraDelta, &m_pRacerInfo->m_pSetupOverrides->m_planeCameraDelta,
												   &m_pRacerInfo->m_pSetupOverrides->m_allStarCameraDelta };
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlCameraChaseParams* const block = blocks[i];
		const RacerCameraDelta* const source = offsets[i];
		block->m_fDistanceOffset = source->m_distanceOffsetDelta + block->m_fDistanceOffset;
		block->m_fBaseElevation = source->m_baseElevationDelta + block->m_fBaseElevation;
		block->m_vTarget.Y() = source->m_targetYDelta + block->m_vTarget.Y();
		block->m_eulerDef.m_fVelocityBlend = source->m_velocityBlendDelta + block->m_eulerDef.m_fVelocityBlend;
		block->m_accelDef.m_fMaxDistOffsetOnAccel = source->m_accelDistDelta + block->m_accelDef.m_fMaxDistOffsetOnAccel;
		block->m_accelDef.m_fSpeedMul = source->m_accelSpeedMul * block->m_accelDef.m_fSpeedMul;
		block->m_eulerDef.m_fRollFraction = source->m_rollMul * block->m_eulerDef.m_fRollFraction;
	}
}

void Racer::SynchronisedUpdate()
{
	HandleTransformEvents();
	m_models[static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current].SynchronisedUpdate();
	static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->UpdateVehicleTransformation();
	m_services.SynchronisedUpdateServices();
}

// Teleporting through a pair of transform nodes.

// the racer's offset from the entry gate is carried into the exit node's frame (the exit matrix times the inverse of
// the entry matrix); the resulting position is put on a racing line (a safe line near it, within 50 m, any surface
// flags 0x200) and, when it falls off the track, pulled back to between 10% and 90% across it. The racer's tracker is
// moved there (on that line, then released) and its line kept by the ghost; the racer's side and forward axes,
// carried the same way and normalised, give the new orientation.
void Racer::CalculateTeleportParameters(TriggerPhantomInstanceNode* entry, SeInstanceTransformNode* exit, SlSimdMath::SlVector4& position,
	SlSimdMath::SlVector4& forward, SlSimdMath::SlVector4& up)
{
	using namespace SlSimdMath;
	const SlBody* body = GetPhysicsBody();
	const SlMatrix4& from = entry->m_world;
	const SlMatrix4& to = exit->m_world;
	const SlVec relative = SlVec(body->m_shapeTransform.row[3]) - from.row[3];
	const SlVec exitPosition = SlVec(to.row[3]);
	exitPosition.Store(position);
	const SlMat carry = Multiply(Inverse(SlMat(from)), to);
	(exitPosition + TransformNormal(relative, carry)).Store(position);

	NavRacingLineTracker tracker;
	FindRacingLineParams query;
	query.m_position = position;
	SlVec(g_SlVector4_YAxis).Store(query.m_up);
	query.m_lineMask = -1;
	query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
	query.m_lineMaskPicked = -1;
	query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
	query.m_trackDist = 0;
	query.m_maxTrackDistance = 0;
	query.m_pCurrentLine = 0;
	query.m_heightAbove = 50.0f;
	query.m_heightBelow = 50.0f;
	query.m_options = FindRacingLineParams::kOption_CheckFacing;
	query.m_takeFirst = 1;
	tracker.PickRandomSafeRacingLine(query);
	tracker.UpdatePosition(position, 0);
	if (tracker.IsOnTrack(0.0f, FLT_MAX, FLT_MAX) == 0)
	{
		float& across = tracker.m_location.m_across;
		if (across < 0.1f)
		{
			across = 0.1f;
		}
		else if (across > 0.9f)
		{
			across = 0.9f;
		}
		tracker.m_location.LocalToWorld();
		position = tracker.GetWorldPos();
	}
	m_lineTracker.SetFixedRacingLine(tracker.m_location.m_pLine, static_cast<unsigned int>(tracker.m_location.m_segment), 0);
	m_lineTracker.UpdatePosition(position, 0);
	m_lineTracker.SetFixedRacingLine(0, 0xFFFFFFFF, 0);
	NovicePilotsAid* const ghostLine = m_pGhostLine;
	if (ghostLine != 0)
	{
		ghostLine->m_pRoute = m_lineTracker.m_location.m_pLine;
	}
	body = GetPhysicsBody();
	Normalise3(TransformStored(body->m_bodyTransform.row[1], carry)).Store(up);
	Normalise3(TransformStored(body->m_bodyTransform.row[2], carry)).Store(forward);
}

// DelayedTeleportSettings::Update: the screen fades out (state 1) for the timer, then
// the racer is teleported (DoRespot, kind 10) and it fades back in (state 2) for half a second.
void Racer::DelayedTeleportSettings::Update(float dt)
{
	const int state = m_state;
	if (state == kState_None)
	{
		return;
	}
	if (m_timer < 0.0f)
	{
		if (state == kState_FadeOut)
		{
			m_timer = 0.5f;
			m_state = kState_FadeIn;
			m_pRacer->CalculateTeleportParameters(m_pEntry, m_pExit, m_position, m_forward, m_up);
			m_pRacer->DoRespot(m_position, m_forward, m_up, 1.0f, false, 10, -1, 3);
		}
		else
		{
			m_state = kState_None;
			RaceHandler::m_pWorld->m_pEffectsManager->SetScreenPortalValue(m_pRacer, 0.0f, 0.0f);
		}
	}
	else
	{
		m_fade = 0.0f;
		if (state == kState_FadeOut)
		{
			m_fade = 1.0f - (m_timer + m_timer);
		}
		else
		{
			m_fade = m_timer + m_timer;
		}
		// (not in the original: with the fade's rate, 2 a second up as it fades out, down as it fades in, so the frame
		// draws it at its time)
		RaceHandler::m_pWorld->m_pEffectsManager->SetScreenPortalValue(m_pRacer, m_fade, state == kState_FadeOut ? 2.0f : -2.0f);
	}
	m_timer = m_timer - dt;
}

int Racer::FindRandomStartLocationNearNoRacers(SlSimdMath::SlMatrix4& start)
{
	const unsigned int count = RaceHandler::m_pTrack->m_startLocators.GetSize();
	unsigned int* const remaining = static_cast<unsigned int*>(_alloca(count * 4));
	for (unsigned int i = 0; i < count; ++i)
	{
		remaining[i] = i;
	}
	unsigned int* const order = static_cast<unsigned int*>(_alloca(count * 4));
	unsigned int shuffled = 0;
	for (unsigned int left = count; left != 0; --left)
	{
		const unsigned int pick = RandGame.genrand_u32() % left;
		order[shuffled++] = remaining[pick];
		for (unsigned int i = pick; i < left - 1; ++i)
		{
			remaining[i] = remaining[i + 1];
		}
	}
	const float clearance = GameDatabase::m_pRacerParams->m_handOfGod.m_respotArenaMinDistFromRacer *
		GameDatabase::m_pRacerParams->m_handOfGod.m_respotArenaMinDistFromRacer;
	float best = 0.0f;
	unsigned int bestIndex = 0;
	for (unsigned int k = 0; k < shuffled; ++k)
	{
		const SeInstanceTransformNode* const node = RaceHandler::m_pTrack->m_startLocators[order[k]];
		float nearest = 0.0f;
		unsigned int nearestRacer = 0xFFFFFFFF;
		for (unsigned int r = 0; r < static_cast<unsigned int>(RaceHandler::m_iNumActiveRacers); ++r)
		{
			if (r == static_cast<unsigned int>(m_index))
			{
				continue;
			}
			Racer* const other = RaceHandler::GetCar(r);
			const SlBody* const body = other->GetPhysicsBody();
			const float distance = SlSimdMath::LengthSq3(SlSimdMath::SlVec(body->m_shapeTransform.row[3])
				- SlSimdMath::SlVec(node->m_world.row[3])).X();
			if (nearestRacer == 0xFFFFFFFF || distance < nearest)
			{
				nearest = distance;
				nearestRacer = r;
			}
		}
		// (NaN: plain ordered tests, so a NaN distance is never taken)
		if (k == 0 || best < nearest)
		{
			best = nearest;
			bestIndex = k;
			if (nearest > clearance)
			{
				break;
			}
		}
	}
	if (bestIndex < shuffled)
	{
		const SeInstanceTransformNode* const node = RaceHandler::m_pTrack->m_startLocators[order[bestIndex]];
		start.row[0] = node->m_world.row[0];
		start.row[1] = node->m_world.row[1];
		start.row[2] = node->m_world.row[2];
		start.row[3] = node->m_world.row[3];
		return 1;
	}
	start.row[0] = SlSimdMath::SlVec(SlSimdMath::cXAxis);
	start.row[1] = SlSimdMath::SlVec(SlSimdMath::cYAxis);
	start.row[2] = SlSimdMath::SlVec(SlSimdMath::cZAxis);
	start.row[3] = SlSimdMath::SlVec(SlSimdMath::cWAxis);
	return 0;
}

// the game camera's default view: the custom camera for a replay ghost, the all star one while the all star status is
// on, otherwise the drive mode's; cut when blend time is 0
void Racer::SetDefaultGameCamera(float blendTime)
{
	GameCamera* const camera = m_pGameCamera;
	if (camera == 0)
	{
		return;
	}
	int type = GameCamera::kCamera_Plane;
	if (m_replayGhost != 0)
	{
		type = GameCamera::kCamera_Custom;
	}
	else if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		type = GameCamera::kCamera_AllStar;
	}
	else if (m_driveMode != eDriveMode_Plane)
	{
		type = m_driveMode == eDriveMode_Boat ? GameCamera::kCamera_Boat : GameCamera::kCamera_Chase;
	}
	if (blendTime == 0.0f)
	{
		camera->SwitchTo(type);
		m_pGameCamera->Reset();
		return;
	}
	camera->BlendTo(type, blendTime);
}

int Racer::GetIsChargingDrift() const
{
	int holding = IsHoldingDrift();
	const DriftBoostService* const drift = static_cast<DriftBoostService*>(m_services.GetService(ServiceHash_DRIFTBOOSTSERVICE));
	if (drift != 0 && drift->m_cooldown > 0.0f)
	{
		holding = 0;
	}
	int charging;
	const int mode = m_driveMode;
	if (mode == eDriveMode_Plane)
	{
		const int plane = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_performingStunt != 0 &&
			static_cast<unsigned int>(m_pNearMissPlane->m_nextChainCount) > 0;
		charging = holding != 0 || plane != 0;
	}
	else
	{
		int flag = 0;
		if (mode == eDriveMode_Car)
		{
			flag = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_performingStunt;
		}
		else if (mode == eDriveMode_Boat)
		{
			flag = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_performingStunt;
		}
		if (holding != 0 || flag != 0)
		{
			charging = 1;
		}
		else
		{
			charging = GetCurrentNumberOfStunts() != 0;
		}
	}
	if ((m_statusController.m_activeStatusMask & status_AllStar) != 0 && AllStar::AllStarSetup::m_defaultSetup.m_useBoost == 0)
	{
		charging = 0;
	}
	return charging;
}

void Racer::Audio_TriggerAudienceChant()
{
	const RacerInfo* const character = m_pRacerInfo;
	if (character == 0)
	{
		return;
	}
	const char* const chant = character->m_pAudienceChant;
	RaceHandler::m_pWorld->m_pAudioManager->AddAudienceEvent(SlStringT<char>(chant), kAudienceChantPriority, 0xFFFFFFFF, false);
}

void Racer::HandleInputFlightStick(float roll, float pitch)
{
	if (fabsf(roll) > kInputDeadZone || fabsf(pitch) > kInputDeadZone)
	{
		m_idleTimer = 0.0f;
	}
	const int flip = m_controlFlip;
	if (flip > -1)
	{
		if (flip != 1)
		{
			roll = -roll;
		}
		if (flip != 0)
		{
			pitch = -pitch;
		}
	}
	// both stick axes under one check (the service re-read for the second)
	RacerNetworkService* const net = m_pNetworkService;
	if (net != 0 && !IsRemotePlayer())
	{
		RacerNetInputChannel& x = net->m_inputs[RacerNetworkService::kControl_StickX];
		x.m_code = SumoNet::NetFloatCompress(x.m_bits, roll, static_cast<float>(x.m_minimum), static_cast<float>(x.m_maximum));
		RacerNetInputChannel& y = m_pNetworkService->m_inputs[RacerNetworkService::kControl_StickY];
		y.m_code = SumoNet::NetFloatCompress(y.m_bits, pitch, static_cast<float>(y.m_minimum), static_cast<float>(y.m_maximum));
	}
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_stickSensitivityY = m_stickSensitivityY;
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.m_stickSensitivityX = m_stickSensitivityX;
		int flying = m_driveMode;
		if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
		{
			const AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
			flying = allStar != 0 ? allStar->m_driveMode : -1;
		}
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.SetPitch(flying == eDriveMode_Plane ? pitch : 0.0f);
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_controls.SetRoll(roll);
		break;
	}
	case eDriveMode_Boat:
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pControls->m_stickSensitivity = m_stickSensitivityX;
		break;
	default:
		break;
	}
}

// a remote racer respotted. Unless respot messages are off (the tuning) the
// racer takes the message's vehicle (transform, or the All-Star power's mode), is reset at the
// message's transform (its up and forward give the matrix; a warp, kind 10, also snaps) and sent
// off at the message's speed (when it has none: the racer's current speed times its scale, or
// 22.37 m/s for a zero scale; at least the tuning's respot speed outside race type 4), the body is
// woken, the game type told, the effects and audio replay the respot (unless the racer finished),
// it gets respot immunity (the tuning's time for race type 4, or for every respot but a warp), a
// warp plays its sound for a local human and counts, any respot but a warp picks a safe
// line, and a known lap is put into the racer's stats.
void Racer::OnNetMessage_Respot(NetMessage_RespotRacer* message)
{
	RaceNetDebugPrintf("Got respot message for racer %i...\n", m_index);
	if (g_AnimSequence.m_entered != 0 || message == 0)
	{
		return;
	}
	if (m_respotDriveMode != 3)
	{
		m_respotDriveMode = 3;
	}
	RacerNetworkService* const net = m_pNetworkService;
	if (net != 0 && net->m_pMethod != 0)
	{
		net->m_pMethod->ResetMethod();
	}
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVector4 forward;
	SlSimdMath::SlVector4 up;
	float speed;
	bool keepSpeed;
	unsigned int kind;
	int lap;
	unsigned int driveMode;
	message->GetParameters(position, forward, up, speed, keepSpeed, kind, lap, driveMode);
	if (driveMode != eDriveMode_Any && static_cast<unsigned int>(GetDriveMode(1)) != driveMode)
	{
		if ((m_statusController.m_activeStatusMask & status_AllStar) == 0)
		{
			ForceVehicleTransform(static_cast<eDriveMode>(driveMode), 0);
		}
		else
		{
			SetAllStarDriveMode(static_cast<eDriveMode>(driveMode));
		}
	}
	if (!keepSpeed)
	{
		if (speed == 0.0f)
		{
			speed = 22.367573f;  // 0x00A02448
		}
		else
		{
			const SlSimdMath::SlVec velocity = SlSimdMath::SlVec(GetPhysicsBody()->m_velocity.m_linear);
			speed = speed * SlSimdMath::Sqrt(SlSimdMath::Dot3(velocity, velocity)).X();
		}
	}
	if (RaceHandler::m_eRaceType != eRaceType_Arena && speed < GameDatabase::m_pRacerParams->m_handOfGod.m_respotSpeedMph)
	{
		speed = GameDatabase::m_pRacerParams->m_handOfGod.m_respotSpeedMph;
	}
	SlSimdMath::SlMatrix4R transform;     // (its fourth row is never written)
	{
		using namespace SlSimdMath;
		const SlVec row0 = Normalise3(Cross3(SlVec(up), SlVec(forward)));
		const SlVec row1 = Normalise3(SlVec(up));
		const SlVec row2 = Normalise3(SlVec(forward));
		const unsigned int warp = kind == RespotReason_Scripted1;
		row0.Store(transform.row[0]);
		row1.Store(transform.row[1]);
		row2.Store(transform.row[2]);
		ResetAtTransform(position, transform.AsMatrix4(), 1, 1, warp, warp);
	}
	SlSimdMath::SlVector4 launch = SlSimdMath::SlVec(forward);
	launch = SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_load_ss(&speed))) * SlSimdMath::SlVec(launch);
	m_models[m_driveMode].SetLinVelocity(launch);
	SlBody* const body = GetPhysicsBody();
	body->SetAngularVelocity(SlSimdMath::SlVector4(SlSimdMath::SlVec(g_SlVector4_Zero)));
	RaceHandler::m_pGameType->OnNetMessage_Respot(this);
	if (static_cast<unsigned char>(RaceHandler::GetIsFinished(m_index)) == 0)
	{
		RacerEffects* const effects = static_cast<RacerEffects*>(m_services.GetService(ServiceHash_RACEREFFECTS));
		if (effects != 0)
		{
			effects->DoRespot();
		}
		RacerAudio* const audio = static_cast<RacerAudio*>(m_services.GetService(ServiceHash_RACERAUDIO));
		if (audio != 0)
		{
			audio->DoRespot();
		}
	}
	bool warpSound = false;
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		m_statusController.SetStatus(status_Immune, GameDatabase::m_pRacerParams->m_handOfGod.m_fArenaImmunityRespot);
		warpSound = kind == RespotReason_Scripted1;
	}
	else if (kind != RespotReason_Scripted1)
	{
		m_statusController.SetStatus(status_Immune, GameDatabase::m_pRacerParams->m_handOfGod.m_fRaceImmunityRespot);
	}
	else
	{
		warpSound = true;
	}
	if (warpSound)
	{
		const int control = m_control;
		if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
		{
			RaceHandler::m_pWorld->m_pAudioManager->Play2DSound(SlAudio_Wwise::GetIDFromString("Play_2D_Warp"), 0, 0);
			++m_lap;
		}
	}
	if (kind != RespotReason_Scripted1)
	{
		unsigned int keepLine = 1;
		if (kind == RespotReason_OffTrack && lap == 2 && g_GameConfig.m_pTrack->m_nameHash == HASH_burningrangers)
		{
			keepLine = 0;
		}
		PickRandomSafeRacingLineForDriveMode(static_cast<eDriveMode>(driveMode), 1, 1, 0, 1, keepLine);
	}
	if (lap != -1)
	{
		RacerStats* const stats = m_pRacerStats;
		const float distance = stats->GetCurrentTrackDistance(1);
		m_pRacerStats->SetCurrentLap(lap, distance < 0.0f);
	}
}

void Racer::UpdateAirborneStatus(float dt)
{
	float rising;
	if (RacerHandOfGod::TestSurfaceVehicleInAir(*this) != 0)
	{
		EstimateTimeToLanding(dt);
		m_airTime = m_airTime + dt;
		const SlSimdMath::SlVector4 velocity = GetLinVelocity();
		SlSimdMath::SlVector4 up;
		m_lineTracker.m_location.GetTrackUp(&up);
		const float upward = SlSimdMath::Dot3(SlSimdMath::SlVec(velocity), SlSimdMath::SlVec(up) * 9.81f).X();
		rising = upward > 0.0f ? m_risingTime + dt : 0.0f;
	}
	else
	{
		rising = 0.0f;
		m_stuntTime = 0.0f;
		m_airTime = 0.0f;
	}
	m_risingTime = rising;
}

SlGamepad* Racer::GetGamepad() const
{
	const int control = m_control;
	if (control == EControlType_Pad1 && m_pUser->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad
		&& g_pTouchScreenDevice != 0)
	{
		return g_pTouchScreenDevice;
	}
	const SlInputDeviceVector* const devices = g_pInputDevices;
	if (devices == 0)
	{
		return 0;
	}
	const unsigned int count = static_cast<unsigned int>(devices->size());
	const unsigned int index = static_cast<unsigned int>(m_control);
	if (index >= count || count == 0 || index >= count)
	{
		return 0;
	}
	return static_cast<SlGamepad*>((*devices)[index]);
}

void Racer::PickRandomSafeRacingLineForDriveMode(unsigned int a, unsigned int b, SlSimdMath::SlVector4* position, unsigned int c)
{
	int mode;
	if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		const AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
		mode = allStar != 0 ? allStar->m_driveMode : eDriveMode_Any;
	}
	else
	{
		mode = m_driveMode;
	}
	PickRandomSafeRacingLineForDriveMode(static_cast<eDriveMode>(mode), a, b, position, c, 1);
}

SePtr<SeInstanceNode> Racer::GetNode() const
{
	return m_pNode;
}

SePtr<SeInstanceNode> Racer::GetShadowNode() const
{
	return m_pShadowNode;
}

void Racer::UpdateCarSetup()
{
	*static_cast<CarPhysics*>(m_models[::eVehicleType_Car].m_pBody)->m_pSetup = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_carSetup;
	CarSetup* const setup = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pSetup;
	setup->m_general.m_mVCollisionMax = m_pRacerInfo->m_pSetupOverrides->m_car.m_collisionMax;
	setup->m_general.m_mVCollisionMin = m_pRacerInfo->m_pSetupOverrides->m_car.m_collisionMin;
	setup->m_wheels[0].m_mFWheelRadiusGraphical = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxRadiusFront;
	setup->m_wheels[1].m_mFWheelRadiusGraphical = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxRadiusFront;
	setup->m_wheels[2].m_mFWheelRadiusGraphical = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxRadiusRear;
	setup->m_wheels[3].m_mFWheelRadiusGraphical = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxRadiusRear;
	setup->m_wheels[0].m_mFWheelWidth = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxSkidmarkWidthFront;
	setup->m_wheels[1].m_mFWheelWidth = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxSkidmarkWidthFront;
	setup->m_wheels[2].m_mFWheelWidth = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxSkidmarkWidthRear;
	setup->m_wheels[3].m_mFWheelWidth = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxSkidmarkWidthRear;
	setup->m_wheels[0].m_mFCamber = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxCamberFront;
	setup->m_wheels[1].m_mFCamber = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxCamberFront;
	setup->m_wheels[2].m_mFCamber = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxCamberRear;
	setup->m_wheels[3].m_mFCamber = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxCamberRear;
	setup->m_wheels[0].m_suspension.m_mFExtraGraphicalMoveInY = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxExtraMoveInYFront;
	setup->m_wheels[1].m_suspension.m_mFExtraGraphicalMoveInY = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxExtraMoveInYFront;
	setup->m_wheels[2].m_suspension.m_mFExtraGraphicalMoveInY = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxExtraMoveInYRear;
	setup->m_wheels[3].m_suspension.m_mFExtraGraphicalMoveInY = m_pRacerInfo->m_pSetupOverrides->m_car.m_gfxExtraMoveInYRear;
	setup->m_wheels[0].m_suspension.m_mVHardPoint.Y() = m_pRacerInfo->m_pSetupOverrides->m_car.m_suspHeightOffset + setup->m_wheels[0].m_suspension.m_mVHardPoint.Y();
	setup->m_wheels[1].m_suspension.m_mVHardPoint.Y() = m_pRacerInfo->m_pSetupOverrides->m_car.m_suspHeightOffset + setup->m_wheels[1].m_suspension.m_mVHardPoint.Y();
	setup->m_wheels[2].m_suspension.m_mVHardPoint.Y() = m_pRacerInfo->m_pSetupOverrides->m_car.m_suspHeightOffset + setup->m_wheels[2].m_suspension.m_mVHardPoint.Y();
	setup->m_wheels[3].m_suspension.m_mVHardPoint.Y() = m_pRacerInfo->m_pSetupOverrides->m_car.m_suspHeightOffset + setup->m_wheels[3].m_suspension.m_mVHardPoint.Y();

	const RacerVehicleSetups* const data = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups;
	const RacerHoverSetup::ControlSchemeSetup* steering = &data->m_hoverSetup.m_controlSchemes[5];
	::User* const options = m_pUser;
	if (options != 0 && options->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Touch)
	{
		steering = &data->m_hoverSetup.m_controlSchemes[6];
	}
	setup->m_control.m_mFCarTiltControlPower = steering->m_carTiltControlPower;
	UpdateCarSetupNoRollingRoad(0);

	if (GameDatabase::m_pRacerParams->m_statOverride.m_noSetupCurves == 0)
	{
		const unsigned int levelA = GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_acceleration, m_pRacerInfo,
			&RacerInfo::m_accelerationBonus, &RacerInfo::m_acceleration);
		const unsigned int levelB = GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_speed, m_pRacerInfo, &RacerInfo::m_speedBonus, &RacerInfo::m_speed);
		const RacerCarStatCurves* const curves = GetHandlingStat() == kHandlingStat_Alternate ? &m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_carArenaCurves
			: &m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_carRacingCurves;
		const float a = static_cast<float>(levelA);
		const float fwdFrictionMul = curves->m_fwdFrictionMul.GetValue(a);
		setup->m_aerodynamics.m_mFTerminalVelocityMph = curves->m_speedMul.GetValue(static_cast<float>(levelB)) * setup->m_aerodynamics.m_mFTerminalVelocityMph;
		setup->m_wheels[2].m_mFFwdFrictionMul = fwdFrictionMul * setup->m_wheels[2].m_mFFwdFrictionMul;
		setup->m_wheels[3].m_mFFwdFrictionMul = fwdFrictionMul * setup->m_wheels[3].m_mFFwdFrictionMul;
		setup->m_driveline.m_torqueCurve.m_fYScale = curves->m_torqueMul.GetValue(a);
		setup->m_aerodynamics.m_mFExtraAccelerationRate = curves->m_aerodynamicAccelMul.GetValue(a) * setup->m_aerodynamics.m_mFExtraAccelerationRate;
	}

	const float timeStep = SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_stepLength;
	setup->m_general.m_collisionGroup = 4;
	setup->m_general.m_bulletCollisionMask = 5;
	setup->m_nitro.m_mBAllowNitro = 0;
	setup->m_general.m_groundMaterial = 1;
	setup->m_general.m_collisionType = CollisionTypes_Racer;
	setup->m_general.m_suspensionFlags = 0x10;
	setup->m_general.m_rayCollisionFlags = 2;
	setup->m_general.m_trackGravityMaterials = 2;
	setup->m_general.m_integrationSubSteps = static_cast<unsigned int>(timeStep / 0.016666668f);
	// not in the original: a step shorter than 1/60 (a tick) gave no substeps, so the
	// car was never integrated; at least one (1 at 60 Hz, as before)
	if (setup->m_general.m_integrationSubSteps == 0)
	{
		setup->m_general.m_integrationSubSteps = 1;
	}
	setup->m_wheels[0].m_suspension.m_groundMaterials = 1;
	setup->m_wheels[1].m_suspension.m_groundMaterials = 1;
	setup->m_wheels[2].m_suspension.m_groundMaterials = 1;
	setup->m_wheels[3].m_suspension.m_groundMaterials = 1;
	setup->m_wheels[0].m_surfacePhaseRate = 0.99f;
	setup->m_wheels[1].m_surfacePhaseRate = 1.0f;
	setup->m_wheels[2].m_surfacePhaseRate = 1.0f;
	setup->m_wheels[3].m_surfacePhaseRate = 1.01f;
	static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pDriveLine->m_wheelAids = 1;
	static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pDriveLine->m_tractionControl = 1;
	static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pDriveLine->m_drivingAid = 1;

	int difficulty = m_handlingStatOverride;
	if (difficulty == -1)
	{
		difficulty = 4;
		if (RaceHandler::m_eRaceType != eRaceType_Arena)
		{
			if (GameDatabase::m_pRacerParams->m_classSettings.m_forceClassAllStar != 0)
			{
				difficulty = 3;
			}
			else if (GameDatabase::m_pRacerParams->m_classSettings.m_forceClassA != 0)
			{
				difficulty = 2;
			}
			else if (GameDatabase::m_pRacerParams->m_classSettings.m_forceClassB != 0)
			{
				difficulty = 1;
			}
			else if (GameDatabase::m_pRacerParams->m_classSettings.m_forceClassC != 0)
			{
				difficulty = 0;
			}
			else if (GameDatabase::m_pRacerParams->m_classSettings.m_forceArena != 0)
			{
				difficulty = 4;
			}
			else
			{
				difficulty = g_GameConfig.m_aiDifficulty;
			}
		}
	}
	setup->m_arcadeDrift.m_mFSpeedMinForDrifting = GameDatabase::m_pRacerParams->m_classSettings.m_carClass[difficulty] * setup->m_arcadeDrift.m_mFSpeedMinForDrifting;
	static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->SetSurfaceFunctions(CarSurfaceFunction);
	static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->UpdateSetup(1);
}

void Racer::AddToWorld(SeInstanceNode* world)
{
	{
		const SePtr<SeGraphNode> node(m_pNode);
		world->AddChildTail(node);
	}
	{
		const SePtr<SeGraphNode> shadow(m_pShadowNode);
		m_pNode->AddChildTail(shadow);
	}
	if (m_replayGhost == 0)
	{
		m_models[eVehicleType_Car].AddToWorld(m_pNode);
		m_models[eVehicleType_Boat].AddToWorld(m_pNode);
		m_models[eVehicleType_Plane].AddToWorld(m_pNode);
		m_models[eVehicleType_Transform].AddToWorld(m_pNode);     // the transform model
	}
	RacerTransformService* const transform = static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE));
	if (transform != 0)
	{
		transform->ResetCurrentModel();
	}
	GameCamera* const camera = m_pGameCamera;
	if (camera != 0)
	{
		camera->AddToWorld();
	}
}

void Racer::SetAlphaMul(float alpha)
{
	if (m_alphaMul == alpha)
	{
		return;
	}
	if (!(alpha <= 0.0f))
	{
		SePtr<SeGraphNode> node(GetNode().Get());
		const SlColourfRGBA colour(1.0f, 1.0f, 1.0f, alpha);
		SeInstanceEntityNode::SetColourMul(node, colour, 1, 1);
		m_pNode->ModifyNodeBaseFlags(SeNodeBaseFlag_EnableRender, 0);
	}
	else
	{
		m_pNode->ModifyNodeBaseFlags(0, SeNodeBaseFlag_EnableRender);
	}
	m_alphaMul = alpha;
}

int Racer::OnTestInsideTransformTrigger(TriggerPhantomInstanceNode* gate, unsigned int eventIndex)
{
	using namespace SlSimdMath;
	int result = 1;
	if (gate == 0)
	{
		return 1;
	}
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		result = 0;
	}
	else if ((m_statusController.m_activeStatusMask & status_Warp) == 0 &&
		GameManager::ms_pSE_RTTI_SINGLETON->m_transformsLocked == 0)
	{
		const SlVec facing = Normalise3(SlVec(gate->m_world.row[2]));
		const SlVector4* spin = &g_SlVector4_Zero;
		if (m_driveMode == eDriveMode_Car)
		{
			spin = &static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_barrelRoll.m_positionOffset;
		}
		else if (m_driveMode == eDriveMode_Boat)
		{
			spin = &static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_barrelRoll.m_positionOffset;
		}
		else if (m_driveMode == eDriveMode_Plane)
		{
			spin = &static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_barrelRoll.m_positionOffset;
		}
		const SlVec moving = Normalise3(SlVec(GetPhysicsBody()->m_velocity.m_linear) + SlVec(*spin));
		if (0.0 > Dot3(moving, facing).X())
		{
			result = 0;
			SetRespotPosition(gate->m_world, 1);
			int linked = 0;
			for (unsigned int i = 0; i < 8; ++i)
			{
				const SePtr<SeNodeBase> link(gate->m_links[i]);
				if (gate->m_messageHashes[i] == HASH_TransformRespot && link.Get() != 0)
				{
					const SeInstanceTransformNode* const linkedNode = static_cast<const SeInstanceTransformNode*>(link.Get());
					SetRespotPosition(linkedNode->m_world, linked == 0);
					linked = 1;
				}
			}
			if ((m_statusController.m_activeStatusMask & status_AllStar) == 0)
			{
				int vehicle = eDriveMode_Any;
				const unsigned int event = gate->m_messageHashes[eventIndex];
				if (event == HASH_TransformPlane)
				{
					if (m_driveMode != eDriveMode_Plane)
					{
						vehicle = eDriveMode_Plane;
					}
				}
				else if (event == HASH_TransformBoat)
				{
					if (m_driveMode != eDriveMode_Boat)
					{
						vehicle = eDriveMode_Boat;
					}
				}
				else if (event == HASH_TransformCar && m_driveMode != eDriveMode_Car)
				{
					vehicle = eDriveMode_Car;
				}
				const StateBase* const current = m_respotStateMachine.m_pCurrent;
				if ((current == 0 || current->m_id != StateID_BehaviourRespot) && RaceHandler::m_eRaceSituation > eRaceSituation_Countdown)
				{
					BehaviourRespot* const state = static_cast<BehaviourRespot*>(m_respotStateMachine.ReqGoto(StateID_BehaviourRespot));
					if (state != 0)
					{
						state->m_reason = RespotReason_TransformGate;
						state->m_driveMode = vehicle;
						state->m_point = -1;
					}
					Message* const message = ::MessageManager::Send(MSG_RESPOT, 0, this, 0, 1);
					if (message != 0)
					{
						message->m_payload[0] = RespotReason_TransformGate;
						message->m_payload[1] = vehicle;
						message->m_payload[2] = static_cast<unsigned int>(-1);
					}
				}
			}
		}
	}
	return result;
}

void Racer::PlayAudioFromTrigger(unsigned int event, SePtr<SeNodeBase>* node, unsigned int* played)
{
	if (node == 0 || node->Get() == 0 || played == 0)
	{
		return;
	}
	SeNodeBase* const target = node->Get();
	SeMessageBase message;
	message.m_pSender = target;
	message.m_pTarget = static_cast<SeNodeBase*>(0);
	if (event == HASH_PlayAudio)
	{
		message.m_kind = SeMessageKind_PlayAudio;
	}
	else if (event == HASH_FadeAudio)
	{
		message.m_kind = SeMessageKind_FadeAudio;
	}
	target->OnMessage(&message);
}

void Racer::HandleRespotEvent(int reason, unsigned int kind, unsigned int extra)
{
	if ((m_pendingEvents & eRacerEvent_Respot) == 0)
	{
		return;
	}
	float speed = 100.0f;
	bool randomStart = false;
	SlSimdMath::SlVector4 position;
	SlSimdMath::SlVector4 facing;
	SlSimdMath::SlVector4 up;
	bool fallback = false;
	if (RaceHandler::m_eRaceType == eRaceType_Arena)
	{
		if (m_respotGiven != 0)
		{
			up = m_respotAxisA;
			facing = m_respotAxisB;
			position = m_respotPosition;
			m_respotGiven = 0;
			DoRespot(position, facing, up, 0.0f, true, extra, reason, kind);
		}
		else
		{
			SlSimdMath::SlMatrix4 start;
			if (FindRandomStartLocationNearNoRacers(start) != 0)
			{
				DoRespot(start.row[3], start.row[2], start.row[1], 0.0f, true, extra, reason, kind);
			}
			else
			{
				randomStart = true;
				fallback = true;
			}
		}
	}
	else if (m_respotGiven != 0)
	{
		up = m_respotAxisA;
		facing = m_respotAxisB;
		position = m_respotPosition;
		m_respotGiven = 0;
		DoRespot(position, facing, up, 1.0f, false, extra, reason, kind);
	}
	else
	{
		if (m_lineTracker.GetRespotPosition(&position, &facing, &up, &speed) != 0)
		{
			m_lineTracker.UpdatePosition(position, 1);
			bool usable = m_lineTracker.IsOnTrack(0.0f, FLT_MAX, FLT_MAX) != 0;
			if (usable)
			{
				const unsigned int flags = m_lineTracker.m_location.m_pLine->m_flags;
				usable = (flags & Siff::NavData::NavRacingLine::eLineFlag_Disabled) == 0 && (flags & Siff::NavData::NavRacingLine::eLineFlag_Blocked) == 0;
			}
			if (!usable)
			{
				PickRandomSafeRacingLineForDriveMode(1, 1, &position, 1);
				m_lineTracker.UpdatePosition(position, 1);
				m_lineTracker.SetRespotPosition(position, 1);
				m_lineTracker.GetRespotPosition(&position, &facing, &up, &speed);
			}
			DoRespot(position, facing, up, 0.0f, false, extra, reason, kind);
		}
		else
		{
			fallback = true;
		}
	}
	if (fallback)
	{
		const unsigned int count = RaceHandler::m_pTrack->m_startLocators.GetSize();
		if (count != 0)
		{
			const unsigned int index = static_cast<unsigned char>(static_cast<int>(RandGame.genrand_u32() & 0xFF) % static_cast<int>(count & 0xFF));
			const SeInstanceTransformNode* const node = RaceHandler::m_pTrack->m_startLocators[index];
			if (node != 0)
			{
				const SlSimdMath::SlVector4 nodeUp = node->m_world.row[1];
				const SlSimdMath::SlVector4 nodeFacing = node->m_world.row[2];
				const SlSimdMath::SlVector4 nodePosition = node->m_world.row[3];
				DoRespot(nodePosition, nodeFacing, nodeUp, 0.0f, randomStart, extra, reason, kind);
			}
		}
	}
	const float now = static_cast<float>(GetTickCount()) / 1000.0f;
	if (now - m_burnTime < 3.0 && m_burnAttacker != -1)
	{
		m_burnAttacker = -1;
		m_burnTime = 0.0f;
	}
	m_pendingEvents &= ~eRacerEvent_Respot;
}

void Racer::PickRandomSafeRacingLineForDriveMode(eDriveMode driveMode, unsigned int force, unsigned int strict, SlSimdMath::SlVector4* near,
	unsigned int acceptDisabled, unsigned int localOnly)
{
	if (localOnly != 0 && (IsRemotePlayer()))
	{
		return;
	}
	const NavRacingLineLocation saved = m_lineTracker.m_location;
	int mode = static_cast<int>(driveMode);
	if (mode == eDriveMode_Any)
	{
		mode = GetDriveMode(1);
	}
	::MessageManager::Send(MSG_SET_AI_WEAPONTRACKING, 0, this, 0, 1);
	unsigned int wanted;
	unsigned int excluded;
	switch (mode)
	{
	case eDriveMode_Plane:
		wanted = Siff::NavData::NavRacingLine::eLineFlag_Plane;
		excluded = Siff::NavData::NavRacingLine::eLineFlag_Car | Siff::NavData::NavRacingLine::eLineFlag_Boat |
			Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		break;
	case eDriveMode_Boat:
		wanted = Siff::NavData::NavRacingLine::eLineFlag_Boat;
		excluded = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Car |
			Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		break;
	default:
		wanted = Siff::NavData::NavRacingLine::eLineFlag_Car;
		excluded = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Boat |
			Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		break;
	}
	const Siff::NavData::NavRacingLine* const line = m_lineTracker.m_location.m_pLine;
	const bool suits = line != 0 && (line->m_flags & wanted) != 0 &&
		(static_cast<unsigned char>(line->m_flags) & Siff::NavData::NavRacingLine::eLineFlag_Disabled) == 0;
	if (!suits || force != 0)
	{
		FindRacingLineParams query;
		query.m_position = near != 0 ? *near : GetPhysicsBody()->m_shapeTransform.row[3];
		query.m_trackDist = 0;
		query.m_maxTrackDistance = 0;
		query.m_heightAbove = FLT_MAX;
		query.m_heightBelow = FLT_MAX;
		query.m_lineMask = -1;
		query.m_lineExcludeMask = 0;
		query.m_pCurrentLine = 0;
		query.m_lineMaskPicked = -1;
		query.m_lineExcludeMaskPicked = 0;
		query.m_options = FindRacingLineParams::kOption_CheckFacing;
		query.m_takeFirst = 0;
		query.m_up = GetPhysicsBody()->m_shapeTransform.row[1];
		switch (mode)
		{
		case eDriveMode_Car:
			query.m_heightBelow = 2.5f;
			break;
		case eDriveMode_Plane:
			query.m_options = 0;
			query.m_heightBelow = 100.0f;
			query.m_heightAbove = 100.0f;
			break;
		}
		query.m_lineMaskPicked = static_cast<int>(wanted);
		query.m_lineMask = static_cast<int>(wanted);
		query.m_lineExcludeMaskPicked = excluded;
		query.m_lineExcludeMask = excluded;
		if (strict == 0)
		{
			query.m_lineMaskPicked = -1;
			query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		}
		FindRacingLineParams& params = query;
		if (m_lineTracker.PickRandomSafeRacingLine(params) != 1)
		{
			query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
			query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Disabled | Siff::NavData::NavRacingLine::eLineFlag_Blocked;
			const int second = m_lineTracker.PickRandomSafeRacingLine(params);
			if (second != 1)
			{
				NavRacingLineLocation backup(m_lineTracker.m_location);
				if (mode == eDriveMode_Car)
				{
					query.m_heightBelow = 4.0f;
				}
				bool lastTry = true;
				if (second == 0 || acceptDisabled != 0)
				{
					query.m_lineMask = static_cast<int>(query.m_lineMask | Siff::NavData::NavRacingLine::eLineFlag_Disabled);
					query.m_lineMaskPicked = static_cast<int>(query.m_lineMaskPicked | Siff::NavData::NavRacingLine::eLineFlag_Disabled);
					query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
					query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
					const int third = m_lineTracker.PickRandomSafeRacingLine(params);
					if (third == 1)
					{
						lastTry = false;
					}
					else if (third != 0)
					{
						lastTry = false;
						const float current = fabsf(0.5f - m_lineTracker.m_location.m_across);
						const float previous = fabsf(0.5f - backup.m_across);
						if ((previous < current || previous == current) && backup.m_pLine != 0)
						{
							m_lineTracker.m_location = backup;
						}
					}
				}
				if (lastTry && second == 0)
				{
					query.m_lineMaskPicked = -1;
					query.m_lineMask = -1;
					query.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
					query.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Blocked;
					if (mode == eDriveMode_Plane)
					{
						query.m_heightBelow = FLT_MAX;
						query.m_heightAbove = FLT_MAX;
					}
					m_lineTracker.PickRandomSafeRacingLine(params);
				}
			}
		}
	}
	if (m_lineTracker.m_location.m_pLine == 0)
	{
		m_lineTracker.m_location = saved;
	}
}

void Racer::CheckIfOnDisabledRacingLine(unsigned int force)
{
	const Siff::NavData::NavRacingLine* const line = m_lineTracker.m_location.m_pLine;
	if (line == 0)
	{
		return;
	}
	const unsigned int flags = line->m_flags;
	if ((flags & Siff::NavData::NavRacingLine::eLineFlag_Disabled) == 0 && (flags & Siff::NavData::NavRacingLine::eLineFlag_Blocked) == 0)
	{
		return;
	}
	if (force != 0 || (flags & Siff::NavData::NavRacingLine::eLineFlag_Blocked) != 0)
	{
		PickRandomSafeRacingLineForDriveMode(static_cast<eDriveMode>(GetDriveMode(1)), 1, 1, 0, 1, 1);
		return;
	}
	NavRacingLineTracker* const tracker = &m_lineTracker;
	for (unsigned int i = 0; i != tracker->GetCurrentSeg()->m_pLink->m_numLines; ++i)
	{
		if ((static_cast<unsigned char>(tracker->GetCurrentSeg()->m_pLink->m_pLines[i].m_pLine->m_flags) & Siff::NavData::NavRacingLine::eLineFlag_Disabled) == 0 &&
			(tracker->GetCurrentSeg()->m_pLink->m_pLines[i].m_pLine->m_flags & Siff::NavData::NavRacingLine::eLineFlag_Blocked) == 0)
		{
			PickRandomSafeRacingLineForDriveMode(static_cast<eDriveMode>(GetDriveMode(1)), 1, 1, 0, 0, 1);
			return;
		}
	}
}

void Racer::InitialiseRacerServices(bool replay)
{
	m_idleTimer = 0.0f;
	m_blinkTimer = 0.0f;
	m_alphaMul = 0.9f;
	SetAlphaMul(1.0f);
	m_hitByWeapon = 0;
	m_steerWindow = 0.0f;
	m_steerAverage = 0.0f;
	m_triggeredLightSet = 0;
	m_steerHistory.Clear();
	m_coolDown = 0.0f;
	m_respotDriveMode = 3;
	memset(&m_accelHistory, 0, sizeof(m_accelHistory));
	m_respotGiven = 0;
	m_lineTracker.ClearRespot();
	m_targetDistance = 100.0f;
	m_hitTimer1 = 3.4028235e37f;
	if (m_teleportSettings.m_state != Racer::DelayedTeleportSettings::kState_None)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->SetScreenPortalValue(m_teleportSettings.m_pRacer, 0.0f, 0.0f);
	}
	m_teleportSettings.m_state = Racer::DelayedTeleportSettings::kState_None;
	m_stateMachine.m_pOwnerObject = this;
	m_stateMachine.SetName("PlayerBehaviour");
	m_stateMachine.Flush();
	m_stateMachine.ReqGoto(StateID_BehaviourGrid);
	m_respotStateMachine.m_pOwnerObject = this;
	m_respotStateMachine.SetName("Respot");
	m_respotStateMachine.Flush();
	m_lineTracker.m_lookAhead = 20;
	m_lineTracker.m_targetWaypoint = 0xFFFFFFF6;
	m_lineTracker.m_navObjectInfo.Setup(eNavObjectType_Racer, 0.8f, -20.0f, 300.0f, NavObjectInfo::kFlag_HasVelocity | NavObjectInfo::kKind_SameLine | NavObjectInfo::kClass_High | NavObjectInfo::kFlag_Level1, 100.0f);

	if (!replay)
	{
		if (!(g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
		{
			m_services.CreateService("INVENTORY", this, 0x140);
			m_services.CreateService("EFFECT_SPINOUT", this, 8);
			m_services.CreateService("EFFECT_STUN", this, 8);
			m_services.CreateService("EFFECT_EXPLOSION", this, 8);
			m_services.CreateService("EFFECT_HOMINGMISSILE", this, 8);
			m_services.CreateService("EFFECT_ICECANNON", this, 0xC);
			m_services.CreateService("EFFECT_1STPLACEATTACK", this, 8);
			m_services.CreateService("EFFECT_BLAST", this, 8);
			m_services.CreateService("EFFECT_FLIPPY", this, 8);
			m_services.CreateService("EFFECT_SQUASH", this, 8);
			m_services.CreateService("EFFECT_SLOWDOWNSHUNT", this, 8);
			m_services.CreateService("EFFECT_UFO", this, 8);
			m_services.CreateService("RACEREFFECTS", this, 0x10C);
		}
		m_services.CreateService("MOTIONFX_RUMBLE", this, 0x140);
		m_services.CreateService("RACERAUDIO", this, 0x108);
		m_services.CreateService("TRANSFORMBUTTON", this, 0x188);
		m_services.CreateService("RACERSTUNT", this, 0x108);
		m_services.CreateService("RACERNAVMARKER", this, 0x10C);
		bool lives = false;
		unsigned int livesSize = 264;
		bool arena = false;
		if (RaceHandler::m_eRaceType == eRaceType_Arena || RaceHandler::m_eRaceType == eRaceType_Challenge)
		{
			arena = true;
			if (RaceHandler::m_pCurrentGame->m_mode == HASH_Tilt)
			{
				m_services.CreateService("RACERCARRIEDOBJECT", this, 0x108);
			}
			const unsigned int mode = RaceHandler::m_pCurrentGame->m_mode;
			if (mode == HASH_BattleArena || mode == HASH_RingRace || mode == HASH_JetSetTag)
			{
				lives = true;
				livesSize = 392;
			}
		}
		else if (RaceHandler::m_pGameSecondaryType != 0)
		{
			lives = true;
			arena = true;
		}
		if (lives)
		{
			m_services.CreateService("RACERLIVES", this, livesSize);
		}
		if (arena)
		{
			m_services.CreateService("RACERCOLLISIONSPHERE", this, 0x108);
			m_services.CreateService("RACERGHOST", this, 0x108);
		}
		if (RaceHandler::m_pCurrentGame->m_mode == HASH_HotLap ||
			RaceHandler::m_pCurrentGame->m_mode == HASH_HotLapWT)
		{
			m_services.CreateService("SPECTRESERVICE", this, 0x10C);
		}
		const bool allStars = (RaceHandler::m_pCurrentGame->m_flags & HUD::HUDElementFlag_StarBar) != 0;
		if (!(g_GameConfig.m_pEvent != 0 && g_GameConfig.m_pEvent->m_nameHash == HASH_ApprovalsViewer))
		{
			m_services.CreateService("RACER_REACTIONS", this, 0x108);
			if (GameManager::ms_pSE_RTTI_SINGLETON->m_transformsLocked == 0)
			{
				m_services.CreateService("RACERHANDOFGOD", this, 0x108);
			}
			if (allStars)
			{
				m_services.CreateService("ALLSTARPOWER", this, 0x108);
			}
			m_services.CreateService("SCORINGMOVESERVICE", this, 0x148);
			m_services.CreateService("BOOSTSERVICE", this, 0x108);
			m_services.CreateService("DRIFTBOOSTSERVICE", this, 0x108);
			m_services.CreateService("WEAPONPODMAGNET", this, 0x104);
			m_services.CreateService("ALLSTARCOINMAGNET", this, 0x104);
			m_services.CreateService("RACERSLOWDOWNSERVICE", this, 0x108);
			m_services.CreateService("VEHICLESCALINGSERVICE", this, 0x108);
			const int control = m_control;
			if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
			{
				m_services.CreateService("RACERMARKERSERVICE", this, 0x108);
				m_services.CreateService("WARNINGINDICATOR", this, 0x108);
				if (!Network_IsNetworkGame() && m_pUser != 0 && m_pUser->m_novicePilot != 0)
				{
					m_services.CreateService("NOVICEPILOTDETECTOR", this, 0x108);
				}
				m_services.CreateService("RACERMODS", this, 0x108);
			}
		}
	}

	m_services.InitialiseServices();
	m_pAudio = static_cast<RacerAudio*>(m_services.GetService(ServiceHash_RACERAUDIO));
	m_pNetworkService = static_cast<RacerNetworkService*>(m_services.GetService(ServiceHash_RACERNETWORK));
	if (m_pNetworkService == 0)
	{
		m_pNetworkService = static_cast<RacerNetworkService*>(m_services.GetService(ServiceHash_RACENETREPLAY));
	}
	if (RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD)))
	{
		handOfGod->Reset();
	}
	const int control = m_control;
	if (RaceHandler::m_eRaceType == eRaceType_Arena || control == EControlType_Remote || control == EControlType_RemoteAI)
	{
		if (RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD)))
		{
			handOfGod->m_enabled = 0;
		}
	}
	else
	{
		if (RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD)))
		{
			handOfGod->m_enabled = 1;
		}
	}
	UpdateInventory();
	if (replay)
	{
		if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
		{
			if (AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER)))
			{
				power->Stop(1);
			}
		}
		WeaponObject* const weapon = RaceHandler::m_pWorld->m_pWeaponManager->FindExistingWeapon(this, kWPN_BLAST);
		if (weapon != 0)
		{
			weapon->SetKill(1);
		}
		m_stuntAngles = g_SlVector4_Zero;
		m_accelLockout = 0.0f;
		m_weaponDebounce = 0;
		m_stuntOffset = g_SlVector4_Zero;
		m_controlFlip = -1;
		m_startBoostLevel = 0;
	}
	m_launchDirectionOverride = 0;
	m_launchSetting = 0;
	m_pendingAllStarAnim = 0;
	m_launchDirection = g_SlVector4_Zero;
}

void Racer::UpdateRacerServices(float dt)
{
	// (the physics steps since the last update counted the statuses down: Racer_StepServices)
	if (m_statusStepped == 0)
	{
		m_statusController.UpdateStatus(dt);
	}
	m_statusStepped = 0;
	UpdateAccelerationHistory(dt);
	if (m_coolDown > 0.0f)
	{
		const float step = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		m_coolDown = m_coolDown - step;
	}
	CheckIfOnDisabledRacingLine(0);
	m_lineTracker.UpdatePosition(GetPhysicsBody()->m_shapeTransform.row[3], 0);
	m_lineTracker.m_respotPending = 1;
	if (m_lineTracker.m_location.m_pLine != 0)
	{
		float limit = FLT_MAX;
		const int mode = GetDriveMode(1);
		switch (mode)
		{
		case eDriveMode_Car:
			if ((static_cast<unsigned char>(m_lineTracker.GetCurrentWaypointLink()->m_pFrom->m_lineFlags) & Siff::NavData::NavRacingLine::eLineFlag_Car) == 0)
			{
				m_lineTracker.m_respotPending = 0;
			}
			break;
		case eDriveMode_Plane:
			if ((static_cast<unsigned char>(m_lineTracker.GetCurrentWaypointLink()->m_pFrom->m_lineFlags) & Siff::NavData::NavRacingLine::eLineFlag_Plane) == 0)
			{
				m_lineTracker.m_respotPending = 0;
			}
			break;
		case eDriveMode_Boat:
			if ((static_cast<unsigned char>(m_lineTracker.GetCurrentWaypointLink()->m_pFrom->m_lineFlags) & Siff::NavData::NavRacingLine::eLineFlag_Boat) == 0)
			{
				m_lineTracker.m_respotPending = 0;
			}
			break;
		}
		const StateBase* state = m_respotStateMachine.m_pCurrent;
		if (state != 0 && state->m_id == StateID_BehaviourRespot)
		{
			m_lineTracker.m_respotPending = 0;
		}
		if (m_driveMode == eDriveMode_Car && static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_airTime == 0.0f &&
			RaceHandler::m_pCurrentGame->m_mode != HASH_RingRace)
		{
			limit = 2.5f;
		}
		if (m_driveMode == eDriveMode_Boat)
		{
			limit = 20.0f;
		}
		state = m_respotStateMachine.m_pCurrent;
		if ((state == 0 || state->m_id != StateID_BehaviourRespot) &&
			m_lineTracker.IsOnTrack(m_ringTimer, limit, FLT_MAX) == 0 &&
			(m_driveMode != eDriveMode_Plane || m_lineTracker.m_pFixedLine == 0))
		{
			const Siff::NavData::NavRacingLine* const line = m_lineTracker.m_location.m_pLine;
			const unsigned int disabled = (line != 0 && (static_cast<unsigned char>(line->m_flags) & Siff::NavData::NavRacingLine::eLineFlag_Disabled) != 0);
			PickRandomSafeRacingLineForDriveMode(1, 1, 0, disabled);
		}
		if (m_driveMode == eDriveMode_Car && static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_airTime > 8.0f)
		{
			m_lineTracker.m_respotPending = 0;
		}
		if (m_driveMode == eDriveMode_Boat)
		{
			RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD));
			if (handOfGod != 0 && handOfGod->TestBoatGrounded(1000.0f) != 0)
			{
				m_lineTracker.m_respotPending = 0;
			}
			WaterSurfaceProperties water(1);
			const SlSimdMath::SlVector4 below = SlSimdMath::SlVec(GetPhysicsBody()->m_shapeTransform.row[3]) - SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
			if (GetWaterProperties3(below, water) != 0 && water.m_depth <= 0.1f)
			{
				m_lineTracker.m_respotPending = 0;
			}
		}
	}
	m_lineTracker.m_navObjectInfo.m_velocity = GetPhysicsBody()->m_velocity.m_linear;
	// (not in the original: the services each at every tick or the 60 Hz tick's, ServiceList::UpdateServices)
	m_services.UpdateServices(dt);
	{
		// the behaviours: the player's controls, the AI's
		SeTickRate::TickPart part(SeTickRate::kPart_RacerBehaviour, dt);
		if (part.m_runs != 0)
		{
			m_stateMachine.OnUpdate();
		}
	}
	// not in the original: a test run's stunt car (RaceHandler_StuntTestCar) reads its key here as a player's stunt
	// stick is read by its behaviour above, unless the physics steps did (Racer_StepStuntInput)
	if (this == RaceHandler_StuntTestCar())
	{
		if (m_stuntStepRead == 0)
		{
			Racer_StuntTestRead(this, 0);
		}
		m_stuntStepRead = 0;
	}
	// the respot behaviour: its timers run on the clock's frame time (the tick's, in the tick view)
	m_respotStateMachine.OnUpdate();
}

void Racer::UpdateVehicleSetups()
{
	const int stat = GetHandlingStat();
	if (m_handlingStatApplied != stat)
	{
		UpdateCarSetup();
		UpdateBoatSetup();
		UpdatePlaneSetup();
		UpdateCameras();
		m_handlingStatApplied = stat;
	}
	float boostOn = 0.0f;
	float boostOn2 = 0.0f;
	float wheelB = 1.0f;
	float wheelA = 1.0f;
	float engine = 1.0f;
	float grip = 1.0f;
	float boatA = 1.0f;
	float boatB = 1.0f;
	m_topSpeedMph = 100.0f;
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		m_topSpeedMph = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pSetup->m_aerodynamics.m_mFTerminalVelocityMph;
		break;
	case eDriveMode_Plane:
	{
		m_topSpeedMph = static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->m_setup.m_main.m_maxSpeed;
		break;
	}
	case eDriveMode_Boat:
		m_topSpeedMph = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->m_pSetup->m_outboardMotor.m_mFTopSpeed;
		break;
	}
	m_topSpeed = m_topSpeedMph;
	float speed = GetCarClassSpeedMul();
	m_classTopSpeed = speed * m_topSpeedMph;
	const AllStar::RacerAllStarPower* const power = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
	if (power != 0)
	{
		speed = power->GetTopSpeedMul() * speed;
	}
	speed = m_speedMul * speed;
	if ((m_statusController.m_activeStatusMask & status_Ghost) != 0)
	{
		speed = GameDatabase::m_pRacerParams->m_classSettings.m_ghostSpeedMul * speed;
		grip = GameDatabase::m_pRacerParams->m_classSettings.m_ghostDragMul;
	}
	if (RaceHandler::m_pGameType != 0)
	{
		speed = RaceHandler::m_pGameType->GetVehicleClassMul(this, speed);
		speed = m_gameTypeSpeedMul * speed;
	}
	speed = m_speedMul2 * speed;
	grip = m_gripMul * grip;
	float capped = speed;
	float limit = speed;
	const float top = speed * m_topSpeed;
	m_topSpeed = top;
	m_boostSpeed = top;
	switch (m_driveMode)
	{
	case eDriveMode_Car:
		m_boostSpeed = top * TopBoostLevel()->m_carTopSpeedMul;
		break;
	case eDriveMode_Plane:
	{
		m_boostSpeed = top * TopBoostLevel()->m_planeTopSpeedMul;
		break;
	}
	case eDriveMode_Boat:
		m_boostSpeed = top * TopBoostLevel()->m_boatTopSpeedMul;
		break;
	}

	if (IsBoosting())
	{
		float curveValue = 1.0f;
		switch (m_driveMode)
		{
		case eDriveMode_Car:
			curveValue = (GetHandlingStat() == kHandlingStat_Alternate ? m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_carArenaCurves
				: m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_carRacingCurves).m_boostMul.GetValue(static_cast<float>(GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_boost, m_pRacerInfo, &RacerInfo::m_boostBonus, &RacerInfo::m_boost)));
			break;
		case eDriveMode_Plane:
		{
			curveValue = (GetHandlingStat() == kHandlingStat_Alternate ? m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_planeArenaCurves
				: m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_planeRacingCurves).m_boostMul.GetValue(static_cast<float>(GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_boost, m_pRacerInfo, &RacerInfo::m_boostBonus, &RacerInfo::m_boost)));
			break;
		}
		case eDriveMode_Boat:
			curveValue = (GetHandlingStat() == kHandlingStat_Alternate ? m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatArenaCurves
				: m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_boatRacingCurves).m_boostMul.GetValue(static_cast<float>(GetStatLevel(GameDatabase::m_pRacerParams->m_statOverride.m_boost, m_pRacerInfo, &RacerInfo::m_boostBonus, &RacerInfo::m_boost)));
			break;
		}
		const float boost = ((m_boostLevelsAbove - 1.0f) < 0.0f ? 0.0f : (m_boostLevelsAbove - 1.0f)) * curveValue + 1.0f;
		capped = boost * capped;
		wheelB = m_boostTuning[0];
		wheelA = m_boostTuning[1];
		engine = m_boostTuning[2];
		grip = m_boostTuning[3] * grip;
		boatA = m_boostTuning[4];
		boatB = m_boostTuning[5];
		limit = speed < boost ? boost : speed;
		RacerSlowdownService* const slowdown = static_cast<RacerSlowdownService*>(m_services.GetService(ServiceHash_RACERSLOWDOWNSERVICE));
		if (slowdown != 0)
		{
			slowdown->Reset();
		}
	}
	// (NaN: the limit is taken unless it is greater)
	capped = limit > capped ? capped : limit;
	m_topSpeedMph = capped * m_topSpeedMph;
	switch (m_driveMode)
	{
	case eDriveMode_Car:
	{
		CarPhysics* const body = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody);
		body->SetTopSpeedMul(capped);
		CarDriveDifferential* const ratio = body->m_pDriveLine->m_pDifferential;
		if (IsBoosting())
		{
			const float baseSpeed = body->m_pSetup->m_driveline.m_mFFinalDriveRatio;
			float targetSpeed = baseSpeed;
			if (m_topSpeedMph != 0.0f)
			{
				const float wheelRadius = body->m_averageWheelRadius;
				targetSpeed = body->m_pDriveLine->m_pGearbox->GetMaxSpeed() * wheelRadius /
					static_cast<float>(m_topSpeedMph * kMphToMetresPerSecond);
			}
			float driveRatio = 1.0f;
			if (baseSpeed != 0.0f)
			{
				driveRatio = targetSpeed / baseSpeed;
			}
			CarDriveDifferential* const driveline = body->m_pDriveLine->m_pDifferential;
			const bool changed = driveRatio != driveline->m_ratioScale;
			driveline->m_ratioScale = driveRatio;
			if (changed)
			{
				static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->SetDriveLineToMatchSpeed();
			}
			boostOn = 1.0f;
			boostOn2 = 1.0f;
		}
		else
		{
			ratio->m_ratioScale = 1.0f;
		}
		for (unsigned int wheel = 0; wheel < 4; ++wheel)
		{
			CarWheel* const tyre = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pWheels[wheel];
			tyre->m_forwardGripMul = wheelA;
			tyre->m_sideGripMul = wheelB;
			tyre->m_minAntiPitch = boostOn;
			tyre->m_minAntiRoll = boostOn2;
		}
		CarEngine* const carEngine = static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pDriveLine->m_pEngine;
		carEngine->m_boostTorqueScale = engine;
		carEngine->CalculateIdleThrottle();
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pAerodynamics->m_dragMul = grip;
		static_cast<CarPhysics*>(m_models[eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_turnRateScale = 1.0f;
		break;
	}
	case eDriveMode_Plane:
	{
		static_cast<SlAeroplane*>(m_models[eVehicleType_Plane].m_pBody)->SetTopSpeedMul(capped);
		break;
	}
	case eDriveMode_Boat:
	{
		static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody)->SetTopSpeedMul(capped);
		if (IsBoosting())
		{
			boostOn = 1.0f;
		}
		BoatPhysics* const boat = static_cast<BoatPhysics*>(m_models[eVehicleType_Boat].m_pBody);
		boat->m_pMotor->m_thrustMul = boatA;
		boat->m_pMotor->m_torqueMul = boatA;
		boat->m_pBuoyancy->m_dragScale = boatB;
		boat->m_pMotor->m_minAntiPitch = boostOn;
		break;
	}
	}
}

// the speeds the field of view and the speed shake work between
void Racer::UpdateCamerChaseSpeedParams(SlCameraChaseParams* params, float scale)
{
	params->m_fovDef.m_fFovMaxSpeed = params->m_fovDef.m_fFovMaxSpeed * scale;
	params->m_fovDef.m_fFovMinSpeed = params->m_fovDef.m_fFovMinSpeed * scale;
	params->m_shakeDef.m_fSpeedMaxSpeed = scale * params->m_shakeDef.m_fSpeedMaxSpeed;
	params->m_shakeDef.m_fSpeedMinSpeed = scale * params->m_shakeDef.m_fSpeedMinSpeed;
}

ControlScheme* Racer::GetControlScheme() const
{
	int scheme;
	switch (m_driveMode)
	{
	case eDriveMode_Plane:
		scheme = 2;
		break;
	case eDriveMode_Boat:
		scheme = 1;
		break;
	default:
		scheme = 0;
		break;
	}
	::User* const user = m_pUser;
	SlGamepad* gamepad = 0;
	if (m_control == EControlType_Pad1 && user->m_controlOptions.GetActiveAltControl() != UserControlOptions::kAltControl_Pad &&
		g_pTouchScreenDevice != 0)
	{
		gamepad = g_pTouchScreenDevice;
	}
	else
	{
		const SlInputDeviceVector* const devices = g_pInputDevices;
		const unsigned int index = static_cast<unsigned int>(m_control);
		if (devices != 0)
		{
			const unsigned int count = static_cast<unsigned int>(devices->size());
			if (index < count && count != 0 && index < count)
			{
				gamepad = static_cast<SlGamepad*>((*devices)[index]);
			}
		}
	}
	return &ControlSchemeList::GetPadSchemeList(gamepad, user)->m_schemes[scheme];
}

// a local human flying the plane form shows a crosshair on its viewport (HUD message HUD_MSG_SMALL_AIR_RETICULE_SHOW
// with the screen position in 0..1000, the racer and whether a target is locked; message 0x21 hides it). With the
// air machine gun (type 7) the crosshair follows the machine gun's aim point and locks when the aimed-at racer projects
// within 0.025 of it; with tilt or touch controls the crosshair sits the racer record's distance ahead of the plane.
// Points behind the camera hide it. (dt: the clock's step at a tick, the time since the last at a display frame)
void Racer::UpdatePlaneCrosshair(float dt)
{
	const int control = m_control;
	if (control == EControlType_AI || control == EControlType_RemoteAI || control == EControlType_Remote || m_view == kNoView)
	{
		return;
	}
	if (m_driveMode == eDriveMode_Plane && m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE) != 0 &&
		static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_state == RacerTransformState_Idle)
	{
		const RacerHoverSetup& data = GameDatabase::m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups->m_hoverSetup;
		const SeWindowNode* viewport;
		{
			const SePtr<SeWindowNode> node = RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(this);
			viewport = node.Get();
		}
		if (viewport != 0 && GetPhysicsBody() != 0)
		{
			Inventory* const inventory = static_cast<Inventory*>(m_services.GetService(ServiceHash_INVENTORY));
			WeaponLauncherBase* const launcher = inventory != 0 ? inventory->GetCurrentWeaponLauncher() : 0;
			if (launcher != 0 && launcher->GetWeaponType(0) == kWPN_AIR_MACHINEGUN)
			{
				Racer* target = 0;
				SlSimdMath::SlVector4 aim;
				WeaponObject_MachineGun::GetWeaponTargetPosition(this, aim, m_targetDistance, dt, target);
				aim = SlSimdMath::TransformPoint(SlSimdMath::SlVec(RacerMarkers_DrawnPosition(this, aim)), viewport->m_pCamera->m_View_Projection);
				const SlSimdMath::SlVector4& screen = aim;
				const float x = screen.X() / screen.W();
				const float y = screen.Y() / screen.W();
				if (screen.Z() > 0.0f)
				{
					int locked = 0;
					if (target != 0)
					{
						const SlSimdMath::SlVector4 projected = SlSimdMath::TransformPoint(SlSimdMath::SlVec(RacerMarkers_DrawnPosition(target)), viewport->m_pCamera->m_View_Projection);
						const SlSimdMath::SlVector4& other = projected;
						if (other.Z() > 0.0f)
						{
							const float otherX = other.X() / other.W();
							if (fabsf(otherX - x) < kLockTolerance)
							{
								const float otherY = other.Y() / other.W();
								if (fabsf(otherY - y) < kLockTolerance)
								{
									locked = 1;
								}
							}
						}
					}
					const HUD::MsgParam message[4] =
					{
						HUD::MsgParam((x + 1.0f) * 0.5f * 1000.0f),
						HUD::MsgParam((1.0f - (y + 1.0f) * 0.5f) * 1000.0f),
						HUD::MsgParam(this),
						HUD::MsgParam(locked)
					};
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SMALL_AIR_RETICULE_SHOW, m_view,
						message, 4);
					return;
				}
			}
			else if (data.m_crosshairEnabled != 0 && (IsUsingTiltControls() || IsUsingTouchControls() != 0))
			{
				const SlSimdMath::SlVec distance = SlSimdMath::SplatX(SlSimdMath::SlVec(_mm_load_ss(&data.m_crosshairDistance)));
				const SlSimdMath::SlVec scaled = SlSimdMath::SlVec(GetPhysicsBody()->m_shapeTransform.row[2]) * distance;
				const SlSimdMath::SlVector4 projected = SlSimdMath::TransformPoint(SlSimdMath::SlVec(RacerMarkers_DrawnPosition(this, SlSimdMath::SlVector4(scaled + SlSimdMath::SlVec(GetPhysicsBody()->m_shapeTransform.row[3])))), viewport->m_pCamera->m_View_Projection);
				const SlSimdMath::SlVector4& screen = projected;
				if (screen.Z() > 0.0f)
				{
					const float x = screen.X() / screen.W();
					const float y = screen.Y() / screen.W();
					const HUD::MsgParam message[4] =
					{
						HUD::MsgParam((x + 1.0f) * 0.5f * 1000.0f),
						HUD::MsgParam((1.0f - (y + 1.0f) * 0.5f) * 1000.0f),
						HUD::MsgParam(this),
						HUD::MsgParam(0)
					};
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SMALL_AIR_RETICULE_SHOW, m_view,
						message, 4);
					return;
				}
			}
		}
	}
	RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_SMALL_AIR_RETICULE_HIDE, m_view, 0, 0);
}

Racer::~Racer()
{
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world
		.Remove(&m_collisionRay);
	m_pShakeParams = 0;
	m_services.DestroyServices();
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_models[static_cast<int>(i)].Destroy();
	}
	m_pNode->RemoveFromGraph(1);
	SeInstanceEntityNode::ForgetDrawn(m_pNode.Get());  // not in the original
	delete m_pRacerStats;
	m_pRacerStats = 0;
	delete m_pGameCamera;
	m_pGameCamera = 0;
	delete m_pPlaneUpListener;
	m_pPlaneUpListener = 0;
	delete m_pPlaneUserCollision;
	m_pPlaneUserCollision = 0;
	delete m_pHoverPlaneUpListener;
	m_pHoverPlaneUpListener = 0;
	delete m_pJumpAssist;
	m_pJumpAssist = 0;
	delete m_pNearMissPlane;
	m_pNearMissPlane = 0;
	delete m_pGhostLine;
	m_pGhostLine = 0;
}

void Racer::UpdateMotionSteering(float dt)
{
	::User* const options = m_pUser;
	if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing && options != 0 &&
		options->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Tilt)
	{
		const RacerVehicleSetups* const data = m_pRacerInfo->m_pSetupOverrides->m_pVehicleSetups;
		const RacerHoverSetup::ControlSchemeSetup* steering = &data->m_hoverSetup.m_controlSchemes[5];
		::User* const options2 = m_pUser;
		if (options2 != 0 && options2->m_controlOptions.GetActiveAltControl() == UserControlOptions::kAltControl_Touch)
		{
			steering = &data->m_hoverSetup.m_controlSchemes[6];
		}
		const float elapsed = dt + m_steerWindow;
		m_steerWindow = elapsed;
		const bool record = m_driveMode != eDriveMode_Plane || elapsed < steering->m_steerRecordTime;
		m_steerWindow = !(steering->m_steerWindowMax > elapsed) ? steering->m_steerWindowMax : m_steerWindow;
		if (record)
		{
			const ControlScheme* const scheme = GetControlScheme();
			SlInputDevice* const pad = GetGamepad();
			const double left = scheme->GetInputAmount(eControlFunction_MotionForward, pad, eControlButtonType_Down, 0);
			const float right = scheme->GetInputAmount(eControlFunction_MotionBack, pad, eControlButtonType_Down, 0);
			m_steerHistory.Add(static_cast<float>((left - right) * 360.0f), dt);
		}
		m_steerHistory.GetAverage(m_steerWindow, &m_steerAverage);
		return;
	}
	m_steerWindow = 0.0f;
	m_steerAverage = 0.0f;
	m_steerHistory.Clear();
}

// Racer(creation, index, info): the racer's members get their defaults (no viewport, drive mode 0,
// no handling stat yet, the car creation's two names, the respot transform, the collision ray,
// the status controller, the racing line tracker, both state machines, the services, the respot
// and teleport state, the steering history, the visual blend at rest, the model scale from the
// racer info, no race timer), its scene nodes are created, the jump assist, near-miss plane and
// novice pilot aid are allocated, the transform and animation services created, the four vehicle
// models built from the creation's files and the racer info's animation sets (with the plane's
// and boat's procedural fans, props and swirls), the stats, game camera and plane listeners
// allocated, the setups applied, the car body taken out of the physics world, the collision ray
// put in, and the network (or replay) service created.
Racer::Racer(CarCreation& creation, unsigned int index, RacerInfo* info)
	: m_unknown14(-1), m_replayGhost(creation.m_flags & CarCreation::kCreate_ReplayGhost), m_useCarSkeleton(0), m_aiRollingRoad(0), m_unknownBit5(0),
	m_unknownBit6(0), m_pursuitHit(0), m_weaponDebounce(0), m_index(index), m_pRacerInfo(info), m_pUser(0),
	m_pDriver(0), m_pendingEvents(0), m_view(-1), m_renderMask(0),
	m_driveMode(eDriveMode_Car), m_respotDriveMode(3), m_handlingStatApplied(0), m_handlingStatOverride(-1),
	m_brakeScale(0.0f), m_pendingAllStarAnim(0), m_pGameCamera(0), m_unknownC1C0(0), m_lastShieldAttacker(0),
	m_pPlaneUserCollision(0), m_pPlaneUpListener(0), m_pAudio(0),
	m_characterName(creation.m_characterName), m_name2(creation.m_name2), m_pTrack(0),
	m_respotPosition(SlSimdMath::SlVec::Zero()),
	m_respotAxisA(g_SlVector4_YAxis),
	m_respotAxisB(g_SlVector4_ZAxis),
	m_respotBlend(1.0f), m_respotGiven(0), m_unknownC270(0),
	m_targetSet(0), m_targetChanged(1), m_targetKind(ArenaTarget_None), m_control(-1), m_pNetRacingLine(0)
{
	m_unknownD70C = 0.0f;
	m_unknownD714 = 0;
	m_unknownD710 = 0.0f;
	m_pNetworkService = 0;
	m_ringTimer = -0.5f;
	m_hitState = kHitState_None;
	m_pShakeParams = 0;
	m_teleportSettings.m_state = Racer::DelayedTeleportSettings::kState_None;
	m_teleportSettings.m_timer = 0.0f;
	m_teleportSettings.m_pRacer = 0;
	m_teleportSettings.m_fade = 0.0f;
	m_teleportSettings.m_pEntry = 0;
	m_teleportSettings.m_pExit = 0;
	m_stuntAngles = g_SlVector4_Zero;
	m_stuntOffset = g_SlVector4_Zero;
	m_controlFlip = -1;
	m_startBoostLevel = 0;
	m_accelLockout = 0.0f;
	memset(&m_accelHistory, 0, sizeof(m_accelHistory));
	m_experience = 0;
	m_steerHistory.Clear();
	m_bumped = 0;
	m_enabled = 1;
	m_enableDrift = 1;
	m_reverseSteering = 0;
	m_enableWeapons = 1;
	m_stuntPressed = 0;
	m_icon = 0;
	m_targetDistance = 100.0f;
	m_alphaMul = 1.0f;
	m_blinkTimer = 0.0f;
	m_lastAttacker = -1;
	m_idleTimer = 0.0f;
	m_steerWindow = 0.0f;
	m_steerAverage = 0.0f;
	m_steerHistory.Clear();
	m_hitFadeLeft = 0.0f;
	m_hitFadeTime = 0.0f;
	m_hitFade = 1.0f;
	m_triggeredLightSet = 0;
	m_unknownD74C = 0;
	m_unknownC140 = 0xFF;
	m_stuntRollTrim = 0.0f;
	m_unknownC144 = 0xFF;
	m_stuntPitchTrim = 0.0f;
	m_teleportSettings.m_pRacer = this;
	m_hitByWeapon = 0;
	m_modelScale = info->m_globalScale;
	m_isAlternateVersion = 0;
	m_useCarSkeleton = 0;
	m_onJumboMap = 0;
	m_hitTimer0 = 0.0f;
	m_respotGiven = 0;
	m_burnAttacker = -1;
	m_hitTimer1 = 3.4028235e37f;
	m_burnTime = 0.0f;
	m_pNode = SeCreateNode<SeInstanceTransformNode>();
	m_pShadowNode = SeCreateNode<SeInstanceTransformNode>();

	m_pJumpAssist = new JumpAssist(this);
	m_pNearMissPlane = new (16) NearMissPlane(this);
	m_pGhostLine = new NovicePilotsAid();

	m_classTopSpeed = 100.0f;
	m_topSpeedMph = 100.0f;
	m_topSpeed = 100.0f;
	m_boostSpeed = 100.0f;
	m_speedMul = 1.0f;
	m_gameTypeSpeedMul = 1.0f;
	m_boostLevelsAbove = 1.0f;
	m_speedMul2 = 1.0f;
	m_gripMul = 1.0f;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_boostTuning[i] = 1.0f;
	}
	m_stickSensitivityX = 0.0f;
	m_stickSensitivityY = 0.0f;
	m_brakeScale = 0.0f;
	m_boostTuning[4] = 1.0f;
	m_boostTuning[5] = 1.0f;
	const float angle = 0.0f;
	SlSimdMath::QuaternionAxisAngle(SlSimdMath::SlVec(g_SlVector4_YAxis), angle * 0.5f).Store(m_visualBlendStart);
	m_hitFadeLeft = 0.0f;
	m_hitFadeTime = 0.0f;
	m_gridSlot = 0;
	m_lap = 0;
	m_replay = 0;
	m_statusStepped = 0;
	m_stuntStepRead = 0;
	m_pendingEvents = 0;
	m_statusController.ClearAllStatus();
	m_mask |= MessageReceiver::kGroup_Racers;

	m_services.CreateService("RACERTRANSFORMSERVICE", this, 0x108);
	m_services.CreateService("RACERANIMATION", this, 0x120);
	RacerAnimation* const animation = static_cast<RacerAnimation*>(m_services.GetService(ServiceHash_RACERANIMATION));
	if (animation != 0)
	{
		m_pAnimationParams = &animation->m_params;
		m_pAnimationParams->m_pRacer = this;
	}
	AnimationManager* const animations = RaceHandler::m_pWorld->m_pAnimationManager;
	m_models[::eVehicleType_Car].Create(this, ::eVehicleType_Car, creation.m_carFile.Get(), animations->GetAnimDefs("car", info->m_pCarAnimationFilePrefix),
		m_pAnimationParams, info);
	m_models[::eVehicleType_Plane].Create(this, ::eVehicleType_Plane, creation.m_planeFile.Get(), animations->GetAnimDefs("plane", info->m_pPlaneAnimationFilePrefix),
		m_pAnimationParams, info);
	m_models[::eVehicleType_Boat].Create(this, ::eVehicleType_Boat, creation.m_boatFile.Get(), animations->GetAnimDefs("boat", info->m_pBoatAnimationFilePrefix),
		m_pAnimationParams, info);
	m_models[::eVehicleType_Transform].Create(this, ::eVehicleType_Transform, creation.m_transformFile.Get(),
		animations->GetAnimDefs("transform", info->m_pTransformAnimationFilePrefix),
		m_pAnimationParams, info);
	if (index != 0)
	{
		m_models[eVehicleType_Car].m_pBody->m_collisionEnabled = 0;
		m_models[eVehicleType_Plane].m_pBody->m_collisionEnabled = 0;
		m_models[eVehicleType_Boat].m_pBody->m_collisionEnabled = 0;
	}
	m_models[::eVehicleType_Boat].AddProcNode("SE_ENTITY_L_Fanblade", AnimationProcNode::kAxis_Z, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Boat].AddProcNode("SE_ENTITY_R_Fanblade", AnimationProcNode::kAxis_Z, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Plane].AddProcNode("SE_ENTITY_L_Prop_Rear", AnimationProcNode::kAxis_Y, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Plane].AddProcNode("SE_ENTITY_L_Prop_Front", AnimationProcNode::kAxis_Y, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Plane].AddProcNode("SE_ENTITY_R_Prop_Rear", AnimationProcNode::kAxis_Y, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Plane].AddProcNode("SE_ENTITY_R_Prop_Front", AnimationProcNode::kAxis_Y, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Boat].AddProcNode("SE_ENTITY_locator11", AnimationProcNode::kAxis_Z, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Boat].AddProcNode("SE_ENTITY_locator12", AnimationProcNode::kAxis_Z, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Boat].AddProcNode("SE_LOCATOR_L_Swirl_Propulsion", AnimationProcNode::kAxis_Z, AnimationProcNode::kInput_Throttle, m_pAnimationParams);
	m_models[::eVehicleType_Boat].AddProcNode("SE_LOCATOR_R_Swirl_Propulsion", AnimationProcNode::kAxis_Z, AnimationProcNode::kInput_Throttle, m_pAnimationParams);

	m_pRacerStats = new (16) RacerStats(this);
	m_pGameCamera = new (16) GameCamera(this);
	m_pPlaneUpListener = new (16) RacerPlaneUpListener(this);
	m_pHoverPlaneUpListener = new (16) RacerHoverPlaneUpListener();
	m_pPlaneUserCollision = new (16) RacerPlaneUserCollision(this);
	ApplyFMStatPerks();
	UpdateCameras();
	UpdateCarSetup();
	UpdateBoatSetup();
	UpdatePlaneSetup();
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(m_models[eVehicleType_Car].m_pBody);
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world
		.Add(&m_collisionRay);
	m_services.CreateService(Network_IsNetworkGame() ? "RACERNETWORK" : "RACENETREPLAY", this, 0x104);
	memset(&m_accelHistory, 0, sizeof(m_accelHistory));
	m_lowLod = 0;
	m_keepLives = 0;
	m_launchSetting = 0;
}

// The rest of the vehicles' clamped control setters, which RacerTransformService hands the old vehicle's throttle,
// brake and steering when the racer changes vehicle: the car's and the boat's (the plane's are further down);
// steering is clamped to [-1, 1], the rest to [0, 1] (the boat's to [-1, 1] too).
void CarControls::SetThrottleAxis(float value)
{
	m_throttleAxis = value;
	m_throttleAxis = m_throttleAxis < 0.0f ? 0.0f : (m_throttleAxis > 1.0f ? 1.0f : m_throttleAxis);                                   // stored raw, then clamped in place
}

void CarControls::SetSteerAxis(float value)
{
	m_steerAxis = value;
	m_steerAxis = m_steerAxis < -1.0f ? -1.0f : (m_steerAxis > 1.0f ? 1.0f : m_steerAxis);                               // stored raw, then clamped in place
}

void CarControls::SetBrakeAxis(float value)
{
	m_brakeAxis = value;
	m_brakeAxis = m_brakeAxis < 0.0f ? 0.0f : (m_brakeAxis > 1.0f ? 1.0f : m_brakeAxis);                                   // stored raw, then clamped in place
}

void CarControls::SetThrottleTarget(float value)
{
	m_throttleTarget = value;
	m_throttleTarget = m_throttleTarget < 0.0f ? 0.0f : (m_throttleTarget > 1.0f ? 1.0f : m_throttleTarget);                                   // stored raw, then clamped in place
}

void CarControls::SetBrakeTarget(float value)
{
	m_brakeTarget = value;
	m_brakeTarget = m_brakeTarget < 0.0f ? 0.0f : (m_brakeTarget > 1.0f ? 1.0f : m_brakeTarget);                                   // stored raw, then clamped in place
}

void BoatControls::SetThrottleAxis(float value)
{
	m_throttleAxis = value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value);
}

void BoatControls::SetBrakeAxis(float value)
{
	m_brakeAxis = value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value);
}

void BoatControls::SetSteerAxis(float value)
{
	m_steerAxis = value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value);
}

void Racer::OnUpdateNodeTransform(float dt)
{
	if (m_hitFadeLeft > 0.0f)
	{
		m_hitFadeLeft -= dt;
		if (m_hitFadeLeft < 0.0f)
		{
			m_hitFadeLeft = 0.0f;
		}
	}
	if (m_hitFadeLeft > 0.0f && m_hitFadeTime > 0.0f)
	{
		const float ratio = m_hitFadeLeft / m_hitFadeTime;
		const float angle = static_cast<float>(ratio * static_cast<double>(kPi));
		m_hitFade = (cosf(angle) + 1.0f) * 0.5f;
	}
	else
	{
		m_hitFade = 1.0f;
	}
	const int mode = m_driveMode;
	if (mode == eDriveMode_Car || mode == eDriveMode_Plane)
	{
		m_stuntRollTrim = SeTickRate::Factor(1.0f - m_hitFade, SeTickRate::N()) * m_stuntRollTrim; // per 60 Hz step (SeTickRate)
	}
	if (mode == eDriveMode_Car || mode == eDriveMode_Boat)
	{
		m_stuntPitchTrim = SeTickRate::Factor(1.0f - m_hitFade, SeTickRate::N()) * m_stuntPitchTrim;
	}
	if (mode == eDriveMode_Car)
	{
		UpdateVehiclePositions(m_models[eVehicleType_Car].m_pBody->m_worldTransform);
	}
	if (m_driveMode == eDriveMode_Plane)
	{
		UpdateVehiclePositions(m_models[eVehicleType_Plane].m_pBody->m_worldTransform);
	}
	if (m_driveMode == eDriveMode_Boat)
	{
		UpdateVehiclePositions(m_models[eVehicleType_Boat].m_pBody->m_worldTransform);
	}
	RacerLives* const lives = static_cast<RacerLives*>(m_services.GetService(ServiceHash_RACERLIVES));
	if (lives != 0)
	{
		lives->UpdateTransform();
	}
	RacerGhost* const ghost = static_cast<RacerGhost*>(m_services.GetService(ServiceHash_RACERGHOST));
	if (ghost != 0)
	{
		ghost->UpdateTransform();
	}
	const unsigned int status = m_statusController.m_activeStatusMask;
	if ((status & status_Ghost) == 0 && (status & status_Immune) != 0 && (status & status_NoFlash) == 0)
	{
		m_blinkTimer -= dt;
		if (m_blinkTimer <= 0.0f)
		{
			m_blinkTimer = kBlinkPeriod;
		}
		SetAlphaMul(m_blinkTimer > 0.075f ? 0.0f : 1.0f);
		return;
	}
	SetAlphaMul(1.0f);
}

// Not in the original: the vehicle's moving parts (wheels rolled, steered and placed on their rays, props, rudders,
// wing flaps, thrusters) follow every physics step (SeTickRate), as the body does, so the display's blend between steps
// moves them smoothly instead of in 60 Hz steps. While physics is stopped they stay in the 60 Hz update.
static int Racer_PhysicsRunning()
{
	return SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running != 0;
}

// Not in the original: the stunt stick read at every physics step (SeTickRate) for a local player on a pad's or the
// keyboard's controls (BehaviourHuman::StepStuntInput), before the stunt service's step: a flick starts its stunt at
// the step after it instead of after the next 60 Hz input read and update (on average about 6 ms sooner at 240 Hz),
// and one shorter than a 60 Hz tick is not missed. The 60 Hz update then leaves the stunt to it (m_stuntStepRead).
// A test run's stunt car reads the test's key the same way (RaceHandler_StuntTestCar).
static void Racer_StepStuntInput(Racer* racer)
{
	StateBase* const state = racer->m_stateMachine.m_pCurrent;
	if (state != 0 && state->m_id == StateID_BehaviourHuman)
	{
		if (static_cast<BehaviourHuman*>(state)->StepStuntInput() != 0)
		{
			racer->m_stuntStepRead = 1;
		}
		return;
	}
	if (racer == RaceHandler_StuntTestCar() && Racer_StuntTestRead(racer, 1) != 0)
	{
		racer->m_stuntStepRead = 1;
	}
}

// the stunt test's key read as a player's stunt stick (side: between the input updates, at a step)
static int Racer_StuntTestRead(Racer* racer, int side)
{
	const ControlScheme* scheme = 0;
	SlGamepadVirtual_Platform* const pad = RaceHandler_StuntTestPad(racer, &scheme);
	if (pad == 0)
	{
		return 0;
	}
	const int read = side != 0 ? pad->BeginSideRead() : 1;
	const int stunt = read != 0 ? BehaviourHuman::ReadStuntButtons(scheme, pad, 0) : eStuntDirection_None;
	if (side != 0)
	{
		pad->EndSideRead();
	}
	if (read == 0)
	{
		return 0;
	}
	s_Racer_stuntTestWriting = 1;
	racer->HandleInputStunt(stunt);
	s_Racer_stuntTestWriting = 0;
	return 1;
}

// Not in the original: the racer services that move the vehicle or that its physics step reads (the input group,
// SeTickRate: ServiceBase::StepService) advance after each physics step while physics runs, as the 60 Hz
// update did after its step, and the vehicle's setups are set from them for the next step: the timed statuses,
// the boosts, the slow downs, the weapon hits' effects, the drift boost and the stunts. They see the step's own
// collision hit (the listener holds it until the next step's reset; the 60 Hz readers see the 60 Hz tick's strongest,
// RacerCollisionListener_RestoreTickHits). With physics stopped, the update advances them as the original did.
static void Racer_StepServices(Racer* racer, float dt)
{
	Racer_StepStuntInput(racer);
	// the timed statuses first, as the 60 Hz update had them (Racer::UpdateRacerServices): the weapon effects switch
	// on and off by them
	racer->m_statusController.UpdateStatus(dt);
	racer->m_statusStepped = 1;
	racer->m_services.StepServices(dt);
	// (the vehicle setups the services' changes make are set at the 60 Hz update, as the original (Racer::Update),
	// not here: setting them also gives the wheels back the side grip the arcade drift takes away while it turns the
	// car, which the original's physics lacked until the next 60 Hz update; set at every step the cars drifted faster,
	// race 0,0's laps 2-6 % shorter)
}

// the original's part updates for the racer's current vehicle (the car's skid marks only with skidMarks)
static void Racer_UpdateVehicleParts(VehicleModel* vehicle, int model, float dt, int skidMarks)
{
	if (model == eVehicleType_Car)
	{
		if (skidMarks != 0)
		{
			vehicle->UpdateWheelPositions(dt);
		}
		else
		{
			vehicle->UpdateWheelRoll(dt);
			vehicle->UpdateWheelTurn(dt);
			vehicle->UpdateWheelPosition(dt);
			// with the racer's part held to the 60 Hz tick (SART_HOLDMASK) the skid marks' points are the
			// 60 Hz update's, and each step draws its own point past them, so the marks reach the wheels every frame;
			// else each tick lays its point after the step (Racer::Update)
			if (!SeTickRate::PartFast(SeTickRate::kPart_Racer))
			{
				vehicle->UpdateSkidMarks(dt, 1);
			}
		}
		vehicle->UpdatePropPositions(dt);
		vehicle->UpdateThrusterPositions(dt);
	}
	else if (model == eVehicleType_Boat || model == eVehicleType_Plane)
	{
		vehicle->UpdatePropPositions(dt);
		vehicle->UpdateRudderPositions(dt);
		vehicle->UpdateThrusterPositions(dt);
	}
}

void Racer::Update(float fastDt)
{
	// Not in the original: at every tick (SeTickRate.h: the whole update at the tick rate; World::Update), dt the
	// tick's, with the clock's tick view. What needs a slower tick (60 Hz) is held to it (SeTickRate::TickPart), its reason
	// given there.
	SeTickRate::TickPart racerPart(SeTickRate::kPart_Racer, fastDt);
	if (racerPart.m_runs == 0)
	{
		return;
	}
	const float dt = racerPart.m_dt;
	if (SeTickRate::IsFirstStepOfTick() == 0)
	{
		// the brake scale the all star power sets after the behaviour has read it (PreUpdate clears it before): cleared
		// at each tick as at each 60 Hz one, so the behaviour never reads it set, as in the original
		m_brakeScale = 0.0f;
	}
	{
		// needs a slower tick (60 Hz): the tilt steering's history holds 600 samples, 10 s of the 60 Hz ticks it was made
		// for (its window is read back by time)
		SeTickRate::TickPart part(SeTickRate::kPart_Held, dt);
		if (part.m_runs != 0)
		{
			UpdateMotionSteering(part.m_dt);
		}
	}
	const int control = m_control;
	if (RaceHandler::m_eRaceType == eRaceType_Arena || control == EControlType_Remote || control == EControlType_RemoteAI)
	{
		RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD));
		if (handOfGod != 0)
		{
			handOfGod->m_enabled = 0;
		}
	}
	else
	{
		RacerHandOfGod* const handOfGod = static_cast<RacerHandOfGod*>(m_services.GetService(ServiceHash_RACERHANDOFGOD));
		if (handOfGod != 0)
		{
			handOfGod->m_enabled = 1;
		}
	}
	const int current = m_control;
	const bool ai = current == EControlType_AI || current == EControlType_RemoteAI || IsAIState();
	if (ai)
	{
		if (m_aiRollingRoad == 0)
		{
			UpdateCarSetupNoRollingRoad(1);
			UpdateBoatSetup();
			UpdatePlaneSetup();
			m_aiRollingRoad = 1;
		}
	}
	else if (m_aiRollingRoad != 0)
	{
		UpdateCarSetupNoRollingRoad(1);
		UpdateBoatSetup();
		UpdatePlaneSetup();
		m_aiRollingRoad = 0;
	}
	{
		// needs a slower tick (60 Hz), the vehicle setups the services' changes make: setting them gives the wheels back
		// the side grip the arcade drift takes from them while it turns the car, which the original's physics lacked
		// until the next 60 Hz update (set more often the cars drift faster: Racer_StepServices)
		SeTickRate::TickPart part(SeTickRate::kPart_Held, dt);
		if (part.m_runs != 0)
		{
			UpdateVehicleSetups();
		}
	}
	m_teleportSettings.Update(dt);
	HandleRespotEvent(-1, 3, 0);
	UpdateRacerServices(dt);
	UpdateAirborneStatus(dt);
	if (SeTickRate::g_hudPerFrame == 0)
	{
		// (not in the original: in the draw group at each display frame instead: RacerMarkers_FrameUpdate)
		UpdatePlaneCrosshair(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);
	}
	m_pJumpAssist->Update(dt);

	const int model = static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current;
	if (model != eVehicleType_Transform)
	{
		if (!Racer_PhysicsRunning())
		{
			// with physics stopped the parts move here, with the racer's part (at every tick, as at each step
			// while physics runs), the skid marks with them
			Racer_UpdateVehicleParts(&m_models[model], model, dt, 1);
		}
		else if (model == eVehicleType_Car)
		{
			// the parts move with each physics step (OnPostIntegrate); the skid marks' points are laid with the
			// racer's part: at every tick, a segment holding as many more points (CarSkidMarks_PointsPerTick), so
			// a mark keeps its length
			m_models[eVehicleType_Car].UpdateSkidMarks(dt);
		}
		if (model == eVehicleType_Plane)
		{
			m_pNearMissPlane->Update(dt);
		}
	}
	m_models[static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current].Update(dt);
	if (RaceHandler::m_eRaceSituation >= eRaceSituation_Countdown)
	{
		Siff::NavData::NavRacingLine* const line = m_lineTracker.m_location.m_pLine;
		const int point = m_lineTracker.m_location.m_segment;
		if (line != 0 && line != m_pNetRacingLine && IsLocallyControlled())
		{
			SendNetMessage_ChangeNavLine(line, point);
		}
	}
	m_models[static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current].UpdateShadow();
	if (m_hitTimer1 != 3.4028235e37f)
	{
		m_hitTimer1 = dt + m_hitTimer1;
	}
	if (RaceHandler::m_eRaceSituation == eRaceSituation_Racing)
	{
		m_hitTimer0 = m_hitTimer0 + dt;
	}
	if (RaceHandler::m_pTrack != 0)
	{
		RaceHandler::m_pTrack->UpdateLightSetAnims(this);
		const int viewport = static_cast<int>(m_view);
		const float distance = m_lineTracker.GetTrackDist();
		RaceHandler::m_pTrack->UpdateTrackPortals(m_renderMask, distance, viewport);
	}
	if (0.0f < m_accelLockout)
	{
		m_accelLockout = m_accelLockout - dt;
	}
	m_idleTimer = dt + m_idleTimer;
}

// the services see every message first. Start (5) turns the motion rumble back on and clears
// the experience count; the end-of-race messages (7..0xB; 8 only for a racer without flag 0x8000)
// hand a human racer to the AI, put the camera on the finish view and make the racer immune, unless
// it was eliminated (then the state machine goes to state 0x30). 0x17..0x1A pick a racing line or
// request a transform. A trigger phantom (0x1F, the node in the message data) carries eight message
// hashes, each with a linked node: boosts, racing line switches, node show/hide/enable, weapon
// effects, teleports, respots, transforms, race events and audio. A respot asked for in race type 4
// moves the racer to a free start position after the loop. Finally the state machine sees the
// message and the teleport-lock status (0x40000) is cleared.
void Racer::OnMsg(Message* msg)
{
	if (msg == 0)
	{
		return;
	}
	m_services.OnMsg(msg);
	switch (msg->m_id)
	{
	case MSG_RACE_START:
		if (IsHumanControlled() && m_pUser != 0 && m_pUser->m_controlOptions.m_rumble != 0)
		{
			if (MotionFXRumble* const rumble = static_cast<MotionFXRumble*>(m_services.GetService(ServiceHash_MOTIONFX_RUMBLE)))
			{
				rumble->SetEnabled(1);
			}
		}
		m_experience = 0;
		break;
	case MSG_RACE_ELIMINATED:
		if (m_keepLives != 0)
		{
			m_stateMachine.ReqGoto(StateID_BehaviourDisabled);
			break;
		}
		// fall through
	case MSG_RACE_COMPLETED:
	case MSG_RACE_TIMEUP:
	case MSG_RACE_FAILED:
	case MSG_RACE_DNF:
		if (IsHumanControlled())
		{
			if (m_pUser != 0 && m_pUser->m_controlOptions.m_rumble != 0)
			{
				if (MotionFXRumble* const rumble = static_cast<MotionFXRumble*>(m_services.GetService(ServiceHash_MOTIONFX_RUMBLE)))
				{
					rumble->SetEnabled(0);
				}
			}
			if ((m_statusController.m_activeStatusMask & status_Eliminated) != 0)
			{
				m_stateMachine.ReqGoto(StateID_BehaviourDisabled);
				break;
			}
			SetAIControl(eDriveMode_Any, true);
		}
		if ((m_statusController.m_activeStatusMask & status_Eliminated) != 0)
		{
			m_stateMachine.ReqGoto(StateID_BehaviourDisabled);
			break;
		}
		m_statusController.SetStatus(status_AutoPilot, kStatusForever);
		m_pGameCamera->SwitchTo(GameCamera::kCamera_TrackSide);
		break;
	case MSG_LAP_COMPLETE:
		if (static_cast<int>(m_view) >= 0)
		{
			::MessageManager::Send(MSG_LAP_COMPLETE, this, 0, 16, 1);
		}
		break;
	case MSG_LANDPLANE:
		PickRandomSafeRacingLineForDriveMode(eDriveMode_Car, 1, 1, 0, 0, 1);
		break;
	case MSG_TRANSFORM_BOAT:
		static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->RequestTransform(RacerTransformService::kTransform_Boat);
		break;
	case MSG_TRANSFORM_PLANE:
		static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->RequestTransform(RacerTransformService::kTransform_Plane);
		break;
	case MSG_TRANSFORM_CAR:
		static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->RequestTransform(RacerTransformService::kTransform_Car);
		break;
	case MSG_TRIGGER_PHANTOM:
	{
		TriggerPhantomInstanceNode* const trigger = static_cast<TriggerPhantomInstanceNode*>(msg->m_pData);
		int respotLater = 0;
		SlDebugPrintf(SlDebugLevel_Info, "TriggerPhantom : Racer %d\n", m_index);
		unsigned int* const hashes = trigger->m_messageHashes;
		for (int i = 0; i < 8; ++i)
		{
			const unsigned int hash = hashes[i];
			switch (hash)
			{
			case HASH_DisableForRacerViewport:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " EnableForRacerViewport");
				SeNodeBase* const node = trigger->m_links[i].Get();
				if (node == 0 || node->DerivesFrom(SeInstanceFolderNode::m_SE_RTTI) == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				if (RaceHandler::GetNumHumanRacers() < 2
					&& RaceHandler::m_pTrack->m_pInfo->m_useViewportRenderSinglePlayer == 0)
				{
					DisableNode(trigger->m_links[i]);
				}
				else if (RaceHandler::m_pWorld != 0)
				{
					const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(this));
					if (viewport.Get() != 0)
					{
						unsigned int mask = viewport->m_renderMask;
						if (m_view == 0)
						{
							mask |= SlSceneLayer_View0;
						}
						static_cast<SeGraphNode*>(trigger->m_links[i].Get())->ModifyRenderMask(0, mask, 1);
					}
				}
				break;
			}
			case HASH_EnableForRacerViewport:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " EnableForRacerViewport");
				SeNodeBase* const node = trigger->m_links[i].Get();
				if (node == 0 || node->DerivesFrom(SeInstanceFolderNode::m_SE_RTTI) == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				const bool single = RaceHandler::GetNumHumanRacers() < 2
					&& RaceHandler::m_pTrack->m_pInfo->m_useViewportRenderSinglePlayer == 0;
				if ((trigger->m_links[i]->m_nodeFlags & SeNodeBaseFlag_Enabled) == 0 || single)
				{
					EnableNode(trigger->m_links[i]);
				}
				if (RaceHandler::m_pWorld != 0 && !single)
				{
					const SePtr<SeWindowNode> viewport(RaceHandler::m_pWorld->m_pCameraManager->GetViewportForRacer(this));
					if (viewport.Get() != 0)
					{
						unsigned int mask = viewport->m_renderMask;
						if (m_view == 0)
						{
							mask |= SlSceneLayer_View0;
						}
						static_cast<SeGraphNode*>(trigger->m_links[i].Get())->ModifyRenderMask(mask, 0, 1);
					}
				}
				break;
			}
			case HASH_BoatBoostGate:
				SlDebugPrintf(SlDebugLevel_NoLevel, " BoatBoostGate");
				if (IsInRollingStart() == 0 && GetDriveMode(AllStar::AllStarSetup::m_defaultSetup.m_useBoost) == eDriveMode_Boat)
				{
					RequestBoost(BoostType_BoatGate, 0xFFFFFFFF, -1.0f, 1, 1.0f);
					if (RaceHandler::m_pGameType != 0)
					{
						RaceHandler::m_pGameType->RequestBoost(this);
					}
					::MessageManager::Send(MSG_HIT_BOOST, 0, &RaceHandler::m_RaceDirector.m_weaponManagers[m_index], 0, 1);
				}
				break;
			case HASH_AirBoost:
				SlDebugPrintf(SlDebugLevel_NoLevel, " AirBoost");
				if (IsInRollingStart() == 0 && m_driveMode == eDriveMode_Plane)
				{
					RequestBoost(BoostType_AirRing, 0xFFFFFFFF, -1.0f, 1, 1.0f);
					if (ScoringMoveService* const scoring = static_cast<ScoringMoveService*>(m_services.GetService(ServiceHash_SCORINGMOVESERVICE)))
					{
						scoring->HandleMessage(HASH_Score_PlaneBoostRing, 0, 1);
					}
					if (RaceHandler::m_pGameType != 0)
					{
						RaceHandler::m_pGameType->RequestBoost(this);
					}
					::MessageManager::Send(MSG_HIT_BOOST, 0, &RaceHandler::m_RaceDirector.m_weaponManagers[m_index], 0, 1);
				}
				break;
			case HASH_BoostPad:
				SlDebugPrintf(SlDebugLevel_NoLevel, " BoostPad");
				if (IsInRollingStart() == 0 && GetDriveMode(AllStar::AllStarSetup::m_defaultSetup.m_useBoost) == eDriveMode_Car)
				{
					RequestBoost(BoostType_Pad, 0xFFFFFFFF, -1.0f, 1, 1.0f);
					if (RaceHandler::m_pGameType != 0)
					{
						RaceHandler::m_pGameType->RequestBoost(this);
					}
					::MessageManager::Send(MSG_HIT_BOOST, 0, &RaceHandler::m_RaceDirector.m_weaponManagers[m_index], 0, 1);
				}
				break;
			case HASH_NightsRing:
			case HASH_NightsRingFinal:
				RequestBoost(BoostType_NightsRing, 0xFFFFFFFF, -1.0f, 1, 1.0f);
				if (RaceHandler::m_pGameType != 0)
				{
					RaceHandler::m_pGameType->RequestBoost(this);
				}
				break;
			case HASH_AudioSwoosh_SmallObject_Center:
			case HASH_AudioSwoosh_MediumObject_Center:
			case HASH_AudioSwoosh_LargeObject_Center:
			case HASH_AudioSwoosh_SmallObject_Pan:
			case HASH_AudioSwoosh_MediumObject_Pan:
			case HASH_AudioSwoosh_LargeObject_Pan:
			case HASH_AudioSwoosh_EnterTunnel:
			case HASH_AudioSwoosh_ExitTunnel:
				if (IsHumanControlled())
				{
					RaceHandler::m_pWorld->m_pAudioManager->TriggerSwooshSoundOnRacer(this, hash);
				}
				break;
			case HASH_ShowNode:
				SlDebugPrintf(SlDebugLevel_NoLevel, " ShowNode");
				if (trigger->m_links[i].Get() == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				ShowNode(trigger->m_links[i]);
				break;
			case HASH_HideNode:
				SlDebugPrintf(SlDebugLevel_NoLevel, " HideNode");
				if (trigger->m_links[i].Get() == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				HideNode(trigger->m_links[i]);
				break;
			case HASH_EnableNode:
				SlDebugPrintf(SlDebugLevel_NoLevel, " EnableNode");
				if (trigger->m_links[i].Get() == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				SlDebugPrintf(SlDebugLevel_NoLevel, "  %s", trigger->m_links[i].Get()->GetShortName());
				EnableNode(trigger->m_links[i]);
				break;
			case HASH_DisableNode:
				SlDebugPrintf(SlDebugLevel_NoLevel, " DisableNode");
				if (trigger->m_links[i].Get() == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				SlDebugPrintf(SlDebugLevel_NoLevel, "  %s", trigger->m_links[i].Get()->GetShortName());
				DisableNode(trigger->m_links[i]);
				break;
			case HASH_EnableTag:
				if (trigger->m_links[i].Get() != 0)
				{
					SetTaggedNodesActive(trigger->m_links[i], 1);
				}
				break;
			case HASH_DisableTag:
				if (trigger->m_links[i].Get() != 0)
				{
					SetTaggedNodesActive(trigger->m_links[i], 0);
				}
				break;
			case HASH_TriggerNode:
				if (trigger->m_links[i].Get() != 0)
				{
					trigger->m_links[i]->OnTrigger();
				}
				break;
			case HASH_EnableRacingLines:
			{
				const char* const tag = trigger->GetTag();
				SlDebugPrintf(SlDebugLevel_NoLevel, " EnableRacingLines %s", tag);
				if (Siff::NavData::Navigation::s_pNavigation != 0)
				{
					Siff::NavData::Navigation::s_pNavigation->EnableRacingLinesUsingMarker(tag, 0);
					if (trigger->m_links[i].Get() != 0)
					{
						const SePtr<SeNodeBase> linked(trigger->m_links[i]);
						Siff::NavData::Navigation::s_pNavigation->EnableRacingLinesUsingMarker(linked->GetTag(), 0);
					}
				}
				break;
			}
			case HASH_EnableRacingLinesPermanently:
			{
				const char* const tag = trigger->GetTag();
				SlDebugPrintf(SlDebugLevel_NoLevel, " EnableRacingLinesPermanently %s", tag);
				if (Siff::NavData::Navigation::s_pNavigation != 0)
				{
					Siff::NavData::Navigation::s_pNavigation->EnableRacingLinesUsingMarker(tag, 1);
					if (trigger->m_links[i].Get() != 0)
					{
						const SePtr<SeNodeBase> linked(trigger->m_links[i]);
						Siff::NavData::Navigation::s_pNavigation->EnableRacingLinesUsingMarker(linked->GetTag(), 1);
					}
				}
				break;
			}
			case HASH_DisableRacingLines:
			{
				const char* const tag = trigger->GetTag();
				SlDebugPrintf(SlDebugLevel_NoLevel, " DisableRacingLines %s", tag);
				if (Siff::NavData::Navigation::s_pNavigation != 0)
				{
					Siff::NavData::Navigation::s_pNavigation->DisableRacingLinesUsingMarker(tag, 0);
					if (trigger->m_links[i].Get() != 0)
					{
						const SePtr<SeNodeBase> linked(trigger->m_links[i]);
						Siff::NavData::Navigation::s_pNavigation->DisableRacingLinesUsingMarker(linked->GetTag(), 0);
						CheckIfOnDisabledRacingLine(1);
					}
					RaceHandler::m_pWorld->m_pWeaponManager->RecheckFirstPlaceAttackLines();
				}
				break;
			}
			case HASH_DisableRacingLinesPermanently:
			{
				const char* const tag = trigger->GetTag();
				SlDebugPrintf(SlDebugLevel_NoLevel, " DisableRacingLinesPermanently %s", tag);
				if (Siff::NavData::Navigation::s_pNavigation != 0)
				{
					Siff::NavData::Navigation::s_pNavigation->DisableRacingLinesUsingMarker(tag, 1);
					if (trigger->m_links[i].Get() != 0)
					{
						const SePtr<SeNodeBase> linked(trigger->m_links[i]);
						Siff::NavData::Navigation::s_pNavigation->DisableRacingLinesUsingMarker(linked->GetTag(), 1);
						CheckIfOnDisabledRacingLine(1);
					}
					RaceHandler::m_pWorld->m_pWeaponManager->RecheckFirstPlaceAttackLines();
				}
				break;
			}
			case HASH_TriggerLightSet1:
				m_triggeredLightSet = 1;
				break;
			case HASH_TriggerLightSet2:
				m_triggeredLightSet = 2;
				break;
			case HASH_TriggerLightSet3:
				m_triggeredLightSet = 3;
				break;
			case kTrig_SpinOutIfLanded:
				if (m_airTime > 0.2f)
				{
					break;
				}
				// fall through
			case HASH_SpinOut:
			case HASH_SpinOutHeavy:
				if (RaceHandler::m_eRaceSituation > eRaceSituation_Countdown)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, " SpinOut");
					if ((m_statusController.m_activeStatusMask & status_Shield) != 0)
					{
						RaceHandler::m_pWorld->m_pWeaponManager->ShieldHitNonWeapon(this, trigger->m_world.row[3]);
						break;
					}
					SlowdownSeverity severity;
					severity.m_value = hashes[i] == HASH_SpinOutHeavy ? 2 : 1;
					WeaponObject::ApplyFullWeaponEffect(this, status_SpinOut, severity, GetPhysPosition(),
						GetPhysPosition(), 0, 0);
					SendNetMessage_RacerEvent(eRacerEvent_LoseLife, -1);
				}
				break;
			case kTrig_Electrify_LightSlowdown:
			case kTrig_Electrify_HeavySlowdown:
				SlDebugPrintf(SlDebugLevel_NoLevel, " Electro Shock Therapy");
				if ((m_statusController.m_activeStatusMask & status_Shield) != 0)
				{
					RaceHandler::m_pWorld->m_pWeaponManager->ShieldHitNonWeapon(this, trigger->m_world.row[3]);
				}
				else if ((m_statusController.m_activeStatusMask & status_AllStar) == 0)
				{
					const float time = hashes[i] == HASH_SlowdownShunt ? 2.0f : 1.0f;
					SlowdownSeverity severity;
					severity.m_value = hashes[i] == HASH_SlowdownShunt;
					WeaponObject::ApplyFullWeaponEffect(this, status_SlowdownShunt, severity, GetPhysPosition(),
						GetPhysPosition(), 0, 0);
					if (RacerAnimation* const animation = static_cast<RacerAnimation*>(m_services.GetService(ServiceHash_RACERANIMATION)))
					{
						animation->m_reaction = RacerAnimation::kReaction_Electrocuted;
						animation->m_reactionTimer = time;
					}
				}
				break;
			case HASH_Squash:
			case HASH_SquashHeavy:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " Squash");
				SlowdownSeverity severity;
				severity.m_value = hashes[i] != HASH_Squash ? 2 : 1;
				WeaponObject::ApplyFullWeaponEffect(this, status_Squash, severity, GetPhysPosition(),
					GetPhysPosition(), 0, 0);
				break;
			}
			case HASH_SlowdownShunt:
			case HASH_SlowdownShuntLight:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " SlowdownShunt");
				SlowdownSeverity severity;
				severity.m_value = hashes[i] == HASH_SlowdownShunt;
				WeaponObject::ApplyFullWeaponEffect(this, status_SlowdownShunt, severity, GetPhysPosition(),
					GetPhysPosition(), 0, 0);
				break;
			}
			case HASH_Explosion:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " Explosion");
				WeaponObject* const weapon =
					RaceHandler::m_pWorld->m_pWeaponManager->CreateWeaponObject(kWPN_EXPLOSION_BOMB);
				if (weapon != 0)
				{
					WeaponLaunchProperties props;
					props.m_type = kWPN_EXPLOSION_BOMB;
					props.m_pRacer = this;
					props.m_pTarget = 0;
					props.m_launcher = 0;
					props.m_surface = WeaponSurfaceTypes_Water;
					props.m_position = trigger->m_world.row[3];
					props.m_direction = g_SlVector4_YAxis;
					weapon->Init(&props);
					if (RaceNetworkManager::ms_pSE_RTTI_SINGLETON != 0)
					{
						RaceNetworkManager::ms_pSE_RTTI_SINGLETON->m_collisionManager.AddCollidablePhantom(
							NetCollidable::NET_COLLIDABLE_PHANTOM_WEAPON, &weapon->m_collision, m_index + 1,
							s_WeaponTypeNames[weapon->m_type], NetCollidable::kInvalidUID, 0);
					}
				}
				break;
			}
			case HASH_TimedTeleport:
				SlDebugPrintf(SlDebugLevel_NoLevel, " Timed teleport");
				if (trigger->m_links[i].Get() != 0 && IsLocallyControlled())
				{
					const SePtr<SeNodeBase> exit(trigger->m_links[i]);
					m_teleportSettings.m_pEntry = trigger;
					m_teleportSettings.m_pExit = static_cast<SeInstanceTransformNode*>(exit.Get());
					m_teleportSettings.m_timer = 0.5f;
					m_teleportSettings.m_state = Racer::DelayedTeleportSettings::kState_FadeOut;
				}
				break;
			case HASH_Teleport:
				SlDebugPrintf(SlDebugLevel_NoLevel, " Teleport");
				m_statusController.SetStatus(status_Warp, kStatusForever);
				if (trigger->m_links[i].Get() != 0 && IsLocallyControlled())
				{
					const SePtr<SeNodeBase> exit(trigger->m_links[i]);
					SlSimdMath::SlVector4 position;
					SlSimdMath::SlVector4 forward;
					SlSimdMath::SlVector4 up;
					CalculateTeleportParameters(trigger, static_cast<SeInstanceTransformNode*>(exit.Get()), position, forward, up);
					DoRespot(position, forward, up, 1.0f, false, 10, -1, 3);
				}
				else
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
				}
				break;
			case HASH_Respot:
				if (RaceHandler::m_eRaceType == eRaceType_Arena)
				{
					respotLater = 1;
				}
				else if (!IsInTeleportState(0))
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, " Respot");
					if (trigger->m_links[i].Get() != 0)
					{
						const SePtr<SeNodeBase> target(trigger->m_links[i]);
						SetRespotPosition(static_cast<SeInstanceTransformNode*>(target.Get())->m_world, i == 0);
					}
					unsigned int mode = eDriveMode_Any;
					for (int j = 0; j < 8; ++j)
					{
						if (hashes[j] == HASH_ForceTransformCar)
						{
							mode = eDriveMode_Car;
						}
					}
					RequestRespot(RespotReason_Triggered, mode, 0xFFFFFFFF);
				}
				break;
			case HASH_ForceTransformCar:
				if (BehaviourRespot* const state = static_cast<BehaviourRespot*>(m_respotStateMachine.ReqGoto(StateID_BehaviourRespot)))
				{
					state->m_driveMode = eDriveMode_Car;
				}
				break;
			case HASH_TransformCar:
			case HASH_TransformPlane:
			case HASH_TransformBoat:
			{
				int inside = OnTestInsideTransformTrigger(trigger, i);
				if (IsInTeleportState(1))
				{
					inside = 0;
				}
				const TransformButton* const button = static_cast<TransformButton*>(m_services.GetService(ServiceHash_TRANSFORMBUTTON));
				if (inside != 0 && (button == 0 || button->m_pending == 0))
				{
					InitialiseTransform(hash);
					::MessageManager::Send(MSG_HIT_TRANSFORM, 0, &RaceHandler::m_RaceDirector.m_weaponManagers[m_index], 0, 1);
				}
				break;
			}
			case HASH_TransformCarPrompt:
			case HASH_TransformBoatPrompt:
			case HASH_TransformPlanePrompt:
				RequestTransformPrompt(hash);
				break;
			case kTrig_RaceEvent1:
			case kRaceEvent_BarrierShot:
			case HASH_TargetSmash:
			case kRaceEvent_BarrierHit:
				if (IsLocallyControlled())
				{
					RaceHandler::RaceEventInterface(m_index, hash, trigger->m_linkUids[0], trigger);
				}
				break;
			case HASH_Checkpoint:
				if (IsLocallyControlled())
				{
					RaceHandler::RaceEventInterface(m_index, HASH_Checkpoint, trigger->m_linkUids[0], trigger);
				}
				break;
			case HASH_FinishLine:
				if (IsLocallyControlled())
				{
					RaceHandler::RaceEventInterface(m_index, HASH_FinishLine, trigger->m_linkUids[0], trigger);
				}
				break;
			case HASH_DropAnObject:
				if (IsLocallyControlled())
				{
					RaceHandler::RaceEventInterface(m_index, HASH_DropAnObject, 0, 0);
				}
				break;
			case HASH_CollectAnObject:
				if (m_pRacerStats->m_immuneTime <= 0.0f && IsLocallyControlled())
				{
					void* const data = RaceHandler::m_pCurrentGame->m_mode == HASH_Pursuit ? trigger : msg->m_pData;
					RaceHandler::RaceEventInterface(m_index, HASH_CollectAnObject, 0, data);
				}
				break;
			case HASH_ForceLap1:
				TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_requested = 0;
				break;
			case HASH_ForceLap2:
				TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_requested = 1;
				break;
			case HASH_ForceLap3:
				TriggerPhantomManager::ms_pSE_RTTI_SINGLETON->m_requested = 2;
				break;
			case HASH_SwitchToCarRoute:
			case HASH_SwitchToExclusiveCarRoute:
				if (m_driveMode == eDriveMode_Car)
				{
					PickRandomSafeRacingLineForDriveMode(eDriveMode_Car, 1, 1, 0, 1, 1);
				}
				else
				{
					PickRandomSafeRacingLineForDriveMode(eDriveMode_Car, 1, 0, 0, 1, 1);
				}
				break;
			case HASH_SwitchToBoatRoute:
			case HASH_SwitchToExclusiveBoatRoute:
				if (m_driveMode == eDriveMode_Boat)
				{
					PickRandomSafeRacingLineForDriveMode(eDriveMode_Boat, 1, 1, 0, 1, 1);
				}
				else
				{
					PickRandomSafeRacingLineForDriveMode(eDriveMode_Boat, 1, 0, 0, 1, 1);
				}
				break;
			case HASH_SwitchToPlaneRoute:
				PickRandomSafeRacingLineForDriveMode(eDriveMode_Plane, 0, 1, 0, 1, 1);
				break;
			case HASH_SwitchToExclusivePlaneRoute:
				PickRandomSafeRacingLineForDriveMode(eDriveMode_Plane, 1, 0, 0, 1, 1);
				break;
			case HASH_SwitchToOpenRoute:
				PickRandomSafeRacingLineForDriveMode(m_driveMode, 1, 1, 0, 0, 1);
				break;
			case HASH_PlayAudio:
				SlDebugPrintf(SlDebugLevel_NoLevel, " PlayAudio");
				PlayAudioFromTrigger(hash, &trigger->m_links[i], hashes);
				break;
			case HASH_FadeAudio:
				SlDebugPrintf(SlDebugLevel_NoLevel, " FadeAudio");
				PlayAudioFromTrigger(hash, &trigger->m_links[i], hashes);
				break;
			case HASH_CameraShake:
				SlDebugPrintf(SlDebugLevel_NoLevel, " CameraShake");
				RaceHandler::StartShake();
				break;
			case HASH_ScreenSplash:
				SlDebugPrintf(SlDebugLevel_NoLevel, " ScreenSplash");
				RaceHandler::m_pWorld->m_pEffectsManager->TriggerScreenSplash(this, true, true);
				break;
			case HASH_MineExplosionFX:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " MineExplosionFX");
				GameEffectAnimation* const effect = new (kMemAlloc) GameEffectAnimation();
				effect->Instance(g_EMANIMATORWATEREXPAnimMineExpANIM01Hash, m_models[eVehicleType_Plane].m_pEntity->GetParent().Get());
				SlSimdMath::SlVector4 position;
				position = trigger->m_world.row[3];
				SlSimdMath::SlVector4 rotation;
				SlSimdMath::SlVec(SlSimdMath::cZero).Store(rotation);
				effect->SetLocalTransform(position, rotation);
				RaceHandler::m_pWorld->m_pEffectsManager->AddGameEffect(effect);
				effect->Start(0.0f);
				effect->PlayAnimation(0, true);
				effect->m_options = GameEffectAnimation::kOption_EndWithAnimations;
				RaceHandler::m_pWorld->m_pEffectsManager->TriggerScreenSplash(this, true, true);
				break;
			}
			case HASH_PlayAnimationLink:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " PlayAnimationLink");
				if (trigger->m_links[i].Get() == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				SePtr<SeNodeBase> stream;
				if (trigger->m_links[i]->DerivesFrom(SeInstanceAnimationStreamNode::m_SE_RTTI) != 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  %s", trigger->m_links[i].Get()->GetShortName());
					stream = SePtr<SeNodeBase>(trigger->m_links[i]);
					RaceHandler_TriggerAnimationStream(stream);
				}
				break;
			}
			case HASH_TriggerParticleLink:
			{
				SlDebugPrintf(SlDebugLevel_NoLevel, " TriggerParticleLink");
				if (trigger->m_links[i].Get() == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				SePtr<SeNodeBase> particles;
				if (trigger->m_links[i]->DerivesFrom(SeInstanceParticleSystemNode::m_SE_RTTI) != 0)
				{
					particles = SePtr<SeNodeBase>(trigger->m_links[i]);
					RaceHandler_TriggerNodeEmitters(particles);
				}
				break;
			}
			case HASH_Cameo_EnableSplineMovement:
				if (trigger->m_links[i].Get() != 0)
				{
					SePtr<CameoObjectInstanceNode> cameo;
					if (trigger->m_links[i]->DerivesFrom(CameoObjectInstanceNode::m_SE_RTTI) != 0)
					{
						cameo = SePtr<SeNodeBase>(trigger->m_links[i]);
						cameo->m_cameoFlags &= ~kCameoFlag_StopSpline;
					}
				}
				break;
			case HASH_ForceTriggerPhantom:
				SlDebugPrintf(SlDebugLevel_NoLevel, " ForceTriggerPhantom");
				if (trigger->m_links[i].Get() == 0 || trigger->m_links[i]->DerivesFrom(TriggerPhantomInstanceNode::m_SE_RTTI) == 0)
				{
					SlDebugPrintf(SlDebugLevel_NoLevel, "  Invalid Link!");
					break;
				}
				static_cast<TriggerPhantomInstanceNode*>(trigger->m_links[i].Get())->ForceActivation(0);
				break;
			case HASH_FillWater:
				SlDebugPrintf(SlDebugLevel_NoLevel, " FillWater");
				if (trigger->m_links[i].Get() == 0)
				{
					WaterManager::ms_pSE_RTTI_SINGLETON->FillAllWater(false);
				}
				else if (trigger->m_links[i]->DerivesFrom(Water13InstanceNode::m_SE_RTTI) != 0)
				{
					const SePtr<SeNodeBase> water(trigger->m_links[i]);
					static_cast<Water13InstanceNode*>(water.Get())->Fill(false);
				}
				break;
			case HASH_TransformRespot:
				break;
			default:
				if (hash != 0)
				{
					SlDebugPrintf(SlDebugLevel_Info, " Unknown Hash %X", hash);
				}
				break;
			}
			WeaponEffect_Flippy* const flippy = static_cast<WeaponEffect_Flippy*>(m_services.GetService(ServiceHash_EFFECT_FLIPPY));
			if (flippy != 0 && flippy->m_effectEnabled != 0)
			{
				flippy->OnTriggerHash(hashes[i]);
			}
		}
		if (respotLater != 0)
		{
			const StateBase* const current = m_respotStateMachine.m_pCurrent;
			SlSimdMath::SlMatrix4 start;
			if ((current == 0 || current->m_id != StateID_BehaviourRespot) && FindRandomStartLocationNearNoRacers(start))
			{
				SetRespotPosition(start, 1);
				RequestRespot(RespotReason_Triggered, eDriveMode_Any, 0xFFFFFFFF);
			}
		}
		break;
	}
	}
	m_stateMachine.OnMsg(msg);
	m_statusController.ClearStatus(status_Warp);
}

// The plane wrong-way check is not built: the body is empty.
void Racer::UpdatePlaneWrongWay()
{
}

// a new drive mode; unless AI controlled or in one of the AI states, a change picks
// a safe racing line for it (the All-Star power's drive mode, or 3, while All-Star) before the
// node transform is updated.
void Racer::SetDriveMode(eDriveMode mode)
{
	const int control = m_control;
	const bool changed = m_driveMode != mode;
	m_driveMode = mode;
	if (control != EControlType_AI && control != EControlType_RemoteAI && !IsAIState() && changed)
	{
		unsigned int lineMode = static_cast<unsigned int>(mode);
		if ((m_statusController.m_activeStatusMask & status_AllStar) != 0)
		{
			const AllStar::RacerAllStarPower* const allStar = static_cast<AllStar::RacerAllStarPower*>(m_services.GetService(ServiceHash_ALLSTARPOWER));
			lineMode = allStar != 0 ? allStar->m_driveMode : eDriveMode_Any;
		}
		PickRandomSafeRacingLineForDriveMode(lineMode, 0, 0, 1);
	}
	OnUpdateNodeTransform(0.0f);
}

void Racer::OnPostIntegrate(float deltaTime)
{
	// not in the original: the input group's services (SeTickRate), after the step as the 60 Hz update after its own
	if (Racer_PhysicsRunning())
	{
		Racer_StepServices(this, deltaTime);
	}
	OnUpdateNodeTransform(deltaTime);
	m_services.UpdateServicesPostIntegrate(deltaTime);
	const int model = static_cast<RacerTransformService*>(m_services.GetService(ServiceHash_RACERTRANSFORMSERVICE))->m_current;
	m_models[model].OnPostIntegrate(deltaTime);
	if (model != eVehicleType_Transform && Racer_PhysicsRunning())
	{
		Racer_UpdateVehicleParts(&m_models[model], model, deltaTime, 0);
	}
}

// the hover planes' up axis starts straight up
RacerHoverPlaneUpListener::RacerHoverPlaneUpListener()
{
	m_up = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
}

void PlaneControls::SetThrottleAxis(float value)
{
	m_throttleAxis = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
}

void PlaneControls::SetSteerAxis(float value)
{
	m_rudderAxis = value < -1.0f ? -1.0f : (value > 1.0f ? 1.0f : value);
}

void PlaneControls::SetBrakeAxis(float value)
{
	m_brakeAxis = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
}
