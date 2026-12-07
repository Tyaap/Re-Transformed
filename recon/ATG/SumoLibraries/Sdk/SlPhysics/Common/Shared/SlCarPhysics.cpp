// The car's physics body (an SlBody): its setup, its controls, the drive state, the barrel roll (its spin
// velocity is added to a body field), three collision objects (the ray and the ray group in the body's world, and
// one in the world of the object it is kept with, kept again).
// Members are read raw.
#include "SlPhysics/Common/Car/CarAerodynamics.h"
#include "CarArcadeDrift.h"
#include "SlPhysics/Common/Car/SlCarControls.h"
#include "SlPhysics/Common/Car/CarControlsUpdateParams.h"
#include "SlPhysics/Common/Shared/SlCarDamage.h"
#include "SlPhysics/Common/Car/CarDriveDifferential.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/CarGearbox.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Car/SlCarInAir.h"
#include "SlPhysics/Common/Car/SlCarNitro.h"
#include "CarPhysics.h"
#include "CarPowerslide.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/SlCarSuspension.h"
#include "CarWeightTransfer.h"

#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"
#include "SlBarrelRoll.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlCollisionWorldClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlSlowDown.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlColour.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include <string.h>
#include <new>
#include "SlPhysics/Common/Shared/SlCarPhysics.h"
#include "SlBulletCollision.h"
#include "SlPhysics/Common/Car/CarDifferential.h"
#include "SlPhysics/Common/Car/CarTyreModel.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysicsArray.h"
#include "SlPhysics/Common/Car/CarEngine.h"
#include "SlPhysics/Common/Shared/SlCarRollingRoad.h"
#include "SlPhysics/Common/Car/CarTyreFriction.h"
#include "SlPhysics/Common/Boat/SlBoatBuoyancy.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"

#include "SlBodyTimeStepClass.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

void CarControls::SetHandbrake(float value)
{
	m_handbrake = value;
	float clamped;
	if (value < 0.0f)
	{
		clamped = 0.0f;
	}
	else if (value > 1.0f)
	{
		clamped = 1.0f;
	}
	else
	{
		clamped = value;
	}
	m_handbrake = clamped;
}

void CarControls::ClampBrake()
{
	m_handbrakeAxis = m_handbrakeAxis > 1.0f ? 1.0f : m_handbrakeAxis;
}

// the barrel roll's spin joins the integration offset before the body moves
void CarPhysics::UpdatePosition(float dt)
{
	SlSimdMath::SlVector4& integrate = m_correction.m_linear;
	const SlSimdMath::SlVector4& roll = m_barrelRoll.m_positionOffset;
	(SlSimdMath::SlVec(roll) + SlSimdMath::SlVec(integrate)).Store(integrate);
	SlBody::UpdatePosition(dt);
}

void CarPhysics::UpdateSAPVisibility(unsigned int visible)
{
	CarPhysics* const car = this;
	car->::SlCollisionObject::UpdateSAPVisibility(visible);
	car->m_rayGroup.UpdateSAPVisibility(visible);
	car->m_ray.UpdateSAPVisibility(visible);
	car->m_bulletCollision.UpdateSAPVisibility(visible);
	car->m_pDamage->UpdateSAPVisibility(visible);
}

void CarPhysics::UserCollisionDetect()
{
	if (m_pWorld == 0 || m_uniqueID == SlCollisionObjectBase::kNoUniqueID)
	{
		return;
	}
	const unsigned int filter = m_pSetup->m_general.m_mBAllowSuspensionHardCollision;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pSuspensions[i]->UserCollisionDetectFullCompression(m_mode, *m_pWorld, filter);
	}
	m_bulletCollision.UserCollisionDetect(m_pSetup->m_general.m_bulletCollisionMask);
}

void CarPhysics::OnAddToWorld()
{
	m_pWorld->Add(&m_rayGroup);
	m_pWorld->Add(&m_ray);
	m_bulletCollision.m_pBody->m_pWorld->Add(&m_bulletCollision.m_ray);
}

void CarPhysics::OnRemoveFromWorld()
{
	m_pWorld->Remove(&m_rayGroup);
	m_pWorld->Remove(&m_ray);
	m_bulletCollision.m_ray.m_pWorld->Remove(&m_bulletCollision.m_ray);
}

// straight ahead at the speed given (mph), the drive line matched and the controls cleared
void CarPhysics::SetSpeedMph(float mph)
{
	using namespace SlSimdMath;
	const float mps = mph / kMetresPerSecondToMph;
	const SlVector4 velocity = SlVec::Splat(mps) * SlVec(m_shapeTransform.row[2]);
	SetLinearVelocityChange(velocity);
	(SlVec(m_velocity.m_linear) - SlVec(m_groundVelocity)).Store(m_velocityChange);
	(SlVec(m_velocity.m_angular) - SlVec(m_groundAngularVelocity)).Store(m_angularVelocityChange);
	SetDriveLineToMatchSpeed();
	m_pControls->m_handbrake = 0.0f;
	m_pControls->m_handbrakeAxis = 0.0f;
	m_pControls->m_clutch = 0.0f;
	m_pControls->m_clutchAxis = 0.0f;
}

void CarPhysics::SetTopSpeedMul(float mul)
{
	m_pAerodynamics->m_topSpeedMul = mul;
}

// a car (with the auto handbrake in its setup) that is practically still in drive state 4, with
// neither throttle nor brake above 0.01, gets the handbrake and the brake
void CarPhysics::UpdateAutoHandbrake()
{
	if (m_pSetup->m_general.m_mBAutoHandbrake == 0 || GetCarPracticallyStill(0) == 0 ||
		m_driveState != 4)
	{
		return;
	}
	CarControls* const controls = m_pControls;
	const float throttle = controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist;
	if (throttle <= 0.01f && controls->m_brakeAxis <= 0.01f)
	{
		controls->SetHandbrake(1.0f);
		m_pControls->m_handbrakeAxis = 1.0f;
		m_pControls->ClampBrake();
	}
}

// below both squared speed thresholds (the body's linear and angular deltas), and either asked
// to ignore the car's own velocity or moving slower than 1
int CarPhysics::GetCarPracticallyStill(unsigned int ignoreVelocity) const
{
	using namespace SlSimdMath;
	const float linearSq = LengthSq3(SlVec(m_velocityChange)).X();
	const float angularSq = LengthSq3(SlVec(m_angularVelocityChange)).X();
	if (linearSq < m_sleepLinearSq && angularSq < m_sleepAngularSq)
	{
		if (ignoreVelocity != 0)
		{
			return 1;
		}
		const float speed = Sqrt(LengthSq3(SlVec(m_force))).X();
		return speed < 1.0f;
	}
	return 0;
}

// a zero duration takes the setup's
void CarPhysics::TriggerBarrelRoll(int type, float duration, float amount)
{
	if (duration == 0.0f)
	{
		duration = m_pSetup->m_inAir.m_barrelRollTime;
	}
	m_barrelRoll.StartStunt(type, duration, amount, &m_trackUp, 0.0f);
}

// the top speed: the gearbox's (its top gear's top rotations over its final ratio, effectively
// unlimited without gears; CarGearbox::GetMaxSpeed inline) times the wheel radius, divided by the
// centre differential's ratio when not zero
float CarPhysics::GetSpeedMaxMps() const
{
	CarDriveLine* const drive = m_pDriveLine;
	const CarGearbox* const gearbox = drive->m_pGearbox;
	const int top = static_cast<int>(gearbox->m_pSetup->m_mUNumGears);
	float speed = top == -1 ? 3.4028235e+37f : gearbox->m_topRotations[top] / gearbox->m_finalRatios[top];
	speed = m_averageWheelRadius * speed;
	const float factor = drive->m_pDifferential->m_ratio;
	if (factor != 0.0f)
	{
		speed = speed / factor;
	}
	return speed;
}

// SetSurfaceFunctions (the callback takes a WheelSurfaceInput and a WheelSurfaceResult):
// every wheel takes the surface callback.
void CarPhysics::SetSurfaceFunctions(WheelSurfaceFunction surface)
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pWheels[i]->m_pSurfaceFunction = surface;
	}
}

void CarPhysics::UpdateWheelVelocityWithDrag(float dt)
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		CarWheel* const wheel = m_pWheels[i];
		using namespace SlSimdMath;
		// the drag with its part along the wheel's up removed, then taken along the roll axis
		const SlVec drag(m_pAerodynamics->m_dragForce);
		const SlVec up(wheel->m_up);
		const SlVec flat = drag - Dot3Splat(up, drag) * up;
		const SlVec roll(wheel->m_rollAxis);
		const float along = Sqrt(LengthSq3(Dot3Splat(flat, roll) * roll)).X();
		float spin = wheel->m_velocity - m_inverseMass * along * dt * wheel->m_inverseRadius;
		if (0.0f < spin * wheel->m_velocity)
		{
			wheel->m_velocity = spin;
			wheel->m_velocity = wheel->ClampRotations(wheel->m_velocity);
		}
	}
}

int CarPhysics::UpdateAutoVelocityHold()
{
	if (m_performingStunt != 0 || static_cast<int>(m_mode) != 0 || GetCarPracticallyStill(1) == 0 ||
		m_driveState != 4 || m_barrelRoll.m_performingStunt != 0)
	{
		return 0;
	}
	const CarControls* const controls = m_pControls;
	const float throttle = controls->m_throttleAxis < controls->m_throttleAssist ? controls->m_throttleAssist : controls->m_throttleAxis;
	if (!(throttle <= 0.01f) || !(controls->m_brakeAxis <= 0.01f) || !(controls->m_handbrakeAxis > 0.5f))
	{
		return 0;
	}
	SetLinearVelocity(m_groundVelocity);
	SetAngularVelocity(m_groundAngularVelocity);
	ClearForces();
	for (unsigned int i = 0; i < 4; ++i)
	{
		CarWheel* const wheel = m_pWheels[i];
		wheel->m_velocity = 0.0f;
		float spin;
		if (0.0f < wheel->m_minRotations)
		{
			spin = wheel->m_minRotations;
		}
		else if (wheel->m_maxRotations < 0.0f)
		{
			spin = wheel->m_maxRotations;
		}
		else
		{
			spin = 0.0f;
		}
		wheel->m_velocity = spin;
		wheel->m_acceleration = 0.0f;
	}
	return 1;
}

namespace
{}

void CarPhysics::UpdateSelfRightCar()
{
	using namespace SlSimdMath;
	const SlVec target = SlVec(m_trackUp);
	const float up = Dot3(SlVec(m_shapeTransform.row[1]), target).X();
	const bool rolling = m_axis != 0;
	if (m_performingStunt != 0 || m_pSetup->m_general.m_mBAllowSelfRight == 0 ||
		(rolling ? !(up < 0.2f) : !(0.0f > up)))
	{
		m_axis = 0;
		return;
	}
	if (!rolling)
	{
		const float forward = Dot3(SlVec(m_shapeTransform.row[2]), target).X();
		const float side = Dot3(SlVec(m_shapeTransform.row[0]), target).X();
		m_axis = fabsf(forward) < fabsf(side) ? 1 : 2;
	}
	const SlVec roll = SlVec(m_axis == 1 ? m_shapeTransform.row[0] : m_shapeTransform.row[2]);
	const SlVec spinning = SlVec(m_velocity.m_angular);
	const float spin = Dot3(spinning, roll).X();
	float amount = static_cast<float>(kPi - fabsf(spin));
	if (amount < 0.0)
	{
		amount = 0.0f;
	}
	amount = (spin < 0.0f ? -1.0f : 1.0f) * amount;
	SetAngularVelocity(SlVector4(SplatX(SlVec(_mm_load_ss(&amount))) * roll + spinning));
	CarInAir* const listener = m_pInAir;
	listener->m_allowAfterTouch = 0;
	listener->m_allowOrientate[1] = 0;
	listener->m_allowOrientate[0] = 0;
}

// reset, then the base copies the other body; the drive line matches the speed, the barrel roll
// resets, the target up is the other body's up, and a ray 10 units down from the position sets
// both ground materials from the hit
void CarPhysics::InitFromPhysicsBody(SlBody* other)
{
	Reset();
	SlBody::InitFromPhysicsBody(other);
	SetDriveLineToMatchSpeed();
	m_barrelRoll.Reset();
	const SlSimdMath::SlVec up(other->m_shapeTransform.row[1]);
	up.Store(m_trackUp);
	SlSimdMath::SlVector4 down;
	(up * -10.0f).Store(down);
	const CarGeneralSetup& general = m_pSetup->m_general;
	if (RayCastInternal(m_shapeTransform.row[3], down, general.m_rayCollisionFlags, general.m_groundMaterial) != 0)
	{
		const unsigned int material = m_ray.m_pResults->m_material[0];
		m_lastGroundMaterial = material;
		m_groundMaterial = material;
	}
}

void CarPhysics::SetControlLowLODAuto(unsigned int mode)
{
	if (mode == 0)
	{
		if (m_mode != 0)
		{
			SetDriveLineToMatchSpeed();
		}
	}
	else if (m_mode == 0)
	{
		using namespace SlSimdMath;
		const SlVec linear(m_velocity.m_linear);
		const SlVec angular(m_velocity.m_angular);
		Reset();
		SlVector4 velocity;
		linear.Store(velocity);
		SetLinearVelocity(velocity);
		angular.Store(velocity);
		SetAngularVelocity(velocity);
		(linear - SlVec(m_groundVelocity)).Store(m_velocityChange);
		(angular - SlVec(m_groundAngularVelocity)).Store(m_angularVelocityChange);
	}
	m_mode = mode;
}

void CarPhysics::CalculateRestHeight()
{
	const unsigned int kAxleWheels[2][2] = { { 0, 1 },{ 2, 3 } };
	const CarWeightTransfer* const weights = m_pWeightTransfer;
	float load[2] = { 0.0f, 0.0f };
	for (int axle = 0; axle < 2; ++axle)
	{
		const float weight = GetGravityForce();
		const float share = (weights->m_wheelBase - weights->m_axleDistance[axle]) * m_mass * weight;
		load[axle] = share / weights->m_wheelBase;
	}
	const float position = m_shapeOffset.Y();
	float total = 0.0f;
	for (int axle = 0; axle < 2; ++axle)
	{
		const unsigned int wheel = kAxleWheels[axle][0];
		const float compression = CarSuspension::GetExtensionAtForce(load[axle] * 0.5f, m_pSetup->m_wheels[wheel].m_suspension);
		float height = position - m_pSetup->m_wheels[wheel].m_suspension.m_mVHardPoint.Y();
		height = height + m_pSetup->m_wheels[wheel].m_mFWheelRadiusGraphical;
		const float rest = height + compression;
		m_pSuspensions[wheel]->m_restCompression = compression;
		m_pSuspensions[kAxleWheels[axle][1]]->m_restCompression = compression;
		total = rest + total;
	}
	m_restHeight = total * 0.5f;
}

void CarPhysics::SetDriveLineToMatchSpeed()
{
	float speed = SlSimdMath::Dot3(SlSimdMath::SlVec(m_velocity.m_linear), SlSimdMath::SlVec(m_shapeTransform.row[2])).X();
	if (fabsf(speed) < 0.01f)
	{
		speed = 0.001f;
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		CarWheel* const wheel = m_pWheels[i];
		float spin = speed / m_pSetup->m_wheels[i].m_mFWheelRadiusLogic;
		wheel->m_minRotations = -3.4028235e+37f;
		wheel->m_maxRotations = 3.4028235e+37f;
		wheel->m_velocity = spin;
		if (wheel->m_minRotations > spin)
		{
			spin = wheel->m_minRotations;
		}
		else if (wheel->m_maxRotations < spin)
		{
			spin = wheel->m_maxRotations;
		}
		wheel->m_velocity = spin;
	}
	m_pDriveLine->LockSystemToWheels();
}

void CarPhysics_AddUserContactPoint(SlCollisionObject* object, SlCollisionPointContact* contact, SlCollisionResult* result, void* tag, unsigned int surface)
{
	SlCollisionPoint* const point = result->AddNewPoint(object, *contact);
	if (point != 0)
	{
		point->m_restitution = 0.0f;
		point->m_friction = 0.0f;
		point->m_debugColour = surface;
		point->m_userTag = tag;
	}
}

// Resetting the car: the body, then the car's own state. The four wheels (CarWheel, their
// Reset) and suspensions (CarSuspension, the surface from the setup, contacts and velocities cleared), the barrel roll,
// the probe origin (the probe body's world position, or 0) and the wheels settled again (RayCalcWheelAndSuspension
// with no time), the drive state (its up vector), the velocity changes and the last few fields. Then each part the
// car keeps a pointer to (the classes from the original's CarPhysics::Reset, which resets them in the same order): the
// controls (all inputs off, full), the aerodynamics, the drive line (its three parts' Reset), the powerslide, the arcade
// drift, the in-air state (identity orientation), the weight transfer (the body's velocity and its own, refreshed again
// after the damage), the nitro and the slow down (100).
// Last the car's slip angles are worked out from the reset state.

void CarPhysics::Reset()
{
	SlBody::Reset();
	m_onRollingRoad = 0;
	m_groundVelocity.X() = 0.0f;
	m_groundVelocity.Y() = 0.0f;
	m_groundVelocity.Z() = 0.0f;
	m_groundVelocity.W() = 0.0f;
	m_groundAngularVelocity.X() = 0.0f;
	m_groundAngularVelocity.Y() = 0.0f;
	m_groundAngularVelocity.Z() = 0.0f;
	m_groundAngularVelocity.W() = 0.0f;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pWheels[i]->Reset();
		CarSuspension* const wheel = m_pSuspensions[i];
		wheel->m_extension = wheel->m_pSetup->m_suspension.m_mFMaxLength;
		wheel->m_extensionSpeed = 0.0f;
		wheel->m_groundGap = 0.0f;
		wheel->m_localForce = g_SlVector4_Zero;
		wheel->m_fullCompressionContact = 0;
		wheel->m_fullExtensionContact = 0;
		wheel->m_inContact = 0;
		wheel->m_localContact = g_SlVector4_Zero;
		wheel->m_hasTouched = 0;
	}
	m_barrelRoll.Reset();
	m_bulletCollision.Reset();
	RayCalcWheelAndSuspension(0.0f);
	m_sideSpeed = 0.0f;
	m_axis = 0;
	m_slipAngle = 0.0f;
	m_rollStabilising = 0;
	m_rollAngle = 0.0f;
	m_previousSlipAngle = 0.0f;
	m_trackUp.X() = 0.0f;
	m_trackUp.Y() = 1.0f;
	m_trackUp.Z() = 0.0f;
	m_trackUp.W() = 0.0f;
	m_performingStunt = 0;
	m_appliedGravity.X() = 0.0f;
	m_appliedGravity.Y() = 0.0f;
	m_appliedGravity.Z() = 0.0f;
	m_appliedGravity.W() = 0.0f;
	m_gravity.X() = 0.0f;
	m_gravity.Y() = 0.0f;
	m_gravity.Z() = 0.0f;
	m_gravity.W() = 0.0f;
	m_lastGroundMaterial = 0;
	m_onEdgeOfTrack = 0;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_wheelHeights[i] = 0.0f;
	}

	CarControls* const controls = m_pControls;
	controls->m_throttleAxis = 0.0f;
	controls->m_brakeAxis = 0.0f;
	controls->m_clutchAxis = 0.0f;
	controls->m_reverseAxis = 0.0f;
	controls->m_steerAxis = 0.0f;
	controls->m_handbrakeAxis = 0.0f;
	controls->m_gear = 0;
	controls->m_throttleTarget = 0.0f;
	controls->m_clutch = 0.0f;
	controls->m_reverse = 0.0f;
	controls->m_brakeTarget = 0.0f;
	controls->m_steer = 0.0f;
	controls->m_handbrake = 0.0f;
	controls->m_boost = 0.0f;
	controls->m_drift = 0.0f;
	controls->m_throttleAssist = 0.0f;
	controls->m_stepFlags = 0;
	controls->m_smoothedSteer = 0.0f;
	controls->m_steerMode = 0;
	controls->m_steerScale = 1.0f;

	// CarAerodynamics::Reset inline
	CarAerodynamics* const aerodynamics = m_pAerodynamics;
	aerodynamics->m_useSimpleDownforce = 0;
	aerodynamics->m_topSpeedMul = 1.0f;
	aerodynamics->m_dragScale = 1.0f;
	aerodynamics->m_dragMul = 1.0f;
	aerodynamics->m_dragForce = g_SlVector4_Zero;

	CarDriveLine* const driveLine = m_pDriveLine;
	driveLine->m_pEngine->Reset();
	driveLine->m_pGearbox->Reset();
	driveLine->m_pDifferential->Reset();
	driveLine->m_clutchSlip = 0.0f;
	driveLine->m_tractionLimited = 0;
	driveLine->m_wheelFlagged = 0;
	driveLine->m_autoClutch = 1.0f;
	driveLine->m_clutch = 1.0f;
	driveLine->m_clutchTorque = 0.0f;
	driveLine->m_driveTorque = 0.0f;

	CarPowerslide* const powerslide = m_pPowerslide;
	powerslide->m_useTrackUp = 0;
	powerslide->m_slideAmount = 0.0f;
	powerslide->m_steeringIntoSlide = 0;
	powerslide->m_severity = 0.0f;
	powerslide->m_forcedSteer = 0.0f;
	powerslide->m_forcedTime = 0.0f;
	powerslide->m_forcedHold = 0.0f;
	powerslide->m_forcedSlideStarted = 0;
	powerslide->m_rearSideSpeed = 0.0f;
	powerslide->m_previousRearSideSpeed = 0.0f;
	powerslide->m_yawRate = 0.0f;
	powerslide->m_yawAcceleration = 0.0f;
	powerslide->m_maintainedSpeed = 0.0f;
	powerslide->m_timeSinceCollision = 0.0f;
	powerslide->m_slideStartTimer = 0.0f;

	m_pArcadeDrift->Reset();

	CarInAir* const roll = m_pInAir;
	roll->m_airTime = 0.0f;
	roll->m_afterTouch[0] = 0.0f;
	roll->m_afterTouch[1] = 0.0f;
	roll->m_orientateState = 0;
	roll->m_groundTimer = 0.0f;
	roll->m_justLeftGround = 0;
	roll->m_wheelContactTimer = 0.0f;
	roll->m_allowOrientate[0] = 1;
	roll->m_allowOrientate[1] = 1;
	roll->m_allowAfterTouch = 1;
	StoreIdentity(roll->m_orientation);

	m_pWeightTransfer->Reset();
	m_pDamage->Reset();
	m_pNitro->m_boostTime = 0.0f;
	m_pWeightTransfer->Reset();

	SlowDown* const speedometer = m_pSlowDown;
	speedometer->m_duration = 0.0f;
	speedometer->m_surfaceActive = 0;
	speedometer->m_decelRate = 0.0f;
	speedometer->m_minSpeed = 100.0f;
	PostApplyForces();
}

// no address of its own: a tyre without a setup, standing under a load of 1000
CarTyreModel::CarTyreModel()
{
	m_pFriction = 0;
	m_input.m_slipRatio = 0.0f;
	m_pCurve = 0;
	m_input.m_slipAngle = 0.0f;
	m_input.m_camber = 0.0f;
	m_input.m_load = 1000.0f;
	m_input.m_forwardSpeed = 0.0f;
	m_input.m_wheelSpeed = 0.0f;
	m_forwardForce = 0.0f;
	m_sideForce = 0.0f;
	m_aligningTorque = 0.0f;
	m_peakForwardForce = 0.0f;
	m_peakSideForce = 0.0f;
}

// no address of its own: everything released, the steering at its full scale
CarControls::CarControls()
{
	m_throttleAxis = 0.0f;
	m_stepFlags = 0;
	m_flags = 8;
	m_brakeAxis = 0.0f;
	m_gear = 0;
	m_clutchAxis = 0.0f;
	m_steerMode = 0;
	m_reverseAxis = 0.0f;
	m_smoothedSteer = 0.0f;
	m_steerAxis = 0.0f;
	m_handbrakeAxis = 0.0f;
	m_throttleTarget = 0.0f;
	m_clutch = 0.0f;
	m_reverse = 0.0f;
	m_brakeTarget = 0.0f;
	m_steer = 0.0f;
	m_handbrake = 0.0f;
	m_boost = 0.0f;
	m_drift = 0.0f;
	m_steerScale = 1.0f;
	m_throttleAssist = 0.0f;
}

// all the car's parts in one block
CarPhysicsParts::CarPhysicsParts(CarPhysics* car)
	: m_wheel0(*car),
	m_wheel1(*car),
	m_wheel2(*car),
	m_wheel3(*car),
	m_suspension0(*car),
	m_suspension1(*car),
	m_suspension2(*car),
	m_suspension3(*car),
	m_aerodynamics(*car),
	m_powerslide(*car),
	m_arcadeDrift(car),
	m_weightTransfer(*car),
	m_damage(*car),
	m_rollingRoad(*car),
	m_nitro(*car),
	m_slowDown(car),
	m_inAir(*car)
{
}

namespace
{}

// The constructor: the body, its useful ray, its ray group of four (the wheels), the twenty ray
// results and the barrel roll; the bullet collision probes for this body. The parts are built in
// one block from the physics allocator and each part pointer set into it. The ray group and ray
// are named and test their last hits first; the car never sleeps (sleep state 3), keeps its
// impulses and every wheel takes the default surface function.
CarPhysics::CarPhysics()
	: m_rayGroup(4),
	m_barrelRoll(this),
	m_bulletCollision(*this)
{
	m_trackUp = g_SlVector4_YAxis;
	void* const memory = SlPhysicsAllocator::ms_pAllocateFunc(0x19E0, 0x10);
	CarPhysicsParts* const parts = new (memory) CarPhysicsParts(this);
	m_velocityChangeLength = 0.0f;
	m_airTime = 0.0f;
	m_speed = 0.0f;
	m_sideSpeed = 0.0f;
	m_pWheels[1] = &parts->m_wheel1;
	m_pWheels[2] = &parts->m_wheel2;
	m_pWheels[3] = &parts->m_wheel3;
	m_pSuspensions[0] = &parts->m_suspension0;
	m_pSuspensions[1] = &parts->m_suspension1;
	m_pSuspensions[2] = &parts->m_suspension2;
	m_pSuspensions[3] = &parts->m_suspension3;
	m_pDriveLine = &parts->m_driveLine;
	m_pAerodynamics = &parts->m_aerodynamics;
	m_pSetup = &parts->m_setup;
	m_pControls = &parts->m_controls;
	m_pPowerslide = &parts->m_powerslide;
	m_pWeightTransfer = &parts->m_weightTransfer;
	m_pRollingRoad = &parts->m_rollingRoad;
	m_pParts = parts;
	m_pWheels[0] = &parts->m_wheel0;
	m_pDamage = &parts->m_damage;
	m_pTyreModels[0] = &parts->m_tyreModel0;
	m_pTyreModels[1] = &parts->m_tyreModel1;
	m_pNitro = &parts->m_nitro;
	m_pArcadeDrift = &parts->m_arcadeDrift;
	m_mode = 0;
	m_unknown468 = 0;
	m_driveState = 0;
	m_pSlowDown = &parts->m_slowDown;
	m_pInAir = &parts->m_inAir;
	m_rayGroup.SetName("CarRayGroup");
	m_rayGroup.ClearCachedTris();
	m_rayGroup.m_useCachedHits = 1;
	m_ray.SetName("CarUsefulRay");
	m_ray.ClearCachedTris();
	m_ray.m_useCachedHits = 1;
	m_pShapeGroup = 0;
	m_controlType = ::ePlatformControlType_Default;
	SetSleepState(kSleep_Held);
	m_stateFlags |= 0x20;
	m_trackImpulse = 1;
	SetSurfaceFunctions(&DefaultSurfaceFunction);
}

// its members destroy themselves, in reverse
CarPhysicsParts::~CarPhysicsParts()                                          // 0x004AF680
{
}

// the parts destroyed and their block freed; the shape group let go (the members destroy themselves)
CarPhysics::~CarPhysics()
{
	CarPhysicsParts* const parts = m_pParts;
	if (parts != 0)
	{
		parts->~CarPhysicsParts();
		SlPhysicsAllocator::ms_pFreeFunc(parts);
	}
	m_pShapeGroup = 0;
}

// the wheels' debug colours, one per wheel
SlColourRGBA k_WHEEL_DEBUG_COLOURS[4] = {
	SlColourStatic<SlColourRGBA>::RED,
	SlColourStatic<SlColourRGBA>::ORANGE,
	SlColourStatic<SlColourRGBA>::GREEN,
	SlColourStatic<SlColourRGBA>::YELLOW
};                                                                    // 0x00EC1FB0

// OnCreate: every part takes its piece of the setup. Each suspension its wheel's setup (and the ray
// group); each wheel (CarWheel::OnCreate, inline) its setup, its axle's tyre setup and tyre model
// (the front pair the first) and its side (left: wheels 0 and 2), is reset and its setup applied,
// and takes its debug colour. The ray group's rays (four at most) write five results each into
// the car's twenty. The tyre models, then the drive line: the engine, gearbox and the front, rear
// and centre differentials (the front between wheels 0 / 1, the rear between 2 / 3, the centre
// between the two); the aerodynamics, controls, powerslide and in-air state. Then the car is reset.
void CarPhysics::OnCreate()
{
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pSuspensions[i]->OnCreate(m_pWheels[i], &m_pSetup->m_wheels[i], m_rayGroup);
		CarWheel* const wheel = m_pWheels[i];
		const unsigned int axle = i < 2 ? 0 : 1;
		wheel->m_pSetup = &m_pSetup->m_wheels[i];
		wheel->m_pTyreSetup = &m_pSetup->m_tyres[axle];
		wheel->m_pTyreModel = m_pTyreModels[axle];
		wheel->m_isLeft = ~i & 1;
		wheel->Reset();
		wheel->UpdateSetup();
		m_pWheels[i]->m_debugColour = k_WHEEL_DEBUG_COLOURS[i].m_packed;
	}
	for (unsigned int i = 0; i < m_rayGroup.m_rays.m_count; ++i)
	{
		if (i < 4)
		{
			m_rayGroup.m_rays[i].SetResultPointers(&m_rayResults[i * 5], 5);
		}
	}
	for (unsigned int axle = 0; axle < 2; ++axle)
	{
		m_pTyreModels[axle]->OnCreate(m_pSetup->m_tyres[axle]);
	}
	CarDriveLine* const driveLine = m_pDriveLine;
	driveLine->m_pSetup = &m_pSetup->m_driveline;
	driveLine->m_pEngine->m_pSetup = driveLine->m_pSetup;
	driveLine->m_pGearbox->m_pSetup = driveLine->m_pSetup;
	driveLine->m_pFrontDifferential->m_pSetup = driveLine->m_pSetup;
	driveLine->m_pFrontDifferential->m_pWheelA = m_pWheels[0];
	driveLine->m_pFrontDifferential->m_pWheelB = m_pWheels[1];
	driveLine->m_pRearDifferential->m_pSetup = driveLine->m_pSetup;
	driveLine->m_pRearDifferential->m_pWheelA = m_pWheels[2];
	driveLine->m_pRearDifferential->m_pWheelB = m_pWheels[3];
	driveLine->m_pDifferential->m_pSetup = driveLine->m_pSetup;
	driveLine->m_pDifferential->m_pDifferentials[0] = driveLine->m_pFrontDifferential;
	driveLine->m_pDifferential->m_pDifferentials[1] = driveLine->m_pRearDifferential;
	m_pAerodynamics->m_pSetup = &m_pSetup->m_aerodynamics;
	m_pControls->m_pSetup = &m_pSetup->m_control;
	m_pPowerslide->m_pConfig = &m_pSetup->m_powerSlide;
	m_pInAir->m_pSetup = &m_pSetup->m_inAir;
	Reset();
}

// SetupCollisionBox: the car's shape is a group of one box, half the collision min / max apart,
// placed at their centre. The box and the group take the setup's collision type and flags, the
// group its restitution and friction; the centre of mass is the shape offset. The ray group takes
// its collision flags (out of the world while they change), then the group becomes the shape.
void CarPhysics::SetupCollisionBox(const SlSimdMath::SlVector4& minimum, const SlSimdMath::SlVector4& maximum)
{
	using namespace SlSimdMath;
	const SlVec centre = (SlVec(minimum) + SlVec(maximum)) * SlVec(0.5f, 0.5f, 0.5f, 0.5f);
	SlVector4 halfExtents;
	(SlVec(maximum) - centre).Store(halfExtents);
	m_pShapeGroup = SlPhysicsAllocator::Construct<SlCollShapeGroup >();
	SlCollShapeBox* const box = SlCollShapeBox::CreateBox(halfExtents);
	const CarGeneralSetup& general = m_pSetup->m_general;
	box->m_collisionType = general.m_collisionType;
	box->m_collisionFlags = general.m_collisionFlags;
	StoreIdentity(m_boxTransform);
	SetW(centre, SlVec(m_boxTransform.row[3])).Store(m_boxTransform.row[3]);
	m_pShapeGroup->AddShape(m_boxTransform, box);
	m_pShapeGroup->m_collisionType = m_pSetup->m_general.m_collisionType;
	m_pShapeGroup->m_collisionFlags = m_pSetup->m_general.m_collisionFlags;
	m_shapeOffset = m_pSetup->m_general.m_mVCenterOfMass;
	m_pShapeGroup->SetAllShapesMaterialProperties(m_pSetup->m_general.m_mFRestitution, m_pSetup->m_general.m_mFFriction);
	SlCollisionWorld* const world = m_pWorld;
	if (world != 0 && m_rayGroup.m_pWorld != 0 && m_rayGroup.m_sapHandle != SlCollShape::kNoSAPHandle)
	{
		world->Remove(&m_rayGroup);
		m_rayGroup.SetCollisionFlags(m_pSetup->m_general.m_rayCollisionFlags);
		m_pWorld->Add(&m_rayGroup);
	}
	else
	{
		m_rayGroup.SetCollisionFlags(m_pSetup->m_general.m_rayCollisionFlags);
	}
	SetShape(m_pShapeGroup);
}

void CarPhysics::UpdateSetup(unsigned int updateRollingRoad)
{
	m_averageWheelRadius = 0.0f;
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_averageWheelRadius += m_pWheels[i]->m_pSetup->m_mFWheelRadiusLogic;
	}
	m_averageWheelRadius *= 0.25;
	SetupCollisionBox(m_pSetup->m_general.m_mVCollisionMin, m_pSetup->m_general.m_mVCollisionMax);
	SetLocalInertia(&m_pSetup->m_general.m_mVInertiaTensor);
	SetMass(m_pSetup->m_general.m_mFMass);
	m_inverseMassScale = 1.0f;
	m_angularDamping = 0.0f;
	m_pTyreModels[0]->UpdateSetup();
	m_pTyreModels[1]->UpdateSetup();
	m_pDriveLine->UpdateSetup();
	m_pAerodynamics->UpdateSetup(GetSpeedMaxMps());
	m_pPowerslide->m_pForcedConfig = 0;
	m_pPowerslide->m_pOverrideConfig = 0;
	m_pArcadeDrift->m_pConfig = &m_pArcadeDrift->m_pCar->m_pSetup->m_arcadeDrift;
	m_pWeightTransfer->UpdateSetup();
	m_pControls->UpdateSetup();
	m_barrelRoll.m_stuntDistanceRoll = m_pSetup->m_inAir.m_barrelRollStrafeDist;
	m_barrelRoll.m_stuntDistanceUp = m_pSetup->m_inAir.m_barrelRollStrafeDistUp;
	CalculateRestHeight();
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pWheels[i]->UpdateSetup();
		m_pSuspensions[i]->UpdateSetup(m_pSetup->m_general.m_suspensionFlags);
	}
	m_integrationSubSteps = m_pSetup->m_general.m_integrationSubSteps;
	UpdateBaseClassTransform(1);
	if (updateRollingRoad != 0)
	{
		const unsigned int mode = m_mode;
		m_mode = 0;
		m_pRollingRoad->UpdateSetup();
		m_mode = mode;
	}
	m_bulletCollision.Reset();
}

// RayCastInternal: the car's ray from the start along the direction. On the rolling road the
// only ground is a level plane through the origin: the ray's cached triangles are dropped and,
// when the line crosses the plane, its hit is filled in by hand (the point, the up normal, the
// setup's ground material, the fraction; no object or triangle). Elsewhere the ray casts against
// the world, ignoring the car.
int CarPhysics::RayCastInternal(const SlSimdMath::SlVector4& start, const SlSimdMath::SlVector4& direction, unsigned int collisionType, unsigned int collisionMask)
{
	using namespace SlSimdMath;
	if (m_onRollingRoad == 0)
	{
		return m_ray.RayCast(start, direction, collisionType, this, 0, 0.0f, collisionMask);
	}
	const SlCollShapePlane ground(g_SlVector4_YAxis);
	m_ray.ClearCachedTris();
	SlVector4 end;
	(SlVec(direction) + SlVec(start)).Store(end);
	SlVector4 point;
	float fraction;
	if (ground.TestLineIntersection(start, end, point, fraction) == 0)
	{
		return 0;
	}
	// only the first and the last word of the material are set here. The two between are
	// uninitialised; word 1 is the hit's surface type
	// (SlCarSuspension). Given here as those values: an uninitialised read is a /RTC failure and garbage.
	unsigned int material[4];
	material[0] = m_pSetup->m_general.m_groundMaterial;
	material[1] = reinterpret_cast<const unsigned int&>(point.Y());
	material[2] = reinterpret_cast<const unsigned int&>(point.Z());
	material[3] = 0;
	SlCollisionRayCastResult* const result = m_ray.GetRayResultFillIn(fraction);
	result->m_point = point;
	result->m_normal = g_SlVector4_YAxis;
	Normalise3(SlVec(result->m_normal)).Store(result->m_normal);
	result->m_distance = fraction;
	result->m_material[0] = material[0];
	result->m_material[1] = material[1];
	result->m_material[2] = material[2];
	result->m_material[3] = material[3];
	result->m_sapHandle = SlCollShape::kNoSAPHandle;
	result->m_onTriangle = 0;
	result->m_pObject = 0;
	result->m_hit = fraction != 1.0e6f;
	return 1;
}

// ValidateResetPosition: when asked, the car is put on the ground: a ray from two units above it
// ten units down (or, missing, up) finds the ground; the car turns to its normal (unless it is
// already within 0.99 of it), stands at its rest height above the hit and keeps its scale. Then
// it is reset, and a hit gives both ground materials and the ground's up.
void CarPhysics::ValidateResetPosition(unsigned int placeOnGround, unsigned int collisionType)
{
	using namespace SlSimdMath;
	if (placeOnGround != 0)
	{
		const SlVec down = SlVec(m_shapeTransform.row[1]) * SlVec(-1.0f, -1.0f, -1.0f, -1.0f) * SlVec::Splat(2.0f);
		SlVector4 start;
		(SlVec(m_shapeTransform.row[3]) - down).Store(start);
		SlVector4 direction;
		(SlVec::Splat(5.0f) * down).Store(direction);
		bool hit = RayCastInternal(start, direction, collisionType, m_pSetup->m_general.m_groundMaterial) != 0;
		if (!hit)
		{
			(SlVec(direction) * SlVec(-1.0f, -1.0f, -1.0f, -1.0f)).Store(direction);
			hit = RayCastInternal(start, direction, collisionType, m_pSetup->m_general.m_groundMaterial) != 0;
		}
		if (hit)
		{
			const SlCollisionRayCastResult* const result = m_ray.m_pResults;
			const SlVec normal(result->m_normal);
			SlMatrix4 transform;
			if (Dot3(SlVec(m_shapeTransform.row[2]), normal).X() < static_cast<double>(0.99f))
			{
				const SlVec up = Normalise3(normal);
				const SlVec side = Normalise3(Cross3(up, SlVec(m_shapeTransform.row[2])));
				side.Store(transform.row[0]);
				up.Store(transform.row[1]);
				Normalise3(Cross3(side, up)).Store(transform.row[2]);
				transform.row[3] = g_SlVector4_Zero;
			}
			else
			{
				transform.row[0] = m_shapeTransform.row[0];
				transform.row[1] = m_shapeTransform.row[1];
				transform.row[2] = m_shapeTransform.row[2];
			}
			const float height = m_restHeight - m_shapeOffset.Y();
			(SlVec(transform.row[0]) * 0.0f + SlVec(transform.row[1]) * height + SlVec(transform.row[2]) * 0.0f + SlVec(result->m_point)).Store(transform.row[3]);
			(SlVec(transform.row[0]) * Sqrt(LengthSq3(SlVec(m_worldTransform.row[0]))).X()).Store(transform.row[0]);
			(SlVec(transform.row[1]) * Sqrt(LengthSq3(SlVec(m_worldTransform.row[1]))).X()).Store(transform.row[1]);
			(SlVec(transform.row[2]) * Sqrt(LengthSq3(SlVec(m_worldTransform.row[2]))).X()).Store(transform.row[2]);
			SetWorldTransform(transform);
		}
	}
	Reset();
	UpdateBaseClassTransform(1);
	const SlCollisionRayCastResult* const result = m_ray.m_pResults;
	if (result->m_hit != 0)
	{
		const unsigned int material = result->m_material[0];
		m_groundMaterial = material;
		m_lastGroundMaterial = material;
		m_trackUp = result->m_normal;
	}
}

// UpdateVelocity: the body's velocity step; in low detail the drive line follows the speed. The
// velocity change since the last step is kept (again after the drift, which may change it). Unless
// the speed is being held, each wheel's graphics turn. While powersliding the slide turns the car,
// damps its sideways speed and keeps its speed, and its severity follows the slip angle; then the
// arcade drift, self righting, the in-air control (all three allowed again), the roll stabiliser
// and, in full detail, the wheels' drag. Last the velocity change and the speed.
void CarPhysics::UpdateVelocity(float dt)
{
	using namespace SlSimdMath;
	SlBody::UpdateVelocity(dt);
	if (m_mode != 0)
	{
		SetDriveLineToMatchSpeed();
	}
	(SlVec(m_velocity.m_linear) - SlVec(m_groundVelocity)).Store(m_velocityChange);
	(SlVec(m_velocity.m_angular) - SlVec(m_groundAngularVelocity)).Store(m_angularVelocityChange);
	if (UpdateAutoVelocityHold() == 0)
	{
		for (unsigned int i = 0; i < 4; ++i)
		{
			m_pWheels[i]->UpdateGfxRotation(dt);
		}
	}
	m_pPowerslide->UpdateVelocity(dt);
	m_pArcadeDrift->UpdateVelocity(dt);
	(SlVec(m_velocity.m_linear) - SlVec(m_groundVelocity)).Store(m_velocityChange);
	(SlVec(m_velocity.m_angular) - SlVec(m_groundAngularVelocity)).Store(m_angularVelocityChange);
	UpdateSelfRightCar();
	m_pInAir->UpdateVelocity(dt);
	UpdateRollStabiliser();
	if (m_mode == 0)
	{
		UpdateWheelVelocityWithDrag(dt);
	}
	m_velocityChangeLength = Sqrt(LengthSq3(SlVec(m_velocityChange))).X();
	m_speed = Sqrt(LengthSq3(SlVec(m_velocity.m_linear))).X();
}

namespace
{}

// UpdateRollStabiliser: a wheel is off the ground with no surface under it or while lifted. With
// the roll stabiliser on (and no stunt), a car with one side's wheels off loses the part of its
// angular velocity change (in its own frame) about its forward axis that would roll it further
// over that side; with the pitch stabiliser, a car with only its front or rear wheels off the same
// about its side axis.
void CarPhysics::UpdateRollStabiliser()
{
	using namespace SlSimdMath;
	m_rollStabilising = 0;
	const int frontLeftOff = m_pWheels[0]->m_surface == 0 || m_pWheels[0]->m_surfaceAssumed != 0;
	const int frontRightOff = m_pWheels[1]->m_surface == 0 || m_pWheels[1]->m_surfaceAssumed != 0;
	const int rearLeftOff = m_pWheels[2]->m_surface == 0 || m_pWheels[2]->m_surfaceAssumed != 0;
	const int rearRightOff = m_pWheels[3]->m_surface == 0 || m_pWheels[3]->m_surfaceAssumed != 0;
	const bool leftOff = frontLeftOff != 0 && rearLeftOff != 0;
	const bool rightOff = frontRightOff != 0 && rearRightOff != 0;
	const bool frontOff = frontLeftOff != 0 && frontRightOff != 0;
	const bool rearOff = rearLeftOff != 0 && rearRightOff != 0;
	if (m_pSetup->m_general.m_mBRollStabiliser != 0 && m_performingStunt == 0 && leftOff != rightOff)
	{
		const SlMat rotation(m_shapeTransform);
		SlVector4 local;
		InverseRotate(SlVec(m_angularVelocityChange), rotation).Store(local);
		if ((leftOff && local.Z() > 0.0f) || (rightOff && local.Z() < 0.0f))
		{
			local.Z() = 0.0f;
			SlVector4 change;
			TransformNormal(SlVec(local), rotation).Store(change);
			SetAngularVelocityChange(change);
			m_rollStabilising = 1;
		}
	}
	if (m_pSetup->m_general.m_mBWheelForceStabiliser != 0 && frontOff != rearOff)
	{
		const SlMat rotation(m_shapeTransform);
		SlVector4 local;
		InverseRotate(SlVec(m_angularVelocityChange), rotation).Store(local);
		if ((frontOff && local.X() < 0.0f) || (rearOff && local.X() > 0.0f))
		{
			local.X() = 0.0f;
			SlVector4 change;
			TransformNormal(SlVec(local), rotation).Store(change);
			SetAngularVelocityChange(change);
		}
	}
}

void CarPhysics::ApplyAllExternalForces(const SlBodyTimeStep& step)
{
	using namespace SlSimdMath;
	if (m_mode == 0)
	{
		for (unsigned int i = 0; i < 4; ++i)
		{
			m_pWheels[i]->CalculateMinAndMaxVelsForAids();
		}
		UpdateAutoHandbrake();
	}
	ApplyControls(step.m_timeStep);
	RayCalcWheelAndSuspension(step.m_timeStep);
	m_pPowerslide->CalcForces(step.m_timeStep);
	m_pArcadeDrift->CalcForces(step.m_timeStep);
	ApplySurfaceForces();
	m_pNitro->CalcAndApplyForces(step.m_timeStep);
	m_pSlowDown->CalcAndApplyForces(step.m_timeStep, m_trackUp);
	m_pInAir->CalcForces(step.m_timeStep);
	m_pAerodynamics->CalcForces();
	if (m_mode == 0)
	{
		const CarArcadeDrift* const drift = m_pArcadeDrift;
		const bool drifting = drift->m_state >= 2 && drift->m_state <= 4 && drift->m_driftPhase == 0;
		m_pDriveLine->m_pEngine->m_frictionScale = drifting ? m_pSetup->m_arcadeDrift.m_extraBrakingMul : 1.0f;
		if (m_pSlowDown->m_duration > 0.0f && m_velocityChangeLength > m_pSlowDown->m_minSpeed)
		{
			m_pDriveLine->m_pEngine->m_noTorqueScale = 1;
			m_pDriveLine->m_pEngine->CalculateIdleThrottle();
		}
		m_pDriveLine->CalcForces(step.m_timeStep);
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pSuspensions[i]->CalcForces();
	}
	m_pWeightTransfer->CalcForces(step.m_inverseTimeStep);
	if (m_mode == 0)
	{
		for (unsigned int i = 0; i < 4; ++i)
		{
			if (m_barrelRoll.m_rotation.row[1].Y() < 0.0f)
			{
				m_pWheels[i]->m_upright = 0;
			}
			else
			{
				m_pWheels[i]->m_upright = 1;
			}
			m_pWheels[i]->CalcAndApplyForces(step.m_timeStep, step.m_inverseTimeStep);
			if ((m_pWheels[i]->m_contactFlags & 8) != 0)
			{
				m_pDriveLine->m_wheelFlagged = 1;
			}
		}
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pSuspensions[i]->ApplyForces();
	}
	m_pAerodynamics->ApplyForces();
	if (m_mode == 0)
	{
		m_pDriveLine->PostWheelIntegration(step.m_timeStep, step.m_inverseTimeStep, m_velocityChangeLength / m_averageWheelRadius);
	}
	if (m_mode != 0)
	{
		UpdateLowLOD();
	}
	PostApplyForces();
	m_pArcadeDrift->PostCalcForces();
	const unsigned int stuntJump = !(0.0f < m_pInAir->m_groundTimer) && 0.0f < m_pInAir->m_airTime;
	m_barrelRoll.Update(step.m_timeStep, stuntJump);
	const SlMatrix4* const local = &m_boxTransform;
	for (unsigned int i = 0; i < m_pShapeGroup->m_children.m_count; ++i)
	{
		SlCollShapeGroupChild& child = m_pShapeGroup->m_children.m_pData[i];
		CopyMatrix(child.m_transform, local[i]);
		Multiply(m_barrelRoll.m_rotation, SlMat(child.m_transform)).Store(child.m_transform);
	}
	m_bulletCollision.StoreCurrPosition();
}

void CarPhysics::ApplyControls(float dt)
{
	using namespace SlSimdMath;
	CarControlsUpdateParams params;
	params.m_slipAngle = m_slipAngle;
	params.m_speedMph = static_cast<float>(m_velocityChangeLength * static_cast<double>(2.2367573f));
	m_pControls->UpdateControls(dt, params, m_controlType);
	const CarControls* const controls = m_pControls;
	float throttle = (controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist);
	float brake = controls->m_brakeAxis;
	if (m_pDriveLine->m_automatic != 0)
	{
		CarGearbox* const gearbox = m_pDriveLine->m_pGearbox;
		if (gearbox->m_gear == 0 && Dot3(SlVec(m_velocityChange), SlVec(m_shapeTransform.row[2])).X() < static_cast<double>(0.1f))
		{
			throttle = controls->m_brakeAxis;
			brake = (controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist);
		}
		gearbox->m_reverseRequested = controls->m_brakeAxis > 0.0f && (controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist) < 0.5f ? 1 : 0;
	}
	if (m_pPowerslide->m_slideAmount > 0.0f)
	{
		brake = 0.0f;
	}
	m_pDriveLine->m_pGearbox->ChangeGearAutoClutch(m_pControls->m_gear);
	m_pControls->m_gear = 0;
	m_pDriveLine->m_pEngine->m_throttle = throttle;
	m_pDriveLine->m_clutchSlip = m_pControls->m_clutchAxis;
	const float steer = m_pControls->m_steerAxis;
	float left = steer * m_pWheels[0]->m_maxSteerAngle;
	float right = steer * m_pWheels[1]->m_maxSteerAngle;
	{
		const float limit = -m_pWheels[0]->m_maxSteerAngle;
		if (left < limit)
		{
			left = limit;
		}
		else if (m_pWheels[0]->m_maxSteerAngle < left)
		{
			left = m_pWheels[0]->m_maxSteerAngle;
		}
		m_pWheels[0]->m_steerAngle = left;
		m_pWheels[0]->m_angle = left + m_pWheels[0]->m_toeAngle;
	}
	{
		const float limit = -m_pWheels[1]->m_maxSteerAngle;
		if (right < limit)
		{
			right = limit;
		}
		else if (m_pWheels[1]->m_maxSteerAngle < right)
		{
			right = m_pWheels[1]->m_maxSteerAngle;
		}
		m_pWheels[1]->m_steerAngle = right;
		m_pWheels[1]->m_angle = right + m_pWheels[1]->m_toeAngle;
	}
	CarWheel* wheel;
	float roll;
	roll = 1.0f - brake;
	if (m_pSetup->m_driveline.m_mFDriveRatioFront > 0.0f)
	{
		const float free = 1.0f - throttle;
		roll = free < roll ? roll : free;
	}
	wheel = m_pWheels[0];
	wheel->m_rollScale = roll;
	wheel->m_brake = brake;
	wheel->m_handbrake = m_pControls->m_handbrakeAxis;
	roll = 1.0f - brake;
	if (m_pSetup->m_driveline.m_mFDriveRatioFront > 0.0f)
	{
		const float free = 1.0f - throttle;
		roll = free < roll ? roll : free;
	}
	wheel = m_pWheels[1];
	wheel->m_rollScale = roll;
	wheel->m_brake = brake;
	wheel->m_handbrake = m_pControls->m_handbrakeAxis;
	roll = 1.0f - brake;
	if (m_pSetup->m_driveline.m_mFDriveRatioFront < 1.0f)
	{
		const float free = 1.0f - throttle;
		roll = free < roll ? roll : free;
	}
	wheel = m_pWheels[2];
	wheel->m_rollScale = roll;
	wheel->m_brake = brake;
	wheel->m_handbrake = m_pControls->m_handbrakeAxis;
	roll = 1.0f - brake;
	if (m_pSetup->m_driveline.m_mFDriveRatioFront < 1.0f)
	{
		const float free = 1.0f - throttle;
		roll = free < roll ? roll : free;
	}
	wheel = m_pWheels[3];
	wheel->m_rollScale = roll;
	wheel->m_brake = brake;
	wheel->m_handbrake = m_pControls->m_handbrakeAxis;
	float slip = m_pDriveLine->m_clutchSlip;
	if (!(slip > m_pControls->m_handbrakeAxis))
	{
		slip = m_pControls->m_handbrakeAxis;
	}
	m_pDriveLine->m_clutchSlip = slip;
}

// ApplySurfaceForces: the car's weight. On a track gravity material (or with the car's flag) it
// pulls along the track's down. Otherwise it pulls straight down, and while driving up a slope it
// is turned about the slope's level axis: by the slope blended towards the setup's maximum angle
// with the throttle (less above half the speed for the maximum), when that angle's cosine is above
// the slope's. The force is added unless the body is static.
void CarPhysics::ApplySurfaceForces()
{
	using namespace SlSimdMath;
	if ((m_lastGroundMaterial & m_pSetup->m_general.m_trackGravityMaterials) == 0 && m_onEdgeOfTrack == 0)
	{
		const float mass = m_mass;
		const float gravityScale = m_pManager != 0 ? m_pManager->m_gravityScale : 1.0f;
		const float gravity = static_cast<float>(m_inverseMassScale * -static_cast<double>(9.81f) * gravityScale);
		const float weight = gravity * mass;
		const SlVec force = SlVec::Splat(weight) * SlVec(g_SlVector4_YAxis);
		force.Store(m_appliedGravity);
		force.Store(m_gravity);
		if (m_driveState != 0)
		{
			const float slope = Dot3(SlVec(m_trackUp), SlVec(g_SlVector4_YAxis)).X();
			if (slope > 0.0f)
			{
				const float maxAngle = static_cast<float>(m_pSetup->m_general.m_mFMaxGravityAngleDegs * static_cast<double>(kDegreesToRadians));
				const CarControls* const controls = m_pControls;
				const float throttle = controls->m_throttleAxis > controls->m_throttleAssist ? controls->m_throttleAxis : controls->m_throttleAssist;
				const float ratio = SlUnitRatio(static_cast<float>(m_velocityChangeLength * static_cast<double>(2.2367573f)),
					static_cast<float>(m_pSetup->m_general.m_mFMaxSpeedForMaxGravityMPH * 0.5),
					m_pSetup->m_general.m_mFMaxSpeedForMaxGravityMPH);
				const float remaining = 1.0f - ratio;
				const float blend = remaining * throttle;
				float angle = (1.0f - blend) * slope + blend * maxAngle;
				if (static_cast<float>(cos(angle)) > slope)
				{
					angle = static_cast<float>(angle * 0.5);
					const SlVec up = SlVec(m_trackUp);
					const SlVector4 q = QuaternionAxisAngle(Normalise3(Cross3(up, SlVec(g_SlVector4_YAxis))), angle);
					SlVec r0, r1, r2;
					QuaternionRows(q, r0, r1, r2);
					(SplatY(up) * r1 + SplatX(up) * r0 + SplatZ(up) * r2).Store(m_appliedGravity);
					(SlVec(m_appliedGravity) * SlVec::Splat(GetGravityForce() * m_mass)).Store(m_appliedGravity);
				}
			}
		}
	}
	else
	{
		const float mass = m_mass;
		const float gravityScale = m_pManager != 0 ? m_pManager->m_gravityScale : 1.0f;
		const float gravity = static_cast<float>(m_inverseMassScale * -static_cast<double>(9.81f) * gravityScale);
		const float weight = gravity * mass;
		const SlVec force = SlVec::Splat(weight) * SlVec(m_trackUp);
		force.Store(m_gravity);
		force.Store(m_appliedGravity);
	}
	if (IsDynamic())
	{
		(SlVec(m_force) + SlVec(m_appliedGravity)).Store(m_force);
	}
}

// CalculateOnEdgeOfTrack: in full detail, the ground under the car is the average of the touching
// wheels' contact points and normals, or (with none touching) the highest hit of the car's rays.
// Each wheel's height above that ground is kept; with two or more wheels more than 0.1 below it
// the car is over an edge: it is pushed along its up, away from the ground's normal, by twenty
// times its mass scaled by its tilt from the ground between 10 and 25 degrees.
// a macro: the value expression is evaluated once per use

void CarPhysics::CalculateOnEdgeOfTrack()
{
	using namespace SlSimdMath;
	m_onEdgeOfTrack = 0;
	m_wheelHeights[0] = 0.0f;
	m_wheelHeights[1] = 0.0f;
	m_wheelHeights[2] = 0.0f;
	m_wheelHeights[3] = 0.0f;
	if (m_mode != 0)
	{
		return;
	}
	SlVec point(g_SlVector4_Zero);
	SlVec normal(g_SlVector4_Zero);
	unsigned int count = 0;
	for (unsigned int i = 0; i < 4; ++i)
	{
		const CarWheel* const wheel = m_pWheels[i];
		if (wheel->m_surface != 0)
		{
			point = point + SlVec(wheel->m_contactPoint);
			normal = normal + SlVec(wheel->m_up);
			++count;
		}
	}
	if (count == 0)
	{
		float highest = 3.4028235e+37f;
		for (unsigned int i = 0; i < m_rayGroup.m_rays.m_count; ++i)
		{
			const InternalRay& ray = m_rayGroup.m_rays.m_pData[i];
			if (ray.m_numHits > 0 && ray.m_pResults->m_hit != 0)
			{
				const SlCollisionRayCastResult& result = *ray.m_pResults;
				const float height = Dot3(SlVec(result.m_point), SlVec(result.m_normal)).X();
				if (highest == 3.4028235e+37f || height > highest)
				{
					highest = height;
					point = SlVec(result.m_point);
					normal = SlVec(result.m_normal);
					count = 1;
				}
			}
		}
	}
	if (count == 0)
	{
		return;
	}
	const float n = static_cast<float>(count);
	point = point / SlVec::Splat(n);
	normal = normal / SlVec::Splat(n);
	unsigned int below = 0;
	for (unsigned int i = 0; i < 4; ++i)
	{
		const float height = Dot3(SlVec(m_pWheels[i]->m_contactPoint) - point, normal).X();
		m_wheelHeights[i] = height;
		below += height < -static_cast<double>(0.1f);
	}
	if (below < 2)
	{
		return;
	}
	const SlVec up(m_shapeTransform.row[1]);
	const float cosTilt = Dot3(up, normal).X();
	const float clamped = cosTilt < -1.0f ? -1.0f : (cosTilt > 1.0f ? 1.0f : cosTilt);
	const float tilt = static_cast<float>(acos(clamped));
	// the ratio of tilt between 10 and 25 degrees, kept within 0..1
	const float scale = (SlUnitRatio(tilt, 0.17453292f, 0.43633232f) < 0.0f ? 0.0f : (SlUnitRatio(tilt, 0.17453292f, 0.43633232f) > 1.0f ? 1.0f : SlUnitRatio(tilt, 0.17453292f, 0.43633232f)));
	const float along = cosTilt < 0.0 ? 0.0f : cosTilt;
	const float strength = static_cast<float>(m_mass * 20.0 * scale);   // one double expression (0x004B0D1B)
	const SlVec push = Normalise3(up - SlVec::Splat(along) * normal);
	if (IsDynamic())
	{
		(push * SlVec::Splat(strength) + SlVec(m_force)).Store(m_force);
	}
	m_onEdgeOfTrack = 1;
}

// PostApplyForces: the slip angle (degrees) between the velocity change and the car's forward,
// negative when sliding to the left; the last one is kept. The roll angle between the track's up
// and the car's side, each first flattened against the direction of gravity, negative when the
// car's forward leans the same way as the track's up.
void CarPhysics::PostApplyForces()
{
	using namespace SlSimdMath;
	m_previousSlipAngle = m_slipAngle;
	const SlVec velocity(m_velocityChange);
	const float side = Dot3(velocity, SlVec(m_shapeTransform.row[0])).X();
	m_sideSpeed = side;
	float cosSlip = Dot3(Normalise3(velocity), SlVec(m_shapeTransform.row[2])).X();
	if (cosSlip < 0.0f)
	{
		cosSlip = 0.0f;
	}
	else if (cosSlip > 1.0f)
	{
		cosSlip = 1.0f;
	}
	const float slipSign = side < 0.0f ? -1.0f : 1.0f;
	m_slipAngle = static_cast<float>(static_cast<float>(acos(cosSlip)) * static_cast<double>(kRadiansToDegrees) * slipSign);

	const SlVec down = Normalise3(SlVec(m_gravity) * SlVec(-1.0f, -1.0f, -1.0f, -1.0f));
	const SlVec carSide(m_shapeTransform.row[0]);
	const SlVec flatSide = Normalise3(carSide - SlVec::Splat(Dot3(down, carSide).X()) * down);
	const SlVec trackUp(m_trackUp);
	const SlVec flatUp = Normalise3(trackUp - SlVec::Splat(Dot3(flatSide, trackUp).X()) * flatSide);
	const SlVec carForward(m_shapeTransform.row[2]);
	const SlVec flatForward = Normalise3(carForward - SlVec::Splat(Dot3(down, carForward).X()) * down);
	const float cosRoll = (Dot3(flatUp, down).X() < -1.0f ? -1.0f : (Dot3(flatUp, down).X() > 1.0f ? 1.0f : Dot3(flatUp, down).X()));
	m_rollAngle = static_cast<float>(static_cast<float>(acos(cosRoll)) * static_cast<double>(kRadiansToDegrees));
	const float rollSign = Dot3(flatForward, flatUp).X() < 0.0f ? -1.0f : 1.0f;
	m_rollAngle = m_rollAngle * -rollSign;
}

namespace
{}

// RayCalcWheelAndSuspension: the wheels grip twice as hard while powersliding or drifting, their
// slide grip the slide's severity (or the drift angle over ten degrees), none below 2 mph. In low
// detail one ray is cast down from the car; in full detail a rolling road's rays hit its ground
// plane (the wheel setup's ground materials), otherwise the ray group casts. Each suspension takes
// its ray's first hit; touching wheels count as driving and add their ground's velocities. With
// no wheel touching the air height is a quarter of 20 plus the suspensions' compressions, the
// ground's up the contacting suspensions' normals (else the track's); otherwise (optionally a
// wheel off the ground takes the last surface) the ground's up is the wheels' normals and the
// ground velocities are averaged. With no ground material a ray is cast down from the car: a hit
// on the ground materials gives the ground's up, the air height and a moving body's velocities at
// the hit. The track's up eases towards the ground's; the velocity changes are against the ground.
void CarPhysics::RayCalcWheelAndSuspension(float dt)
{
	using namespace SlSimdMath;
	m_airTime = 0.0f;
	SlVector4 groundUp;
	groundUp = m_trackUp;
	m_driveState = 0;
	m_groundMaterial = 0;
	m_groundVelocity = g_SlVector4_Zero;
	m_groundAngularVelocity = g_SlVector4_Zero;
	unsigned int wheelFlags = 0;
	if (m_pDriveLine->m_wheelAids != 0)
	{
		wheelFlags = 1;
	}
	float gripScale = 1.0f;
	float slideGrip = 0.0f;
	const CarArcadeDrift* const drift = m_pArcadeDrift;
	if ((drift->m_state >= 2 && drift->m_state <= 4) || m_pPowerslide->m_slideAmount > 0.0f)
	{
		gripScale = 2.0f;
		if (m_pPowerslide->m_slideAmount > 0.0f)
		{
			slideGrip = m_pPowerslide->m_severity;
		}
		else if (drift->m_state >= 2 && drift->m_state <= 4)
		{
			slideGrip = fabsf(drift->m_driftAngle) / static_cast<double>(0.17453292f) < 0.0f ? 0.0f
				: (fabsf(drift->m_driftAngle) / 0.17453292f > 1.0f ? 1.0f : fabsf(drift->m_driftAngle) / 0.17453292f);
		}
		const float speed = m_velocityChangeLength;
		const float mph = static_cast<float>(speed * static_cast<double>(2.2367573f));
		if (mph < 2.0f)
		{
			slideGrip = 0.0f;
		}
	}
	const SlCollisionRayCastResult* lowDetailResult = 0;
	if (m_mode != 0)
	{
		SlVec up(groundUp);
		if ((m_lastGroundMaterial & m_pSetup->m_general.m_trackGravityMaterials) == 0)
		{
			up = SlVec(g_SlVector4_YAxis);
		}
		SlVector4 start;
		(SlVec(m_shapeTransform.row[3]) + SlVec::Splat(1.0f) * up).Store(start);
		SlVector4 direction;
		(SlVec::Splat(-20.0f) * up).Store(direction);
		if (RayCastInternal(start, direction, m_pSetup->m_general.m_rayCollisionFlags, m_pSetup->m_general.m_groundMaterial) != 0)
		{
			lowDetailResult = m_ray.m_pResults;
		}
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		m_pSuspensions[i]->PreCalcExtension(m_mode);
		m_pWheels[i]->m_contactFlags = wheelFlags;
		m_pWheels[i]->m_gripScale = gripScale;
		m_pWheels[i]->m_surfaceAssumed = 0;
		m_pWheels[i]->m_slideGrip = slideGrip;
	}
	if (m_mode == 0)
	{
		if (m_onRollingRoad != 0)
		{
			m_rayGroup.ClearCachedTris();
			SlCollShapePlane ground(g_SlVector4_YAxis);
			for (unsigned int i = 0; i < m_rayGroup.m_rays.m_count; ++i)
			{
				InternalRay& ray = m_rayGroup.m_rays.m_pData[i];
				float fraction = 0.0f;
				SlVector4 end;
				(SlVec(ray.m_start) + SlVec(ray.m_direction)).Store(end);
				SlVector4 point;
				if (ground.TestLineIntersection(ray.m_start, end, point, fraction) != 0)
				{
					const unsigned int material = m_pSetup->m_wheels[0].m_suspension.m_groundMaterials;
					SlCollisionRayCastResult* const result = ray.GetRayResultFillIn(fraction);
					const float distance = fraction;
					result->m_point = point;
					result->m_normal = g_SlVector4_YAxis;
					Normalise3(SlVec(result->m_normal)).Store(result->m_normal);
					result->m_distance = distance;
					result->m_material[0] = material;
					result->m_material[1] = 0;
					result->m_sapHandle = SlCollShape::kNoSAPHandle;
					result->m_material[2] = 0;
					result->m_material[3] = 0;
					result->m_pObject = 0;
					result->m_onTriangle = 0;
					result->m_hit = distance != 1000000.0;
				}
			}
		}
		else
		{
			m_rayGroup.ExecuteAllRayCasts(m_pSetup->m_general.m_rayCollisionFlags, this, 0);
		}
	}
	unsigned int lastSurface = 0;
	for (unsigned int i = 0; i < 4; ++i)
	{
		CarSuspension* const suspension = m_pSuspensions[i];
		const SlCollisionRayCastResult* result = lowDetailResult;
		if (m_mode == 0)
		{
			const InternalRay& ray = suspension->m_pRayGroup->m_rays.m_pData[suspension->m_rayIndex];
			if (ray.m_numHits != 0)
			{
				result = ray.m_pResults;
			}
		}
		suspension->PostCalcExtension(m_mode, result);
		m_pSuspensions[i]->CalculateContact(dt);
		if (m_pWheels[i]->m_surface != 0)
		{
			++m_driveState;
			(SlVec(m_pWheels[i]->m_groundVelocity) + SlVec(m_groundVelocity)).Store(m_groundVelocity);
			lastSurface = m_pWheels[i]->m_surface;
			(SlVec(m_pWheels[i]->m_groundAngularVelocity) + SlVec(m_groundAngularVelocity)).Store(m_groundAngularVelocity);
		}
	}
	CalculateOnEdgeOfTrack();
	if (m_driveState == 0)
	{
		m_airTime = 20.0f;
		unsigned int touching = 0;
		SlVec up(groundUp);
		for (unsigned int i = 0; i < 4; ++i)
		{
			const CarSuspension* const suspension = m_pSuspensions[i];
			if (suspension->m_inContact != 0)
			{
				up = up + SlVec(m_pWheels[i]->m_up);
				++touching;
			}
			m_airTime = suspension->m_groundGap + m_airTime;
			m_groundMaterial |= m_pWheels[i]->m_surface;
		}
		if (touching == 0)
		{
			groundUp = m_trackUp;
		}
		else
		{
			Normalise3(up).Store(groundUp);
		}
		m_airTime = static_cast<float>(m_airTime * 0.25);
	}
	else
	{
		if (m_pSetup->m_general.m_mBWheelForceStabiliser != 0)
		{
			if (m_pWheels[0]->m_surface == 0)
			{
				m_pWheels[0]->m_surface = lastSurface;
				m_pWheels[0]->m_surfaceAssumed = 1;
			}
			m_groundMaterial |= m_pWheels[0]->m_surface;
			if (m_pWheels[1]->m_surface == 0)
			{
				m_pWheels[1]->m_surface = lastSurface;
				m_pWheels[1]->m_surfaceAssumed = 1;
			}
			m_groundMaterial |= m_pWheels[1]->m_surface;
			if (m_pWheels[2]->m_surface == 0)
			{
				m_pWheels[2]->m_surface = lastSurface;
				m_pWheels[2]->m_surfaceAssumed = 1;
			}
			m_groundMaterial |= m_pWheels[2]->m_surface;
			if (m_pWheels[3]->m_surface == 0)
			{
				m_pWheels[3]->m_surface = lastSurface;
				m_pWheels[3]->m_surfaceAssumed = 1;
			}
			m_groundMaterial |= m_pWheels[3]->m_surface;
		}
		SlVec up(groundUp);
		for (unsigned int i = 0; i < 4; ++i)
		{
			up = up + SlVec(m_pWheels[i]->m_up);
		}
		Normalise3(up).Store(groundUp);
		const float scale = 1.0f / static_cast<float>(m_driveState);
		(SlVec(m_groundVelocity) * SlVec::Splat(scale)).Store(m_groundVelocity);
		(SlVec::Splat(scale) * SlVec(m_groundAngularVelocity)).Store(m_groundAngularVelocity);
	}
	if (m_groundMaterial != 0)
	{
		m_lastGroundMaterial = m_groundMaterial;
	}
	else
	{
		SlVector4 direction;
		if ((m_lastGroundMaterial & m_pSetup->m_general.m_trackGravityMaterials) == 0)
		{
			(SlVec::Splat(-20.0f) * SlVec(g_SlVector4_YAxis)).Store(direction);
		}
		else
		{
			(SlVec::Splat(-20.0f) * SlVec(groundUp)).Store(direction);
		}
		if (RayCastInternal(m_shapeTransform.row[3], direction, m_pSetup->m_general.m_rayCollisionFlags, m_pSetup->m_general.m_groundMaterial) != 0 &&
			(m_pSetup->m_wheels[0].m_suspension.m_groundMaterials & m_ray.m_pResults->m_material[0]) != 0)
		{
			const SlCollisionRayCastResult* const hit = m_ray.m_pResults;
			groundUp = hit->m_normal;
			m_airTime = hit->m_distance * Sqrt(LengthSq3(SlVec(direction))).X();
			if (hit->m_pObject != 0)
			{
				const SlBody* const body = hit->m_pObject->GetAsPhysicsBody();
				if (body != 0)
				{
					Cross3(SlVec(body->m_velocity.m_angular), SlVec(m_ray.m_pResults->m_point) - SlVec(body->m_shapeTransform.row[3])).Store(m_groundVelocity);
					(SlVec(body->m_velocity.m_linear) + SlVec(m_groundVelocity)).Store(m_groundVelocity);
					m_groundAngularVelocity = body->m_velocity.m_angular;
				}
			}
		}
	}
	(SlVec::Splat(static_cast<float>(dt * 10.0)) * (SlVec(groundUp) - SlVec(m_trackUp)) + SlVec(m_trackUp)).Store(m_trackUp);
	Normalise3(SlVec(m_trackUp)).Store(m_trackUp);
	(SlVec(m_velocity.m_linear) - SlVec(m_groundVelocity)).Store(m_velocityChange);
	(SlVec(m_velocity.m_angular) - SlVec(m_groundAngularVelocity)).Store(m_angularVelocityChange);
}

void CarPhysics::UpdateLowLOD()
{
	using namespace SlSimdMath;
	const int upright = m_barrelRoll.m_rotation.row[1].Y() < 0.0f ? 0 : 1;
	int wheelForces = upright;
	const CarArcadeDrift* const drift = m_pArcadeDrift;
	if (drift->m_state >= 2 && drift->m_state <= 4)
	{
		wheelForces = 0;
	}
	if (wheelForces == 0 && upright == 0)
	{
		return;
	}
	if ((m_groundMaterial & m_pSetup->m_general.m_groundMaterial) == 0)
	{
		return;
	}
	const SlVec up(m_trackUp);
	const SlVec ahead = Normalise3(Cross3(SlVec(m_shapeTransform.row[0]), up));
	const SlVec side = Normalise3(Cross3(up, ahead));
	const SlVec forward = Normalise3(Cross3(side, up));
	SlVector4 sideAxis;
	side.Store(sideAxis);
	SlVector4 forwardAxis;
	forward.Store(forwardAxis);
	const float speed = Dot3(SlVec(m_velocityChange), forward).X();
	if (!(static_cast<float>(m_driveState) > 0.0f))
	{
		return;
	}
	if (upright != 0)
	{
		const CarControls* const controls = m_pControls;
		float throttle = controls->m_throttleAssist < controls->m_throttleAxis ? controls->m_throttleAxis : controls->m_throttleAssist;
		float brake = controls->m_brakeAxis;
		if (speed < 0.0f)
		{
			const float swap = throttle;
			throttle = brake;
			brake = swap;
		}
		if (0.0f < throttle)
		{
			const float topSpeed = static_cast<float>(m_pSetup->m_aerodynamics.m_mFTerminalVelocityMph * static_cast<double>(0.44707575f) * m_pAerodynamics->m_topSpeedMul);
			if (topSpeed > speed)
			{
				const CarRollingRoad* const road = m_pRollingRoad;
				const float limit = road->m_forceLimitCurve.GetValue(fabsf(speed));
				float force = road->m_driveForceCurve.GetValue(speed) * m_pDriveLine->m_pEngine->m_boostTorqueScale;
				if (limit < force)
				{
					force = limit;
				}
				if (speed < 0.0f)
				{
					float inverseRatio = 1.0f;
					const float ratio = m_pDriveLine->m_pDifferential->m_ratio;
					if (ratio != 0.0f)
					{
						inverseRatio = 1.0f / ratio;
					}
					const CarGearbox* const gearbox = m_pDriveLine->m_pGearbox;
					const float reverseTop = gearbox->m_topRotations[0] / gearbox->m_finalRatios[0];
					const float reverseSpeed = reverseTop * m_averageWheelRadius * inverseRatio;
					if (reverseSpeed > speed)
					{
						force = 0.0f;
					}
				}
				if (force != 0.0f)
				{
					const float sign = speed < 0.0f ? -1.0f : 1.0f;
					SlVector4 push;
					(SlVec::Splat(force * throttle * sign) * SlVec(forwardAxis)).Store(push);
					AddWorldForce(push);
				}
			}
		}
		else if (brake > 0.0f)
		{
			float brakeForce = 0.0f;
			if (m_pWheels[0]->m_surface != 0)
			{
				const float wheelBrake = m_pSetup->m_wheels[0].m_mFBrakeTorque / m_pSetup->m_wheels[0].m_mFWheelRadiusGraphical;
				brakeForce = wheelBrake + brakeForce;
			}
			if (m_pWheels[1]->m_surface != 0)
			{
				const float wheelBrake = m_pSetup->m_wheels[1].m_mFBrakeTorque / m_pSetup->m_wheels[1].m_mFWheelRadiusGraphical;
				brakeForce = wheelBrake + brakeForce;
			}
			if (m_pWheels[2]->m_surface != 0)
			{
				const float wheelBrake = m_pSetup->m_wheels[2].m_mFBrakeTorque / m_pSetup->m_wheels[2].m_mFWheelRadiusGraphical;
				brakeForce = wheelBrake + brakeForce;
			}
			if (m_pWheels[3]->m_surface != 0)
			{
				const float wheelBrake = m_pSetup->m_wheels[3].m_mFBrakeTorque / m_pSetup->m_wheels[3].m_mFWheelRadiusGraphical;
				brakeForce = wheelBrake + brakeForce;
			}
			const float sign = speed < 0.0f ? -1.0f : 1.0f;
			const float force = -brakeForce * brake * sign;
			if (IsDynamic())
			{
				(SlVec::Splat(force) * SlVec(forwardAxis) + SlVec(m_force)).Store(m_force);
			}
		}
		else
		{
			const float drag = static_cast<float>(m_pRollingRoad->m_driveForceCurve.GetValue(fabsf(speed)) * 0.25);
			const float sign = speed < 0.0f ? -1.0f : 1.0f;
			SlVector4 push;
			(SlVec::Splat(-drag * sign) * SlVec(forwardAxis)).Store(push);
			AddWorldForce(push);
		}
	}
	if (wheelForces == 0)
	{
		return;
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		const CarWheel* const wheel = m_pWheels[i];
		if (wheel->m_surface == 0)
		{
			continue;
		}
		SlVector4 axis;
		SlVec wheelForward(forwardAxis);
		if (wheel->m_angle != 0.0f)
		{
			const float s = static_cast<float>(sin(wheel->m_angle));
			const float c = static_cast<float>(cos(wheel->m_angle));
			const SlVec local = Normalise3(SlVec(c, -s, 0.0f, 0.0f));
			const SlVec world = SplatY(local) * SlVec(m_shapeTransform.row[1]) + SplatX(local) * SlVec(m_shapeTransform.row[0]) + SplatZ(local) * SlVec(m_shapeTransform.row[2]);
			const SlVec normal(wheel->m_up);
			const SlVec flat = Normalise3(world - SlVec::Splat(Dot3(world, normal).X()) * normal);
			flat.Store(axis);
			wheelForward = Normalise3(Cross3(flat, normal));
		}
		else
		{
			axis = sideAxis;
		}
		SlVector4 arm;
		(SlVec(wheel->m_contactPoint) - SlVec(m_shapeTransform.row[3])).Store(arm);
		SlVec velocity = Cross3(SlVec(m_velocity.m_angular), SlVec(arm)) + SlVec(m_velocity.m_linear) - SlVec(wheel->m_groundVelocity);
		velocity = velocity - SlVec::Splat(Dot3(velocity, SlVec(wheel->m_up)).X()) * SlVec(wheel->m_up);
		const float lateral = Dot3(velocity, SlVec(axis)).X();
		float cosSlip = Dot3(Normalise3(velocity), wheelForward).X();
		cosSlip = cosSlip < -1.0f ? -1.0f : (cosSlip > 1.0f ? 1.0f : cosSlip);
		float slip = static_cast<float>(acos(cosSlip));
		if (slip < -static_cast<double>(kHalfPi))
		{
			slip = static_cast<float>(slip + static_cast<double>(kPi));
		}
		else if (slip > static_cast<double>(kHalfPi))
		{
			slip = static_cast<float>(slip - static_cast<double>(kPi));
		}
		const float lateralSign = lateral < 0.0f ? -1.0f : 1.0f;
		const float signedSlip = fabsf(slip) * -lateralSign;
		const float slipSign = signedSlip < 0.0f ? -1.0f : 1.0f;
		float force = m_pSetup->m_tyres[i < 2 ? 0 : 1].m_slipAngleCurve.GetValue(fabsf(signedSlip)) * slipSign;
		const float grip = m_pSetup->m_wheels[i].m_mFSideFrictionMul * wheel->m_frictionScale;
		force = force * grip * wheel->m_load;
		const float sliding = fabsf(lateral);
		if (sliding < 1.0f)
		{
			force = sliding * force;
		}
		(SlVec(arm) - SlVec::Splat(Dot3(SlVec(arm), SlVec(wheel->m_up)).X()) * SlVec(wheel->m_up)).Store(arm);
		SlVector4 push;
		(SlVec::Splat(force) * SlVec(axis)).Store(push);
		AddWorldForce(push, arm);
	}
}

// The velocity on top of the ground's: the change is kept, the body's velocity becomes the ground's
// plus the change, and a resting body that is not practically still wakes.

void CarPhysics::SetLinearVelocityChange(const SlSimdMath::SlVector4& change)
{
	using namespace SlSimdMath;
	const SlVec value = SlVec(change);
	value.Store(m_velocityChange);
	SetLinearVelocity(SlSimdMath::SlVector4(SlVec(m_groundVelocity) + value));
	m_velocityChangeLength = Sqrt(LengthSq3(SlVec(m_velocityChange))).X();
	m_speed = Sqrt(LengthSq3(SlVec(m_velocity.m_linear))).X();
}

void CarPhysics::SetAngularVelocityChange(const SlSimdMath::SlVector4& change)
{
	using namespace SlSimdMath;
	const SlVec value = SlVec(change);
	value.Store(m_angularVelocityChange);
	SetAngularVelocity(SlSimdMath::SlVector4(SlVec(m_groundAngularVelocity) + value));
}

void CarPhysics::PostPhysics(float dt)
{
	m_pPowerslide->m_timeSinceCollision += dt;
	m_pArcadeDrift->m_timeSinceCollision += dt;
}
