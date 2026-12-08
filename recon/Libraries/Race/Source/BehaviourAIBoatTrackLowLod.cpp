#include "BehaviourAIBoatTrackLowLod.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "Racer.h"
#include "VehicleAudioTweaks.h"

BehaviourAIBoatTrackLowLod::BehaviourAIBoatTrackLowLod()
{
	BehaviourBase::Reset();
}

void BehaviourAIBoatTrackLowLod::OnEnter()
{
	BehaviourAIBoatTrack::OnEnter();
	static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->SetLowLod(1);
}

// This calls BehaviourAIBoatTrack::OnEnter, not OnExit; the car version (BehaviourAICarTrackLowLod)
// calls its base OnExit at this point.
void BehaviourAIBoatTrackLowLod::OnExit()
{
	BehaviourAIBoatTrack::OnEnter();
	static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->SetLowLod(0);
}

void BehaviourAIBoatTrackLowLod::OnUpdate()
{
	BehaviourAIBoatTrack::OnUpdate();
	static_cast<BoatPhysics*>(m_pRacer->m_models[eVehicleType_Boat].m_pBody)->SetLowLod(1);
}

BehaviourAIBoatTrackLowLod::~BehaviourAIBoatTrackLowLod()
{
	Reset();
}
