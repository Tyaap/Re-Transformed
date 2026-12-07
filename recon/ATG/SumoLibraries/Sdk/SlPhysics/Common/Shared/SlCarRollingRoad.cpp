// The rolling road measures the car: put at the origin and driven at full throttle with no drag
// at the physics' own steps (for at most the given seconds at six times the frame rate), the
// wheels' mean forward force and the rear wheels' mean force limit per speed band
// up to the top speed, until the top gear is on the limiter, the gears run out or the car stops
// gaining speed for a second; the drive force curve becomes the aerodynamic drag curve. Then
// braking with drag from the top speed, the stopping distance per speed. The plane it puts
// the car on has bounds without end (centre 0, half size 3.4e37 on each axis) whatever its matrix.
#include "SlPhysics/Common/Car/CarAerodynamics.h"
#include "SlPhysics/Common/Car/CarDifferential.h"
#include "SlPhysics/Common/Car/CarDriveLine.h"
#include "SlPhysics/Common/Car/SlCarSetup.h"
#include "SlPhysics/Common/Car/CarEngine.h"
#include "SlPhysics/Common/Car/CarGearbox.h"
#include "CarPhysics.h"
#include "SlPhysics/Common/Shared/SlCarRollingRoad.h"
#include "CarWeightTransfer.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlCoreDataCurve.h"
#include "SlBodyTimeStepClass.h"
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include <malloc.h>
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlPhysics/Common/Car/SlCarControls.h"

class half;

float g_CarRollingRoad_MaxTime = 59.999996f;                           // 0x00BC1CF4 (60 seconds)

namespace
{
	const float kFrameTime = 0.016666668f;
	const unsigned int kCurveSamples = 25;
}

CarRollingRoad::CarRollingRoad(CarPhysics& car)
	: m_pCar(&car)
{
	m_calculated = 0;
}

// the four curves are destroyed as members
CarRollingRoad::~CarRollingRoad()
{
}

// the car is measured, then put back as it was (reset, with its transform and velocities)
void CarRollingRoad::UpdateSetup()
{
	using namespace SlSimdMath;
	CarPhysics* car = m_pCar;
	const SlVector4 linearVelocity = car->m_velocity.m_linear;
	const SlVector4 angularVelocity = car->m_velocity.m_angular;
	const SlMatrix4 transform = car->m_worldTransform;
	DoRollingRoad();
	m_calculated = 1;
	m_pCar->Reset();
	m_pCar->SetWorldTransform(transform);
	m_pCar->SetLinearVelocity(linearVelocity);
	m_pCar->SetAngularVelocity(angularVelocity);
	m_pCar->SetDriveLineToMatchSpeed();
	car = m_pCar;
	(SlVec(car->m_velocity.m_linear) - SlVec(car->m_groundVelocity)).Store(car->m_velocityChange);
	(SlVec(car->m_velocity.m_angular) - SlVec(car->m_groundAngularVelocity)).Store(car->m_angularVelocityChange);
}

void CarRollingRoad::DoRollingRoad()
{
	using namespace SlSimdMath;
	m_driveForceCurve.Reserve(kCurveSamples);
	m_forceLimitCurve.Reserve(kCurveSamples);
	m_brakeDistanceCurve.Reserve(kCurveSamples);
	m_curve84.Reserve(kCurveSamples);
	m_pCar->m_onRollingRoad = 1;
	m_pCar->SetWorldTransform(g_SlMatrix4_Identity);
	m_pCar->ValidateResetPosition(1, 0xFFFFFFFF);
	m_pCar->m_onRollingRoad = 1;
	SlBodyTimeStep step;
	step.m_timeStep = static_cast<float>(static_cast<double>(kFrameTime) / m_pCar->m_integrationSubSteps);
	step.m_inverseTimeStep = 1.0f / step.m_timeStep;
	m_pCar->m_pControls->Reset();
	m_pCar->m_pControls->m_boost = 0.0f;
	m_pCar->m_pControls->m_throttleTarget = 1.0f;
	m_pCar->m_pControls->m_throttleAxis = 1.0f;
	m_pCar->m_pWeightTransfer->m_useRestWeights = 1;

	// one frame to settle
	m_pCar->PrePhysics(kFrameTime);
	m_pCar->ApplyAllExternalForces(step);
	m_pCar->ClearForces();
	m_pCar->PostPhysics(kFrameTime);

	const float topSpeed = m_pCar->GetSpeedMaxMps();
	const int numGears = static_cast<int>(m_pCar->m_pDriveLine->m_pGearbox->m_pSetup->m_mUNumGears);
	const int forceCapacity = static_cast<int>(m_driveForceCurve.m_capacity);
	int forceCount = 0;
	float* const driveForces = static_cast<float*>(_alloca(forceCapacity * sizeof(float)));
	float* const forceLimits = static_cast<float*>(_alloca(forceCapacity * sizeof(float)));
	const float speedStep = topSpeed / forceCapacity;
	const int distanceCapacity = static_cast<int>(m_brakeDistanceCurve.m_capacity);
	unsigned int samples = 0;
	float forceSum = 0.0f;
	float limitSum = 0.0f;
	float nextSpeed = speedStep;
	float* const distances = static_cast<float*>(_alloca(distanceCapacity * sizeof(float)));
	distances[0] = 0.0f;
	const float distanceStep = topSpeed / (distanceCapacity - 1);
	int distanceCount = 1;
	unsigned int done = 0;
	int accelerating = 1;
	float distance = 0.0f;
	float stuckTime = 0.0f;
	float bestSpeed = 0.0f;
	float speedLeft = distanceStep;
	const unsigned int frames = static_cast<unsigned int>(g_CarRollingRoad_MaxTime * 60.0f * 6.0f);
	for (unsigned int frame = 0; frame < frames; ++frame)
	{
		if (done != 0)
		{
			break;
		}
		m_pCar->PrePhysics(kFrameTime);
		for (int i = 0; i < m_pCar->m_integrationSubSteps; ++i)
		{
			m_pCar->m_pAerodynamics->m_dragScale = accelerating != 0 ? 0.0f : 1.0f;
			CarPhysics* const car = m_pCar;
			const SlVec previousPosition(car->m_shapeTransform.row[3]);
			const float previousSpeed = Dot3(SlVec(car->m_velocity.m_linear), SlVec(car->m_shapeTransform.row[2])).X();
			car->ApplyAllExternalForces(step);
			m_pCar->UpdateVelocity(step.m_timeStep);
			m_pCar->UpdatePosition(step.m_timeStep);
			m_pCar->ClearForces();
			CarPhysics* const moved = m_pCar;
			if (accelerating != 0)
			{
				// accelerating: the mean wheel forces in each speed band
				const float speed = moved->m_speed;
				const CarDriveLine* const driveLine = moved->m_pDriveLine;
				float force = 0.0f;
				for (unsigned int wheel = 0; wheel < 4; ++wheel)
				{
					force += moved->m_pWheels[wheel]->m_forwardForce;
				}
				const CarDifferential* const rear = driveLine->m_pRearDifferential;
				float limit = 0.0f;
				limit += fabsf(rear->m_pWheelA->m_maxForwardForce);
				limit += fabsf(rear->m_pWheelB->m_maxForwardForce);
				if (force > 0.0f)
				{
					++samples;
					forceSum += force;
					limitSum += limit;
				}
				if (nextSpeed < speed)
				{
					forceSum = samples != 0 ? forceSum / samples : 0.0f;
					const float meanLimit = samples != 0 ? limitSum / samples : 0.0f;
					driveForces[forceCount] = forceSum;
					forceLimits[forceCount] = meanLimit;
					samples = 0;
					forceSum = 0.0f;
					++forceCount;
					limitSum = 0.0f;
					nextSpeed += speedStep;
				}
				if (driveLine->m_clutch == 0.0f && speed < bestSpeed)
				{
					stuckTime += step.m_timeStep;
				}
				bool stuck = false;
				if (speed > bestSpeed)
				{
					bestSpeed = speed + 1.0f;
					stuckTime = 0.0f;
				}
				else if (stuckTime > 1.0f)
				{
					stuck = true;
				}
				if (!stuck && forceCount < forceCapacity &&
					(driveLine->m_pGearbox->m_gear < numGears || !(driveLine->m_pEngine->m_limiterTimer > 0.0f)))
				{
					continue;
				}
				// the top speed reached: the curves made, then braking from the top speed
				bestSpeed = speed;
				if (forceCount < forceCapacity && samples != 0)
				{
					forceSum = forceSum / samples;
					limitSum = limitSum / samples;
					++forceCount;
					driveForces[forceCount - 1] = forceSum;
					forceLimits[forceCount - 1] = limitSum;
				}
				m_driveForceCurve.Initialise(forceCount, driveForces);
				m_driveForceCurve.SetXLimits(0.0f, nextSpeed);
				m_driveForceCurve.m_fYScale = 1.0f;
				m_forceLimitCurve.Initialise(forceCount, forceLimits);
				m_forceLimitCurve.SetXLimits(0.0f, nextSpeed);
				m_forceLimitCurve.m_fYScale = 1.0f;
				SlCoreDataCurve& drag = m_pCar->m_pAerodynamics->m_dragCurve;
				drag.Initialise(m_driveForceCurve.m_count, m_driveForceCurve.m_pSamples);
				drag.m_fXMax = m_driveForceCurve.m_fXMax;
				drag.m_fXMin = m_driveForceCurve.m_fXMin;
				drag.m_fYScale = m_driveForceCurve.m_fYScale;
				drag.m_fXStep = m_driveForceCurve.m_fXStep;
				drag.m_fInvXStep = m_driveForceCurve.m_fInvXStep;
				m_pCar->SetSpeedMph(topSpeed * kMetresPerSecondToMph);
				m_pCar->m_pControls->m_throttleTarget = 0.0f;
				m_pCar->m_pControls->m_throttleAxis = 0.0f;
				m_pCar->m_pControls->m_brakeTarget = 1.0f;
				m_pCar->m_pControls->m_brakeAxis = 1.0f;
				accelerating = 0;
			}
			else
			{
				// braking: the distance gone at each speed step down to standing
				const float speed = Dot3(SlVec(moved->m_velocity.m_linear), SlVec(moved->m_shapeTransform.row[2])).X();
				speedLeft -= previousSpeed - speed;
				if (speedLeft <= 0.0f)
				{
					distances[distanceCount] = distance;
					++distanceCount;
					speedLeft = distanceStep;
				}
				const SlVec moveBy = SlVec(moved->m_shapeTransform.row[3]) - previousPosition;
				distance += Sqrt(Dot3(moveBy, moveBy)).X();
				if (speed <= 0.0f)
				{
					if (distanceCount < distanceCapacity)
					{
						distances[distanceCount] = distance;
						++distanceCount;
					}
				}
				else if (distanceCount < distanceCapacity)
				{
					continue;
				}
				// the distance left to stop from each speed, from standing up
				for (int j = 0; j < distanceCount; ++j)
				{
					distances[j] = distance - distances[j];
				}
				const unsigned int half = distanceCount / 2;
				for (unsigned int j = 0; j < half; ++j)
				{
					const float swap = distances[distanceCount - j - 1];
					distances[distanceCount - j - 1] = distances[j];
					distances[j] = swap;
				}
				m_brakeDistanceCurve.Initialise(distanceCount, distances);
				m_brakeDistanceCurve.SetXLimits(0.0f, topSpeed);
				m_brakeDistanceCurve.m_fYScale = 1.0f;
				done = 1;
			}
		}
		m_pCar->PostPhysics(kFrameTime);
	}
}

// 0x0042BD40 folded into SlCollShapeMesh::GetLocalInertia on PC (identical code)
void SlCollShapePlane::GetLocalInertia(float, SlSimdMath::SlVector4& inertia) const
{
	inertia = g_SlVector4_Zero;
}
