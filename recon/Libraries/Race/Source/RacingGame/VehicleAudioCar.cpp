
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "VehicleAudioCar.h"
#include "Libraries/Race/Source/VehicleAudioInfo.h"
#include "SlCore/Common/SlStringT.h"

#include "SeCore/Common/SeClockManager.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/CarEngine.h"

#include "Libraries/Race/Source/RacerAudio.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_VehicleAudioCar_SkidThreshold = 0.2f;     // 0x00BA63A0  (VehicleAudioCar_Tweaks +0x4, 0.2)
float g_VehicleAudioCar_RpmScale = 100.0f;    // 0x00BA63A4  (VehicleAudioCar_Tweaks +0x8, 100)
float g_VehicleAudioCar_ContactScale = 1.0f;      // 0x00BA63AC  (VehicleAudioCar_Tweaks +0x10, 1)
float g_VehicleAudioCar_DriftWobbleRange = 500.0f;    // 0x00BA63B0  (VehicleAudioCar_Tweaks +0x14, 500)
float g_VehicleAudioCar_DriftWobbleRate = 0.0175f;     // 0x00BA63B4  (VehicleAudioCar_Tweaks +0x18, 0.0175)
float g_VehicleAudioCar_DriftFullTime = 0.45f;       // 0x00BA63B8  (VehicleAudioCar_Tweaks +0x1C, 0.45)
float g_VehicleAudioCar_DriftRpmScale = 0.85f;       // 0x00BA63BC  (VehicleAudioCar_Tweaks +0x20, 0.85)
float g_VehicleAudioCar_BlendTime = 0.5f;         // 0x00BA63C0  (VehicleAudioCar_Tweaks +0x24, 0.5)
float g_VehicleAudioCar_FadeTime = 300.0f;          // 0x00BA63C4  (VehicleAudioCar_Tweaks +0x28, 300 ms)
float g_VehicleAudioCar_SoftCollision = 5.2f;                         // 0x00BA63C8  (5.2)
float g_VehicleAudioCar_HardCollision = 11.9f;                               // 0x00BA63CC  (11.9)

namespace
{
	const double kFiveStep = 0.2f;

	const int kCarWheels = 4;

	// Guessed: the names.
	enum
	{
		kEvent_Drift = 0x10,
		kEvent_DriftStop = 0x11,
		kEvent_Roll = 0x12,
		kEvent_RollStop = 0x13,
		kEvent_Skid = 0x14,
		kEvent_SkidStop = 0x15
	};

	const double kDriftMinimumThrottle = 0.4f;
	enum
	{
		kSimEvent_PlayBlat,
		kSimEvent_GearDown,
		kSimEvent_GearUp,
		kSimEvent_BOVStart,
		kSimEvent_BOVStop
	};
}

// The car audio's tuning (VehicleAudioCar_Tweaks): thirteen floats, the last two the soft and hard collision thresholds.

VehicleAudioCar_Tweaks::VehicleAudioCar_Tweaks()
{
	m_sideSkidThreshold = 0.2f;
	m_fwdSkidThreshold = 0.2f;
	m_valueMulti = 100.0f;
	m_driftVolMulti = 0.375f;
	m_skidVolMulti = 1.0f;
	m_audioBoostMaxShift = 500.0f;
	m_limiterWaveFreq = 0.0175f;
	m_unknown1C = 0.45f;
	m_limiterRpmMulti = 0.85f;
	m_driftInOutTime = 0.5f;
	m_fadeTimeMs = 300.0f;
	m_softCollision = 5.2f;                                   // the soft collision threshold
	m_hardCollision = 11.9f;                                  // the hard collision threshold
}

void VehicleAudioCar::UpdateCollisions(float dt)
{
	::VehicleAudioBase::UpdateCollisions(dt);
}

void VehicleAudioCar::ResetVars()
{
	m_surface = -1;
	m_surfaceBlendTime = 0.0f;
	m_lastSurface = -1;
	m_contactBlendTime = 0.0f;
	m_wasInContact = 0;
	m_inContact = 0;
	m_paramsChanged = 0;
}

float VehicleAudioCar::GetCollisionThreshold(CollisionThresholds threshold)
{
	float value = 0.0f;
	switch (threshold)
	{
	case CollisionThresholds_Soft:
		value = g_VehicleAudioCar_SoftCollision;
		break;
	case CollisionThresholds_Hard:
		value = g_VehicleAudioCar_HardCollision;
		break;
	}
	return value;
}

// UpdateCarEngineParams: the first four values go to the base; then for every engine instance the
// engine's rpm over its maximum, times the rpm scale (100), rounded down to steps of 5, is the seventh
// value, sent (and the parameters marked changed) when it changed.
void VehicleAudioCar::UpdateCarEngineParams(float first, float second, float third, float fourth, float, float, float, float)
{
	VehicleAudioBase::UpdateEngineParams(first, second, third, fourth);
	for (unsigned int i = 0; i < static_cast<unsigned int>(GetNumInstances(VehicleAudioDefNodes_Engine)); ++i)
	{
		SeAudio_Wwise_ParamControl_InstanceNode* const instance = GetInstance(VehicleAudioDefNodes_Engine, static_cast<int>(i));
		if (instance != 0)
		{
			float rpm = m_engineSim.getRpm() / m_engineSim.m_pConfig->m_rPMMax;
			rpm = g_VehicleAudioCar_RpmScale * rpm;
			rpm = static_cast<float>(static_cast<int>(rpm * kFiveStep) / kFiveStep);
			if (m_paramValues[6] != rpm)
			{
				m_paramValues[6] = rpm;
				m_paramsChanged = 1;
				SetParam(instance, VehicleAudioParams_SurfaceContactVol);
			}
		}
	}
}

// The car's tyre contact, in car mode. Over the four wheels on a surface the largest
// spin/grip skid and the largest slide/grip skid are found: with two or more wheels spinning and
// none sliding the car is in contact (its blend restarts on a change, 0.5 s). Two or more wheels
// on a surface make it grounded; otherwise the roll, drift and skid sounds stop (0x13, 0x11, 0x15),
// the parameters 4..6 are cleared and the material forgotten. On the ground a new material sets the
// material switch and restarts the roll sound 0x12 (and the drift 0x10 and the skid 0x14 while
// those run); the skid plays while the largest spin skid is above 0.2 without drifting, and the
// drift plays while drifting; both fade out over 300 ms otherwise. The rpm ratio times the surface
// blend and the contact blend (reversed when out of contact), times 100 in steps of 5, go to the
// parameters 4 and 5 when they changed.
void VehicleAudioCar::UpdateSurfaceContact(float dt)
{
	if (m_pRacer->m_driveMode != ::eDriveMode_Car)
	{
		return;
	}
	float ratio = m_engineSim.getRpm() / m_engineSim.m_pConfig->m_rPMMax;
	SeAudio_Wwise_ParamControl_InstanceNode* const instance =
		static_cast<::SeAudio_Wwise_ParamControl_DefinitionNode*>(m_definitions[1].Get())->GetInstanceFromData(0);
	if (instance == 0)
	{
		return;
	}

	int spinning = 0;
	unsigned int contacts = 0;
	m_surfaceBlendTime = dt + m_surfaceBlendTime;
	m_contactBlendTime = dt + m_contactBlendTime;
	float spinSkid = 0.0f;
	float slideSkid = 0.0f;
	CarWheel* const* wheel = static_cast<const CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pWheels;
	for (int i = kCarWheels; i != 0; --i, ++wheel)
	{
		const CarWheel* const w = *wheel;
		if (w->m_surface != 0)
		{
			const float spin = w->m_spinSkid > w->m_slideGrip ? w->m_spinSkid : w->m_slideGrip;
			const float slide = w->m_slideSkid > w->m_slideGrip ? w->m_slideSkid : w->m_slideGrip;
			if (spin > 0.0f)
			{
				++spinning;
			}
			spinSkid = spin > spinSkid ? spin : spinSkid;
			slideSkid = slide > slideSkid ? slide : slideSkid;
			++contacts;
		}
	}
	if (spinning < 2 || slideSkid > 0.0f)
	{
		spinSkid = 0.0f;
		m_inContact = 0;
	}
	else
	{
		m_inContact = 1;
	}
	if (m_inContact != m_wasInContact)
	{
		m_contactBlendTime = 0.0f;
		m_wasInContact = m_inContact;
		m_contactBlendFrom = m_contactBlendDuration = g_VehicleAudioCar_BlendTime;
		m_contactBlendTime = 0.0f;
	}

	const bool grounded = contacts >= 2;
	const int drifting = m_pRacer->IsDrifting();
	const bool skid = spinSkid > g_VehicleAudioCar_SkidThreshold && m_pRacer->IsDrifting() == 0;
	if (!grounded)
	{
		instance->PlayEvent(kEvent_RollStop, 0);
		instance->PlayEvent(kEvent_DriftStop, 0);
		instance->PlayEvent(kEvent_SkidStop, 0);
		m_paramValues[VehicleAudioParams_DriftAmount] = 0.0f;
		m_paramValues[VehicleAudioParams_SkidAmount] = 0.0f;
		m_paramValues[VehicleAudioParams_SurfaceContactVol] = 0.0f;
		m_surface = m_lastSurface = -1;
		SetParam(instance, VehicleAudioParams_DriftAmount);
		SetParam(instance, VehicleAudioParams_SkidAmount);
		SetParam(instance, VehicleAudioParams_SurfaceContactVol);
	}
	const unsigned int material = GetAudioMaterialSwitch(m_pRacer->GetSurfaceType(), m_lastSurface);
	if (grounded)
	{
		if (m_lastSurface != m_surface)
		{
			m_surface = m_lastSurface;
			instance->SetSwitch(GetAudioMaterialGroup(), material);
			instance->FadeEvent(kEvent_Roll, static_cast<int>(g_VehicleAudioCar_FadeTime));
			instance->PlayEvent(kEvent_Roll, 1);
			if (drifting != 0)
			{
				m_surfaceBlendTime = 0.0f;
				m_surfaceBlendFrom = m_surfaceBlendDuration = g_VehicleAudioCar_BlendTime;
				m_surfaceBlendTime = 0.0f;
				instance->FadeEvent(kEvent_Drift, static_cast<int>(g_VehicleAudioCar_FadeTime));
				instance->PlayEvent(kEvent_Drift, 1);
			}
			if (skid)
			{
				instance->FadeEvent(kEvent_Skid, static_cast<int>(g_VehicleAudioCar_FadeTime));
				instance->PlayEvent(kEvent_Skid, 1);
			}
		}
		if (skid)
		{
			instance->PlayEvent(kEvent_Skid, 0);
		}
		else
		{
			instance->FadeEvent(kEvent_Skid, static_cast<int>(g_VehicleAudioCar_FadeTime));
		}
		if (drifting != 0)
		{
			if (instance->IsPlaying(kEvent_Drift) == 0)
			{
				instance->SetSwitch(GetAudioMaterialGroup(), material);
				m_surfaceBlendTime = 0.0f;
				m_surfaceBlendFrom = m_surfaceBlendDuration = g_VehicleAudioCar_BlendTime;
				m_surfaceBlendTime = 0.0f;
				instance->PlayEvent(kEvent_Drift, 0);
			}
		}
		else
		{
			instance->FadeEvent(kEvent_Drift, static_cast<int>(g_VehicleAudioCar_FadeTime));
		}

		const float surfaceBlend = ((m_surfaceBlendTime / m_surfaceBlendDuration) < 0.0f ? 0.0f : ((m_surfaceBlendTime / m_surfaceBlendDuration) > 1.0f ? 1.0f : (m_surfaceBlendTime / m_surfaceBlendDuration)));
		float contactBlend = ((m_contactBlendTime / m_contactBlendDuration) < 0.0f ? 0.0f : ((m_contactBlendTime / m_contactBlendDuration) > 1.0f ? 1.0f : (m_contactBlendTime / m_contactBlendDuration)));
		if (m_inContact == 0)
		{
			contactBlend = 1.0f - contactBlend;
		}
		ratio = g_VehicleAudioCar_RpmScale * ratio * surfaceBlend;
		ratio = static_cast<float>(static_cast<int>(ratio * kFiveStep) / kFiveStep);
		contactBlend = g_VehicleAudioCar_RpmScale * (g_VehicleAudioCar_ContactScale * contactBlend);
		contactBlend = static_cast<float>(static_cast<int>(contactBlend * kFiveStep) / kFiveStep);
		if (m_paramValues[VehicleAudioParams_DriftAmount] != ratio)
		{
			m_paramValues[VehicleAudioParams_DriftAmount] = ratio;
			SetParam(instance, VehicleAudioParams_DriftAmount);
		}
		if (m_paramValues[VehicleAudioParams_SkidAmount] != contactBlend)
		{
			m_paramValues[VehicleAudioParams_SkidAmount] = contactBlend;
			SetParam(instance, VehicleAudioParams_SkidAmount);
		}
		if (m_paramsChanged != 0)
		{
			SetParam(instance, VehicleAudioParams_SurfaceContactVol);
			m_paramsChanged = 0;
		}
	}
	m_wasOnWater = grounded;
}

void VehicleAudioCar::UpdateSuspension(float)
{
}

VehicleAudioCar::VehicleAudioCar(Racer* racer, ::eVehicleTypes type) : ::VehicleAudioBase(racer, type), m_engineSim(0)
{
	m_surfaceBlendFrom = 0.0f;
	m_surfaceBlendTime = 0.0f;
	m_surfaceBlendDuration = 0.0f;
	m_contactBlendFrom = 0.0f;
	m_contactBlendTime = 0.0f;
	m_contactBlendDuration = 0.0f;
	const RacerInfo* const vehicle = racer->m_pRacerInfo;
	if (vehicle != 0)
	{
		const VehicleAudioInfo* const record = GameDatabase::GetVehicleAudio(vehicle->m_hash);
		if (record != 0)
		{
			const AudioEngCfgInfo* const config =
				GameDatabase::GetEngineConfig(SlStringT<char>(record->m_pEngineConfig).GetHash());
			if (config != 0)
			{
				m_engineSim.m_pConfig = &config->m_config;
			}
		}
	}
}

// nothing of its own to release (the engine simulation goes with the member); the same code as the boat's destructor
VehicleAudioCar::~VehicleAudioCar()
{
}

// UpdateEngine (cars only): the engine simulator runs on the frame time in milliseconds, the load
// (the speed over half the top speed, times 1.5, at most 2), the engine's throttle and the brake.
// While drifting (not in the control states 7 and 9) the rpm is pulled towards a wobbling target
// (the maximum rpm plus 250 +- 250 at the wobble rate, times 0.85) by the throttle (at least 0.4)
// times how far into the drift it is; otherwise the simulator's rpm and rev direction are used.
// The simulator's pending events play (blow-off start / stop, gear down / up, blat) and are
// cleared. On the podium the rpm is the idle rpm and the load and throttle 0.
void VehicleAudioCar::UpdateEngine(float deltaTime)
{
	using namespace SlSimdMath;
	if (m_pRacer->m_driveMode != ::eDriveMode_Car)
	{
		return;
	}
	CarPhysics* const car = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody);
	const float speed = Sqrt(LengthSq3(SlVec(car->m_velocity.m_linear))).X();
	const float ratio = speed / (car->GetSpeedMaxMps() * 0.5f);
	float load = ratio * 1.5f;
	if (load > 2.0f)
	{
		load = 2.0f;
	}
	const CarPhysics* const physics = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody);
	float throttle = physics->m_pDriveLine->m_pEngine->m_throttle;
	m_engineSim.Update(static_cast<unsigned int>(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime * 1000.0f), load, throttle,
		physics->m_pControls->m_brakeAxis);
	float rpm;
	if (m_pRacer->IsDrifting() != 0 && m_pRacer->m_control != EControlType_AI &&
		m_pRacer->m_control != EControlType_RemoteAI)
	{
		float drift = ((m_pRacer->GetTotalDriftTime() / g_VehicleAudioCar_DriftFullTime) < 0.0f ? 0.0f : ((m_pRacer->GetTotalDriftTime() / g_VehicleAudioCar_DriftFullTime) > 1.0f ? 1.0f : (m_pRacer->GetTotalDriftTime() / g_VehicleAudioCar_DriftFullTime)));
		++m_driftWobbleStep;
		const double halfRange = g_VehicleAudioCar_DriftWobbleRange * 0.5f;
		const float phase = m_driftWobbleStep * g_VehicleAudioCar_DriftWobbleRate * 60.0f;
		const float wave = sinf(phase);
		float target = static_cast<float>(halfRange + m_engineSim.m_pConfig->m_rPMMax + wave * halfRange);
		target = target * g_VehicleAudioCar_DriftRpmScale;
		rpm = m_engineSim.getRpm();
		float minimum = throttle;
		if (minimum < kDriftMinimumThrottle)
		{
			minimum = 0.4f;
		}
		drift = minimum * drift;
		rpm = (target - rpm) * drift + rpm;
	}
	else
	{
		m_driftWobbleStep = 0;
		rpm = m_engineSim.getRpm();
		throttle = m_engineSim.m_fRevDirection;
	}
	const float pitch = m_engineSim.m_fPitch;
	const float engineLoad = m_engineSim.m_fLoad;
	if (m_engineSim.m_eventFlags[kSimEvent_BOVStart] != 0)
	{
		m_engineSim.m_eventFlags[kSimEvent_BOVStart] = 0;
		PlayEngineEvent(0xB, true);
	}
	if (m_engineSim.m_eventFlags[kSimEvent_BOVStop] != 0)
	{
		m_engineSim.m_eventFlags[kSimEvent_BOVStop] = 0;
		PlayEngineEvent(0xC, true);
	}
	if (m_engineSim.m_eventFlags[kSimEvent_GearDown] != 0)
	{
		m_engineSim.m_eventFlags[kSimEvent_GearDown] = 0;
		PlayEngineEvent(0xD, true);
	}
	if (m_engineSim.m_eventFlags[kSimEvent_GearUp] != 0)
	{
		m_engineSim.m_eventFlags[kSimEvent_GearUp] = 0;
		PlayEngineEvent(0xE, true);
	}
	if (m_engineSim.m_eventFlags[kSimEvent_PlayBlat] != 0)
	{
		m_engineSim.m_eventFlags[kSimEvent_PlayBlat] = 0;
		PlayEngineEvent(0xF, true);
	}
	const RacerAudio* const audio = static_cast<RacerAudio*>(m_pRacer->m_services.GetService(ServiceHash_RACERAUDIO));
	if (audio != 0 && audio->m_podiumMode != 0)
	{
		rpm = m_engineSim.m_pConfig->m_rPMMin;
		load = 0.0f;
		throttle = 0.0f;
	}
	UpdateCarEngineParams(deltaTime, rpm, load, throttle, 100.0f, engineLoad, pitch, 0.0f);
}
