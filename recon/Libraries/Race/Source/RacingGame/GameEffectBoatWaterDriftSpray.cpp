#include "SlPhysics/Common/Shared/BoatDrift.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "GameEffectBoatWaterDriftSpray.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SeParticle/Common/SeParticleSystem.h"
#include "Libraries/Race/Source/Racer.h"
#include "GameEffectParticleSystem.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/Driver.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_DriftSpray_History0;                                                 // 0x00C572AC
float g_DriftSpray_SpawnFromSpeed = 0.75f;                                   // 0x00BB3D74
float g_DriftSpray_SpawnFromDrift = 0.25f;                                   // 0x00BB3E34
float g_DriftSpray_History1 = 0.75f;                                         // 0x00BB3EA0
float g_DriftSpray_ScaleFromSpeed = 0.75f;                            // 0x00BB3EA4
float g_DriftSpray_ScaleFromDrift = 0.5f;                             // 0x00BB3EA8
float g_DriftSpray_History2 = 0.25f;                                         // 0x00BB3EAC
float g_DriftSpray_VelocityFromSpeed = 0.6f;                          // 0x00BB3EB0
float g_DriftSpray_VelocityFromDrift = 0.15f;                         // 0x00BB3EB4
float g_DriftSpray_Life = 1.25f;                                      // 0x00BB3EB8
float g_DriftSpray_LifeFromSpeed = -0.35f;                            // 0x00BB3EBC
float g_DriftSpray_Yaw = 1.57f;                                       // 0x00BB3EC0 (1.57)
float g_DriftSpray_History3 = -0.4f;                                       // 0x00BB3EC4

void GameEffectBoatWaterDriftSpray::ResetHistory()
{
	float* const history = m_history;
	history[0] = g_DriftSpray_History0;
	history[1] = g_DriftSpray_History1;
	history[2] = g_DriftSpray_History2;
	history[3] = g_DriftSpray_History3;
}

GameEffectBoatWaterDriftSpray::GameEffectBoatWaterDriftSpray()
{
	float* const history = m_history;
	history[0] = g_DriftSpray_History0;
	m_isActive = 0;
	history[1] = g_DriftSpray_History1;
	m_pAnchors[1] = 0;
	m_pAnchors[0] = 0;
	history[2] = g_DriftSpray_History2;
	m_side = 0;
	m_boostMask = 0;
	history[3] = g_DriftSpray_History3;
	m_kind = kKind_BoatWaterDriftSpray;
}

int GameEffectBoatWaterDriftSpray::Update(float)
{
	static float s_fDepthMin = 0.0f;                                        // 0x00C572F0
	static float s_fDepthMax = 2.0f;                                        // 0x00BB3F14
	static float s_fSpeedMin = 5.0f;                                        // 0x00BB3F24
	static float s_fSpeedMax = 40.0f;                                       // 0x00BB3F20
	static float s_fAngleMin = 0.25f;                                       // 0x00BB3F1C
	static float s_fAngleMax = 0.9f;                                        // 0x00BB3F18
	static float s_fSmoothing = 0.05f;                                      // 0x00BB3F10
	using namespace SlSimdMath;
	Racer* const racer = m_pRacer;
	SeInstanceParticleSystemNode* const system = m_pParticleInstance;
	if (m_isActive == 0 || racer == 0 || system == 0)
	{
		return 0;
	}
	BoatPhysics* const boat = static_cast<BoatPhysics*>(racer->m_models[::eVehicleType_Boat].m_pBody);
	if (racer->m_driveMode != ::eDriveMode_Boat || boat == 0)
	{
		return 0;
	}
	const unsigned int count = GetEmitterCount(system);
	BoatOutboardMotor* const hull = boat->m_pMotor;
	SlVector4 offset;
	(SlVec(hull->m_forcePosition) - boat->m_shapeTransform.row[3]).Store(offset);
	SlVector4 velocity;
	boat->GetVelocityAtOffset(offset, velocity);
	const float rate = boat->m_pMotor->m_throttle;
	const float depth = boat->m_pMotor->m_depth;
	float speed = (Sqrt(LengthSq3(SlVec(velocity))).X() - s_fSpeedMin) / (s_fSpeedMax - s_fSpeedMin);
	speed = speed < 0.0f ? 0.0f : (speed > 1.0f ? 1.0f : speed);
	float drift = (fabsf(boat->m_slipAngle) - s_fAngleMin) / (s_fAngleMax - s_fAngleMin);
	drift = drift < 0.0f ? 0.0f : (drift <= 1.0f ? drift : 1.0f);

	// the targets
	float spawn = g_DriftSpray_History0;
	float scale = g_DriftSpray_History1;
	float speedUp = g_DriftSpray_History2;
	float angle = g_DriftSpray_History3;
	float life = g_DriftSpray_Life;
	if (boat->m_pDrift->IsDrifting() && s_fDepthMin < depth && depth <= s_fDepthMax)
	{
		spawn = g_DriftSpray_History0 + rate * (drift * g_DriftSpray_SpawnFromDrift + speed * g_DriftSpray_SpawnFromSpeed);
		scale = (g_DriftSpray_ScaleFromSpeed * speed + g_DriftSpray_ScaleFromDrift * drift) * rate + g_DriftSpray_History1;
		speedUp = g_DriftSpray_History2 + rate * (g_DriftSpray_VelocityFromSpeed * speed + g_DriftSpray_VelocityFromDrift * drift);
		angle = (1.0f - speed * rate) * g_DriftSpray_History3;
		const unsigned int boost = boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_flags : 0;
		if ((m_boostMask & boost) == 0)
		{
			life = (rate * g_DriftSpray_LifeFromSpeed * speed + g_DriftSpray_Life) * speedUp;
		}
		else
		{
			life = (g_DriftSpray_Life + 0.0f) * speedUp;
		}
	}

	// eased towards them
	float* const history = m_history;
	const float keep = 1.0f - s_fSmoothing;
	spawn = history[0] * keep + s_fSmoothing * spawn;
	scale = history[1] * keep + s_fSmoothing * scale;
	speedUp = history[2] * keep + s_fSmoothing * speedUp;
	angle = keep * history[3] + angle * s_fSmoothing;
	history[0] = spawn;
	history[1] = scale;
	history[2] = speedUp;
	history[3] = angle;

	// the spray's turn, the side and the system's inverse (its axes made orthonormal)
	SlSimdMath::SlMatrix4A turn;
	turn.AsMatrix4().row[0] = SlVec(g_SlMatrix4_Identity.row[0]);
	turn.AsMatrix4().row[1] = SlVec(g_SlMatrix4_Identity.row[1]);
	turn.AsMatrix4().row[2] = SlVec(g_SlMatrix4_Identity.row[2]);
	turn.AsMatrix4().row[3] = SlVec(g_SlMatrix4_Identity.row[3]);
	SlMatrix4_PreRotateY(&turn.AsMatrix4(), g_DriftSpray_Yaw);
	SlMatrix_RotateLocalZ(turn.AsMatrix4(), angle);
	const unsigned int side = static_cast<unsigned int>(boat->m_pDrift->m_driftDirection + 1.0) >> 1;
	if (m_side != side)
	{
		ResetHistory();
	}
	m_side = side;
	const SlSimdMath::SlMatrix4R world = SlSimdMath::SlMatrix4R::At(&system->m_world);
	const SlVec x = Normalise3(SlVec(world.row[0]));
	const SlVec y = Normalise3(SlVec(world.row[1]));
	const SlVec z = Cross3(x, y);
	const SlVec up = Cross3(z, x);
	const SlMat inverse = Inverse(SlMat(x, up, z, SlVec(world.row[3])));

	for (unsigned int i = 0; i < count; ++i)
	{
		const SeInstanceTransformNode* const anchor = m_pAnchors[side];
		if (anchor == 0)
		{
			SetSpawnModifier(system, 0.0f, static_cast<int>(i));
			continue;
		}
		const SlMat relative = Multiply(anchor->m_world, inverse);
		SlSimdMath::SlMatrix4A local;
		const SlMat product = Multiply(SlMat(turn.AsMatrix4()), relative);
		for (int r = 0; r < 4; ++r)
		{
			local.AsMatrix4().row[r] = product.r[r];
		}
		SetLocalMatrix(system, i, local.AsMatrix4());
		if (depth <= s_fDepthMax + s_fDepthMax)
		{
			EmitterEnable(system, i);
			SetSpawnModifier(system, spawn, static_cast<int>(i));
			SetScaleModifier(system, scale, static_cast<int>(i));
			SetVelModifier(system, speedUp, static_cast<int>(i));
			SetLifeModifier(system, life, static_cast<int>(i));
		}
		else
		{
			SetSpawnModifier(system, 0.0f, static_cast<int>(i));
			EmitterDisable(system, i);
			ResetHistory();
		}
	}
	return 0;
}

// The anchor of a side (0 or 1) the emitters sit at.
void GameEffectBoatWaterDriftSpray::SetAnchor(int index, SeInstanceTransformNode* node)
{
	m_pAnchors[index] = node;
}

void GameEffectBoatWaterDriftSpray::Destroy()
{
	if (m_pParticleInstance.Get() != 0)
	{
		SetSystemActive(m_pParticleInstance, false);
		m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
	}
}

GameEffectBoatWaterDriftSpray::~GameEffectBoatWaterDriftSpray()
{
	SeInstanceParticleSystemNode* const system = m_pParticleInstance;
	if (system != 0)
	{
		SetSystemActive(system, false);
	}
	m_pParticleInstance = 0;
}

void GameEffectBoatWaterDriftSpray::Start(float)
{
	GameEffect::Start(0.0f);
	if (*GetSystem() != 0)
	{
		SetSystemActive(m_pParticleInstance, true);
	}
}

void GameEffectBoatWaterDriftSpray::Stop()
{
	GameEffect::Stop();
	if (*GetSystem() != 0)
	{
		SetSystemActive(m_pParticleInstance, false);
	}
}
