// Reset() (in the constructor and CarPhysics::ResetCar).
// The car's air: a drag force against the velocity, from the drag curve at the (scaled) top speed
// times the speed ratio raised to the extra acceleration rate, plus a steep over-speed drag above
// the top speed; and a downforce at the front and the rear (each a curve of the forward speed,
// built from the setup for the top speed), applied at its point when the setup says so, or as one
// simple force along the car's up (instead of the drag) in the simple mode.
#include "SlMemory/Common/SlMemory.h"
#include "CarAerodynamics.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include <malloc.h>
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const double kMpsToMph = 2.2367573f;
	const double kGravity = -9.81f;
	const unsigned int kCurveSamples = 20;
}

CarAerodynamics::CarAerodynamics(SlBody& body)
	: m_pSetup(0), m_pBody(&body), m_topSpeed(0.0f)
{
	Reset();
}

CarAerodynamics::~CarAerodynamics()
{
	m_pBody = 0;
	m_pSetup = 0;
}

// no simple downforce, the multipliers 1, no drag
void CarAerodynamics::Reset()
{
	m_useSimpleDownforce = 0;
	m_topSpeedMul = 1.0f;
	m_dragScale = 1.0f;
	m_dragMul = 1.0f;
	m_dragForce = g_SlVector4_Zero;
}

// the downforce points (local: x 0, the setup's height and length) and, for a top speed, the curves
void CarAerodynamics::UpdateSetup(float topSpeed)
{
	using SlSimdMath::SlVec;
	m_topSpeed = topSpeed;
	const CarAerodynamicsSetup* const setup = m_pSetup;
	SlVec(0.0f, setup->m_frontDownforce.m_mFForceYPos, setup->m_frontDownforce.m_mFForceZPos, 1.0f).Store(m_frontForcePosition);
	SlVec(0.0f, setup->m_rearDownforce.m_mFForceYPos, setup->m_rearDownforce.m_mFForceZPos, 1.0f).Store(m_rearForcePosition);
	if (!(topSpeed <= 0.0f))
	{
		GenerateDownforceCurve(m_frontDownforceCurve, setup->m_frontDownforce, topSpeed);
	}
	const float rearTopSpeed = m_topSpeed;
	if (!(rearTopSpeed <= 0.0f))
	{
		GenerateDownforceCurve(m_rearDownforceCurve, m_pSetup->m_rearDownforce, rearTopSpeed);
	}
}

// the downforce over 0..top speed (mph) in 20 samples: the weight multiplier (above 1) at the given
// speed, along the speed ratio raised to the aerodynamic coefficient
void CarAerodynamics::GenerateDownforceCurve(SlCoreDataCurve& curve, const CarAerodynamicsDownforceSetup& setup, float topSpeed)
{
	curve.Reserve(kCurveSamples);
	float ratio = static_cast<float>(setup.m_mFSpeedForWeightMulMph * static_cast<double>(kMphToMetresPerSecond));
	const float extra = setup.m_mFWeightMulAtSpeed - 1.0f;
	const float weightMul = extra > 0.0f ? extra : 0.0f;
	const double weight = weightMul;
	ratio = ratio / topSpeed;
	const float scale = static_cast<float>(weight / SlPowf(ratio, setup.m_mFAerodynamicCoeff));
	const int count = static_cast<int>(curve.m_capacity);
	float* const samples = static_cast<float*>(_alloca(count * sizeof(float)));
	const float step = 1.0f / static_cast<float>(count - 1);
	float x = 0.0f;
	for (int i = 0; i < count; ++i)
	{
		samples[i] = SlPowf(x, setup.m_mFAerodynamicCoeff) * scale;
		x = x + step;
	}
	curve.Initialise(count, samples);
	// the x range 0..top speed (mph), SetXLimits inline
	const float maximum = static_cast<float>(topSpeed * kMpsToMph);
	curve.m_fXMax = maximum;
	curve.m_fXMin = 0.0f;
	const float xStep = (maximum - 0.0f) / static_cast<float>(curve.m_count - 1);
	curve.m_fXStep = xStep;
	curve.m_fInvXStep = 1.0f / xStep;
	curve.m_fYScale = 1.0f;
}

// the drag at a speed (mph): the curve at the top speed (the setup's, scaled, at least 1) times the
// speed ratio raised to the extra acceleration rate (mirrored when the rate is negative); above
// both top speeds the ratio is 1 and the over-speed drag is added
// whether the aerodynamics apply the axle's downforce as a force (otherwise the weight transfer adds it to the wheel
// loads); in line in CarWeightTransfer across objects (/GL)
unsigned int CarAerodynamics::GetApplyingFrontDownforce() const
{
	return m_pSetup->m_frontDownforce.m_mBApplyForce;
}

unsigned int CarAerodynamics::GetApplyingRearDownforce() const
{
	return m_pSetup->m_rearDownforce.m_mBApplyForce;
}

float CarAerodynamics::CalculateDrag(float speed) const
{
	float drag = 0.0f;
	const CarAerodynamicsSetup* const setup = m_pSetup;
	const float speedMps = static_cast<float>(speed * static_cast<double>(kMphToMetresPerSecond));
	float topSpeed = static_cast<float>(static_cast<double>(kMphToMetresPerSecond) * setup->m_mFTerminalVelocityMph * m_topSpeedMul);
	if (topSpeed < 1.0)
	{
		topSpeed = 1.0f;
	}
	else if (!(topSpeed > 0.0f))
	{
		return drag;
	}
	const float atTop = m_dragCurve.GetValue(topSpeed);
	float ratio = fabsf(speedMps / topSpeed);
	float overSpeed = 0.0f;
	if (1.0f < ratio && m_topSpeed > topSpeed)
	{
		overSpeed = static_cast<float>(pow(static_cast<double>(SlUnitRatio(speedMps, topSpeed, m_topSpeed)), static_cast<double>(setup->m_mFOverSpeedDragPower))) * setup->m_mFOverSpeedDrag * m_pBody->m_mass;
		ratio = 1.0f;
	}
	float shaped = static_cast<float>(pow(ratio, fabsf(setup->m_mFExtraAccelerationRate)));
	if (setup->m_mFExtraAccelerationRate < 0.0f)
	{
		shaped = ratio + (ratio - shaped);
	}
	return shaped * atTop + overSpeed;
}

// the downforce amounts not applied at their points, times the body's gravity force
float CarAerodynamics::CalculateDownforce() const
{
	const float front = m_pSetup->m_frontDownforce.m_mBApplyForce != 0 ? 0.0f : m_frontDownforce;
	const float rear = m_pSetup->m_rearDownforce.m_mBApplyForce != 0 ? 0.0f : m_rearDownforce;
	const SlBody* const body = m_pBody;
	const float gravityScale = body->m_pManager != 0 ? body->m_pManager->m_gravityScale : 1.0f;
	const float gravity = static_cast<float>(body->m_inverseMassScale * kGravity * gravityScale);
	return gravity * (rear + front);
}

// moving: the drag against the velocity (unless simple), and the downforce amounts from the
// forward speed (mph) times the mass
void CarAerodynamics::CalcForces()
{
	using namespace SlSimdMath;
	m_frontDownforce = 0.0f;
	SlVec::Zero().Store(m_dragForce);
	SlVec::Zero().Store(m_simpleDownforce);
	m_rearDownforce = 0.0f;
	SlVec::Zero().Store(m_frontForce);
	SlVec::Zero().Store(m_rearForce);
	const SlBody* const body = m_pBody;
	if (!(Dot3(SlVec(body->m_velocity.m_linear), SlVec(body->m_velocity.m_linear)).X() > 0.0f))
	{
		return;
	}
	if (m_useSimpleDownforce == 0)
	{
		const SlVec velocity(body->m_velocity.m_linear);
		const SlVec lengthSq = Dot3(velocity, velocity);
		const SlVec inverse = SplatX(InvLength(lengthSq));
		const float speed = (lengthSq * inverse).X();
		const float drag = CalculateDrag(static_cast<float>(speed * kMpsToMph)) * m_dragScale * m_dragMul;
		(SlVec::Splat(-drag) * (inverse * velocity)).Store(m_dragForce);
	}
	const float forward = static_cast<float>(InverseRotate(SlVec(body->m_velocity.m_linear), body->m_shapeTransform).Z() * kMpsToMph);
	m_frontDownforce = m_frontDownforceCurve.GetValue(forward) * body->m_mass;
	m_rearDownforce = m_rearDownforceCurve.GetValue(forward) * body->m_mass;
}

// the simple downforce along the car's up (simple mode), the drag and it added to the body's force
// (unless static), then each downforce applied at its point
void CarAerodynamics::ApplyForces()
{
	using namespace SlSimdMath;
	if (m_useSimpleDownforce != 0)
	{
		(SlVec::Splat(CalculateDownforce()) * SlVec(m_pBody->m_shapeTransform.row[1])).Store(m_simpleDownforce);
	}
	SlBody* body = m_pBody;
	if (body->IsDynamic())
	{
		(SlVec(m_simpleDownforce) + SlVec(m_dragForce) + SlVec(body->m_force)).Store(body->m_force);
	}
	if (m_pSetup->m_frontDownforce.m_mBApplyForce != 0)
	{
		body = m_pBody;
		const float gravityScale = body->m_pManager != 0 ? body->m_pManager->m_gravityScale : 1.0f;
		const float gravity = static_cast<float>(body->m_inverseMassScale * kGravity * gravityScale);
		const float force = gravity * m_frontDownforce;
		(SlVec::Splat(force) * SlVec(body->m_shapeTransform.row[1])).Store(m_frontForce);
		SlVector4 position;
		TransformNormal(SlVec(m_frontForcePosition), body->m_shapeTransform).Store(position);
		body->AddWorldForce(m_frontForce, position);
	}
	if (m_pSetup->m_rearDownforce.m_mBApplyForce != 0)
	{
		body = m_pBody;
		const float gravityScale = body->m_pManager != 0 ? body->m_pManager->m_gravityScale : 1.0f;
		const float gravity = static_cast<float>(body->m_inverseMassScale * kGravity * gravityScale);
		const float force = gravity * m_rearDownforce;
		(SlVec::Splat(force) * SlVec(body->m_shapeTransform.row[1])).Store(m_rearForce);
		SlVector4 position;
		TransformNormal(SlVec(m_rearForcePosition), body->m_shapeTransform).Store(position);
		body->AddWorldForce(m_rearForce, position);
	}
}
