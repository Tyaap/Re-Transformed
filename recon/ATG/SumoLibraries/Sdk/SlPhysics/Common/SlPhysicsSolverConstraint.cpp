// SetImpulsePreviousApplied(float): the body reads the impulse from the member its callers store
// just before the call. The argument is kept, unnamed.
// The object is 0x90 bytes (SlPhysicsSolverContactConstraint steps through an array of them in
// 0x90 strides); the last 8 bytes are not touched by this file.
// Identifiers that are not from the matched symbols are descriptive guesses: every data member
// name, GetBodyVelocitiesAlongConstraint, the parameter names, BodyIsFixed, Cross, Dot3,
// kImpulseLimit and all locals.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysicsSolverConstraint.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

using SlSimdMath::SlVector4;

// Speed of each body along the constraint: linear velocity along the direction plus angular
// velocity along the stored cross product. Body B's linear part counts negatively.
void SlPhysicsSolverConstraint::GetBodyVelocitiesAlongConstraint(float& velocityA, float& velocityB)
{
	float a = 0.0f;
	if (m_pBodyA != 0)
	{
		const float linear = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyA->m_velocity.m_linear), SlSimdMath::SlVec(m_direction)).X();
		const float angular = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyA->m_velocity.m_angular), SlSimdMath::SlVec(m_armCrossDirectionA)).X();
		a = angular + linear;
	}
	velocityA = a;

	float b = 0.0f;
	if (m_pBodyB != 0)
	{
		const float linear = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyB->m_velocity.m_linear), SlSimdMath::SlVec(m_direction)).X();
		const float angular = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyB->m_velocity.m_angular), SlSimdMath::SlVec(m_directionCrossArmB)).X();
		b = angular - linear;
	}
	velocityB = b;
}

// the speeds of the velocity changes gathered so far this step (SlPhysicsSolver::SolveConstraint)
void SlPhysicsSolverConstraint::GetBodyImpulseVelocitiesAlongConstraint(float& velocityA, float& velocityB)
{
	float a = 0.0f;
	if (m_pBodyA != 0)
	{
		const float linear = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyA->m_impulseVelocity.m_linear), SlSimdMath::SlVec(m_direction)).X();
		const float angular = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyA->m_impulseVelocity.m_angular), SlSimdMath::SlVec(m_armCrossDirectionA)).X();
		a = angular + linear;
	}
	velocityA = a;

	float b = 0.0f;
	if (m_pBodyB != 0)
	{
		const float linear = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyB->m_impulseVelocity.m_linear), SlSimdMath::SlVec(m_direction)).X();
		const float angular = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyB->m_impulseVelocity.m_angular), SlSimdMath::SlVec(m_directionCrossArmB)).X();
		b = angular - linear;
	}
	velocityB = b;
}

// the speeds of the position corrections (SlPhysicsSolver::SolvePenetration)
void SlPhysicsSolverConstraint::GetBodyCorrectionVelocitiesAlongConstraint(float& velocityA, float& velocityB)
{
	float a = 0.0f;
	if (m_pBodyA != 0)
	{
		const float linear = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyA->m_correction.m_linear), SlSimdMath::SlVec(m_direction)).X();
		const float angular = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyA->m_correction.m_angular), SlSimdMath::SlVec(m_armCrossDirectionA)).X();
		a = angular + linear;
	}
	velocityA = a;

	float b = 0.0f;
	if (m_pBodyB != 0)
	{
		const float linear = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyB->m_correction.m_linear), SlSimdMath::SlVec(m_direction)).X();
		const float angular = SlSimdMath::Dot3(SlSimdMath::SlVec(m_pBodyB->m_correction.m_angular), SlSimdMath::SlVec(m_directionCrossArmB)).X();
		b = angular - linear;
	}
	velocityB = b;
}

void SlPhysicsSolverConstraint::Setup(SlBody* bodyA, SlBody* bodyB, SlPhysicsReaction* reaction)
{
	m_impulseMin = -kImpulseLimit;
	m_pBodyA = bodyA;
	m_pBodyB = bodyB;
	m_impulseMax = kImpulseLimit;
	m_impulsePreviousApplied = 0.0f;
	m_penetrationImpulse = 0.0f;
	m_targetImpulse = 0.0f;
	m_penetrationTarget = 0.0f;

	if (reaction != 0)
	{
		m_linearFactorA = reaction->m_linearFactorA;
		m_linearFactorB = reaction->m_linearFactorB;
		m_angularFactorA = reaction->m_angularFactorA;
		m_angularFactorB = reaction->m_angularFactorB;
	}
	else
	{
		m_linearFactorA = 1.0f;
		m_linearFactorB = 1.0f;
		m_angularFactorA = 1.0f;
		m_angularFactorB = 1.0f;
	}

	if (bodyA != 0 && (bodyA->m_stateFlags & SlCollisionObjectBase::kState_Frozen) == SlCollisionObjectBase::kState_Frozen)
	{
		m_angularFactorA = 0.0f;
		m_linearFactorA = 0.0f;
	}
	if (bodyB != 0 && (bodyB->m_stateFlags & SlCollisionObjectBase::kState_Frozen) == SlCollisionObjectBase::kState_Frozen)
	{
		m_angularFactorB = 0.0f;
		m_linearFactorB = 0.0f;
	}
}

void SlPhysicsSolverConstraint::SetupRelative(SlBody* bodyA, SlBody* bodyB, const SlVector4& direction,
	const SlVector4& armA, const SlVector4& armB,
	SlPhysicsReaction* reaction)
{
	using namespace SlSimdMath;
	Setup(bodyA, bodyB, reaction);

	const SlVec d(direction);
	d.Store(m_direction);
	Cross3(SlVec(armA), d).Store(m_armCrossDirectionA);
	Cross3(SlVec(m_direction), SlVec(armB)).Store(m_directionCrossArmB);

	UpdateAngularComponent();
	UpdateJacobian(armA, armB);
}

// Adds the effect of the impulse kept from the previous step (m_impulsePreviousApplied) to both
// bodies' gathered velocity changes.
void SlPhysicsSolverConstraint::SetImpulsePreviousApplied(float)
{
	if (m_pBodyA != 0)
	{
		const float angularScale = m_angularFactorA * m_impulsePreviousApplied;
		const float linearScale = m_linearFactorA * m_impulsePreviousApplied * m_pBodyA->m_inverseMass;
		const SlSimdMath::SlVec angular = SlSimdMath::SlVec(m_angularComponentA) * angularScale;

		(SlSimdMath::SlVec(m_direction) * linearScale + SlSimdMath::SlVec(m_pBodyA->m_impulseVelocity.m_linear))
			.Store(m_pBodyA->m_impulseVelocity.m_linear);
		(SlSimdMath::SlVec(m_pBodyA->m_impulseVelocity.m_angular) + angular).Store(m_pBodyA->m_impulseVelocity.m_angular);
	}

	if (m_pBodyB != 0)
	{
		const float angularScale = m_angularFactorB * m_impulsePreviousApplied;
		const float linearScale = -m_impulsePreviousApplied * m_linearFactorB * m_pBodyB->m_inverseMass;
		const SlSimdMath::SlVec angular = SlSimdMath::SlVec(m_angularComponentB) * angularScale;

		(SlSimdMath::SlVec(m_direction) * linearScale + SlSimdMath::SlVec(m_pBodyB->m_impulseVelocity.m_linear))
			.Store(m_pBodyB->m_impulseVelocity.m_linear);
		(SlSimdMath::SlVec(m_pBodyB->m_impulseVelocity.m_angular) + angular).Store(m_pBodyB->m_impulseVelocity.m_angular);
	}
}

void SlPhysicsSolverConstraint::UpdateJacobian(const SlVector4& armA, const SlVector4& armB)
{
	using namespace SlSimdMath;
	m_jacobian = 0.0f;
	m_invJacobian = 0.0f;

	if (m_pBodyA != 0 && (m_pBodyA->m_stateFlags & SlCollisionObjectBase::kState_Frozen) != SlCollisionObjectBase::kState_Frozen)
	{
		m_jacobian += m_pBodyA->m_inverseMass * m_linearFactorA +
			m_angularFactorA * Dot3(Cross3(SlVec(m_angularComponentA), SlVec(armA)), SlVec(m_direction)).X();
	}

	if (m_pBodyB != 0 && (m_pBodyB->m_stateFlags & SlCollisionObjectBase::kState_Frozen) != SlCollisionObjectBase::kState_Frozen)
	{
		m_jacobian += m_pBodyB->m_inverseMass * m_linearFactorB +
			m_angularFactorB * Dot3(Cross3(SlVec(armB), SlVec(m_angularComponentB)), SlVec(m_direction)).X();
	}

	if (m_jacobian != 0.0f)
	{
		m_invJacobian = 1.0f / m_jacobian;
	}
}

// The two stored cross products taken through each body's inverse inertia rows.
void SlPhysicsSolverConstraint::UpdateAngularComponent()
{
	using namespace SlSimdMath;
	if (m_pBodyA != 0)
	{
		TransformNormal(SlVec(m_armCrossDirectionA), m_pBodyA->m_inertia).Store(m_angularComponentA);
	}
	else
	{
		SlVec(g_SlVector4_Zero).Store(m_angularComponentA);
	}

	if (m_pBodyB != 0)
	{
		TransformNormal(SlVec(m_directionCrossArmB), m_pBodyB->m_inertia).Store(m_angularComponentB);
	}
	else
	{
		SlVec(g_SlVector4_Zero).Store(m_angularComponentB);
	}
}
