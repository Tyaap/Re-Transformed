// The two solver rows of a contact point. Along the normal: the target is the impulse that turns
// the closing speed into the bounce (restitution times the closing speed, never pulling), and the
// depth beyond the allowed penetration is corrected over the step (part of it each step, its own
// penetration row when it is large, else folded into the target); the bodies' largest impulses
// are noted, and part of the point's last normal impulse is applied at once (warm start). Across
// the normal, for a point with friction: the sliding direction found once (kept on the point),
// the row set up along it with the friction warm start and a target that stops the sliding. Its
// limits are set by SlPhysicsSolver::SolveAllConstraints from the normal impulse.
// The original's name for the friction part is SetupForFrictionSolve.
#include "SlMemory/Common/SlMemory.h"
#include "SeCore/Common/SeTickRate.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlPhysicsSolverConstraint.h"
#include "SlPhysicsSolverClasses.h"
#include "SlCollisionGlobalsClass.h"
#include "SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include <math.h>

using SlSimdMath::SlVec;

namespace
{
	// a sliding speed (squared) below this gives no friction direction
	const float kMinSlidingSq = 1.1920929e-7f;
}

void SlPhysicsSolverContactConstraint::Setup(SlCollisionPoint* point, const SlBodyTimeStep& step)
{
	m_pPoint = point;
	SlBody* const bodyA = point->m_pObjectA->GetAsPhysicsBody();
	SlBody* const bodyB = point->m_pObjectB->GetAsPhysicsBody();
	SlPhysicsReaction reaction;
	reaction.m_linearFactorA = point->m_impulseScale[0];
	reaction.m_linearFactorB = point->m_impulseScale[1];
	reaction.m_angularFactorA = point->m_impulseScale[2];
	reaction.m_angularFactorB = point->m_impulseScale[3];
	m_normal.SetupRelative(bodyA, bodyB, point->m_normal, point->m_relativeA, point->m_relativeB, &reaction);

	float velocityA;
	float velocityB;
	m_normal.GetBodyVelocitiesAlongConstraint(velocityA, velocityB);
	const float closing = velocityB + velocityA;
	float bounce = -closing * m_pPoint->m_restitution;
	if (!(bounce >= 0.0f))
	{
		bounce = 0.0f;
	}
	const float target = (bounce - closing) * m_normal.m_invJacobian;
	const float depth = point->m_userState != 0 ? 0.0f : m_pPoint->m_depth;
	// the part of the depth corrected each step: the original's part of a 60 Hz tick, compounded for a fast tick
	// (so the depth closes as fast each second at every rate; exact at 60 Hz)
	const float correction = step.m_inverseTimeStep * SeTickRate::Fraction(g_CollisionGlobals.m_penetrationCorrection, SeTickRate::N()) * depth * m_normal.m_invJacobian;
	if (g_CollisionGlobals.m_allowedPenetration < fabsf(depth))
	{
		m_normal.m_targetImpulse = target;
		m_normal.m_penetrationTarget = correction;
	}
	else
	{
		m_normal.m_targetImpulse = correction + target;
		m_normal.m_penetrationTarget = 0.0f;
	}

	if (m_normal.m_pBodyA != 0)
	{
		SlSimdMath::SlVector4 impulse;
		(SlVec::Splat(m_normal.m_linearFactorA * m_normal.m_targetImpulse) * m_normal.m_direction).Store(impulse);
		m_normal.m_pBodyA->UpdateMaxImpulse(impulse);
	}
	if (m_normal.m_pBodyB != 0)
	{
		SlSimdMath::SlVector4 impulse;
		(SlVec::Splat(-m_normal.m_targetImpulse * m_normal.m_linearFactorB) * m_normal.m_direction).Store(impulse);
		m_normal.m_pBodyB->UpdateMaxImpulse(impulse);
	}

	m_normal.m_impulsePreviousApplied = point->m_normalImpulse * g_CollisionGlobals.m_normalWarmStart;
	if (m_normal.m_impulsePreviousApplied != 0.0f)
	{
		m_normal.SetImpulsePreviousApplied(m_normal.m_impulsePreviousApplied);
	}
	m_normal.m_impulseMin = 0.0f;
	m_hasFriction = 0;
	m_normal.m_impulseMax = kImpulseLimit;

	if (point->m_friction == 0.0f)
	{
		return;
	}
	if (point->m_hasTangent == 0)
	{
		// the sliding direction: the relative velocity at the point less its part along the normal
		SlVec velocityA(g_SlVector4_Zero);
		if (bodyA != 0)
		{
			SlSimdMath::SlVector4 velocity;
			bodyA->GetVelocityAtOffset(point->m_relativeA, velocity);
			velocityA = SlVec(velocity);
		}
		SlVec velocityB(g_SlVector4_Zero);
		if (bodyB != 0)
		{
			SlSimdMath::SlVector4 velocity;
			bodyB->GetVelocityAtOffset(point->m_relativeB, velocity);
			velocityB = SlVec(velocity);
		}
		const SlVec relative = velocityA - velocityB;
		const float along = SlSimdMath::Sum3(relative * m_normal.m_direction).X();
		const SlVec sliding = relative - SlVec::Splat(along) * m_normal.m_direction;
		const float slidingSq = SlSimdMath::Sum3(sliding * sliding).X();
		if (slidingSq > kMinSlidingSq)
		{
			(SlVec::Splat(SlSimdMath::InvLengthOrZero(slidingSq)) * sliding).Store(point->m_tangent);
			point->m_hasTangent = 1;
		}
	}
	if (point->m_hasTangent == 0)
	{
		return;
	}
	m_friction.SetupRelative(bodyA, bodyB, point->m_tangent, point->m_relativeA, point->m_relativeB, &reaction);
	m_friction.m_impulseMin = 0.0f;
	m_friction.m_impulseMax = kImpulseLimit;
	m_friction.m_impulsePreviousApplied = point->m_tangentImpulse * g_CollisionGlobals.m_frictionWarmStart;
	if (m_friction.m_impulsePreviousApplied != 0.0f)
	{
		m_friction.SetImpulsePreviousApplied(m_friction.m_impulsePreviousApplied);
	}
	m_friction.GetBodyVelocitiesAlongConstraint(velocityA, velocityB);
	const float sliding = velocityB + velocityA;
	m_friction.m_targetImpulse = -sliding * m_friction.m_invJacobian;
	m_friction.m_penetrationTarget = 0.0f;
	m_hasFriction = 1;
}
