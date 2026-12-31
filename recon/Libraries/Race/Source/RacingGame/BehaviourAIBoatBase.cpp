// The boat AI sets its throttle and brake from m_throttle (written by UpdateSpeed and
// subclasses) and its steering from m_steer (written by UpdateSteering), but only
// while the racer is under AI control (7 AI, 9 remote AI).
// UpdateSteeringTarget is called first, with no arguments.
#include "BehaviourAIBoatBase.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <math.h>
#include <float.h>

float k_MINANGLE_TO_KICKINEXTRATURN = 3.0f;  // 0x00BA02D4 (3)
float k_MAXANGLE_TO_KICKINEXTRATURN = 20.0f;  // 0x00BA0394 (20)
float k_BOAT_EXTRA_STEERMUL = 0.65f;  // 0x00BA0400 (0.65)
float k_BOAT_MAX_ANGLE_DIFF = 20.0f;  // 0x00BA0404 (20)

float BehaviourAIBoatBase::GetBrake()
{
	return m_brake;
}

void BehaviourAIBoatBase::UpdateSteeringTarget()
{
}

BehaviourAIBoatBase::BehaviourAIBoatBase()
{
	BehaviourBase::Reset();
}

BehaviourAIBoatBase::~BehaviourAIBoatBase()
{
	BehaviourBase::Reset();
}

void BehaviourAIBoatBase::OnEnter()
{
	BehaviourAIBase::OnEnter();
	BoatControls* const controls = static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->m_pControls;
	m_speedLimit = FLT_MAX;
	m_throttle = 1.0f;
	m_pBoatControls = controls;
	m_targetPoint.X() = 0.0f;
	m_targetPoint.Y() = 0.0f;
	m_targetPoint.Z() = 0.0f;
	m_targetPoint.W() = 0.0f;
	m_steer = 0.0f;
	m_brake = 0.0f;
	m_steerAngle = 0.0f;
}

// The control values the AI hands the racer.
float BehaviourAIBoatBase::GetSteering()
{
	return m_steer;
}

float BehaviourAIBoatBase::GetThrottle()
{
	return m_throttle;
}

void BehaviourAIBoatBase::UpdateControls()
{
	BehaviourAIBase::UpdateControls();

	UpdateSteeringTarget();

	UpdateSteering();
	UpdateSpeed();

	if (m_pRacer->IsUnderAiControl())
	{
		m_pRacer->HandleInputAccel(m_throttle);
		m_pRacer->HandleInputBrake(0.0f);
		m_pRacer->HandleInputSteer(m_steer, 0);
	}
}

void BehaviourAIBoatBase::UpdateSpeed()
{
	m_throttle = 1.0f;
}

void BehaviourAIBoatBase::UpdateSteering()
{
	using namespace SlSimdMath;
	const BoatPhysics* body = static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody);
	SlVec up = SlVec(body->m_worldTransform.row[1]);
	SlVec right = SlVec(body->m_worldTransform.row[0]);
	// the heading and the velocity, both flattened
	SlVector4 forward = SlVec(body->m_worldTransform.row[2]);
	forward.Y() = 0.0f;
	forward = Normalise3(SlVec(forward));
	SlVector4 velocity = m_pRacer->GetLinVelocity();
	velocity.Y() = forward.Y();
	velocity = Normalise3(SlVec(velocity));
	const float cosine = Dot3(SlVec(forward), SlVec(velocity)).X();
	float slide = static_cast<float>(acos(cosine < -1.0f ? -1.0f : (cosine > 1.0f ? 1.0f : cosine)) * static_cast<double>(kRadiansToDegrees));
	const float speed = m_pRacer->GetVehicleSpeedMps();
	if (slide > k_MINANGLE_TO_KICKINEXTRATURN && speed > 20.0f)
	{
		SlVec d = SlVec(forward) - SlVec(velocity);
		if (k_BOAT_MAX_ANGLE_DIFF < slide)
		{
			const float scale = k_BOAT_MAX_ANGLE_DIFF / slide;
			d = d * SplatX(SlVec(_mm_load_ss(&scale)));
		}
		slide = slide - k_MINANGLE_TO_KICKINEXTRATURN;
		if (0.0 > slide)
		{
			slide = 0.0f;
		}
		slide = slide / (k_MAXANGLE_TO_KICKINEXTRATURN - k_MINANGLE_TO_KICKINEXTRATURN);
		if (!(slide < 0.5f))
		{
			slide = 0.5f;
		}
		const SlVec heading = Normalise3(SlVec(forward) - SplatX(SlVec(_mm_load_ss(&slide))) * d);
		up = SlVec(g_SlVector4_YAxis);
		right = Cross3(up, heading);
	}
	const SlVec toTarget = SlVec(m_targetPoint) - body->m_worldTransform.row[3];
	const SlVec c = Cross3(up, toTarget);
	body = static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody);
	const SlVec way = -Cross3(up, c);
	float angle = -Dot3(Normalise3(way), right).X();
	float lock = static_cast<float>(body->m_pSetup->m_outboardMotor.m_mFMaxSteerAngleDegs * kDegreesToRadians
		* body->m_pControls->m_steerReduction);
	if (speed > 40.0f)
	{
		lock = k_BOAT_EXTRA_STEERMUL * lock;
	}
	m_steerAngle = angle;
	float steer;
	if (lock == 0.0f)
	{
		steer = 0.0f;
	}
	else
	{
		angle = angle / lock;
		steer = angle;
		if (angle < -1.0f)
		{
			steer = -1.0f;
		}
		else if (angle > 1.0f)
		{
			steer = 1.0f;
		}
	}
	m_steer = steer * -1.0f;
}

void BehaviourAIBoatBase::OnUpdate()
{
	BehaviourBase::OnUpdate();
}
