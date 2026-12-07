#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Boat/SlBoatInAir.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Car/SlCarInAir.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionListener.h"
#include "RacerHandOfGod.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/HUDManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include <float.h>
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Track.h"

#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The "hand of god" service: notices a racer that is stuck, beached, flying off or going the
// wrong way and puts it back on the track.

namespace
{
	// the HUD's "wrong way" sign

	const float kWrongWayFlashPeriod = 1.5f;
	const float kMaxWorldDistance = 20000.0f;
	const float kOffLineMinSpeed = 5.0f;
	const float kMaxOffLineTime = 5.0f;
}

void RacerHandOfGod::Reset()
{
	m_groundedTime = 0.0f;
	m_invertedTime = 0.0f;
	m_wrongWayTime = 0.0f;
	m_wrongWayFlashTime = 0.0f;
	m_resetTrackDist = 0.0f;
	m_bestTrackDist = -FLT_MAX;
	if (m_pRacer != 0)
	{
		m_resetTrackDist = m_pRacer->m_lineTracker.GetTrackDist();
	}

	// take the "wrong way" sign off the racer's HUD
	const int view = static_cast<int>(m_pRacer->m_view);
	if (view >= 0)
	{
		RaceHandler::m_pWorld->m_pHUDManager
			->HandleMessage(HUD::HUD_MSG_WRONG_WAY_RESET, static_cast<unsigned int>(view), 0, 0);
	}
	m_wrongWaySignShown = 0;
	m_lastTrackDist = -1.0f;
	m_drivingWrongWay = 0;
	m_offLineTime = 0.0f;
}

void RacerHandOfGod::InitialiseService()
{
	if (m_pRacer != 0)
	{
		m_lastTrackDist = -1.0f;
		m_offLineTime = 0.0f;
	}
}
// The constructor clears the racer state and the timers and starts the best distance at -FLT_MAX.
RacerHandOfGod::RacerHandOfGod()
{
	m_bestTrackDist = -FLT_MAX;
	m_enabled = 0;
	m_wrongWaySignShown = 0;
	m_offLineTime = 0.0f;
	m_drivingWrongWay = 0;
}

// A car off its wheels and against another vehicle for too long is respotted.
void RacerHandOfGod::UpdateInvertedTime(float dt)
{
	const CarPhysics* const car = static_cast<const CarPhysics*>(m_pRacer->m_models[::eVehicleType_Car].m_pBody);
	if (car != 0 && !(car->m_pInAir->m_groundTimer > 0.0f) && car->m_pInAir->m_airTime > 0.0f)
	{
		const VehicleModel* const model = m_pRacer->GetVehicleModel(::eVehicleType_Car);
		if (model->m_pListener != 0 && model->m_pListener->m_vehicleHit != RacerCollisionListener::kHit_None)
		{
			dt += m_invertedTime;
			m_invertedTime = dt;
			if (!(dt > GameDatabase::m_pRacerParams->m_handOfGod.m_maxTimeInverted))
			{
				return;
			}
			m_pRacer->RequestRespot(RespotReason_Inverted, ::eDriveMode_Any, 0xFFFFFFFF);
		}
	}
	m_invertedTime = 0.0f;
}

// a boat that sits out of the water and moves slower than "maxSpeed"
int RacerHandOfGod::TestBoatGrounded(float maxSpeed)
{
	const BoatPhysics* const boat = static_cast<const BoatPhysics*>(m_pRacer->m_models[::eVehicleType_Boat].m_pBody);
	if (boat == 0 || boat->m_pManager == 0 || boat->m_pManager->m_running == 0 || !(boat->m_speed < maxSpeed) || boat->m_pInAir->m_state != BoatInAir::kState_Collision)
	{
		return 0;
	}
	return 1;
}

// a boat in the physics world that is airborne or out of the water with hardly any hull submerged
int RacerHandOfGod::TestBoatInAir(Racer& racer)
{
	const BoatPhysics* const boat = static_cast<const BoatPhysics*>(racer.m_models[::eVehicleType_Boat].m_pBody);
	if (boat != 0 && boat->m_pManager != 0)
	{
		const int waterState = boat->m_pInAir->m_state;
		if ((waterState == BoatInAir::kState_Airborne || waterState == BoatInAir::kState_Collision) && boat->m_pBuoyancy->m_submergedRatio < 0.05f)
		{
			return 1;
		}
	}
	return 0;
}

// TestDrivingWrongWay: in a race of type 1 or 3 (or with the hand of god forced on), a racer that
// is not teleporting is going the wrong way when its direction of travel (the normalised linear
// velocity) points more than slightly against the track direction (dot below -0.1) and either its
// vehicle faces against the track too (its forward axis, the shape transform's z row) or it is
// reversing. The answer is kept in m_drivingWrongWay and returned (0 while teleporting, the kept
// answer unchanged).
unsigned int RacerHandOfGod::TestDrivingWrongWay()
{
	using namespace SlSimdMath;
	unsigned int wrongWay = 0;
	if ((m_pRacer != 0 && (RaceHandler::m_eRaceType == ::eRaceType_Race || RaceHandler::m_eRaceType == ::eRaceType_Challenge)) || ms_bForceHandOfGodOn != 0)
	{
		if (m_pRacer->IsInTeleportState(0))
		{
			return 0;
		}
		SlVector4 track;
		m_pRacer->m_lineTracker.GetTrackDir(&track);
		const SlVec travel = Normalise3(SlVec(m_pRacer->GetPhysicsBody()->m_velocity.m_linear));
		const double kAgainst = -0.1f;
		const float against = Dot3(travel, SlVec(track)).X();
		if (against < kAgainst)
		{
			const float facing = Dot3(SlVec(m_pRacer->GetPhysicsBody()->m_shapeTransform.row[2]), SlVec(track)).X();
			if (facing < kAgainst || m_pRacer->GetIsReversing() != 0)
			{
				wrongWay = 1;
			}
		}
	}
	m_drivingWrongWay = wrongWay;
	return wrongWay;
}

// A boat grounded and nearly still for too long is respotted.
void RacerHandOfGod::UpdateGroundedTime(float dt)
{
	if (TestBoatGrounded(5.0f) != 0)
	{
		dt += m_groundedTime;
		m_groundedTime = dt;
		if (!(dt > GameDatabase::m_pRacerParams->m_handOfGod.m_maxTimeGrounded))
		{
			return;
		}
		m_pRacer->RequestRespot(RespotReason_Grounded, ::eDriveMode_Any, 0xFFFFFFFF);
	}
	m_groundedTime = 0.0f;
}

unsigned int RacerHandOfGod::TestSurfaceVehicleInAir(Racer& racer)
{
	if (racer.GetDriveMode(1) == ::eDriveMode_Boat)
	{
		return static_cast<unsigned int>(TestBoatInAir(racer));
	}
	if (racer.GetDriveMode(1) != ::eDriveMode_Car)
	{
		// a plane is always "in the air"
		return racer.GetDriveMode(1) == ::eDriveMode_Plane;
	}

	// a car: no wheel on the ground but some time in the air
	const CarPhysics* const car = static_cast<const CarPhysics*>(racer.m_models[::eVehicleType_Car].m_pBody);
	if (car != 0)
	{
		const CarInAir* const inAir = car->m_pInAir;
		if (!(inAir->m_groundTimer > 0.0f) && inAir->m_airTime > 0.0f)
		{
			return 1;
		}
	}
	return 0;
}

int RacerHandOfGod::ms_bForceHandOfGodOn;                                    // 0x00C4BDF8  "Force Hand Of God On"

// UpdateRespotChecks: the checks of an enabled service.
//  - Going the wrong way (outside a finished game): the wrong-way time grows (the sign's flash
//    timer wraps at 1.5 s); past the maximum the racer (unless eliminated) is respotted, the best
//    distance and the time start again and a shown sign goes; past the minimum the sign shows.
//    Otherwise, moving, the sign goes and the times clear.
//  - With navigation, outside a teleport, the racer is respotted when it is below or above the
//    navigation's limits (moved by the track's out-of-bounds offset), more than 20 km out in x or
//    z, its track distance jumped more than the track's limit since the last update, or it drives
//    faster than 5 m/s for over 5 s on a racing line not meant for its vehicle.
//  - Then the car's inverted or the boat's grounded time.
void RacerHandOfGod::UpdateRespotChecks(float dt)
{
	using namespace SlSimdMath;
	m_pRacer->GetVehicleModel(::eVehicleType_Car);
	if (TestDrivingWrongWay() != 0 && RaceHandler::m_eGameResult == 0)
	{
		const float wrongWayTime = m_wrongWayTime + dt;
		m_wrongWayTime = wrongWayTime;
		const float flashTime = m_wrongWayFlashTime + dt;
		m_wrongWayFlashTime = flashTime;
		if (flashTime > kWrongWayFlashPeriod)
		{
			m_wrongWayFlashTime = 0.0f;
		}
		if ((m_pRacer->m_statusController.m_activeStatusMask & (::status_Ghost | ::status_Eliminated)) == 0 &&
			wrongWayTime > GameDatabase::m_pRacerParams->m_handOfGod.m_maxTimeWrongWay)
		{
			m_pRacer->RequestRespot(RespotReason_WrongWay, ::eDriveMode_Any, 0xFFFFFFFF);
			m_bestTrackDist = -FLT_MAX;
			m_wrongWayTime = 0.0f;
			if (m_wrongWaySignShown != 0)
			{
				if (static_cast<int>(m_pRacer->m_view) >= 0)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_WRONG_WAY_HIDE, m_pRacer->m_view, 0, 0);
				}
			}
		}
		if (m_wrongWayTime > GameDatabase::m_pRacerParams->m_handOfGod.m_minTimeWrongWay)
		{
			if (m_wrongWaySignShown == 0)
			{
				if (static_cast<int>(m_pRacer->m_view) >= 0)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_WRONG_WAY_SHOW, m_pRacer->m_view, 0, 0);
				}
			}
			m_wrongWaySignShown = 1;
		}
	}
	else
	{
		const SlVec velocity = SlSimdMath::SlVec(m_pRacer->GetLinVelocity());
		const float speed = Sqrt(Dot3(velocity, velocity)).X();
		if (speed >= 0.0f)
		{
			if (m_wrongWaySignShown != 0)
			{
				if (static_cast<int>(m_pRacer->m_view) >= 0)
				{
					RaceHandler::m_pWorld->m_pHUDManager->HandleMessage(HUD::HUD_MSG_WRONG_WAY_HIDE, m_pRacer->m_view, 0, 0);
				}
			}
			m_wrongWayTime = 0.0f;
			m_wrongWaySignShown = 0;
			m_wrongWayFlashTime = 0.0f;
		}
	}

	int respot = 0;
	if (Siff::NavData::Navigation::s_pNavigation != 0 && !m_pRacer->IsInTeleportState(0))
	{
		if (m_pRacer->GetPhysPosition().Y() < Siff::NavData::Navigation::s_pNavigation->m_depthBelow - m_pRacer->m_pTrack->m_pInfo->m_outOfBoundsOffset)
		{
			respot = 1;
		}
		if (m_pRacer->GetPhysPosition().Y() > m_pRacer->m_pTrack->m_pInfo->m_outOfBoundsOffset + Siff::NavData::Navigation::s_pNavigation->m_heightAbove)
		{
			respot = 1;
		}
		const float distZ = fabsf(m_pRacer->GetPhysPosition().Z());
		if (distZ > kMaxWorldDistance)
		{
			respot = 1;
		}
		const float distX = fabsf(m_pRacer->GetPhysPosition().X());
		if (distX > kMaxWorldDistance)
		{
			respot = 1;
		}
		if (m_lastTrackDist != -1.0f && RaceHandler::m_pWorld != 0 && RaceHandler::m_pTrack != 0)
		{
			const float jumpLimit = RaceHandler::m_pTrack->m_pInfo->m_trackJumpTestLimit;
			if (jumpLimit > 0.0f)
			{
				const float jump = fabsf(Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(m_lastTrackDist, m_pRacer->m_lineTracker.GetTrackDist()));
				if (jump > jumpLimit)
				{
					respot = 1;
				}
			}
		}
		m_lastTrackDist = m_pRacer->m_lineTracker.GetTrackDist();
		if (m_pRacer->GetVehicleSpeedMps() > kOffLineMinSpeed)
		{
			int onLine = 1;
			switch (m_pRacer->GetDriveMode(1))
			{
			case ::eDriveMode_Car:
				if ((m_pRacer->m_lineTracker.GetCurrentWaypointLink()->m_pFrom->m_lineFlags & Siff::NavData::NavRacingLine::eLineFlag_Car) == 0)
				{
					onLine = 0;
					m_offLineTime += dt;
				}
				break;
			case ::eDriveMode_Plane:
				if ((m_pRacer->m_lineTracker.GetCurrentWaypointLink()->m_pFrom->m_lineFlags & Siff::NavData::NavRacingLine::eLineFlag_Plane) == 0)
				{
					onLine = 0;
					m_offLineTime += dt;
				}
				break;
			case ::eDriveMode_Boat:
				if ((m_pRacer->m_lineTracker.GetCurrentWaypointLink()->m_pFrom->m_lineFlags & Siff::NavData::NavRacingLine::eLineFlag_Boat) == 0)
				{
					onLine = 0;
					m_offLineTime += dt;
				}
				break;
			}
			if (m_offLineTime > kMaxOffLineTime)
			{
				respot = 1;
				m_offLineTime = 0.0f;
			}
			else if (onLine != 0)
			{
				m_offLineTime = 0.0f;
			}
		}
		if (respot != 0)
		{
			m_pRacer->RequestRespot(RespotReason_OutOfBounds, ::eDriveMode_Any, 0xFFFFFFFF);
		}
	}

	switch (m_pRacer->m_driveMode)
	{
	case ::eDriveMode_Car:
		UpdateInvertedTime(dt);
		break;
	case ::eDriveMode_Plane:
		return;
	case ::eDriveMode_Boat:
		UpdateGroundedTime(dt);
		break;
	}
}

// UpdateService: in an arena game (race type 4) a racer, outside a teleport, in the air for longer
// than the arena's limit is respotted; an enabled service runs its checks.
void RacerHandOfGod::UpdateService(float dt)
{
	if (m_pRacer != 0)
	{
		if (!m_pRacer->IsInTeleportState(0) && RaceHandler::m_eRaceType == ::eRaceType_Arena &&
			m_pRacer->GetTimeInAir() > GameDatabase::m_pRacerParams->m_handOfGod.m_fArenaMaxTimeInAir)
		{
			m_pRacer->RequestRespot(RespotReason_OutOfBounds, ::eDriveMode_Any, 0xFFFFFFFF);
		}
		if (m_enabled != 0)
		{
			UpdateRespotChecks(dt);
		}
	}
}

void RacerHandOfGod::Render()
{
}

// 0x00609E50 folded on PC with RacerAudio::SetServiceObject
void RacerHandOfGod::SetServiceObject(void* object)
{
	m_pRacer = static_cast<Racer*>(object);
}
