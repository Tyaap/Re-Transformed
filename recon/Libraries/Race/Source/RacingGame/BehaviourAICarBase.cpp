#include "BehaviourAICarBase.h"
#include "SlPhysics/Common/Shared/CarArcadeDrift.h"

#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <float.h>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;

// Identifiers that are not from the matched symbols (the k*
// constants, local names) are descriptive guesses. The racer's car physics is
// the body of its car model (Racer::m_models[0]).

namespace
{
	const float kLargestFloat = FLT_MAX;       // FLT_MAX (0x7F7FFFFF)
}

// 0x0082FEF0 folded into BehaviourAIBoatBase::GetThrottle on PC (identical code)
float BehaviourAICarBase::GetThrottle()
{
	return m_throttle;
}

float BehaviourAICarBase::GetSteering()
{
	return m_steering;
}

// 0x00830300 folded into BehaviourAIBoatBase::GetSteering on PC (identical code)
float BehaviourAICarBase::GetBrake()
{
	return m_brake;
}

// 0x00837320 folded into BehaviourAIBoatBase::UpdateSpeed on PC (identical code): the AI car drives
// at full throttle unless a subclass works out its speed
void BehaviourAICarBase::UpdateSpeed()
{
	m_throttle = 1.0f;
}

// 0x00838480: forwards to BehaviourAIBase::OnMsg (0x0088D940); the boat and plane bases' are the
// same code
void BehaviourAICarBase::OnMsg(Message* message)
{
	this->::BehaviourAIBase::OnMsg(message);
}

BehaviourAICarBase::BehaviourAICarBase()
{
	BehaviourBase::Reset();
}

BehaviourAICarBase::~BehaviourAICarBase()
{
	// Inside a destructor this binds statically; nothing between BehaviourBase and this class
	// overrides Reset, so BehaviourBase::Reset is called directly.
	Reset();
}

void BehaviourAICarBase::OnEnter()
{
	BehaviourAIBase::OnEnter();

	m_throttle = 1.0f;
	m_brake = 0.0f;
	m_speedLimit = kLargestFloat;
	m_pCarControls = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pControls;

	SlSimdMath::SlVec::Zero().Store(m_targetPoint);

	static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->m_pArcadeDrift->m_playerControlled = 0;

	m_steeringAngle = 0.0f;
	m_steering = 0.0f;
}

void BehaviourAICarBase::OnExit()
{
	Racer* const racer = m_pRacer;
	if (racer != 0)
	{
		CarPhysics* const car = static_cast<CarPhysics*>(racer->m_models[::eVehicleType_Car].m_pBody);
		if (car != 0)
		{
			CarArcadeDrift* const drift = car->m_pArcadeDrift;
			if (drift != 0)
			{
				drift->m_playerControlled = 1;
			}
		}
	}
}

void BehaviourAICarBase::UpdateControls()
{
	BehaviourAIBase::UpdateControls();

	UpdateSteeringTarget();         // empty in this class
	UpdateSteering();
	UpdateSpeed();

	if (m_pRacer->IsUnderAiControl())
	{
		m_pRacer->HandleInputBrake(0.0f);
	}
	m_pRacer->HandleInputReverse(0.0f);
	m_pRacer->HandleInputHandBrake(0.0f);
	m_pRacer->HandleInputClutch(0.0f);
	if (m_pRacer->IsUnderAiControl())
	{
		m_pRacer->HandleInputSteer(m_steering, 0);
	}
	m_pRacer->HandleInputGear(0);
	if (m_pRacer->IsUnderAiControl())
	{
		m_pRacer->HandleInputAccel(m_throttle);
	}
}

void BehaviourAICarBase::UpdateSteering()
{
	using namespace SlSimdMath;
	const CarPhysics* const body = static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody);
	float steering = 0.0f;
	const SlVec up(body->m_worldTransform.row[1]);
	const SlVec toTarget = SlVec(m_targetPoint) - SlVec(body->m_worldTransform.row[3]);
	const SlVec across = Cross3(up, toTarget);
	const SlVec flat = SlVec::Zero() - Cross3(up, across);
	const float lateral = -Dot3(Normalise3(flat), SlVec(body->m_worldTransform.row[0])).X();
	const float limit = body->m_pWheels[0]->m_maxSteerAngle * m_pCarControls->m_steerScale;
	m_steeringAngle = lateral;
	if (limit != 0.0f)
	{
		const float share = lateral / limit;
		steering = -1.0f;
		if (!(-1.0f > share))
		{
			steering = share > 1.0f ? 1.0f : share;
		}
	}
	m_steering = steering * -1.0f;
}

void BehaviourAICarBase::UpdateSteeringTarget()
{
}

// 0x0083A100 folded on PC with BehaviourAIBoatBase::OnUpdate
void BehaviourAICarBase::OnUpdate()
{
	this->::BehaviourBase::OnUpdate();
}
