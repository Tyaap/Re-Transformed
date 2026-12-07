// Identifiers that are not from the matched symbols
// (the k* constants, the helper functions, RaceHandler::m_pGameType's spelling, local names)
// are descriptive guesses. The meaning of the fields written here is not known; they are
// named after their offsets.
#include "Libraries/Race/Source/RacingGame/BehaviourAICarTrack.h"
#include "BehaviourAIVersusCar.h"

#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

BehaviourAIVersusCar::BehaviourAIVersusCar()
{
	BehaviourBase::Reset();
}

// 0x00830CC0: forwards to BehaviourAICarTrack::OnEnter (0x00838F90)
void BehaviourAIVersusCar::OnEnter()
{
	this->::BehaviourAICarTrack::OnEnter();
}

void BehaviourAIVersusCar::OnUpdate()
{
	if (RaceHandler::m_pGameType != 0 &&
			static_cast<Race_GameTypeVersus*>(RaceHandler::m_pGameType)->m_roundInterval != 0)
	{
		m_navCluster.m_searchMask |= NavObjectCluster::kSearch_SkipLevel4 | NavObjectCluster::kSearch_SkipLevel1;
		m_driftAllowed = 0;
		m_stuntsB = 0;
		m_boost = 0;
	}
	else
	{
		m_navCluster.m_searchMask &= ~(NavObjectCluster::kSearch_SkipLevel4 | NavObjectCluster::kSearch_SkipLevel1);
		m_driftAllowed = 1;
		m_stuntsB = 1;
		m_boost = 1;
	}
	BehaviourAICarTrack::OnUpdate();
}

// 0x00830D30: forwards to BehaviourAICarTrack::UpdateControls (0x00839DC0)
void BehaviourAIVersusCar::UpdateControls()
{
	this->::BehaviourAICarTrack::UpdateControls();
}

BehaviourAIVersusCarStart::BehaviourAIVersusCarStart()
{
	Reset();
}

// 0x00830DA0: forwards to BehaviourAICarTrack::OnUpdate (0x00838580)
void BehaviourAIVersusCarStart::OnUpdate()
{
	this->::BehaviourAICarTrack::OnUpdate();
}

// 0x00830CC0 folded on PC with BehaviourAIVersusCar::OnEnter
void BehaviourAIVersusCarStart::OnEnter()
{
	this->::BehaviourAICarTrack::OnEnter();
}

void BehaviourAIVersusCarStart::UpdateControls()
{
	BehaviourAICarTrack::UpdateControls();
	m_throttle = 0.2f;
}

BehaviourAIVersusCar::~BehaviourAIVersusCar()
{
	// Inside a destructor this binds statically; nothing between BehaviourBase and this class
	// overrides Reset, so the call goes directly to BehaviourBase::Reset.
	Reset();
}

// BehaviourAICarTrack has no OnExit of its own - the call resolves to BehaviourAICarBase.
void BehaviourAIVersusCar::OnExit()
{
	BehaviourAICarTrack::OnExit();

	SlBody* const plane = m_pRacer->m_models[::eVehicleType_Plane].m_pBody;
	if (plane != 0)
	{
		plane->m_stateFlags &= ~SlBody::kState_Static;
	}
}

BehaviourAIVersusCarStart::~BehaviourAIVersusCarStart()
{
	Reset();
}

// Unlike BehaviourAIVersusCar::OnExit this one does not test the pointer.
void BehaviourAIVersusCarStart::OnExit()
{
	BehaviourAICarTrack::OnExit();

	m_pRacer->m_models[::eVehicleType_Plane].m_pBody->m_stateFlags &= ~SlBody::kState_Static;
}
