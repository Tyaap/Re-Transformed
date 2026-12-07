
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacerAudio.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "VehicleAudioBoat.h"
#include "Libraries/Race/Source/VehicleAudioInfo.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlStringT.h"
#include <math.h>

#include "Libraries/Race/Source/World.h"
#include "GameAudioManager.h"
#include "SeAudio_Wwise/Common/SeAudio_WwiseManager.h"
#include "Libraries/Race/Source/AudioGameSyncs.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"

#include "RacerCollisionListener.h"
#include "RacerCollisionResponseBoat.h"
#include "SeAudio_Wwise/Common/SeAudio_Event_ParamControl.h"

#include "RaceHandler.h"
#include "Libraries/SeSumoTool/SumoTool/Hash.h"
#include "Libraries/Race/Source/ServiceHash.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The boat's engine sound: ResetVars clears its state (the splash flag starts set); the collision thresholds are soft
// and hard; the speed ratio is the boat body's speed (the racer's model 2 body, its linear velocity) over the top speed,
// at most 1.
// Field names guessed.

float g_VehicleAudioBoat_SlipRpm = 1500.0f;      // 0x00BA5F04
float g_VehicleAudioBoat_SpeedParam = 100.0f;    // 0x00BA5F08
float g_VehicleAudioBoat_TopSpeed = 40.0f;                            // 0x00BA5F0C
int g_VehicleAudioBoat_SplashSamples = 4;                                // 0x00BA5F14
float g_VehicleAudioBoat_SplashHard = 0.75f;                                 // 0x00BA5F18
float g_VehicleAudioBoat_SplashMedium = 0.5f;                               // 0x00BA5F1C
float g_VehicleAudioBoat_SplashSoft = 0.2f;                                 // 0x00BA5F20
float g_VehicleAudioBoat_FullDepth = 0.85f;      // 0x00BA5F24
float g_VehicleAudioBoat_SoftCollision = 3.2f;                        // 0x00BA5F2C
float g_VehicleAudioBoat_HardCollision = 8.9f;                              // 0x00BA5F30

// The boat's contact with the water, in boat mode. Going under (submerged 98%) or back up plays the 2D underwater
// low-pass on/off sound (not with split-screen audio, nor while the racer's control is 7 or 9). Landing on the water
// plays event 0x12 (after the landing switch), leaving it 0x13. The rear corners' depth (0..1) is summed while
// splashing: once enough samples are in their average picks the splash strength switch and rumble (above the set
// values), and the liquid switch and splash event 0x18 play; the first time only the strongest switch is set. Drift
// start and end play 0x10 / 0x11. The wake level (speed over the top speed, fading 0.05 an update in the air) and the
// speed ratio (the full speed parameter under water) go to parameters 4 and 6. Coming out of a jump (in-air state 3)
// sets the jump strength switch by the speed ratio and the jump surface's material, then plays event 0x16.

SlStringT<char> g_SetLPFUnderwaterOnName("Set_LPF_Underwater_On");                          // 0x00C5383C
SlStringT<char> g_SetLPFUnderwaterOffName("Set_LPF_Underwater_Off");                         // 0x00C5385C
// three character names (not read by this file; the name is a guess)
unsigned int g_CharacterHashes[3] =
{
	Hash("amy"),
	Hash("bdjoe"),
	Hash("knuckles")
};    // 0x00C5387C

namespace
{
	const int kSoundCategory_Underwater = 7;

	// Guessed: the names.
	enum
	{
		kEvent_DriftStart = 0x10,
		kEvent_DriftEnd = 0x11,
		kEvent_Land = 0x12,
		kEvent_TakeOff = 0x13,
		kEvent_JumpLand = 0x16,
		kEvent_Splash = 0x18
	};
}

// The boat audio's tuning (VehicleAudioBoat_Tweaks): twelve words, the third the top speed, the fifth a count, the last two the soft and hard collision thresholds.

VehicleAudioBoat_Tweaks::VehicleAudioBoat_Tweaks()
{
	m_accountForSlip = 1500.0f;
	m_valueMulti = 100.0f;
	m_topSpeed = 40.0f;                                   // the top speed
	m_cellDepthThreshold = 0.35f;
	m_count = 4;
	m_bigSplashThreshold = 0.75f;
	m_mediumSplashThreshold = 0.5f;
	m_smallSplashThreshold = 0.2f;
	m_maxAverageLoad = 0.85f;
	m_atRestRevs = 2000.0f;
	m_softCollision = 3.2f;                                   // the soft collision threshold
	m_hardCollision = 8.9f;                                   // the hard collision threshold
}

void VehicleAudioBoat::ResetVars()
{
	m_splashTime = 0.0f;
	m_splashing = 0;
	m_splashLevel = 0.0f;
	m_splashCount = 0;
	m_underwater = 0;
	m_wakeState = 0;
	m_drifting = 0;
	for (int i = 0; i < 5; ++i)
	{
		m_splashStates[i] = 0;
	}
	m_wakeLevel = 0.0f;
	m_firstUpdate = 1;
}

float VehicleAudioBoat::GetCollisionThreshold(CollisionThresholds threshold)
{
	float value = 0.0f;
	switch (threshold)
	{
	case CollisionThresholds_Soft:
		value = g_VehicleAudioBoat_SoftCollision;
		break;
	case CollisionThresholds_Hard:
		value = g_VehicleAudioBoat_HardCollision;
		break;
	}
	return value;
}

float VehicleAudioBoat::GetSpeedRatio()
{
	const SlBody* const body = m_pRacer->m_models[::eVehicleType_Boat].m_pBody;
	float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(body->m_velocity.m_linear))).X();
	if (!(speed < g_VehicleAudioBoat_TopSpeed))
	{
		speed = g_VehicleAudioBoat_TopSpeed;
	}
	return speed / g_VehicleAudioBoat_TopSpeed;
}

void VehicleAudioBoat::UpdateSurfaceContact(float dt)
{
	if (m_pRacer->m_driveMode != ::eDriveMode_Boat)
	{
		return;
	}
	SeAudio_Wwise_ParamControl_InstanceNode* const instance =
		static_cast<::SeAudio_Wwise_ParamControl_DefinitionNode*>(m_definitions[1].Get())->GetInstanceFromData(0);
	if (instance == 0)
	{
		return;
	}

	Racer* const racer = m_pRacer;
	const BoatPhysics* const boat = static_cast<const BoatPhysics*>(racer->m_models[::eVehicleType_Boat].m_pBody);
	const bool onWater = boat->m_pInAir->m_airborneTime == 0.0f;
	GameAudioManager* const audio = RaceHandler::m_pWorld->m_pAudioManager;
	if (audio->m_splitScreenAudio == 0 && racer->m_control != EControlType_AI && racer->m_control != EControlType_RemoteAI)
	{
		const int underwater = boat->m_pBuoyancy->m_submergedRatio >= 0.98f;
		if (underwater != m_underwater)
		{
			const unsigned int output = static_cast<unsigned int>(audio->Get2DOutputIndexFromRacer(racer, kSoundCategory_Underwater));
			const char* const name = underwater != 0 ? g_SetLPFUnderwaterOnName.AsChar() : g_SetLPFUnderwaterOffName.AsChar();
			SeAudio_WwiseManager::ms_pSE_RTTI_SINGLETON->Play2DSound(name, 0, output);
			m_underwater = underwater;
		}
	}

	if (onWater)
	{
		if (!m_wasOnWater)
		{
			instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_WaterSurfaceTypes), AudioGameSyncs::GetGameSync(AudioSwitch_CalmWater));
			instance->PlayEvent(kEvent_Land, 1);
		}
	}
	else if (m_wasOnWater)
	{
		instance->PlayEvent(kEvent_TakeOff, 1);
	}

	float level = 0.0f;
	const BoatPhysics* const hull = static_cast<const BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody);
	if (hull != 0)
	{
		const BoatBuoyancyTestCorners* const rearLeft = &hull->m_pBuoyancy->m_corners[2];
		const BoatBuoyancyTestCorners* const rearRight = &hull->m_pBuoyancy->m_corners[3];
		if (rearLeft != 0 && rearRight != 0)
		{
			level = (rearLeft->GetBottomDepth() + rearRight->GetBottomDepth()) * 0.5f;
		}
	}
	if (level < 0.0f)
	{
		level = 0.0f;
	}
	else if (level > 1.0f)
	{
		level = 1.0f;
	}
	if (m_splashTime == 0.0f && level != 0.0f && m_splashing == 0)
	{
		m_splashing = 1;
	}
	m_splashTime = level;
	if (m_splashing == 1)
	{
		++m_splashCount;
		m_splashLevel = level + m_splashLevel;
	}

	if (m_splashCount > g_VehicleAudioBoat_SplashSamples)
	{
		if (m_firstUpdate != 0)
		{
			instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_WaterImpacts), AudioGameSyncs::GetGameSync(AudioSwitch_BigSplash));
			m_firstUpdate = 0;
		}
		else
		{
			const float average = m_splashLevel / g_VehicleAudioBoat_SplashSamples;
			m_splashLevel = average;
			if (average > g_VehicleAudioBoat_SplashHard)
			{
				instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_WaterImpacts), AudioGameSyncs::GetGameSync(AudioSwitch_BigSplash));
				m_pRacer->PostRumbleEvent(::kPlay_Rumble_Short_Lrg, 0);
			}
			else if (average > g_VehicleAudioBoat_SplashMedium)
			{
				instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_WaterImpacts), AudioGameSyncs::GetGameSync(AudioSwitch_MediumSplash));
				m_pRacer->PostRumbleEvent(::kPlay_Rumble_Short_Med, 0);
			}
			else if (m_splashLevel > g_VehicleAudioBoat_SplashSoft)
			{
				instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_WaterImpacts), AudioGameSyncs::GetGameSync(AudioSwitch_SmallSplash));
				m_pRacer->PostRumbleEvent(::kPlay_Rumble_Short_Sml, 0);
			}
		}
		m_splashCount = 0;
		m_splashLevel = 0.0f;
		m_splashing = 0;
		instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Liquid_Type), RaceHandler::m_pWorld->m_pAudioManager->GetLiquidSwitch());
		instance->PlayEvent(kEvent_Splash, 1);
	}

	if (m_pRacer->IsDrifting() != 0 && m_drifting == 0)
	{
		instance->PlayEvent(kEvent_DriftStart, 1);
		m_drifting = 1;
	}
	else if (m_pRacer->IsDrifting() == 0 && m_drifting != 0)
	{
		instance->PlayEvent(kEvent_DriftEnd, 1);
		m_drifting = 0;
	}

	float ratio = GetSpeedRatio();
	const SlBody* const body = m_pRacer->m_models[::eVehicleType_Boat].m_pBody;
	float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(body->m_velocity.m_linear))).X();
	if (!(speed < g_VehicleAudioBoat_TopSpeed))
	{
		speed = g_VehicleAudioBoat_TopSpeed;
	}
	float wake = speed / g_VehicleAudioBoat_TopSpeed;
	if (m_pRacer->GetTimeInAir() != 0.0f)
	{
		m_wakeLevel = m_wakeLevel - 0.05f;
		wake = m_wakeLevel < 0.0f ? 0.0f : (m_wakeLevel > 1.0f ? 1.0f : m_wakeLevel);
	}
	m_wakeLevel = wake;
	m_paramValues[VehicleAudioParams_DriftAmount] = m_wakeLevel * g_VehicleAudioBoat_SpeedParam;
	SetParam(instance, VehicleAudioParams_DriftAmount);
	m_paramValues[VehicleAudioParams_SurfaceContactVol] =
		m_underwater == 0 ? g_VehicleAudioBoat_SpeedParam * ratio : g_VehicleAudioBoat_SpeedParam;
	SetParam(instance, VehicleAudioParams_SurfaceContactVol);
	m_wasOnWater = onWater;

	if (m_wakeState == 0 && static_cast<const BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody)->m_pInAir->m_state == BoatInAir::kState_Collision)
	{
		int strength;
		if (ratio <= 0.35f)
		{
			strength = 0xF;
		}
		else if (ratio <= 0.65)
		{
			strength = 0xE;
		}
		else
		{
			strength = 0xD;
		}
		instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Force), AudioGameSyncs::GetGameSync(strength));
		RacerCollisionListener* const listener = GetCollisionListener();
		if (listener != 0 && listener->GetBoatResponse() != 0)
		{
			int material = 0;
			instance->SetSwitch(AudioGameSyncs::GetGameSync(AudioSwitch_Material),
				GetAudioMaterialSwitch(listener->GetBoatResponse()->m_jumpMaterial, material));
		}
		instance->PlayEvent(kEvent_JumpLand, 1);
	}
	m_wakeState = static_cast<const BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody)->m_pInAir->m_state == BoatInAir::kState_Collision;
}

void VehicleAudioBoat::UpdateSuspension(float)
{
}

VehicleAudioBoat::VehicleAudioBoat(Racer* racer, ::eVehicleTypes type) : ::VehicleAudioBase(racer, type), m_engineSim(0)
{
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
	m_splashing = 0;
	m_splashTime = 0.0f;
	m_splashCount = 0;
	m_splashLevel = 0.0f;
	m_underwater = 0;
	m_wakeState = 0;
	m_drifting = 0;
	for (int i = 0; i < 5; ++i)
	{
		m_splashStates[i] = 0;
	}
	m_wakeLevel = 0.0f;
	m_firstUpdate = 1;
}

// In boat mode: the engine position runs from the configuration's lowest to highest rpm as the
// motor's rpm (less its prop slip and how deep the hull sits) runs from the setup's idle to max.
// A killed engine (the racer's audio) is silent and at rest.
void VehicleAudioBoat::UpdateEngine(float dt)
{
	Racer* const racer = m_pRacer;
	if (racer->m_driveMode != ::eDriveMode_Boat)
	{
		return;
	}
	const BoatPhysics* const boat = static_cast<const BoatPhysics*>(racer->m_models[::eVehicleType_Boat].m_pBody);
	const BoatOutboardMotor* const motor = boat->m_pMotor;
	const float engineRpm = motor->m_engineSpeed * 9.549296f;
	const float motorRpm = engineRpm - motor->m_propSlip * g_VehicleAudioBoat_SlipRpm;

	const BoatBuoyancy* const buoyancy = boat->m_pBuoyancy;
	float depth = (buoyancy->m_corners[0].GetBottomDepth() + buoyancy->m_corners[1].GetBottomDepth() + buoyancy->m_corners[2].GetBottomDepth() + buoyancy->m_corners[3].GetBottomDepth()) * 0.25f;
	if (depth < 0.0f)
	{
		depth = 0.0f;
	}
	float depthRatio = depth / g_VehicleAudioBoat_FullDepth;
	if (depthRatio > 1.0f)
	{
		depthRatio = 1.0f;
	}

	const float rpm = motorRpm - depthRatio;
	const float idleRpm = boat->m_pSetup->m_outboardMotor.m_mFEngineIdleRPM;
	const float maxRpm = boat->m_pSetup->m_outboardMotor.m_mFEngineMaxRPM;
	const float lowest = m_engineSim.m_pConfig->m_rPMMin;
	const float highest = m_engineSim.m_pConfig->m_rPMMax;
	float position = lowest;
	if (idleRpm < rpm)
	{
		position = highest;
		if (rpm < maxRpm)
		{
			position = (highest - lowest) * ((rpm - idleRpm) / (maxRpm - idleRpm)) + lowest;
		}
	}

	float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(boat->m_velocity.m_linear))).X();
	const RacerAudio* const audio = static_cast<const RacerAudio*>(racer->m_services.GetService(ServiceHash_RACERAUDIO));
	if (audio != 0 && audio->m_podiumMode != 0)
	{
		speed = 0.0f;
		position = lowest;
	}
	UpdateEngineParams(dt, position, speed, 1.0f - depthRatio);

	const VehicleAudioDefNodes engine = VehicleAudioDefNodes_Engine;
	for (unsigned int i = 0; i < static_cast<unsigned int>(GetNumInstances(engine)); ++i)
	{
		SeAudio_Wwise_ParamControl_InstanceNode* const node = GetInstance(engine, i);
		m_paramValues[VehicleAudioParams_SurfaceContactVol] = GetSpeedRatio() * g_VehicleAudioBoat_SpeedParam;
		SetParam(node, VehicleAudioParams_SurfaceContactVol);
	}
}

VehicleAudioBoat::~VehicleAudioBoat()
{
}
