#include "SlPhysicsBody.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SlPhysicsSolverClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlPhysicsRigidBody.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysicsArray.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "SlMaths/Common/SlMatrix4Helpers.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

void SlBody_SetInertia(SlBody* body, const float* inertia);  // 0x0042DC80

namespace
{
	const float kCreep = 0.005f;

	// Not in the original: the damping of a step dt long. The original's 1 - dt * damping (clamped) is for a step
	// of a 60 Hz tick (dt / n, the step's length at 60 Hz); a tick n long takes it to the power n, so the
	// velocity lost each second is the same at every rate.
	float SlBody_StepDamping(float dt, float rate)
	{
		const float n = SeTickRate::N();
		float damping = 1.0f - dt / n * rate;
		if (damping < 0.0f)
		{
			damping = 0.0f;
		}
		else if (1.0f < damping)
		{
			damping = 1.0f;
		}
		return SeTickRate::Factor(damping, n);
	}
}

SlSimdMath::SlMatrix4 g_SlBody_DefaultInertia;  // 0x00E9A470

void SlBody::AddWorldForce(const SlSimdMath::SlVector4& force)
{
	if (IsDynamic())
	{
		m_force = SlSimdMath::SlVec(m_force) + SlSimdMath::SlVec(force);
	}
}

// "arm" is the offset of the point of application from the centre of mass
void SlBody::AddWorldForce(const SlSimdMath::SlVector4& force, const SlSimdMath::SlVector4& arm)
{
	if (IsDynamic())
	{
		m_force = SlSimdMath::SlVec(force) + SlSimdMath::SlVec(m_force);
		// torque = arm x force
		m_torque = SlSimdMath::Cross3(SlSimdMath::SlVec(arm), SlSimdMath::SlVec(force)) + SlSimdMath::SlVec(m_torque);
	}
}

void SlBody::ClearForces()
{
	m_force = g_SlVector4_Zero;
	m_torque = g_SlVector4_Zero;
	m_maxImpulse = g_SlVector4_Zero;
}

int SlBody::BodyPracticallyStill()
{
	const float linear = SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_velocity.m_linear)).X();
	const float angular = SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_velocity.m_angular)).X();
	return linear < m_sleepLinearSq && angular < m_sleepAngularSq;
}

void SlBody::ResetConstraints()
{
	for (unsigned int i = 0; i < m_constraints.m_count; ++i)
	{
		SlConstraintBase* const constraint = m_constraints.m_pData[i];
		const SlBody* const bodyA = constraint->m_pBodyA;
		if (InterlockedExchangeAdd(&constraint->m_lock, 0) == 0)
		{
			SlConstraintBase* const current = m_constraints.m_pData[i];
			if (current->m_active != 0)
			{
				// reset the other side of the constraint: B when this body is A
				current->ResetConstraint(bodyA == this);
			}
		}
	}
}

void SlBody::Reset()
{
	m_velocity.m_linear = g_SlVector4_Zero;
	m_velocity.m_angular = g_SlVector4_Zero;
	m_impulseVelocity.m_linear = g_SlVector4_Zero;
	m_impulseVelocity.m_angular = g_SlVector4_Zero;
	m_correction.m_linear = g_SlVector4_Zero;
	m_correction.m_angular = g_SlVector4_Zero;
	m_force = g_SlVector4_Zero;
	m_torque = g_SlVector4_Zero;
	UpdateBaseClassTransform(1);
	SetLinearVelocity(g_SlVector4_Zero);
	SetAngularVelocity(g_SlVector4_Zero);
}

void SlBody::ApplyAllExternalForces(const SlBodyTimeStep&)
{
	if (!IsDynamic() || m_useGravity == 0)
	{
		return;
	}
	const float mass = m_mass;
	float scale;
	if (m_pManager == 0)
	{
		scale = 1.0f;
	}
	else
	{
		scale = m_pManager->m_gravityScale;
	}
	const float acceleration = m_inverseMassScale * -9.81f * scale;
	const float weight = acceleration * mass;
	m_force = SlSimdMath::SlVec(0.0f, weight, 0.0f, 0.0f) + SlSimdMath::SlVec(m_force);
}

void SlBody::UpdateVelocity(float dt)
{
	if (!IsUnfrozen())
	{
		return;
	}
	PredictLinearVelocity(m_velocity, dt, m_force);
	PredictAngularVelocity(m_velocity, dt, m_torque);
}

void SlBody::UpdatePosition(float dt)
{
	if (!IsUnfrozen())
	{
		return;
	}
	SlPhysTransformRate rate;
	rate.m_linear = SlSimdMath::SlVec(m_velocity.m_linear) + SlSimdMath::SlVec(m_correction.m_linear);
	rate.m_angular = SlSimdMath::SlVec(m_velocity.m_angular) + SlSimdMath::SlVec(m_correction.m_angular);
	PredictTransform(m_bodyTransform, rate, dt);
	m_correction.m_linear = g_SlVector4_Zero;
	m_correction.m_angular = g_SlVector4_Zero;
	UpdateBaseClassTransform(0);
}

void SlBody::SetWorldTransformInternal(const SlSimdMath::SlMatrix4& transform, unsigned int atCentreOfMass)
{
	using namespace SlSimdMath;
	CopyMatrix(m_bodyTransform, transform);
	// each row scaled to unit length; the old length (its squared length times the inverse length) is the scale
	{
		const SlVec v(m_bodyTransform.row[0]);
		const SlVec inverse = SplatX(InvLength(Dot3(v, v)));
		const float length = (Dot3(v, v) * inverse).X();
		(v * inverse).Store(m_bodyTransform.row[0]);
		m_scale.X() = length;
	}
	{
		const SlVec v(m_bodyTransform.row[1]);
		const SlVec inverse = SplatX(InvLength(Dot3(v, v)));
		const float length = (Dot3(v, v) * inverse).X();
		(v * inverse).Store(m_bodyTransform.row[1]);
		m_scale.Y() = length;
	}
	{
		const SlVec v(m_bodyTransform.row[2]);
		const SlVec inverse = SplatX(InvLength(Dot3(v, v)));
		const float length = (Dot3(v, v) * inverse).X();
		(v * inverse).Store(m_bodyTransform.row[2]);
		m_scale.Z() = length;
	}
	if (atCentreOfMass == 0)
	{
		const SlVec c(&m_shapeOffset.X());
		(SplatY(c) * m_bodyTransform.row[1] + SplatX(c) * m_bodyTransform.row[0] + SplatZ(c) * m_bodyTransform.row[2] + m_bodyTransform.row[3]).Store(m_bodyTransform.row[3]);
	}
	SetW(SlVec(m_bodyTransform.row[3]), SlVec(cOne)).Store(m_bodyTransform.row[3]);
	UpdateBaseClassTransform(1);
}

// ResetWorldTransform: the transform is set as already at the centre of mass, the previous transform is
// made the current one and the constraints are reset.
void SlBody::ResetWorldTransform(const SlSimdMath::SlMatrix4& transform)
{
	SetWorldTransformInternal(transform, 1);
	SlSimdMath::CopyMatrix(m_previousTransform, m_bodyTransform);
	ResetConstraints();
}

void SlBody::SetMass(float mass)
{
	m_inverseMass = 0.0f;
	m_mass = mass;
	if (mass > 0.0f)
	{
		m_inverseMass = 1.0f / mass;
	}
	SlSimdMath::SlVector4 inertia;
	inertia = g_SlVector4_Zero;
	if (m_hasLocalInertia == 0)
	{
		SlCollShape* const shape = m_pShape;
		if (shape != 0)
		{
			shape->GetLocalInertia(mass, inertia);
		}
	}
	else
	{
		inertia = SlSimdMath::SlVec::Splat(mass) * SlSimdMath::SlVec(m_localInertia);
	}
	SlBody_SetInertia(this, &inertia.X());
}

// one step: the external forces are applied, the velocity and the
// position move on by the step's time and the accumulated force, torque and
// impulse clear.
void SlBody::Integrate(const SlBodyTimeStep& step)
{
	ApplyAllExternalForces(step);
	UpdateVelocity(step.m_timeStep);
	UpdatePosition(step.m_timeStep);
	m_force = g_SlVector4_Zero;
	m_torque = g_SlVector4_Zero;
	m_maxImpulse = g_SlVector4_Zero;
}

// a new world matrix that also becomes the previous one (no motion between them), the constraints
// starting over
void SlBody::SetWorldTransform(const SlSimdMath::SlMatrix4& matrix)
{
	SetWorldTransformInternal(matrix, 0);
	SlSimdMath::CopyMatrix(m_previousTransform, m_bodyTransform);
	ResetConstraints();
}

SlBody::SlBody()
{
	SlSimdMath::CopyMatrix(m_inertia, g_SlBody_DefaultInertia);
	SlSimdMath::CopyMatrix(m_inverseInertia, g_SlBody_DefaultInertia);
	m_constraints.m_pData = 0;
	m_constraints.m_count = 0;
	m_constraints.m_capacity = 0;
	m_typeFlags |= kType_Body;
	m_mass = 0.0f;
	m_inverseMass = 0.0f;
	m_integrationSubSteps = 1;
	m_angularDamping = 0;
	m_pManager = 0;
	m_linearDamping = 0;
	m_inverseMassScale = 1.0f;
	m_localInertia = g_SlVector4_Zero;
	m_scale = SlSimdMath::SlVec(g_SlVector4_One);
	SlSimdMath::CopyMatrix(m_bodyTransform, g_SlMatrix4_Identity);
	SlSimdMath::CopyMatrix(m_previousTransform, g_SlMatrix4_Identity);
	m_sleepTimer = 0;
	m_useGravity = 1;
	m_hasLocalInertia = 0;
	m_trackImpulse = 0;
	m_sleepState = kSleep_Awake;
	m_force = g_SlVector4_Zero;
	m_torque = g_SlVector4_Zero;
	m_sleepLinearSq = 0.25f;
	m_sleepAngularSq = 0.0225f;
	m_maxImpulse = g_SlVector4_Zero;
	SetMass(1.0f);
	Reset();
}

SlBody::~SlBody()
{
}

// torque from a force at an arm (both in world space); nothing for a static body
void SlBody::AddWorldTorque(const SlSimdMath::SlVector4& force, const SlSimdMath::SlVector4& arm)
{
	if (IsDynamic())
	{
		// torque = arm x force
		m_torque = SlSimdMath::Cross3(SlSimdMath::SlVec(arm), SlSimdMath::SlVec(force)) + SlSimdMath::SlVec(m_torque);
	}
}

// the angular velocity changed by an impulse at an arm (through the inverse inertia)
void SlBody::ApplyBodyTorqueImpulse(const SlSimdMath::SlVector4& impulse, const SlSimdMath::SlVector4& arm)
{
	if (IsDynamic())
	{
		const SlSimdMath::SlVec torque = SlSimdMath::Cross3(SlSimdMath::SlVec(arm), SlSimdMath::SlVec(impulse));
		m_velocity.m_angular = SlSimdMath::TransformNormal(torque, m_inertia) + SlSimdMath::SlVec(m_velocity.m_angular);
		m_velocity.m_angular = SlSimdMath::SetW(SlSimdMath::SlVec(m_velocity.m_angular), SlSimdMath::SlVec(g_SlVector4_Zero));
	}
}

// an impulse at an arm: the linear velocity by the inverse mass, the angular by the torque impulse,
// and the biggest impulse kept
void SlBody::ApplyBodyWorldImpulse(const SlSimdMath::SlVector4& impulse, const SlSimdMath::SlVector4& arm)
{
	if (IsDynamic())
	{
		m_velocity.m_linear = SlSimdMath::SlVec::Splat(m_inverseMass) * SlSimdMath::SlVec(impulse) + SlSimdMath::SlVec(m_velocity.m_linear);
		ApplyBodyTorqueImpulse(impulse, arm);
		UpdateMaxImpulse(impulse);
	}
}

void SlBody::UpdateMaxImpulse(const SlSimdMath::SlVector4& impulse)
{
	if (m_trackImpulse == 0)
	{
		return;
	}
	const SlSimdMath::SlVec j(impulse);
	const float impulseSq = SlSimdMath::LengthSq3(j).X();
	if (impulseSq > SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_maxImpulse)).X())
	{
		j.Store(m_maxImpulse);
	}
}

void SlBody::PredictLinearVelocity(SlPhysTransformRate& rate, float dt, const SlSimdMath::SlVector4& force) const
{
	using namespace SlSimdMath;
	rate.m_linear = SlVec::Splat(dt * m_inverseMass) * SlVec(force) + SlVec(rate.m_linear);
	const float damping = SlBody_StepDamping(dt, m_linearDamping);
	rate.m_linear = SlVec::Splat(damping) * SlVec(rate.m_linear);
	const SlVec v(rate.m_linear);
	const float speed = Sqrt(LengthSq3(v)).X();
	if (m_linearDamping > speed)
	{
		if (speed > kCreep)
		{
			rate.m_linear = v - Normalise3(v) * SlVec::Splat(SeTickRate::PerTick(kCreep, SeTickRate::N()));
		}
		else
		{
			rate.m_linear = g_SlVector4_Zero;
		}
	}
}

void SlBody::PredictAngularVelocity(SlPhysTransformRate& rate, float dt, const SlSimdMath::SlVector4& torque) const
{
	using namespace SlSimdMath;
	rate.m_angular = TransformNormal(SlVec::Splat(dt) * SlVec(torque), m_inertia) + SlVec(rate.m_angular);
	const float damping = SlBody_StepDamping(dt, m_angularDamping);
	rate.m_angular = SlVec::Splat(damping) * SlVec(rate.m_angular);
	const SlVec v(rate.m_angular);
	const float speed = Sqrt(LengthSq3(v)).X();
	if (m_angularDamping > speed)
	{
		if (speed > kCreep)
		{
			rate.m_angular = v - Normalise3(v) * SlVec::Splat(SeTickRate::PerTick(kCreep, SeTickRate::N()));
		}
		else
		{
			rate.m_angular = g_SlVector4_Zero;
		}
	}
}

// how hard the body resists an impulse along the normal at the point: 1 / (inverse mass +
// n . ((I^-1 (r x n)) x r)), r from the centre of mass
float SlBody::GetImpulseDenominator(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& normal) const
{
	using namespace SlSimdMath;
	const SlVec n(normal);
	const SlVec r = SlVec(point) - SlVec(m_shapeTransform.row[3]);
	const SlVec turn = TransformNormal(Cross3(r, n), m_inertia);
	return 1.0f / (m_inverseMass + Dot3(Cross3(turn, r), n).X());
}

// a constraint taken out of the body's list (the last one moved into its place)
void SlBody::RemoveConstraint(SlConstraintBase* constraint)
{
	const unsigned int count = m_constraints.m_count;
	SlConstraintBase** const constraints = m_constraints.m_pData;
	for (unsigned int i = 0; i < count; ++i)
	{
		if (constraints[i] == constraint)
		{
			SlConstraintBase* const found = constraints[i];
			constraints[i] = constraints[count - 1];
			m_constraints.m_pData[m_constraints.m_count - 1] = found;
			--m_constraints.m_count;
			return;
		}
	}
}

// The body's matrix one step on: moved by the linear rate and turned by the angular rate (each
// row r becomes r + w x r for the step's rotation w), then the rotation made orthonormal again
// (rows 0 and 1 normalised, row 2 = row 0 x row 1, row 1 = row 2 x row 0).
void SlBody::PredictTransform(SlSimdMath::SlMatrix4& out, const SlPhysTransformRate& rate, float dt)
{
	using namespace SlSimdMath;
	CopyMatrix(out, m_bodyTransform);
	const SlVec step(dt, dt, dt, 0.0f);
	out.row[3] = SlVec(rate.m_linear) * step + SlVec(out.row[3]);
	SlVector4 turn;
	const SlVec angle = SlVec(rate.m_angular) * step;
	angle.Store(turn);
	const float lengthSq = LengthSq3(angle).X();
	if (lengthSq > 0.0f)
	{
		// the cross product matrix of the turn: v times it is turn x v
		const SlMat spin(SlVec(0.0f, turn.Z(), -turn.Y(), 0.0f), SlVec(-turn.Z(), 0.0f, turn.X(), 0.0f),
			SlVec(turn.Y(), -turn.X(), 0.0f, 0.0f), SlVec(g_SlVector4_Zero));
		const SlVec delta0 = Transform(SlVec(out.row[0]), spin);
		const SlVec delta1 = Transform(SlVec(out.row[1]), spin);
		const SlVec delta2 = Transform(SlVec(out.row[2]), spin);
		out.row[0] = SlVec(out.row[0]) + delta0;
		out.row[1] = SlVec(out.row[1]) + delta1;
		out.row[2] = SlVec(out.row[2]) + delta2;
		out.row[0] = Normalise3(SlVec(out.row[0]));
		out.row[1] = Normalise3(SlVec(out.row[1]));
		out.row[2] = Cross3(SlVec(out.row[0]), SlVec(out.row[1]));
		out.row[1] = Cross3(SlVec(out.row[2]), SlVec(out.row[0]));
	}
}

// the weight per unit mass: gravity scaled by the body and by its manager (1 when it has none)
float SlBody::GetGravityForce() const
{
	const float scale = m_pManager == 0 ? 1.0f : m_pManager->m_gravityScale;
	return m_inverseMassScale * -9.81f * scale;
}

void SlBody::GetVelocityAtOffset(const SlSimdMath::SlVector4& offset, SlSimdMath::SlVector4& velocity) const
{
	using namespace SlSimdMath;
	const SlVec spin = Cross3(SlVec(m_velocity.m_angular), SlVec(offset));
	spin.Store(velocity);
	(SlVec(m_velocity.m_linear) + spin).Store(velocity);
}

// the rotation about Y, then Z, then X; straight up or down (the sine of Z at one) X is taken as none
void ExtractEulerAngles(const SlSimdMath::SlMatrix4& matrix, float& x, float& y, float& z)
{
	z = 0.0f;
	x = 0.0f;
	y = 0.0f;
	if (matrix.row[1].X() > static_cast<double>(0.9999999f))
	{
		y = atan2f(matrix.row[0].Z(), matrix.row[2].Z());
		z = kHalfPi;
		x = 0.0f;
	}
	else if (matrix.row[1].X() < -static_cast<double>(0.9999999f))
	{
		y = atan2f(matrix.row[0].Z(), matrix.row[2].Z());
		z = -kHalfPi;
		x = 0.0f;
	}
	else
	{
		y = atan2f(-matrix.row[2].X(), matrix.row[0].X());
		x = atan2f(-matrix.row[1].Z(), matrix.row[1].Y());
		z = asinf(matrix.row[1].X());
	}
}

// The inertia in world space: the local tensor between the body's rotation and its transpose.
// A body with both of the state flags 4 and 8 keeps what it has.
void SlBody_UpdateWorldInertia(SlBody* body)
{
	using namespace SlSimdMath;
	if ((body->m_stateFlags & SlCollisionObjectBase::kState_Frozen) == 0xC)
	{
		return;
	}
	SlMat rotation(body->m_bodyTransform);
	rotation.r[3] = SlVec(g_SlVector4_Origin);
	const SlMat world = Multiply(Multiply(Transpose(rotation), body->m_inverseInertia), rotation);
	for (int i = 0; i < 4; ++i)
	{
		world.r[i].Store(body->m_inertia.row[i]);
	}
}

// The collision object's world matrix from the body's: the scaled axes, moved back by the shape's
// offset from the centre of mass.
void SlBody::UpdateBaseClassTransform(unsigned int force)
{
	using namespace SlSimdMath;
	if (force == 0 && (m_stateFlags & SlCollisionObjectBase::kState_Frozen) == 0xC)
	{
		return;
	}
	SlBody_UpdateWorldInertia(this);
	SlMat scaled;
	scaled.r[0] = SlVec(m_bodyTransform.row[0]) * SplatX(SlVec(m_scale));
	scaled.r[1] = SlVec(m_bodyTransform.row[1]) * SplatY(SlVec(m_scale));
	scaled.r[2] = SlVec(m_bodyTransform.row[2]) * SplatZ(SlVec(m_scale));
	scaled.r[3] = SlVec(m_bodyTransform.row[3]);
	SlMat offset;
	offset.r[0] = SlVec(cXAxis);
	offset.r[1] = SlVec(cYAxis);
	offset.r[2] = SlVec(cZAxis);
	offset.r[3] = SetW(SlVec(m_shapeOffset) * SlVec(g_SlVector4_NegativeOne), SlVec(cOne));
	const SlMat world = Multiply(offset, scaled);
	SlMatrix4 stored;
	for (int i = 0; i < 4; ++i)
	{
		world.r[i].Store(stored.row[i]);
	}
	SlCollisionObject::SetWorldTransform(stored);
}

// A body made from another carries on at its velocities.
void SlBody::InitFromPhysicsBody(SlBody* other)
{
	if (other != 0)
	{
		SetLinearVelocity(other->m_velocity.m_linear);
		SetAngularVelocity(other->m_velocity.m_angular);
	}
}

// The inverse inertia from the diagonal of the inertia (0 stays 0: that axis does not turn).
void SlBody_SetInertia(SlBody* body, const float* inertia)
{
	SlSimdMath::SlMatrix4& inverse = body->m_inverseInertia;
	SlSimdMath::SlMat::Identity().Store(inverse);
	inverse.row[0].X() = inertia[0] != 0.0f ? 1.0f / inertia[0] : 0.0f;
	inverse.row[1].Y() = inertia[1] != 0.0f ? 1.0f / inertia[1] : 0.0f;
	inverse.row[2].Z() = inertia[2] != 0.0f ? 1.0f / inertia[2] : 0.0f;
	SlBody_UpdateWorldInertia(body);
}

// the velocity change the solver gathered made the body's velocity
void SlBody::SolverWriteVelocities()
{
	(SlSimdMath::SlVec(m_velocity.m_linear) + m_impulseVelocity.m_linear).Store(m_velocity.m_linear);
	(SlSimdMath::SlVec(m_impulseVelocity.m_angular) + m_velocity.m_angular).Store(m_velocity.m_angular);
	m_impulseVelocity.m_linear = g_SlVector4_Zero;
	m_impulseVelocity.m_angular = g_SlVector4_Zero;
}

// the linear rate is the move from previous to current, the angular rate the Euler angles of
// the turn between them (current's inverse times previous, both made orthonormal first), each times the time scale.
void SlBody::GetRateFromTransforms(const SlSimdMath::SlMatrix4& current, const SlSimdMath::SlMatrix4& previous,
	const SlSimdMath::SlVector4& timeScale, SlPhysTransformRate& rate)
{
	using namespace SlSimdMath;
	(SlVec(current.row[3]) - SlVec(previous.row[3])).Store(rate.m_linear);
	rate.m_linear = SplatX(SlVec(timeScale)) * SlVec(rate.m_linear);
	// both made orthonormal: rows 0 and 1 normalised, row 2 = row 0 x row 1, row 1 = row 2 x row 0 (the position kept)
	const SlVec currentX = Normalise3(SlVec(current.row[0]));
	const SlVec currentY = Normalise3(SlVec(current.row[1]));
	const SlVec currentZ = Cross3(currentX, currentY);
	const SlVec previousX = Normalise3(SlVec(previous.row[0]));
	const SlVec previousY = Normalise3(SlVec(previous.row[1]));
	const SlVec previousZ = Cross3(previousX, previousY);
	const SlMat turn = Multiply(Inverse(SlMat(currentX, Cross3(currentZ, currentX), currentZ, SlVec(current.row[3]))),
		SlMat(previousX, Cross3(previousZ, previousX), previousZ, SlVec(previous.row[3])));
	SlMatrix4 stored;
	turn.Store(stored);
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	ExtractEulerAngles(stored, x, y, z);
	rate.m_angular = SlVec(x, y, z, 0.0f);
	rate.m_angular = SplatX(SlVec(timeScale)) * SlVec(rate.m_angular);
}

// the new shape takes the body's mass again.
void SlBody::SetShape(SlCollShape* shape)
{
	SlCollisionObject::SetShape(shape);
	SetMass(m_mass);
}

SlBody* SlBody::GetAsPhysicsBody()
{
	return this;
}

const SlBody* SlBody::GetAsPhysicsBody() const
{
	return this;
}
