// Identifiers that are not from the matched symbols (the k*
// constants, the helper functions, the g_RaceHandler_* spellings, local names) are descriptive
// guesses. The fields are named after what this file does with them; anything called "Unknown"
// is not understood.
#include "BehaviourRollingStartPlane.h"
#include "BoostStart.h"
#include "MessageManager.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/CarRaceStats.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/RacingGame/Track.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <new>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace Siff { namespace NavData { class NavRacingLine; }}

using SlSimdMath::SlVector4;

namespace
{
	const float kLookAheadDistance = 30.0f;
}

BehaviourRollingStartPlane::BehaviourRollingStartPlane()
{
	m_pBoostStart = 0;
	Reset();
}

BehaviourRollingStartPlane::~BehaviourRollingStartPlane()
{
	delete m_pBoostStart;

	// Inside a destructor this binds statically; nothing between BehaviourBase and this class
	// overrides Reset, so the call goes directly to BehaviourBase::Reset.
	Reset();
}

void BehaviourRollingStartPlane::OnEnter()
{
	BehaviourAIPlaneBase::OnEnter();

	m_pBoostStart = new BoostStart(m_pRacer);

	m_lineOffset = m_pTracker->m_location.m_across;
	m_firstSpeedFix = 1;
	m_unknown3EC = 0.0f;

	m_pRacer->m_pRacerStats->Update();

	// the start's racing line: the tracker is put on it for one position update
	VehicleStartInfo* const startInfo = m_pRacer->m_pRacerStats->m_pStartInfo;
	if (startInfo != 0)
	{
		Siff::NavData::NavRacingLine* const racingLine = startInfo->m_tracker.m_location.m_pLine;
		if (racingLine != 0)
		{
			// put the tracker on that line for one position update, then release it again
			m_pTracker->SetFixedRacingLine(racingLine, 0xFFFFFFFF, 0);
			m_pTracker
				->UpdatePosition(m_pRacer->GetPhysPosition(), 0);
			m_pTracker->SetFixedRacingLine(0, 0xFFFFFFFF, 0);
		}
	}
}

void BehaviourRollingStartPlane::OnUpdate()
{
	// skips BehaviourAIPlaneTrack::OnUpdate
	BehaviourAIPlaneBase::OnUpdate();
	m_pRacer->m_pRacerStats->Update();
	m_pBoostStart->Update();
}

void BehaviourRollingStartPlane::UpdateSpeed()
{
	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Countdown)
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

// Slot 19, called by the base classes to refresh the point the plane steers at: the point 30 m
// down the racing line, moved sideways to the offset the plane had when the state was entered.
void BehaviourRollingStartPlane::UpdateSteeringTarget()
{
	NavRacingLineLocation location;
	float adjust = 0.0f;

	// the returned point is not used; only the moved location is
	m_pTracker
		->GetPointDownRacingLine(kLookAheadDistance, &location, &adjust, 0, 0);

	location.m_across = m_lineOffset;
	location.LocalToWorld();

	m_steeringTarget = location.m_position;
}

void BehaviourRollingStartPlane::OnExit()
{
	MessageManager::Send(MSG_EXIT_GRID_BEHAVIOUR, this, m_pRacer, 4, 1);

	BehaviourAIPlaneBase::OnExit();

	SlBody* const body = m_pRacer->m_models[::eVehicleType_Plane].m_pBody;
	if (!body->IsDynamic())
	{
		body->m_stateFlags &= ~SlBody::kState_Static;
	}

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

void BehaviourRollingStartPlane::UpdateControls()
{
	if (m_pRacer == 0)
	{
		return;
	}

	if (RaceHandler::m_eRaceSituation == ::eRaceSituation_Countdown)
	{
		if (RaceHandler::m_eRaceType == ::eRaceType_Arena)
		{
			// no steering in this race type: only the throttle is driven
			UpdateSpeed();
			m_pRacer->HandleInputAccel(m_throttle);
		}
		else
		{
			// skips BehaviourAIPlaneTrack::UpdateControls
			BehaviourAIPlaneBase::UpdateControls();
		}
		m_pRacer->m_models[::eVehicleType_Plane].m_pBody->m_stateFlags &= ~SlBody::kState_Static;
	}
	else
	{
		// hold the plane still until the race starts
		ZeroControls();
		m_pRacer->m_models[::eVehicleType_Plane].m_pBody->ClearForces();
		const SlSimdMath::SlVector4 zero = SlSimdMath::SlVec::Splat(0.0f);
		m_pRacer->SetLinVelocity(zero);
		m_pRacer->m_models[::eVehicleType_Plane].m_pBody->m_stateFlags |= SlBody::kState_Static;
	}

	BoostStart* const boostStart = m_pBoostStart;
	if (boostStart != 0)
	{
		boostStart->Update();
	}
}
