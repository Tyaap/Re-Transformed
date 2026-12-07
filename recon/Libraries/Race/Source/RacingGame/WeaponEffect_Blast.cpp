#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/StatusEffect.h"
#include "WeaponEffect_Blast.h"
#include "Libraries/Race/Source/WeaponEffect_UFO.h"
#include "Libraries/Race/Source/WeaponSetup_Blast.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include <math.h>
#include "GameEffectsManager.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/World.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	// Guessed: the names.
	enum
	{
		kHitDirection_None = 0,
		kHitDirection_NegativeSide = 1,
		kHitDirection_PositiveSide = 2
	};
}

void WeaponEffect_Blast::InitialiseService()
{
	WeaponEffect_Base::InitialiseService();
	m_statusMask = ::status_Blast;
	Reset();
	m_pushDirection = g_SlVector4_Zero;
	m_pBlastSetup = 0;
	m_bFirstUpdate = 1;
	m_bPlayFlipAnim = 1;
}

void WeaponEffect_Blast::Reset()
{
	WeaponEffect_Base::Reset();

	m_bFirstUpdate = 1;
	m_bPlayFlipAnim = 1;
	SlSimdMath::SlVec(g_SlVector4_Origin).Store(m_blastOrigin);
	m_parameters.m_radiusMin = 0;
	m_parameters.m_radiusMax = 0.0f;
	m_parameters.m_allStar = 0;
	m_parameters.m_strengthMin = 0.0f;
	m_parameters.m_strengthMax = 0.0f;
	m_parameters.m_timeRemaining = 0.0f;
}

void WeaponEffect_Blast::EffectEnabled()
{
	using namespace SlSimdMath;
	if (m_pRacer == 0)
	{
		return;
	}
	const SlVector4 origin = m_blastOrigin;
	const SlVec direction = Normalise3(SlVec(m_pRacer->GetPhysPosition()) - origin);
	int flip = 1;
	bool sideways = false;
	if (RaceHandler::m_eRaceType != ::eRaceType_Arena)
	{
		SlVec launch = Normalise3(SlVec(m_sourceVelocity));
		if (LengthSq3(launch).X() <= 0.001f)
		{
			launch = SlVec(m_sourceMatrix.row[2]);
		}
		if (Dot4(launch, direction).X() < 0.0f)
		{
			SlVec side = Normalise3(Cross3(launch, SlVec(m_sourceMatrix.row[1])));
			if (Dot4(side, direction).X() < 0.0f)
			{
				side = side * SlVec::Splat(-1.0f);
			}
			side.Store(&m_pushDirection.X());
			flip = 0;
			sideways = true;
		}
	}
	if (!sideways)
	{
		direction.Store(&m_pushDirection.X());
	}
	m_bPlayFlipAnim = flip;
	if (flip == 0 && m_parameters.m_allStar != 0)
	{
		m_playHitAnim = 1;
	}
	m_bFirstUpdate = 1;
	WeaponEffect_Base::EffectEnabled();
}

void WeaponEffect_Blast::SetStatusEffect(::status_type status)
{
	Racer* const racer = m_pRacer;
	if (racer == 0)
	{
		return;
	}

	const unsigned int flags = static_cast<unsigned int>(status);

	if ((racer->m_statusController.m_activeStatusMask & flags) == 0)
	{
		racer->m_statusController.SetStatus(status, m_parameters.m_timeRemaining);
	}
	if ((m_pRacer->m_statusController.m_activeStatusMask & flags) != 0)
	{
		TriggerSlowdown();
	}
}

int WeaponEffect_Blast::GetPlayFlipAnim()
{
	return m_bPlayFlipAnim;
}

bool WeaponEffect_Blast::DetermineHitLevel()
{
	using namespace SlSimdMath;
	const SlVector4 origin = m_blastOrigin;
	const SlVec direction = Normalise3(SlVec(m_pRacer->GetPhysPosition()) - origin);
	int front = 1;
	if (RaceHandler::m_eRaceType != ::eRaceType_Arena)
	{
		SlVec launch = Normalise3(SlVec(m_sourceVelocity));
		if (LengthSq3(launch).X() <= 0.001f)
		{
			launch = SlVec(m_sourceMatrix.row[2]);
		}
		if (Dot4(launch, direction).X() < 0.0f)
		{
			front = 0;
		}
	}
	return front == 0;
}

void WeaponEffect_Blast::UpdateEffect(float dt)
{
	if (static_cast<char>(m_effectEnabled) == 0)
	{
		return;
	}
	if (m_bFirstUpdate == 0 && m_pBlastSetup->m_continuousImpulses == 0)
	{
		return;
	}
	Racer* const racer = m_pRacer;
	if (racer->m_driveMode == ::eDriveMode_Boat)
	{
		RaceHandler::m_pWorld->m_pEffectsManager->TriggerScreenSplash(racer, false, true);
	}
	using namespace SlSimdMath;
	const SlVector4 origin = m_blastOrigin;
	const SlVector4& at = racer->GetPhysicsBody()->m_shapeTransform.row[3];
	const float nearRange = m_parameters.m_radiusMin;
	const float farRange = m_parameters.m_radiusMax;
	const float nearPush = m_parameters.m_strengthMin;
	const float farPush = m_parameters.m_strengthMax;
	const float distance = Sqrt(LengthSq3(SlSimdMath::SlVec(origin) - at)).X();
	if (distance <= farRange || m_bFirstUpdate != 0)
	{
		const float t = SlUnitRatio(distance, nearRange, farRange);
		const WeaponSetup_Blast* const setup = m_pBlastSetup;
		const float power = powf(setup->m_baseMass / racer->m_models[::eVehicleType_Car].m_pBody->m_mass, setup->m_massMultiplier);
		SlVector4 push = m_pushDirection;
		const float strength = power * ((1.0f - t) * farPush + nearPush * t);
		if (setup->m_continuousImpulses != 0)
		{
			push = SlVec::Splat(dt) * SlVec(push);
		}
		const SlVector4 scale = SlVec(_mm_set_ss(strength));
		const SlVector4 velocity = SplatX(SlVec(scale)) * SlVec(push) + racer->GetPhysicsBody()->m_velocity.m_linear;
		SlBody* const body = racer->GetPhysicsBody();
		body->SetLinearVelocity(velocity);
	}
	m_bFirstUpdate = 0;
}

int WeaponEffect_Blast::GetCollisionDir(const SlSimdMath::SlVector4& direction)
{
	if (m_pRacer == 0)
	{
		return kHitDirection_None;
	}
	const SlSimdMath::SlVec blast = SlSimdMath::Normalise3(SlSimdMath::SlVec(direction));
	SlBody* const body = m_pRacer->GetPhysicsBody();
	const SlSimdMath::SlVec side(&body->m_shapeTransform.row[0].X());
	const SlSimdMath::SlVec along = SlSimdMath::SplatX(SlSimdMath::Dot4(blast, side));
	return SlSimdMath::MoveMask(SlSimdMath::CmpLt(SlSimdMath::SlVec::Splat(0.0f), along)) == 0xF ? kHitDirection_PositiveSide : kHitDirection_NegativeSide;
}

// 0x008B64B0 folded on PC with WeaponEffect_Explosion::UpdateService
void WeaponEffect_Blast::UpdateService(float deltaTime)
{
	WeaponEffect_Base::UpdateService(deltaTime);
}
