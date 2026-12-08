// The versus mode's AI plane: while the game type's field is set the behaviour sets the flags 0x30000 and clears three
// fields, otherwise the other way round, before the plane track update. At the start it flies the track at a fifth of
// the throttle.
#include "Libraries/Race/Source/RacingGame/BehaviourAIPlaneTrack.h"
#include "BehaviourAIPlaneTrackLowLod.h"
#include "BehaviourAIVersusPlane.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "VehicleAudioTweaks.h"

namespace
{
	const float kStartThrottle = 0.2f;
}

BehaviourAIVersusPlane::BehaviourAIVersusPlane()
{
	BehaviourBase::Reset();
}

void BehaviourAIVersusPlane::OnExit()
{
	BehaviourAIPlaneBase::OnExit();
}

void BehaviourAIVersusPlane::OnUpdate()
{
	if (RaceHandler::m_pGameType != 0 &&
			static_cast<Race_GameTypeVersus*>(RaceHandler::m_pGameType)->m_roundInterval != 0)
	{
		m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel4 | NavObjectCluster::kSearch_SkipLevel1;
		m_driftAllowed = 0;
		m_boostAllowed = 0;
		m_aimFlag = 0;
	}
	else
	{
		m_navCluster.m_searchMask &= ~(NavObjectCluster::kSearch_SkipLevel4 | NavObjectCluster::kSearch_SkipLevel1);
		m_driftAllowed = 1;
		m_boostAllowed = 1;
		m_aimFlag = 1;
	}
	BehaviourAIPlaneTrack::OnUpdate();
}

void BehaviourAIVersusPlane::UpdateControls()
{
	BehaviourAIPlaneTrack::UpdateControls();
}

BehaviourAIVersusPlaneStart::BehaviourAIVersusPlaneStart()
{
	BehaviourBase::Reset();
}

void BehaviourAIPlaneTrackLowLod::OnEnter()
{
	BehaviourAIPlaneTrack::OnEnter();
}

void BehaviourAIVersusPlaneStart::UpdateControls()
{
	BehaviourAIPlaneTrack::UpdateControls();
	m_throttle = kStartThrottle;
}

BehaviourAIVersusPlane::~BehaviourAIVersusPlane()
{
	BehaviourBase::Reset();
}

BehaviourAIVersusPlaneStart::~BehaviourAIVersusPlaneStart()
{
	BehaviourBase::Reset();
}

// 0x00830740 folded on PC with BehaviourAIVersusPlane::OnExit
void BehaviourAIVersusPlaneStart::OnExit()
{
	BehaviourAIPlaneBase::OnExit();
}

// 0x00830820 folded on PC with BehaviourAIPlaneTrackLowLod::OnEnter
void BehaviourAIVersusPlane::OnEnter()
{
	BehaviourAIPlaneTrack::OnEnter();
}

// 0x00830820 folded on PC with BehaviourAIPlaneTrackLowLod::OnEnter
void BehaviourAIVersusPlaneStart::OnEnter()
{
	BehaviourAIPlaneTrack::OnEnter();
}

// 0x008348B0 folded on PC with BehaviourAIPlaneTrackLowLod::OnUpdate
void BehaviourAIVersusPlaneStart::OnUpdate()
{
	BehaviourAIPlaneTrack::OnUpdate();
}
