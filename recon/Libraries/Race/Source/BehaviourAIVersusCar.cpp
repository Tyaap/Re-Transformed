#include "Libraries/Race/Source/RacingGame/BehaviourAICarTrack.h"
#include "BehaviourAIVersusCar.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/Race_GameType_Versus.h"
#include "Racer.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "VehicleAudioTweaks.h"

BehaviourAIVersusCar::BehaviourAIVersusCar()
{
	BehaviourBase::Reset();
}

void BehaviourAIVersusCar::OnEnter()
{
	BehaviourAICarTrack::OnEnter();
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

void BehaviourAIVersusCar::UpdateControls()
{
	BehaviourAICarTrack::UpdateControls();
}

BehaviourAIVersusCarStart::BehaviourAIVersusCarStart()
{
	Reset();
}

void BehaviourAIVersusCarStart::OnUpdate()
{
	BehaviourAICarTrack::OnUpdate();
}

// 0x00830CC0 folded on PC with BehaviourAIVersusCar::OnEnter
void BehaviourAIVersusCarStart::OnEnter()
{
	BehaviourAICarTrack::OnEnter();
}

void BehaviourAIVersusCarStart::UpdateControls()
{
	BehaviourAICarTrack::UpdateControls();
	m_throttle = 0.2f;
}

BehaviourAIVersusCar::~BehaviourAIVersusCar()
{
	Reset();
}

// BehaviourAICarTrack has no OnExit of its own - the call resolves to BehaviourAICarBase.
void BehaviourAIVersusCar::OnExit()
{
	BehaviourAICarTrack::OnExit();

	SlBody* const plane = m_pRacer->m_models[eVehicleType_Plane].m_pBody;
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

	m_pRacer->m_models[eVehicleType_Plane].m_pBody->m_stateFlags &= ~SlBody::kState_Static;
}
