#include "BehaviourAIPlaneBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The control values the AI hands the racer (slots 12, 13 and 14).
float BehaviourAIPlaneBase::GetSteering()
{
	return m_stickX;
}

float BehaviourAIPlaneBase::GetPitch()
{
	return m_stickY;
}

float BehaviourAIPlaneBase::GetThrottle()
{
	return m_throttle;
}

BehaviourAIPlaneBase::BehaviourAIPlaneBase()
{
	BehaviourBase::Reset();
}

BehaviourAIPlaneBase::~BehaviourAIPlaneBase()
{
	BehaviourBase::Reset();
}

void BehaviourAIPlaneBase::OnEnter()
{
	BehaviourAIBase::OnEnter();
	const Racer* const racer = m_pRacer;
	m_throttle = 1.0f;
	m_targetSpeed = FLT_MAX;
	m_stickX = 0.0f;
	m_stickY = 0.0f;
	m_driftAngle = 0.0f;
	static_cast<SlAeroplane*>(racer->m_models[::eVehicleType_Plane].m_pBody)->m_controls.m_rawStick = 1;
}

void BehaviourAIPlaneBase::OnExit()
{
	static_cast<SlAeroplane*>(m_pRacer->m_models[::eVehicleType_Plane].m_pBody)->m_controls.m_rawStick = 0;
}

void BehaviourAIPlaneBase::UpdateSpeed()
{
	m_throttle = 1.0f;
}

void BehaviourAIPlaneBase::UpdateControls()
{
	if (m_pRacer->m_models[::eVehicleType_Plane].m_pBody == 0)
	{
		return;
	}
	BehaviourAIBase::UpdateControls();
	UpdateSteeringTarget();
	UpdateSteering(m_stickX, m_stickY);
	UpdateSpeed();
	Racer* const racer = m_pRacer;
	if (racer->m_replay == 0)
	{
		racer->HandleInputFlightStick(m_stickX, m_stickY);
		m_pRacer->HandleInputAccel(m_throttle);
	}
}

float g_BehaviourAIPlaneBase_SteeringGain = 5.0f;   // 0x00B9FA2C (5.0)
float g_BehaviourAIPlaneBase_PitchGain = 5.0f;      // 0x00B9FAEC (5.0)

void BehaviourAIPlaneBase::ApplySteeringDamping(float& steering, float& pitch)
{
	steering *= g_BehaviourAIPlaneBase_SteeringGain;
	pitch *= g_BehaviourAIPlaneBase_PitchGain;
}

void BehaviourAIPlaneBase::UpdateSteeringTarget()
{
}

// 0x0083A100 folded on PC with BehaviourAIBoatBase::OnUpdate
void BehaviourAIPlaneBase::OnUpdate()
{
	this->::BehaviourBase::OnUpdate();
}

void BehaviourAIPlaneBase::UpdateSteering(float& steering, float& pitch)
{
	Racer* const racer = m_pRacer;
	const SlBody* const plane = racer->m_models[::eVehicleType_Plane].m_pBody;
	const SlSimdMath::SlVector4 direction = SlSimdMath::SlVec(m_steeringTarget) - plane->m_worldTransform.row[3];
	racer->TurnToTargetPoint(direction, steering, 0, m_mode);
	m_pRacer->TurnToTargetPoint(direction, pitch, 1, m_mode);
	ApplySteeringDamping(steering, pitch);
	steering = steering < -1.0f ? -1.0f : (steering > 1.0f ? 1.0f : steering);
	pitch = pitch < -1.0f ? -1.0f : (pitch > 1.0f ? 1.0f : pitch);
}
