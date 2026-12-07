#include "BehaviourRollingStart.h"
#include "BoostStart.h"
#include "MessageManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

namespace
{
	const float kLookAheadDistance = 10.0f;
}

BehaviourRollingStart::BehaviourRollingStart()
{
	BehaviourBase::Reset();
	m_pBoostStart = 0;
}

BehaviourRollingStart::~BehaviourRollingStart()
{
	delete m_pBoostStart;

	// Inside a destructor this binds statically; nothing between BehaviourBase and this class
	// overrides Reset, so the call goes directly to BehaviourBase::Reset.
	Reset();
}

void BehaviourRollingStart::OnEnter()
{
	BehaviourAICarBase::OnEnter();

	// overwritten below.
	const float currentOffset = m_pTracker->m_location.m_across;
	m_lineOffset = currentOffset;

	// where this racer stands on the grid
	SlSimdMath::SlMatrix4 gridMatrix;  // the last row is the position
	Racer* const racer = m_pRacer;
	RaceHandler::m_pTrack
		->GenerateGridPosition(racer->m_gridSlot,
			gridMatrix,
			static_cast<unsigned int>(racer->m_driveMode), 0, 0, 0);

	// a temporary tracker on the same racing line, placed on the grid position, gives the
	// sideways offset the car keeps during the rolling start
	NavRacingLineTracker gridTracker;
	NavRacingLineTracker* const tracker = m_pTracker;
	gridTracker.SetFixedRacingLine(tracker->m_location.m_pLine,
		static_cast<unsigned int>(tracker->m_location.m_segment), 0);
	gridTracker.UpdatePosition(gridMatrix.row[3], 0);

	m_lineOffset = gridTracker.m_location.m_across;
	m_firstSpeedFix = 1;
	m_unknown3EC = 0.0f;
}

void BehaviourRollingStart::OnUpdate()
{
	// skips BehaviourAICarTrack::OnUpdate
	BehaviourAICarBase::OnUpdate();
	m_pRacer->m_pRacerStats->Update();

	BoostStart* const boostStart = m_pBoostStart;
	if (boostStart != 0)
	{
		boostStart->Update();
	}
}

void BehaviourRollingStart::UpdateControls()
{
	if (m_pRacer == 0)
	{
		return;
	}

	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Countdown)
	{
		// skips BehaviourAICarTrack::UpdateControls
		BehaviourAICarBase::UpdateControls();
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

void BehaviourRollingStart::UpdateSpeed()
{
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Countdown)
	{
		FixMaxSpeedMps(m_rollSpeed, m_firstSpeedFix);
		m_throttle = 0.0f;
		m_firstSpeedFix = 0;

		if (m_pRacer->GetVehicleSpeedMps() < m_rollSpeed)
		{
			m_throttle = 1.0f;
		}
	}
	else
	{
		m_throttle = 0.0f;
		m_pRacer->m_gameTypeSpeedMul = 1.0f;
	}
}

// Slot 19, called by the base classes to refresh the point the car steers at: the point 10 m
// down the racing line, moved sideways to the offset of the car's grid position.
void BehaviourRollingStart::UpdateSteeringTarget()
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

void BehaviourRollingStart::OnExit()
{
	MessageManager::Send(MSG_EXIT_GRID_BEHAVIOUR, this, m_pRacer, 4, 1);

	BehaviourAICarBase::OnExit();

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
