#include "BehaviourRollingStartBoat.h"
#include "BoostStart.h"
#include "MessageManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Racer.h"
#include "CarRaceStats.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "VehicleAudioTweaks.h"
#include <new>

using SlSimdMath::SlVector4;

namespace
{
	const float kLookAheadDistance = 30.0f;
}

BehaviourRollingStartBoat::BehaviourRollingStartBoat()
{
	m_pBoostStart = 0;
	Reset();
}

BehaviourRollingStartBoat::~BehaviourRollingStartBoat()
{
	delete m_pBoostStart;

	Reset();
}

void BehaviourRollingStartBoat::OnUpdate()
{
	// skips BehaviourAIBoatTrack::OnUpdate
	BehaviourAIBoatBase::OnUpdate();
	m_pRacer->m_pRacerStats->Update();
	if (m_pBoostStart != 0)  // not in the original: the test
	{
		m_pBoostStart->Update();
	}
}

void BehaviourRollingStartBoat::UpdateControls()
{
	if (m_pRacer == 0)
	{
		return;
	}

	if (RaceHandler::m_eRaceSituation == eRaceSituation_Countdown)
	{
		// skips BehaviourAIBoatTrack::UpdateControls
		BehaviourAIBoatBase::UpdateControls();
	}
	else
	{
		ZeroControls();
	}

	BoostStart* const boostStart = m_pBoostStart;
	if (boostStart != 0)
	{
		boostStart->Update();
	}
}

void BehaviourRollingStartBoat::UpdateSpeed()
{
	if (RaceHandler::m_eRaceSituation == eRaceSituation_Countdown)
	{
		FixMaxSpeedMps(m_rollSpeed, m_firstSpeedFix);
		m_firstSpeedFix = 0;
		m_throttle = 1.0f;
	}
	else
	{
		m_throttle = 0.0f;
		m_pRacer->m_gameTypeSpeedMul = 1.0f;
	}
}

// Called by the base classes to refresh the point the boat steers at: the point 30 m
// down the racing line, moved sideways to the offset the boat had when the state was entered.
void BehaviourRollingStartBoat::UpdateSteeringTarget()
{
	NavRacingLineLocation location;
	float adjust = 0.0f;

	// the returned point is not used; only the moved location is
	m_pTracker
		->GetPointDownRacingLine(kLookAheadDistance, &location, &adjust, 0, 0);

	location.m_across = m_lineOffset;
	location.LocalToWorld();

	m_targetPoint = location.m_position;
}

void BehaviourRollingStartBoat::OnEnter()
{
	BehaviourAIBoatBase::OnEnter();

	m_pBoostStart = new BoostStart(m_pRacer);

	// the offset across the racing line the boat keeps while it rolls to the start
	m_lineOffset = m_pTracker->m_location.m_across;
	m_startTimer = 0.0f;

	// the boat body's transform
	const SlBody* const boat = m_pRacer->m_models[eVehicleType_Boat].m_pBody;
	SlSimdMath::CopyMatrix(m_startMatrix, boat->m_worldTransform);

	m_firstSpeedFix = 1;
}

void BehaviourRollingStartBoat::OnExit()
{
	MessageManager::Send(MSG_EXIT_GRID_BEHAVIOUR, this, m_pRacer, 4, 1);

	BehaviourAIBoatTrack::OnExit();

	const int control = m_pRacer->m_control;
	if (control != EControlType_AI && control != EControlType_RemoteAI && control != EControlType_Remote)
	{
		ProcessFruitMachine();
	}

	BoostStart* const boostStart = m_pBoostStart;
	if (boostStart != 0)
	{
		boostStart->OnExit();
	}

	m_pRacer->m_gameTypeSpeedMul = 1.0f;
}
