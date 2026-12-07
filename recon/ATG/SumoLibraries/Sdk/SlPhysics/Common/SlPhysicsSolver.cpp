// A sequential impulse solver. Each step the touching points of the collision results become
// contact constraints (a row along the normal and one across it for friction) and the active
// body constraints add their rows; SolveAllConstraints then runs over all the rows a number of
// times, each row's impulse clamped to its limits (the friction row's to the normal impulse
// times the point's coefficient) and the change applied to both bodies' gathered velocity
// changes, and finally the penetration rows push the bodies apart through their position
// corrections. WriteSolverResults gives the points their impulses and the bodies their new
// velocities and empties both arrays.
// Calling conventions: whole-program optimisation gave most of these private register
// conventions (noted in the status lines); the bodies use ordinary member calls (differs by
// design).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlCollisionListener.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "SlPhysicsSolverConstraint.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

int SlPhysicsSolver::ms_bIgnoreFriction;                                    // 0x00E9A8B8
int SlPhysicsSolver::ms_bIgnoreNormal;                                      // 0x00E9A8BC
int SlPhysicsSolver::ms_bIgnorePenetration;                                 // 0x00E9A8C0
int SlPhysicsSolver::ms_bIgnoreBodyConstraints;                             // 0x00E9A8C4

using SlSimdMath::SlVec;

namespace
{
	const unsigned int kInitialCapacity = 0x20;
}

void SlPhysicsSolver::Reserve(unsigned int count)
{
	m_contacts.Reserve(count);
	m_constraints.Reserve(count / 4);
}

void SlPhysicsSolver::SolveSetupContacts(SlCollisionResult* result, const SlBodyTimeStep& step)
{
	m_phase = kPhase_SetUp;
	SlCollisionObject* const objectB = result->m_pObjectB;
	SlCollisionListener* listener = result->m_pObjectA != 0 ? result->m_pObjectA->m_pListener : 0;
	if (listener != 0)
	{
		listener->OnPreSolveSetup(result, step);
	}
	listener = objectB != 0 ? objectB->m_pListener : 0;
	if (listener != 0)
	{
		listener->OnPreSolveSetup(result, step);
	}
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		SlCollisionPoint& point = result->m_points[i];
		point.m_age = step.m_timeStep + point.m_age;
		if (point.m_isNew == 0)
		{
			continue;
		}
		const unsigned int capacity = m_contacts.m_capacity;
		if (capacity == 0)
		{
			m_contacts.Reserve(kInitialCapacity);
		}
		else if (capacity <= m_contacts.m_count)
		{
			m_contacts.Reserve(capacity * 2);
		}
		++m_contacts.m_count;
		m_contacts[m_contacts.m_count - 1].Setup(&point, step);
	}
}

// the constraint adds its rows; each new row's target is the impulse that cancels the bodies'
// velocity along it, plus the row's own bias (taken from the penetration target, which is then
// cleared)
void SlPhysicsSolver::SolveSetupConstraint(SlConstraintBase* constraint, const SlBodyTimeStep& step)
{
	const unsigned int first = m_constraints.m_count;
	constraint->SetupSolve(m_constraints, step);
	const int added = m_constraints.m_count - first;
	for (int k = 0; k < added; ++k)
	{
		SlPhysicsSolverConstraint& row = m_constraints[first + k];
		float velocityA;
		float velocityB;
		row.GetBodyVelocitiesAlongConstraint(velocityA, velocityB);
		const float closing = velocityB + velocityA;
		const float stop = -closing * row.m_invJacobian;
		const float push = row.m_invJacobian * row.m_penetrationTarget;
		row.m_targetImpulse = stop + push;
		row.m_penetrationTarget = 0.0f;
	}
}

void SlPhysicsSolver::SolveAllConstraints(const SlBodyTimeStep&, unsigned int iterations)
{
	const unsigned int contacts = m_contacts.m_count;
	const unsigned int constraints = m_constraints.m_count;
	for (unsigned int pass = iterations; pass != 0; --pass)
	{
		if (ms_bIgnoreNormal == 0)
		{
			m_phase = kPhase_Normal;
			for (unsigned int i = 0; i < contacts; ++i)
			{
				SolveConstraint(m_contacts[i].m_normal);
			}
		}
		if (ms_bIgnoreFriction == 0)
		{
			m_phase = kPhase_Friction;
			for (unsigned int i = 0; i < contacts; ++i)
			{
				SlPhysicsSolverContactConstraint& contact = m_contacts[i];
				if (contact.m_hasFriction == 0 || !(contact.m_normal.m_impulsePreviousApplied > 0.0f))
				{
					continue;
				}
				const float limit = contact.m_normal.m_impulsePreviousApplied * contact.m_pPoint->m_friction;
				contact.m_friction.m_impulseMin = -contact.m_pPoint->m_friction * contact.m_normal.m_impulsePreviousApplied;
				contact.m_friction.m_impulseMax = limit;
				SolveConstraint(contact.m_friction);
			}
		}
		if (ms_bIgnoreBodyConstraints == 0)
		{
			m_phase = kPhase_BodyConstraints;
			for (unsigned int i = 0; i < constraints; ++i)
			{
				SolveConstraint(m_constraints[i]);
			}
		}
	}
	if (ms_bIgnorePenetration == 0)
	{
		for (unsigned int pass = iterations; pass != 0; --pass)
		{
			m_phase = kPhase_Penetration;
			for (unsigned int i = 0; i < contacts; ++i)
			{
				SolvePenetration(m_contacts[i].m_normal);
			}
		}
	}
}

void SlPhysicsSolver::WriteSolverResults()
{
	const unsigned int contacts = m_contacts.m_count;
	const unsigned int constraints = m_constraints.m_count;
	for (unsigned int i = 0; i < contacts; ++i)
	{
		SlPhysicsSolverContactConstraint& contact = m_contacts[i];
		m_phase = kPhase_WriteResults;
		SlCollisionPoint* const point = contact.m_pPoint;
		point->m_normalImpulse = contact.m_normal.m_impulsePreviousApplied;
		if (contact.m_hasFriction != 0)
		{
			point->m_tangentImpulse = contact.m_friction.m_impulsePreviousApplied;
		}
		if (contact.m_normal.m_pBodyA != 0)
		{
			contact.m_normal.m_pBodyA->SolverWriteVelocities();
		}
		if (contact.m_normal.m_pBodyB != 0)
		{
			contact.m_normal.m_pBodyB->SolverWriteVelocities();
		}
	}
	for (unsigned int i = 0; i < constraints; ++i)
	{
		if (m_constraints[i].m_pBodyA != 0)
		{
			m_constraints[i].m_pBodyA->SolverWriteVelocities();
		}
		if (m_constraints[i].m_pBodyB != 0)
		{
			m_constraints[i].m_pBodyB->SolverWriteVelocities();
		}
	}
	m_contacts.m_count = 0;
	m_constraints.m_count = 0;
}

// one row: the impulse that removes the bodies' remaining velocity along it, clamped
void SlPhysicsSolver::SolveConstraint(SlPhysicsSolverConstraint& constraint)
{
	float velocityA;
	float velocityB;
	constraint.GetBodyImpulseVelocitiesAlongConstraint(velocityA, velocityB);
	float change = constraint.m_targetImpulse - constraint.m_invJacobian * velocityA;
	change = change - constraint.m_invJacobian * velocityB;
	const float wanted = change + constraint.m_impulsePreviousApplied;
	if (wanted < constraint.m_impulseMin)
	{
		change = constraint.m_impulseMin - constraint.m_impulsePreviousApplied;
		constraint.m_impulsePreviousApplied = constraint.m_impulseMin;
	}
	else if (wanted > constraint.m_impulseMax)
	{
		change = constraint.m_impulseMax - constraint.m_impulsePreviousApplied;
		constraint.m_impulsePreviousApplied = constraint.m_impulseMax;
	}
	else
	{
		constraint.m_impulsePreviousApplied = wanted;
	}
	if (change != 0.0f)
	{
		SolveApplyImpulses(constraint, change, constraint.m_pBodyA->m_impulseVelocity, constraint.m_pBodyB->m_impulseVelocity);
	}
}

// the same for the penetration target through the position corrections (only pushing apart)
void SlPhysicsSolver::SolvePenetration(SlPhysicsSolverConstraint& constraint)
{
	if (constraint.m_penetrationTarget == 0.0f)
	{
		return;
	}
	float velocityA;
	float velocityB;
	constraint.GetBodyCorrectionVelocitiesAlongConstraint(velocityA, velocityB);
	float change = constraint.m_penetrationTarget - constraint.m_invJacobian * velocityA;
	change = change - constraint.m_invJacobian * velocityB;
	const float wanted = constraint.m_penetrationImpulse + change;
	if (wanted < constraint.m_impulseMin)
	{
		change = constraint.m_impulseMin - constraint.m_penetrationImpulse;
		constraint.m_penetrationImpulse = constraint.m_impulseMin;
	}
	else
	{
		constraint.m_penetrationImpulse = wanted;
	}
	if (change != 0.0f)
	{
		SolveApplyImpulses(constraint, change, constraint.m_pBodyA->m_correction, constraint.m_pBodyB->m_correction);
	}
}

// an impulse along the row given to both bodies' rates (body B the other way), scaled by the
// row's reaction factors and each body's inverse mass
void SlPhysicsSolver::SolveApplyImpulses(SlPhysicsSolverConstraint& constraint, float impulse, SlPhysTransformRate& rateA,
	SlPhysTransformRate& rateB)
{
	// a body with both bits set takes no impulses
	SlBody* const bodyA = constraint.m_pBodyA;
	if (bodyA != 0 && (bodyA->m_stateFlags & SlCollisionObjectBase::kState_Frozen) != SlCollisionObjectBase::kState_Frozen)
	{
		const SlVec angular = SlVec::Splat(constraint.m_angularFactorA * impulse) * constraint.m_angularComponentA;
		const SlVec linear = SlVec::Splat(constraint.m_linearFactorA * impulse * bodyA->m_inverseMass) * constraint.m_direction;
		(linear + rateA.m_linear).Store(rateA.m_linear);
		(SlVec(rateA.m_angular) + angular).Store(rateA.m_angular);
	}
	SlBody* const bodyB = constraint.m_pBodyB;
	if (bodyB != 0 && (bodyB->m_stateFlags & SlCollisionObjectBase::kState_Frozen) != SlCollisionObjectBase::kState_Frozen)
	{
		const SlVec angular = SlVec::Splat(constraint.m_angularFactorB * impulse) * constraint.m_angularComponentB;
		const SlVec linear = SlVec::Splat(-(constraint.m_linearFactorB * impulse) * bodyB->m_inverseMass) * constraint.m_direction;
		(linear + rateB.m_linear).Store(rateB.m_linear);
		(SlVec(rateB.m_angular) + angular).Store(rateB.m_angular);
	}
}

// how fast the two objects move apart along the point's normal at the point
float SlPhysicsSolver::GetRelativeVelocity(SlCollisionPoint* point)
{
	const SlBody* const bodyA = point->m_pObjectA->GetAsPhysicsBody();
	const SlBody* const bodyB = point->m_pObjectB->GetAsPhysicsBody();
	// each body's velocity at the point (its linear velocity plus angular velocity x arm)
	SlVec velocityA = SlVec(g_SlVector4_Zero);
	SlVec velocityB = SlVec(g_SlVector4_Zero);
	if (bodyA != 0)
	{
		velocityA = SlSimdMath::Cross3(SlVec(bodyA->m_velocity.m_angular), SlVec(point->m_relativeA)) + bodyA->m_velocity.m_linear;
	}
	if (bodyB != 0)
	{
		velocityB = SlSimdMath::Cross3(SlVec(bodyB->m_velocity.m_angular), SlVec(point->m_relativeB)) + bodyB->m_velocity.m_linear;
	}
	return SlSimdMath::Sum3((velocityA - velocityB) * point->m_normal).X();
}
