#include "SlPhysics/Common/Shared/CarArcadeDrift.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Car/SlCarInAir.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "Libraries/Race/Source/RacerCollisionResponseBase.h"
#include "RacerCollisionResponseCar.h"
#include "RacerCollisionResponseSlideWall.h"
#include "RacerCollisionResponseVehicleVehicle.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlBarrelRoll.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/Racer.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlBodyTimeStep;

// The parts are made in place: the slide-wall part (for cars: kind 1) and the vehicle-vehicle part; the destructor drops the
// slide wall's contacts (its own destructor; the vehicle-vehicle part's is empty). An update of a car in a world (flag 0x10)
// that is awake: the parts' updates, then the car's air timers from its air state (airborne while its first value is not
// above 0 and its second is): the time in the air and on the ground, a flag set for the frame the car lands; a pending reset
// clears the air time. The time since the last wall hit runs on until the car is in the air again (then "never", FLT_MAX / 10),
// and the next value always runs; then the water's effect.

namespace
{
	const float kNever = 3.4028235e+37f;
}

RacerCollisionResponseCar::RacerCollisionResponseCar(Racer* racer)
	: m_slideWall(1, racer),
	m_vehicleVehicle(1)
{
}

// The car's collision response: the base, the slide-wall part, the vehicle-vehicle part (its Reset is the shared empty
// body) and the car's own state: a word, the nearest distance (very large when none), and the words after it cleared.

void RacerCollisionResponseCar::Reset()
{
	RacerCollisionResponseBase::Reset();
	m_vehicleVehicle.Reset();
	m_slideWall.ResetAll();
	m_timeSinceWallHit = 3.4028235e+37f;
	m_justLanded = 0;
	m_runningTime = 0.0f;
	m_resetAirTime = 0;
	m_timeAirborne = 0.0f;
	m_timeGrounded = 0.0f;
	m_timeInWater = 0.0f;
}

RacerCollisionResponseCar::~RacerCollisionResponseCar()
{
}

void RacerCollisionResponseCar::OnPostSolve(SlCollisionResult*, SlBody* body, const SlBodyTimeStep& step)
{
	if ((body->m_userFlags & kBodyUser_Car) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	const CarGeneralSetup& setup = static_cast<CarPhysics*>(body)->m_pSetup->m_general;
	const float halfLength = (setup.m_mVCollisionMax.X() - setup.m_mVCollisionMin.X()) * 0.5f;
	const float halfWidth = (setup.m_mVCollisionMax.Z() - setup.m_mVCollisionMin.Z()) * 0.5f;
	const CarControls* const controls = static_cast<CarPhysics*>(body)->m_pControls;
	RacerCollisionResponseSlideWall::Input input;
	input.m_pBody = body;
	input.m_up = static_cast<CarPhysics*>(body)->m_trackUp;
	input.m_scrapeTime = m_threshold;
	input.m_clearance = halfWidth < halfLength ? halfWidth : halfLength;
	input.m_steerAngle = static_cast<CarPhysics*>(body)->m_pArcadeDrift->m_driftAngle;
	input.m_holdBack = controls->m_brakeAxis;
	input.m_stickSide = controls->m_steer;
	input.m_throttle = controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist;
	input.m_stickUp = 0.0f;
	RacerCollisionResponseSlideWall::Output velocities;
	CarPhysics* const car = static_cast<CarPhysics*>(body);
	velocities.m_velocity = car->m_velocityChange;
	velocities.m_angularVelocity = car->m_angularVelocityChange;
	m_slideWall.PostSolve(&input, &velocities, &GameDatabase::m_pRacerParams->m_collision.m_car, step);
	car->SetLinearVelocityChange(velocities.m_velocity);
	car->SetAngularVelocityChange(velocities.m_angularVelocity);
}

// The solver's pass over a car's contacts (a car in a world that is awake): the slide wall's
// iteration, then every contact still pushing: the car's rays drop their cached triangles and the
// vehicle-vehicle part may take the contact. Otherwise, during a barrel roll, the car's side of
// the contact stops pushing, the contact is dropped and a wall (material bit 1) ends the stunt.
// A wall contact facing up (its normal, from the car, above 0.1 along the car's up) is eased in:
// fully pushing only after a tenth of a second on the ground and a tenth since the last wall hit
// (from 5%); while easing, both points lose their part along the axis across the car's velocity
// and the contact's normal and take new local points. The contact then has no friction or
// bounce, is dropped at the next refresh and is drawn orange; a wall hit resets the car's ground timer.

void RacerCollisionResponseCar::Process(SlCollisionResult* result, SlBody* body, const SlBodyTimeStep& step)
{
	using namespace SlSimdMath;
	const double kTenth = 0.1f;
	const double kFivePercent = 0.05f;
	if ((body->m_userFlags & kBodyUser_Car) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	m_slideWall.SolverIterate(result, body);
	CarPhysics* const car = static_cast<CarPhysics*>(body);
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		SlCollisionPoint& point = result->m_points.m_pData[i];
		if (point.m_impulseScale[0] == 0.0f && point.m_impulseScale[1] == 0.0f && point.m_impulseScale[2] == 0.0f
			&& point.m_impulseScale[3] == 0.0f)
		{
			continue;
		}
		car->m_rayGroup.ClearCachedTris();
		car->m_ray.ClearCachedTris();
		if (m_vehicleVehicle.Process(&point, car->m_trackUp, body, step) != 0)
		{
			continue;
		}
		if (car->m_barrelRoll.m_performingStunt != 0)
		{
			if (point.m_pObjectA == body)
			{
				point.m_impulseScale[2] = 0.0f;
			}
			else
			{
				point.m_impulseScale[3] = 0.0f;
			}
			point.m_invalid = 1;
			if ((point.m_material[0] & 1) != 0)
			{
				Racer* const racer = RaceHandler::GetCarWithPhysicsBody(body);
				if (racer != 0)
				{
					racer->InvalidateCurrentStunt(0);
				}
				car->m_pInAir->m_groundTimer = 0.1f;
			}
			continue;
		}
		if ((point.m_material[0] & 1) == 0)
		{
			continue;
		}
		SlVec normal = SlVec(point.m_normal);
		if (point.m_pObjectB == body)
		{
			normal = normal * SlVec(g_SlVector4_NegativeOne);
		}
		if (!(kTenth < Dot3(SlVec(body->m_shapeTransform.row[1]), normal).X()))
		{
			car->m_pInAir->m_groundTimer = 0.1f;
			continue;
		}
		float blend = 0.0f;
		float scale = 1.0f;
		if (m_timeGrounded < kTenth || kTenth < m_timeAirborne || m_justLanded != 0)
		{
			blend = 1.0f;
			if (m_justLanded == 0)
			{
				scale = static_cast<float>(m_timeGrounded / kTenth);
			}
			else
			{
				scale = 0.0f;
			}
			m_resetAirTime = 1;
		}
		if (kTenth < m_timeSinceWallHit)
		{
			m_runningTime = 0.0f;
		}
		if (m_runningTime < kTenth)
		{
			float ratio = static_cast<float>(m_runningTime / kTenth);
			blend = 1.0f;
			ratio = static_cast<float>((1.0f - ratio) * kFivePercent + ratio);
			if (ratio < scale)
			{
				scale = ratio;
			}
		}
		if (blend > 0.0f)
		{
			SlCollisionObject* const objectA = point.m_pObjectA;
			SlVec mine = SlVec(body == objectA ? point.m_worldA : point.m_worldB);
			SlVec other = SlVec(body == objectA ? point.m_worldB : point.m_worldA);
			const SlVec axis = Cross3(SlVec(body->m_velocity.m_linear), SlVec(point.m_normal));
			const float lengthSq = Dot3(axis, axis).X();
			if (lengthSq > 0.001f)
			{
				const SlVec unit = Normalise3(axis);
				const SlVec shift = Dot3Splat(mine - SlVec(body->m_shapeTransform.row[3]), unit) * unit;
				mine = mine - SlVec::Splat(blend) * shift;
				other = other - SlVec::Splat(blend) * shift;
			}
			SlVector4 localMine;
			SlVector4 localOther;
			if (body == objectA)
			{
				InverseTransformPoint(mine, objectA->m_shapeTransform).Store(&localMine.X());
				InverseTransformPoint(other, point.m_pObjectB->m_shapeTransform).Store(&localOther.X());
				point.SetLocalPoints(localMine, localOther, 0);
			}
			else
			{
				InverseTransformPoint(mine, point.m_pObjectB->m_shapeTransform).Store(&localMine.X());
				InverseTransformPoint(other, objectA->m_shapeTransform).Store(&localOther.X());
				point.SetLocalPoints(localOther, localMine, 0);
			}
		}
		if (scale < 1.0f)
		{
			point.m_impulseScale[2] = scale;
			point.m_impulseScale[3] = scale;
		}
		if (point.m_userTag == 0)
		{
			point.m_debugColour = SlColourStatic<SlColourRGBA>::ORANGE.m_packed;
		}
		point.m_friction = 0.0f;
		point.m_invalid = 1;
		point.m_restitution = 0.0f;
		m_timeSinceWallHit = 0.0f;
		car->m_pInAir->m_groundTimer = 0.1f;
	}
}

// A car on the water, tested at the four lower corners of its collision box. Each corner in water lifts the car by a
// share of its weight (all of it from 0.3 deep) along the water's normal and damps its speed along the surface's: moving
// in at up to 15 counts in full; moving out is resisted up to four times as hard, the deeper the more. The fastest corner
// going in makes the splash, if the car had been in the air for over a second. Two seconds in water get it respotted.

void RacerCollisionResponseCar::UpdateInWater(CarPhysics* car, float dt)
{
	using namespace SlSimdMath;
	Racer* const racer = RaceHandler::GetCarWithPhysicsBody(car);
	if (racer == 0 || car->m_pShape->m_shapeType != SlCollShape::kShape_Group || car->m_driveState > 0)
	{
		return;
	}
	float fastestIn = 0.0f;
	const SlCollShapeGroup* const shape = static_cast<const SlCollShapeGroup*>(car->m_pShape);
	// the four corners of the shape's bounds (in its plane), then in the world
	const SlVec corner(shape->m_boundsMin);
	const SlVec flipped = -corner;
	SlVector4 samples[4];
	corner.Store(samples[0]);
	Shuffle<0x94>(corner, SlVec(_mm_unpackhi_ps(corner.m, flipped.m))).Store(samples[1]);   // ( x, y, -z,  w)
	Shuffle<0xEC>(SlVec(_mm_unpacklo_ps(flipped.m, corner.m)), flipped).Store(samples[2]);  // (-x, y, -z, -w)
	Shuffle<0xE9>(SlVec(_mm_unpacklo_ps(corner.m, flipped.m)), corner).Store(samples[3]);   // (-x, y,  z,  w)
	for (unsigned int i = 0; i < 4; ++i)
	{
		TransformPoint(SlVec(samples[i]), shape->m_worldTransform).Store(samples[i]);
	}

	static const __m128 s_radii[4] = { _mm_set_ss(0.0f), _mm_set_ss(0.0f), _mm_set_ss(0.0f), _mm_set_ss(0.0f) };
	WaterSurfaceProperties water0(1);
	WaterSurfaceProperties water1(1);
	WaterSurfaceProperties water2(1);
	WaterSurfaceProperties water3(1);
	WaterSurfaceProperties* results[4] = { &water0, &water1, &water2, &water3 };
	Racer::GetWaterProperties2(samples, reinterpret_cast<const SlSimdFloat*>(s_radii), results, 4);

	unsigned int wet = 0;
	SlVector4 splashAt;
	for (unsigned int i = 0; i < 4; ++i)
	{
		const WaterSurfaceProperties* const water = results[i];
		if (water->m_found == 0)
		{
			continue;
		}
		const SlVec offset = SlVec(samples[i]) - SlVec(car->m_shapeTransform.row[3]);
		const float ratio = SlUnitRatio(water->m_depth, 0.0f, 0.3f);
		SlVector4 force;
		(SlVec(water->m_normal) * -(ratio * car->m_mass * car->GetGravityForce())).Store(force);
		SlVector4 position;
		offset.Store(position);
		car->AddWorldForce(force, position);

		const SlVec velocity = SlVec(car->m_velocity.m_linear) + Cross3(SlVec(car->m_velocity.m_angular), offset);
		const SlVec surfaceNormal(water->m_surfaceNormal);
		const float closing = Dot3(velocity, surfaceNormal).X();
		float clamped = closing;
		if (clamped < -15.0f)
		{
			clamped = -15.0f;
		}
		else if (clamped > 3.4028235e+37f)
		{
			clamped = 3.4028235e+37f;
		}
		float depthFactor = water->m_depth;
		if (depthFactor < 0.3f)
		{
			depthFactor = 0.3f;
		}
		else if (depthFactor > 1.0f)
		{
			depthFactor = 1.0f;
		}
		const float scale = !(clamped < 0.0f) ? depthFactor * 4.0f : 1.0f;
		const float push = ratio * clamped * scale * car->m_mass;
		(SplatX(SlVec(_mm_set_ss(Xor(SlVec(_mm_set_ss(push)), SignMask()).X()))) * surfaceNormal).Store(force);
		car->AddWorldForce(force, position);

		racer->InvalidateCurrentStunt(0);
		car->m_pInAir->m_wheelContactTimer = 0.1f;
		if (closing < fastestIn)
		{
			fastestIn = closing;
			splashAt = position;
		}
		++wet;
	}

	if (fastestIn < 0.0f && m_timeAirborne > 1.0f)
	{
		racer->TriggerWaterSplashEffect(fabs(fastestIn) / 15.0f, splashAt);
	}
	m_timeInWater = wet != 0 ? m_timeInWater + dt : 0.0f;
	if (m_timeInWater > 2.0f)
	{
		racer->RequestRespot(RespotReason_Hazard, ::eDriveMode_Any, 0xFFFFFFFF);
	}
}

void RacerCollisionResponseCar::Update(float dt, SlBody* body)
{
	if ((body->m_userFlags & kBodyUser_Car) == 0 || (body->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	m_vehicleVehicle.Update(dt);
	m_slideWall.Update(dt);
	if (m_resetAirTime != 0)
	{
		m_timeAirborne = 0.0f;
		m_justLanded = 0;
		m_resetAirTime = 0;
	}
	const CarInAir* const airState = static_cast<CarPhysics*>(body)->m_pInAir;
	if (!(airState->m_groundTimer > 0.0f) && airState->m_airTime > 0.0f)
	{
		m_timeGrounded = 0.0f;
		m_timeAirborne += dt;
		m_justLanded = 0;
	}
	else if (m_timeAirborne > 0.0f)
	{
		m_timeGrounded = 0.0f;
		m_justLanded = 1;
		m_timeAirborne = 0.0f;
	}
	else
	{
		m_timeGrounded += dt;
		m_timeAirborne = 0.0f;
		m_justLanded = 0;
	}
	if (m_timeSinceWallHit != kNever)
	{
		m_timeSinceWallHit += dt;
	}
	if (!(airState->m_groundTimer > 0.0f) && airState->m_airTime > 0.0f)
	{
		m_timeSinceWallHit = kNever;
	}
	m_runningTime += dt;
	UpdateInWater(static_cast<CarPhysics*>(body), dt);
}
