#include "SlMemory/Common/SlMemory.h"
#include "BehaviourAIPlaneTrackLowLod.h"
#include "VehicleAudioTweaks.h"

// the low-detail plane track behaviour: its update forwards to BehaviourAIPlaneTrack; the constructor and
// destructor reset the base behaviour.
BehaviourAIPlaneTrackLowLod::BehaviourAIPlaneTrackLowLod()
{
	BehaviourBase::Reset();
}

void BehaviourAIPlaneTrackLowLod::OnUpdate()
{
	BehaviourAIPlaneTrack::OnUpdate();
}

BehaviourAIPlaneTrackLowLod::~BehaviourAIPlaneTrackLowLod()
{
	BehaviourBase::Reset();
}
