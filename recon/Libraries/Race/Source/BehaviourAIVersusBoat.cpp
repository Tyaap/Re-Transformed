// Identifiers that are not from the matched symbols
// (the k* constants, the helper functions, RaceHandler::m_pGameType's spelling, local names)
// are descriptive guesses. The meaning of the fields written here is not known; they are
// named after their offsets.
#include "Libraries/Race/Source/RacingGame/BehaviourAIBoatTrack.h"
#include "BehaviourAIVersusBoat.h"

#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

BehaviourAIVersusBoat::BehaviourAIVersusBoat()
{
	BehaviourBase::Reset();
}

void BehaviourAIVersusBoat::OnUpdate()
{
	if (RaceHandler::m_pGameType != 0 &&
			static_cast<Race_GameTypeVersus*>(RaceHandler::m_pGameType)->m_roundInterval != 0)
	{
		m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel4 | NavObjectCluster::kSearch_SkipLevel1;
		m_canDrift = 0;
		m_noOvertakeLatched = 0;
		m_fullThrottle = 0;
	}
	else
	{
		m_navCluster.m_searchMask &= ~(NavObjectCluster::kSearch_SkipLevel4 | NavObjectCluster::kSearch_SkipLevel1);
		m_canDrift = 1;
		m_noOvertakeLatched = 1;
		m_fullThrottle = 1;
	}
	BehaviourAIBoatTrack::OnUpdate();
}

void BehaviourAIVersusBoat::UpdateControls()
{
	BehaviourAIBoatTrack::UpdateControls();
	m_throttle = 0.7f;
	m_pRacer->HandleInputAccel(0.7f);
}

BehaviourAIVersusBoatStart::BehaviourAIVersusBoatStart()
{
	Reset();
}

// 0x00830AE0: forwards to BehaviourAIBoatTrack::OnEnter (0x008357E0)
void BehaviourAIVersusBoat::OnEnter()
{
	this->::BehaviourAIBoatTrack::OnEnter();
}

void BehaviourAIVersusBoatStart::OnUpdate()
{
	BehaviourAIBoatTrack::OnUpdate();
}

// 0x00830AE0 folded on PC with BehaviourAIVersusBoat::OnEnter
void BehaviourAIVersusBoatStart::OnEnter()
{
	this->::BehaviourAIBoatTrack::OnEnter();
}

void BehaviourAIVersusBoatStart::UpdateControls()
{
	BehaviourAIBoatTrack::UpdateControls();
	m_throttle = 0.2f;
}

BehaviourAIVersusBoat::~BehaviourAIVersusBoat()
{
	// Inside a destructor this binds statically; nothing between BehaviourBase and this class
	// overrides Reset, so the call goes directly to BehaviourBase::Reset.
	Reset();
}

BehaviourAIVersusBoatStart::~BehaviourAIVersusBoatStart()
{
	Reset();
}
