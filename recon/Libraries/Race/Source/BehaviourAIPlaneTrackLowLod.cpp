#include "SlMemory/Common/SlMemory.h"
#include "BehaviourAIPlaneTrackLowLod.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// BehaviourAIPlaneTrackLowLod: the low-detail plane track behaviour; its constructor, destructor
// and update forward to BehaviourAIPlaneTrack (OnEnter lies in the versus plane object).
BehaviourAIPlaneTrackLowLod::BehaviourAIPlaneTrackLowLod()
{
	BehaviourBase::Reset();
}

// 0x008348B0: forwards to BehaviourAIPlaneTrack::OnUpdate (0x00834800)
void BehaviourAIPlaneTrackLowLod::OnUpdate()
{
	this->::BehaviourAIPlaneTrack::OnUpdate();
}

BehaviourAIPlaneTrackLowLod::~BehaviourAIPlaneTrackLowLod()
{
	BehaviourBase::Reset();
}
