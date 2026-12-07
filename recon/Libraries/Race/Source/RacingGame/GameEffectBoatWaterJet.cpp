#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Boat/SlBoatOutboardMotor.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "Libraries/Race/Source/GameEffect.h"
#include "GameEffectBoatWaterJet.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <math.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SeInstanceParticleSystemNode;

// The node an emitter (0 or 1) follows.
void GameEffectBoatWaterJet::SetNode(int index, SeInstanceTransformNode* node)
{
	m_pNodes[index] = node;
}

GameEffectBoatWaterJet::GameEffectBoatWaterJet()
{
	m_boostMinimum = 0.0f;
	m_isActive = 0;
	m_boostMask = 0;
	m_pNodes[1] = 0;
	m_pNodes[0] = 0;
	m_kind = kKind_BoatWaterJet;
}

int GameEffectBoatWaterJet::Update(float)
{
	static float depthMin = 0.0f;                                           // 0x00C572F8
	static float depthMax = 2.0f;                                           // 0x00BB4158
	static float SPEED_MIN = 0.0f;                                          // 0x00C572F4
	static float SPEED_MAX = 10.0f;                                         // 0x00BB4154
	Racer* const racer = m_pRacer;
	if (m_isActive == 0 || racer == 0 || m_pParticleInstance.Get() == 0 || racer->m_driveMode != ::eDriveMode_Boat)
	{
		return 0;
	}
	// the boat model's body is the boat's physics
	BoatPhysics* const boat = static_cast<BoatPhysics*>(racer->m_models[::eVehicleType_Boat].m_pBody);
	if (boat == 0)
	{
		return 0;
	}
	float spawn = boat->m_pMotor->m_throttle;
	CalcLocalMatrix(m_pParticleInstance, 0, m_pNodes[0]);
	CalcLocalMatrix(m_pParticleInstance, 1, m_pNodes[1]);
	const unsigned int count = GetEmitterCount(GetSystem()->Get());
	for (unsigned int i = 0; i < count; ++i)
	{
		const float depth = boat->m_pMotor->m_depth;
		unsigned int boosting = 0;
		if (boat->m_waterSurface.m_found != 0)
		{
			boosting = boat->m_waterSurface.m_flags & m_boostMask;
		}
		if (depth <= depthMin || depthMax < depth)
		{
			SetSpawnModifier(m_pParticleInstance, 0.0f, static_cast<int>(i));
			if (depth > depthMax + depthMax)
			{
				EmitterDisable(GetSystem()->Get(), i);
			}
			continue;
		}
		EmitterEnable(GetSystem()->Get(), i);
		SlSimdMath::SlVector4 centre;
		centre = g_SlVector4_Zero;
		SlSimdMath::SlVector4 velocity;
		boat->GetVelocityAtOffset(centre, velocity);
		float speed = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(velocity))).X() / (SPEED_MAX - SPEED_MIN);
		if (speed < 0.0f)
		{
			speed = 0.0f;
		}
		else if (speed > 1.0f)
		{
			speed = 1.0f;
		}
		if (boosting != 0)
		{
			if (m_boostMinimum > spawn)
			{
				spawn = m_boostMinimum;
			}
			if (m_boostMinimum > speed)
			{
				speed = m_boostMinimum;
			}
		}
		SetVelModifier(m_pParticleInstance, speed, static_cast<int>(i));
		SetSpawnModifier(m_pParticleInstance, (speed * 4.0f + 1.0f) * spawn, static_cast<int>(i));
		SetScaleModifier(m_pParticleInstance, speed, static_cast<int>(i));
	}
	return 0;
}

// the drift spray's bodies.
void GameEffectBoatWaterJet::Destroy()
{
	SePtr<SeInstanceParticleSystemNode>& system = m_pParticleInstance;
	if (system.Get() != 0)
	{
		SetSystemActive(system.Get(), false);
		system = static_cast<SeInstanceParticleSystemNode*>(0);
	}
}

void GameEffectBoatWaterJet::Stop()
{
	GameEffect::Stop();
	if (*GetSystem() != 0)
	{
		SetSystemActive(m_pParticleInstance, false);
	}
}

void GameEffectBoatWaterJet::Start(float)
{
	GameEffect::Start(0.0f);
	if (*GetSystem() != 0)
	{
		SetSystemActive(m_pParticleInstance, true);
	}
}

GameEffectBoatWaterJet::~GameEffectBoatWaterJet()
{
	SeInstanceParticleSystemNode* const system = m_pParticleInstance;
	if (system != 0)
	{
		SetSystemActive(system, false);
	}
	m_pParticleInstance = static_cast<SeInstanceParticleSystemNode*>(0);
}
