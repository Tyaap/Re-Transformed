#include "RacerCollisionResponseBoat.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Boat/BoatSetup.h"

#include "Libraries/Race/Source/GameDatabase.h"
#include "RacerCollisionResponseVehicleVehicle.h"
#include "Libraries/Race/Source/RacerCollisionResponseBase.h"
#include "RacerCollisionResponseBoatAvoid.h"
#include "RacerCollisionResponseSlideWall.h"
#include "SeCore/Common/SeNodeBase.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The boat collision response is response type 2.

int RacerCollisionResponseBoat::GetType() const
{
	return 2;
}

// The boat's parts, made in place: the slide-wall part (kind 1), the vehicle-vehicle part and the
// avoidance.
RacerCollisionResponseBoat::RacerCollisionResponseBoat(Racer* racer)
	: m_slideWall(1, racer),
	m_vehicleVehicle(1)
{
}

// Resetting the boat's collision response: the base and each part.
void RacerCollisionResponseBoat::Reset()
{
	RacerCollisionResponseBase::Reset();
	m_vehicleVehicle.Reset();
	m_slideWall.ResetAll();
	m_avoid.Reset();
	m_jumpMaterial = 0;
}

RacerCollisionResponseBoat::~RacerCollisionResponseBoat()
{
}

void RacerCollisionResponseBoat::Update(float dt, SlBody* body)
{
	if ((body->m_userFlags & kBodyUser_Boat) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	m_vehicleVehicle.Update(dt);
	m_slideWall.Update(dt);
	m_avoid.Update(dt, static_cast<BoatPhysics*>(body));
}

// OnPostSolve (a boat body, collision class 0x20, enabled): the body slides along walls; its description has the reference
// point (when its flag is set, else the default), half the smaller of the extents of its bounds, and the handling values of
// its boat controls; the wall response parameters are the racer parameters' wall block.
void RacerCollisionResponseBoat::OnPostSolve(SlCollisionResult*, SlBody* body, const SlBodyTimeStep& step)
{
	if ((body->m_userFlags & kBodyUser_Boat) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	const BoatPhysics* const boat = static_cast<const BoatPhysics*>(body);
	const float* const point = boat->m_waterSurface.m_found != 0 ? &boat->m_waterSurface.m_normal.X() : &g_SlVector4_YAxis.X();
	const BoatGeneralSetup& general = boat->m_pSetup->m_general;
	RacerCollisionResponseSlideWall::Input info;
	info.m_pBody = body;
	for (int i = 0; i < 4; ++i)
	{
		info.m_up[i] = point[i];
	}
	const float halfX = (general.m_mVCollisionMax.X() - general.m_mVCollisionMin.X()) * 0.5f;
	const float halfZ = (general.m_mVCollisionMax.Z() - general.m_mVCollisionMin.Z()) * 0.5f;
	info.m_scrapeTime = m_threshold;
	info.m_clearance = halfZ < halfX ? halfZ : halfX;
	info.m_steerAngle = 0.0f;
	const BoatControls* const controls = boat->m_pControls;
	info.m_holdBack = controls->m_brakeAxis;
	info.m_stickSide = controls->m_steer;
	info.m_throttle = controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist;
	info.m_stickUp = controls->m_pitchAxis;
	RacerCollisionResponseSlideWall::Output velocities;
	velocities.m_velocity = body->m_velocity.m_linear;
	velocities.m_angularVelocity = body->m_velocity.m_angular;
	m_slideWall.PostSolve(&info, &velocities, &GameDatabase::m_pRacerParams->m_collision.m_boat, step);
	body->SetLinearVelocity(velocities.m_velocity);
	body->SetAngularVelocity(velocities.m_angularVelocity);
}

// A contact with the scenery (no user tag) may not kick the boat around too hard: what the contact's
// impulse would do to the angular velocity, in the body's frame, is held to a limit that falls from
// 1 at rest to m_boatJumpMaxAngImpulse at m_boatJumpMaxSpeedForMaxAngReactionMph. The point's last
// two impulse scales take the factor, it shows orange in debug and its material is remembered.

void RacerCollisionResponseBoat::LimitJumpReaction(SlCollisionPoint* point, SlBody* body, const SlBodyTimeStep& step)
{
	using namespace SlSimdMath;
	if (point->m_userTag != 0)
	{
		return;
	}
	const RacerParams* const params = GameDatabase::m_pRacerParams;
	SlPhysicsSolverContactConstraint contact;
	contact.Setup(point, step);
	float velocityA;
	float velocityB;
	contact.m_normal.GetBodyImpulseVelocitiesAlongConstraint(velocityA, velocityB);
	const float impulse = contact.m_normal.m_targetImpulse - contact.m_normal.m_invJacobian * velocityA - velocityB * contact.m_normal.m_invJacobian;
	SlVector4 angular;
	if (contact.m_normal.m_pBodyA == body)
	{
		(SlVec::Splat(contact.m_normal.m_angularFactorA * impulse) * SlVec(contact.m_normal.m_angularComponentA)).Store(angular);
	}
	else if (contact.m_normal.m_pBodyB == body)
	{
		(SlVec::Splat(contact.m_normal.m_angularFactorB * impulse) * SlVec(contact.m_normal.m_angularComponentB)).Store(angular);
	}
	SlVector4 local;
	InverseRotate(SlVec(angular), body->m_shapeTransform).Store(local);
	const float speed = _mm_cvtss_f32(Sqrt(LengthSq3(SlVec(body->m_velocity.m_linear))).m);
	const float ratio = SlUnitRatio(speed * 2.2367573f, 0.0f, params->m_collision.m_boatJumpMaxSpeedForMaxAngReactionMph);
	const float limit = (1.0f - ratio) + ratio * params->m_collision.m_boatJumpMaxAngImpulse;
	float scale = 1.0f;
	const float x = fabsf(local.X());
	if (limit < x)
	{
		scale = limit / x;
	}
	const float y = fabsf(local.Y());
	if (limit < y)
	{
		const float scaleY = limit / y;
		scale = scale < scaleY ? scale : scaleY;
	}
	const float z = fabsf(local.Z());
	if (limit < z)
	{
		const float scaleZ = limit / z;
		scale = scale < scaleZ ? scale : scaleZ;
	}
	point->m_impulseScale[2] = scale;
	point->m_impulseScale[3] = scale;
	point->m_debugColour = SlColourStatic<SlColourRGBA>::ORANGE.m_packed;
	m_jumpMaterial = point->m_material[1];
}

// The boat hears of each contact, the slide wall iterates, and each point with an impulse scale
// goes through the vehicle-vehicle part; left alone, the jump limit applies unless the point has
// the boat itself as its user tag, and a stunt ends at a point whose material says so.

void RacerCollisionResponseBoat::Process(SlCollisionResult* result, SlBody* body, const SlBodyTimeStep& step)
{
	if ((body->m_userFlags & kBodyUser_Boat) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	BoatPhysics* const boat = static_cast<BoatPhysics*>(body);
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		boat->OnContact(result->m_points.m_pData[i]);
	}
	const SlSimdMath::SlVector4& up = boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_normal : g_SlVector4_YAxis;
	m_slideWall.SolverIterate(result, body);
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		SlCollisionPoint* const point = &result->m_points.m_pData[i];
		if ((point->m_impulseScale[0] != 0.0f || point->m_impulseScale[1] != 0.0f || point->m_impulseScale[2] != 0.0f || point->m_impulseScale[3] != 0.0f)
			&& m_vehicleVehicle.Process(point, up, body, step) == 0)
		{
			if (point->m_userTag != body)
			{
				LimitJumpReaction(point, body, step);
			}
			if ((point->m_material[0] & 1) != 0 && boat->m_barrelRoll.m_performingStunt != 0)
			{
				Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
				if (racer != 0)
				{
					racer->InvalidateCurrentStunt(0);
				}
			}
		}
	}
}
