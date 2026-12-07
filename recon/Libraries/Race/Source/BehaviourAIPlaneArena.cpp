// OnEnter and UpdateSteering are this class's overrides but only forward to the
// BehaviourAIPlaneBase versions; they and OnUpdate are not reconstructed here.
// Identifiers that are not from the matched symbols
// (m_steerX/m_steerY/m_accel as used in comments) are
// descriptive guesses.
#include "BehaviourAIPlaneArena.h"
#include "BehaviourAIPlaneBase.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class Message;

BehaviourAIPlaneArena::BehaviourAIPlaneArena()
{
	BehaviourBase::Reset();
}

// 0x00833230: forwards to BehaviourAIPlaneBase::OnEnter (0x00834A30)
void BehaviourAIPlaneArena::OnEnter()
{
	this->::BehaviourAIPlaneBase::OnEnter();
}

void BehaviourAIPlaneArena::UpdateControls()
{
	// only with a plane body
	if (m_pRacer->m_models[::eVehicleType_Plane].m_pBody != 0)
	{
		UpdateSteeringTarget();
		UpdateSteering(m_stickX, m_stickY);
		UpdateSpeed();

		m_pRacer->HandleInputFlightStick(m_stickX, m_stickY);
		m_pRacer->HandleInputAccel(m_throttle);
	}
}

// 0x008332B0: forwards to BehaviourAIPlaneBase::UpdateSteering (0x00834C00)
void BehaviourAIPlaneArena::UpdateSteering(float& steering, float& pitch)
{
	this->::BehaviourAIPlaneBase::UpdateSteering(steering, pitch);
}

void BehaviourAIPlaneArena::OnMsg(Message*)
{
}

BehaviourAIPlaneArena::~BehaviourAIPlaneArena()
{
	// Inside a destructor this binds statically; nothing between BehaviourBase and this class
	// overrides Reset, so the call goes directly to BehaviourBase::Reset.
	Reset();
}
