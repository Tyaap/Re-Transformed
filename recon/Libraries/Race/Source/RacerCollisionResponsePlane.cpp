#include "Libraries/Race/Source/RacingGame/RacerCollisionResponseVehicleVehicle.h"
#include "RacerCollisionResponseBase.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponsePlaneAvoid.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponsePlaneHover.h"
#include "Libraries/Race/Source/RacingGame/RacerCollisionResponseSlideWall.h"
#include "SeCore/Common/SeNodeBase.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "Libraries/Race/Source/RacingGame/RacerParamsClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "GameDatabase.h"

#include "Libraries/Race/Source/RacingGame/RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerCollisionResponsePlane.h"
#include "RacerParams.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlPhysics/Common/Aeroplane/SlAeroplaneSetup.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

RacerCollisionResponsePlane::RacerCollisionResponsePlane(Racer* racer)
	: m_slideWall(0, racer), m_vehicleVehicle(0)
{
}

RacerCollisionResponsePlane::~RacerCollisionResponsePlane()
{
}

void RacerCollisionResponsePlane::Reset()
{
	RacerCollisionResponseBase::Reset();
	m_vehicleVehicle.Reset();
	m_slideWall.ResetAll();
	m_avoid.Reset();
	m_hover.Reset();
}

void RacerCollisionResponsePlane::Update(float dt, SlBody* body)
{
	if ((body->m_userFlags & kBodyUser_Plane) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	m_vehicleVehicle.Update(dt);
	m_slideWall.Update(dt);
	m_avoid.Update(dt, body);
	const float boost = m_avoid.m_avoiding != 0 ? m_avoid.m_pitchInput : 0.0f;
	m_hover.Update(dt, static_cast<SlAeroplane*>(body), boost);
}

void RacerCollisionResponsePlane::OnPostSolve(SlCollisionResult*, SlBody* body, const SlBodyTimeStep& step)
{
	if ((body->m_userFlags & kBodyUser_Plane) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	RacerCollisionResponseSlideWall::Input info;
	info.m_pBody = body;
	const SlAeroplane* const plane = static_cast<const SlAeroplane*>(body);
	info.m_up = plane->m_trackFrame.row[1];
	const SlAeroplaneGeneralSetup& general = plane->m_setup.m_general;
	const float halfX = (general.m_collisionBodyMax.X() - general.m_collisionBodyMin.X()) * 0.5f;
	const float halfZ = (general.m_collisionBodyMax.Z() - general.m_collisionBodyMin.Z()) * 0.5f;
	info.m_scrapeTime = m_threshold;
	info.m_clearance = halfZ < halfX ? halfZ : halfX;
	info.m_steerAngle = 0.0f;
	const PlaneControls& controls = plane->m_controls;
	info.m_holdBack = controls.m_brakeAxis;
	info.m_stickSide = controls.m_rudderAxis;
	info.m_throttle = controls.m_throttleAxis > controls.m_throttleAssist ? controls.m_throttleAxis : controls.m_throttleAssist;
	info.m_stickUp = controls.m_elevatorAxis;
	RacerCollisionResponseSlideWall::Output velocities;
	velocities.m_velocity = body->m_velocity.m_linear;
	const RacerParamsCollision& collision = GameDatabase::m_pRacerParams->m_collision;
	velocities.m_angularVelocity = body->m_velocity.m_angular;
	const Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
	const RacerParamsCollision::WallParams* const params =
		(racer != 0 && (static_cast<unsigned char>(racer->m_statusController.m_activeStatusMask) & 0x40) != 0) ? &collision.m_hoverPlane : &collision.m_plane;
	m_slideWall.PostSolve(&info, &velocities, params, step);
	body->SetLinearVelocity(velocities.m_velocity);
	body->SetAngularVelocity(velocities.m_angularVelocity);
}

// A plane body (collision class 0x40, enabled): the slide-wall part first, then the vehicle part
// for every point the solver pushed on.
void RacerCollisionResponsePlane::Process(SlCollisionResult* result, SlBody* body, const SlBodyTimeStep& step)
{
	if ((body->m_userFlags & kBodyUser_Plane) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	m_slideWall.SolverIterate(result, body);
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		SlCollisionPoint& point = result->m_points.m_pData[i];
		if (point.m_impulseScale[0] != 0.0f || point.m_impulseScale[1] != 0.0f || point.m_impulseScale[2] != 0.0f || point.m_impulseScale[3] != 0.0f)
		{
			m_vehicleVehicle.Process(&point, static_cast<const SlAeroplane*>(body)->m_trackFrame.row[1], body, step);
		}
	}
}
