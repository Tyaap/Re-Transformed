// A constraint joins two bodies (either may be missing: the world). The base keeps the bodies (each
// lists the constraint), their relative rotation when they were joined and a lock held while the
// constraint is reset. The ball socket holds a pivot of each body together: each step it adds three
// solver rows, along the world's axes, through the pivots (turned to the world), their penetration
// targets the pivots' separation along the axis (corrected at the collision globals' rate). When a
// body is reset (SlBody::ResetConstraints) the ball socket puts it back against the other: the
// relative rotation restored and the pivots meeting.
//
// Calling conventions: whole-program optimisation passes InternalSolveSetup's array in EAX and the
// array add's in EAX; written as ordinary members (differs by design).
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlPhysicsSolverConstraint.h"
#include "SlCollisionGlobalsClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysicsSolverClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

using namespace SlSimdMath;

SlConstraintBallSocket::SlConstraintBallSocket()
{
	SlVec(g_SlVector4_Zero).Store(m_pivotA);
	SlVec(g_SlVector4_Zero).Store(m_pivotB);
	SlVec(g_SlVector4_Zero).Store(m_worldArmA);
	SlVec(g_SlVector4_Zero).Store(m_worldArmB);
}

void SlConstraintBallSocket::SetPivots(const SlSimdMath::SlVector4& pivotA, const SlSimdMath::SlVector4& pivotB)
{
	m_pivotA = pivotA;
	m_pivotB = pivotB;
	SlVec(g_SlVector4_Zero).Store(m_worldArmA);
	SlVec(g_SlVector4_Zero).Store(m_worldArmB);
}

void SlConstraintBallSocket::SetupSolve(SlCoreArray<SlPhysicsSolverConstraint >& constraints, const SlBodyTimeStep& step)
{
	InternalSolveSetup(constraints, step, *reinterpret_cast<const SlSimdMath::SlVector4*>(reinterpret_cast<const float*>(&SlSimdMath::cXAxis)), *reinterpret_cast<const SlSimdMath::SlVector4*>(reinterpret_cast<const float*>(&SlSimdMath::cYAxis)), *reinterpret_cast<const SlSimdMath::SlVector4*>(reinterpret_cast<const float*>(&SlSimdMath::cZAxis)));
}

void SlConstraintBallSocket::InternalSolveSetup(SlCoreArray<SlPhysicsSolverConstraint >& constraints, const SlBodyTimeStep& step,
	const SlSimdMath::SlVector4& axisX, const SlSimdMath::SlVector4& axisY,
	const SlSimdMath::SlVector4& axisZ)
{
	const SlSimdMath::SlVector4* const axes[3] = { &axisX, &axisY, &axisZ };
	const unsigned int first = constraints.m_count;
	constraints.Add();
	constraints.Add();
	constraints.Add();
	SlPhysicsSolverConstraint* const rows[3] = { &constraints.m_pData[first], &constraints.m_pData[first + 1], &constraints.m_pData[first + 2] };

	// the pivots turned to the world
	if (m_pBodyA != 0)
	{
		TransformNormal(SlVec(m_pivotA), m_pBodyA->m_shapeTransform).Store(m_worldArmA);
	}
	if (m_pBodyB != 0)
	{
		TransformNormal(SlVec(m_pivotB), m_pBodyB->m_shapeTransform).Store(m_worldArmB);
	}
	rows[0]->SetupRelative(m_pBodyA, m_pBodyB, axisX, m_worldArmA, m_worldArmB, &m_reaction);
	rows[1]->SetupRelative(m_pBodyA, m_pBodyB, axisY, m_worldArmA, m_worldArmB, &m_reaction);
	rows[2]->SetupRelative(m_pBodyA, m_pBodyB, axisZ, m_worldArmA, m_worldArmB, &m_reaction);

	// each row corrects the pivots' separation along its axis
	const float rate = step.m_inverseTimeStep * g_CollisionGlobals.m_penetrationCorrection;
	SlVec pivotA;
	if (m_pBodyA != 0)
	{
		pivotA = SlVec(m_pBodyA->m_shapeTransform.row[3]) + SlVec(m_worldArmA);
	}
	else
	{
		pivotA = SlVec(m_pivotA);
	}
	SlVec pivotB;
	if (m_pBodyB != 0)
	{
		pivotB = SlVec(m_pBodyB->m_shapeTransform.row[3]) + SlVec(m_worldArmB);
	}
	else
	{
		pivotB = SlVec(m_pivotB);
	}
	for (unsigned int i = 0; i < 3; ++i)
	{
		const SlVec axis(*axes[i]);
		rows[i]->m_penetrationTarget = (Dot3(axis, pivotB).X() - Dot3(axis, pivotA).X()) * rate;
	}
}

void SlConstraintBallSocket::OnResetConstraint(unsigned int bodyIsB)
{
	if (m_pBodyA != 0 && m_pBodyB != 0)
	{
		// the other body stays; the reset one is put back against it
		SlBody* const other = bodyIsB != 0 ? m_pBodyA : m_pBodyB;
		SlBody* const body = bodyIsB != 0 ? m_pBodyB : m_pBodyA;
		const SlSimdMath::SlVector4& otherPivot = bodyIsB != 0 ? m_pivotA : m_pivotB;
		const SlSimdMath::SlVector4& pivot = bodyIsB != 0 ? m_pivotB : m_pivotA;
		const SlVector4 anchor = TransformPoint(SlVec(otherPivot), other->m_shapeTransform);
		SlMatrix4A transform;
		if (other == m_pBodyA)
		{
			Multiply(SlMat(m_relativeRotation), other->m_shapeTransform).Store(transform);
		}
		else
		{
			Multiply(Inverse(SlMat(m_relativeRotation)), other->m_shapeTransform).Store(transform);
		}
		const SlVec arm = TransformNormal(SlVec(pivot), other->m_shapeTransform);
		(SlVec(anchor) - arm - TransformNormal(SlVec(body->m_shapeOffset), transform)).Store(transform.r3);
		body->SetWorldTransform(transform.AsMatrix4());
	}
	SlConstraintBase::OnResetConstraint(bodyIsB);
}

// the bodies let go (SetBodies(0, 0), as the original has it inline)
SlConstraintBase::~SlConstraintBase()
{
	if (m_pBodyA != 0)
	{
		m_pBodyA->RemoveConstraint(this);
	}
	if (m_pBodyB != 0)
	{
		m_pBodyB->RemoveConstraint(this);
	}
	m_pBodyA = 0;
	m_pBodyB = 0;
	ResetRelativeRotation();
	if (m_pBodyA != 0)
	{
		m_pBodyA->m_constraints.Append(this);
	}
	if (m_pBodyB != 0)
	{
		m_pBodyB->m_constraints.Append(this);
	}
}

void SlConstraintBase::ResetRelativeRotation()
{
	if (m_pBodyA != 0 && m_pBodyB != 0)
	{
		Multiply(Inverse(SlMat(m_pBodyB->m_shapeTransform)), m_pBodyA->m_shapeTransform).Store(m_relativeRotation);
	}
	else
	{
		SlMat::IdentityRows().Store(m_relativeRotation);
	}
}

void SlConstraintBase::ResetConstraint(unsigned int bodyIsB)
{
	Lock();
	OnResetConstraint(bodyIsB);
	Unlock();
}

void SlConstraintBase::OnResetConstraint(unsigned int bodyIsB)
{
	SlBody* const body = bodyIsB != 0 ? m_pBodyB : m_pBodyA;
	if (body != 0)
	{
		body->Reset();
	}
}

void SlConstraintBase::SetBodies(SlBody* bodyA, SlBody* bodyB)
{
	if (m_pBodyA != 0)
	{
		m_pBodyA->RemoveConstraint(this);
	}
	if (m_pBodyB != 0)
	{
		m_pBodyB->RemoveConstraint(this);
	}
	m_pBodyB = bodyB;
	m_pBodyA = bodyA;
	ResetRelativeRotation();
	if (m_pBodyA != 0)
	{
		m_pBodyA->m_constraints.Append(this);
	}
	if (m_pBodyB != 0)
	{
		m_pBodyB->m_constraints.Append(this);
	}
}
