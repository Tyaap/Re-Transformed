// The wheels' loads (CarWheel::m_load), by the setup's weight transfer type: 0 the rest weights
// (the body's weight shared over the axles by the centre of mass) plus the axles' downforce, 1 the
// suspensions' forces plus the downforce, smoothed, and otherwise the weights calculated from the
// change of velocity along the car's forward and side axes (clamped to the setup's maximum
// accelerations) at the setup's height and offset, smoothed. With rear stabilising, the trailing
// axle's wheels take at least the leading axle's loads.
#include "SlMemory/Common/SlMemory.h"
#include "CarAerodynamics.h"
#include "SlCarSetupSaveLoad.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlCarSetup.h"
#include "SlCarSuspension.h"
#include "SlPhysics/Common/Shared/CarWeightTransfer.h"
#include "SlCarWheel.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

namespace
{
	// not in the original: the part of the way the loads ease in a step (the setup's share a step, as a rate a second)
	float CarWeightTransfer_Smooth(const CarSetup& setup, float dt)
	{
		return SeTickRate::FractionPerSecond(SeTickRate::RateOfShare(setup.m_weightTransfer.m_mFSuspensionWeightTypeSmooth), dt);
	}
}

void CarWeightTransfer::Reset()
{
	m_previousVelocityChange = m_pCar->m_velocityChange;
	m_smoothedWeights[0] = m_restWeights[0];
	m_smoothedWeights[1] = m_restWeights[1];
	m_smoothedWeights[2] = m_restWeights[2];
	m_smoothedWeights[3] = m_restWeights[3];
	m_useRestWeights = 0;
}

// the axles' distances from the centre of mass, the wheel base and track, and the rest weights
void CarWeightTransfer::UpdateSetup()
{
	CarPhysics* const car = m_pCar;
	const float mass = car->m_mass;
	const float gravityScale = car->m_pManager != 0 ? car->m_pManager->m_gravityScale : 1.0f;
	const float gravity = static_cast<float>(car->m_inverseMassScale * -9.81f * gravityScale);
	m_maxWeight = fabsf(gravity * mass * 2.0f);
	const CarSetup* const setup = car->m_pSetup;
	float axleZ[2];
	float axleX[2];
	for (unsigned int axle = 0; axle < 2; ++axle)
	{
		const SlSimdMath::SlVector4& left = setup->m_wheels[axle * 2].m_suspension.m_mVHardPoint;
		const SlSimdMath::SlVector4& right = setup->m_wheels[axle * 2 + 1].m_suspension.m_mVHardPoint;
		axleZ[axle] = left.Z() + right.Z();
		axleZ[axle] *= 0.5;
		axleX[axle] = left.X() - right.X();
		axleX[axle] *= 0.5;
		m_axleDistance[axle] = fabsf(axleZ[axle] - m_pCar->m_shapeOffset.Z());
	}
	m_wheelBase = fabsf(axleZ[0] - m_pCar->m_shapeOffset.Z()) + fabsf(axleZ[1] - m_pCar->m_shapeOffset.Z());
	m_track = fabsf(axleX[0] - m_pCar->m_shapeOffset.X()) + fabsf(axleX[1] - m_pCar->m_shapeOffset.X());
	m_inverseWheelBase = 1.0f / m_wheelBase;
	const float offset = m_axleDistance[1] - (m_axleDistance[0] + m_axleDistance[1]) * 0.5f;
	for (unsigned int wheel = 0; wheel < 4; ++wheel)
	{
		m_restWeights[wheel] = CalcWeight(wheel, 0.0f, 0.0f, 0.0f, offset, m_pCar->m_mass);
	}
	Reset();
}

void CarWeightTransfer::CalcForces(float inverseTimeStep)
{
	switch (m_pCar->m_pSetup->m_weightTransfer.m_mUWeightTransferType)
	{
	case CarWeightTransferSetup::kWeightTransfer_Rest:
		UpdateRestForces();
		break;
	case CarWeightTransferSetup::kWeightTransfer_Suspension:
		UpdateSuspensionForces();
		break;
	default:
		UpdateCalculatedWeight(inverseTimeStep);
		break;
	}
	CarPhysics* const car = m_pCar;
	if (car->m_pSetup->m_weightTransfer.m_mBWeightRearStabilise != 0)
	{
		CarWheel* const* const wheels = car->m_pWheels;
		if (SlSimdMath::Dot3(SlSimdMath::SlVec(car->m_velocityChange), SlSimdMath::SlVec(car->m_shapeTransform.row[2])).X() < 0.0f)
		{
			// backwards: the front wheels trail
			wheels[0]->m_load = wheels[2]->m_load > wheels[0]->m_load ? wheels[2]->m_load : wheels[0]->m_load;
			wheels[1]->m_load = wheels[3]->m_load > wheels[1]->m_load ? wheels[3]->m_load : wheels[1]->m_load;
		}
		else
		{
			wheels[2]->m_load = wheels[2]->m_load > wheels[0]->m_load ? wheels[2]->m_load : wheels[0]->m_load;
			wheels[3]->m_load = wheels[3]->m_load > wheels[1]->m_load ? wheels[3]->m_load : wheels[1]->m_load;
		}
	}
}

// the rest weights and the downforce
void CarWeightTransfer::UpdateRestForces()
{
	CarPhysics* const car = m_pCar;
	const CarAerodynamics& aero = *car->m_pAerodynamics;
	car->m_pWheels[0]->m_load = m_restWeights[0] + (aero.GetApplyingFrontDownforce() != 0 ? 0.0f : aero.m_frontDownforce);
	car->m_pWheels[1]->m_load = m_restWeights[1] + (aero.GetApplyingFrontDownforce() != 0 ? 0.0f : aero.m_frontDownforce);
	car->m_pWheels[2]->m_load = m_restWeights[2] + (aero.GetApplyingRearDownforce() != 0 ? 0.0f : aero.m_rearDownforce);
	car->m_pWheels[3]->m_load = m_restWeights[3] + (aero.GetApplyingRearDownforce() != 0 ? 0.0f : aero.m_rearDownforce);
}

// the suspensions' (upward) forces plus the downforce, smoothed
void CarWeightTransfer::UpdateSuspensionForces()
{
	if (m_useRestWeights != 0)
	{
		UpdateRestForces();
		return;
	}
	const float smooth = CarWeightTransfer_Smooth(*m_pCar->m_pSetup, SeTickRate::Dt());
	for (unsigned int wheel = 0; wheel < 4; ++wheel)
	{
		const CarAerodynamics& aero = *m_pCar->m_pAerodynamics;
		const float downforce = wheel < 2 ? (aero.GetApplyingFrontDownforce() != 0 ? 0.0f : aero.m_frontDownforce)
			: (aero.GetApplyingRearDownforce() != 0 ? 0.0f : aero.m_rearDownforce);
		const float suspension = m_pCar->m_pSuspensions[wheel]->m_localForce.Y();
		// the load never pulls the wheel: the sum clamped at zero before it rounds
		const float force = suspension + downforce < 0.0f ? 0.0f : suspension + downforce;
		m_smoothedWeights[wheel] = m_smoothedWeights[wheel] * (1.0f - smooth) + force * smooth;
		m_pCar->m_pWheels[wheel]->m_load = m_smoothedWeights[wheel];
	}
}

// the weights from the change of velocity along the forward and side axes, smoothed
void CarWeightTransfer::UpdateCalculatedWeight(float inverseTimeStep)
{
	using namespace SlSimdMath;
	CarPhysics* const car = m_pCar;
	const SlVec current(car->m_velocityChange);
	const SlVec change = current - SlVec(m_previousVelocityChange);
	current.Store(m_previousVelocityChange);
	const SlVec forward(car->m_shapeTransform.row[2]);
	const float along = Dot3(change, forward).X();
	const float sign = along < 0.0f ? -1.0f : 1.0f;
	float longAccel = sign * inverseTimeStep * Sqrt(Dot3Splat(SlVec::Splat(along) * forward, SlVec::Splat(along) * forward)).X();
	const SlVec side(car->m_shapeTransform.row[0]);
	const float across = Dot3(change, side).X();
	float sideSign = 1.0f;
	if (across < 0.0f)
	{
		sideSign = -1.0f;
	}
	float latAccel = sideSign * Sqrt(Dot3Splat(SlVec::Splat(across) * side, SlVec::Splat(across) * side)).X() * inverseTimeStep;
	const float frontMass = fabsf(car->m_pAerodynamics->m_frontDownforce + car->m_mass);
	const float rearMass = fabsf(car->m_pAerodynamics->m_rearDownforce + car->m_mass);
	const CarWeightTransferSetup& setup = car->m_pSetup->m_weightTransfer;
	const float height = setup.m_mFCalcWeightTranferY;
	const float offset = setup.m_mFCalcWeightTranferZ;
	if (m_useRestWeights != 0)
	{
		longAccel = 0.0f;
		latAccel = 0.0f;
	}
	longAccel = -setup.m_mFMaxLongAccel > longAccel ? -setup.m_mFMaxLongAccel : (setup.m_mFMaxLongAccel < longAccel ? setup.m_mFMaxLongAccel : longAccel);
	latAccel = -setup.m_mFMaxLatAccel > latAccel ? -setup.m_mFMaxLatAccel : (setup.m_mFMaxLatAccel < latAccel ? setup.m_mFMaxLatAccel : latAccel);
	car->m_pWheels[2]->m_load = CalcWeight(2, longAccel, latAccel, height, offset, rearMass);
	m_pCar->m_pWheels[3]->m_load = CalcWeight(3, longAccel, latAccel, height, offset, rearMass);
	m_pCar->m_pWheels[0]->m_load = CalcWeight(0, longAccel, latAccel, height, offset, frontMass);
	m_pCar->m_pWheels[1]->m_load = CalcWeight(1, longAccel, latAccel, height, offset, frontMass);
	const float smooth = CarWeightTransfer_Smooth(*m_pCar->m_pSetup, 1.0f / inverseTimeStep);
	for (unsigned int wheel = 0; wheel < 4; ++wheel)
	{
		m_smoothedWeights[wheel] = (1.0f - smooth) * m_smoothedWeights[wheel] + smooth * m_pCar->m_pWheels[wheel]->m_load;
		m_pCar->m_pWheels[wheel]->m_load = m_smoothedWeights[wheel];
	}
}

// one wheel's weight: the axle's share of the body's weight (with the centre of mass moved by the
// offset) moved between the axles by the longitudinal and between the sides by the lateral
// acceleration at the height, clamped to 0 and the maximum weight
float CarWeightTransfer::CalcWeight(unsigned int wheel, float longAccel, float latAccel, float height, float offset, float mass)
{
	const CarPhysics* const car = m_pCar;
	const float gravityScale = car->m_pManager != 0 ? car->m_pManager->m_gravityScale : 1.0f;
	const float gravity = static_cast<float>(car->m_inverseMassScale * -9.81f * gravityScale);
	const float weight = fabsf(gravity * mass);
	const float halfBase = m_wheelBase * 0.5f;
	const float front = halfBase - offset;
	const float rear = offset + halfBase;
	const float halfTrack = m_track * 0.5f;
	const float longTransfer = height * longAccel * mass;
	const float frontAxle = (weight * rear - longTransfer) * 0.5f;
	const float rearAxle = (front * weight + longTransfer) * 0.5f;
	const float latTransfer = height * latAccel * mass / ((halfTrack * front + halfTrack * rear) * weight);
	float result = 0.0f;
	if (wheel == 0)
	{
		result = (m_inverseWheelBase - latTransfer) * frontAxle;
	}
	else if (wheel == 1)
	{
		result = (m_inverseWheelBase + latTransfer) * frontAxle;
	}
	else if (wheel == 2)
	{
		result = (m_inverseWheelBase - latTransfer) * rearAxle;
	}
	else if (wheel == 3)
	{
		result = (m_inverseWheelBase + latTransfer) * rearAxle;
	}
	// only a weight below 0 becomes 0 (a NaN passes), then the maximum
	if (result < 0.0f)
	{
		return 0.0f;
	}
	return m_maxWeight < result ? m_maxWeight : result;
}
