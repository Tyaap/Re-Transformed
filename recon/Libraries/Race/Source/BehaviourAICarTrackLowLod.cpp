#include "BehaviourAICarTrackLowLod.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

BehaviourAICarTrackLowLod::BehaviourAICarTrackLowLod()
{
	BehaviourBase::Reset();
}

void BehaviourAICarTrackLowLod::OnEnter()
{
	BehaviourAICarTrack::OnEnter();
	static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->SetControlLowLODAuto(1);
}

// Skips BehaviourAICarTrack (which has no OnExit of its own) - the call resolves to BehaviourAICarBase.
void BehaviourAICarTrackLowLod::OnExit()
{
	BehaviourAICarTrack::OnExit();
	static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->SetControlLowLODAuto(0);
}

void BehaviourAICarTrackLowLod::OnUpdate()
{
	BehaviourAICarTrack::OnUpdate();
	static_cast<CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody)->SetControlLowLODAuto(1);
}

BehaviourAICarTrackLowLod::~BehaviourAICarTrackLowLod()
{
	// Inside a destructor this binds statically; nothing between BehaviourBase and this class
	// overrides Reset, so the call goes directly to BehaviourBase::Reset.
	Reset();
}
