#include "BehaviourAIPlaneArena.h"
#include "BehaviourAIPlaneBase.h"
#include "Racer.h"
#include "VehicleAudioTweaks.h"

class Message;

BehaviourAIPlaneArena::BehaviourAIPlaneArena()
{
	BehaviourBase::Reset();
}

void BehaviourAIPlaneArena::OnEnter()
{
	BehaviourAIPlaneBase::OnEnter();
}

void BehaviourAIPlaneArena::UpdateControls()
{
	// only with a plane body
	if (m_pRacer->m_models[eVehicleType_Plane].m_pBody != 0)
	{
		UpdateSteeringTarget();
		UpdateSteering(m_stickX, m_stickY);
		UpdateSpeed();

		m_pRacer->HandleInputFlightStick(m_stickX, m_stickY);
		m_pRacer->HandleInputAccel(m_throttle);
	}
}

void BehaviourAIPlaneArena::UpdateSteering(float& steering, float& pitch)
{
	BehaviourAIPlaneBase::UpdateSteering(steering, pitch);
}

void BehaviourAIPlaneArena::OnMsg(Message*)
{
}

BehaviourAIPlaneArena::~BehaviourAIPlaneArena()
{
	Reset();
}
