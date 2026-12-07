#pragma once
// Hand-written (docs/Overrides.csv: hand). SlPhysics' constraint solver: the reaction factors, the
// constraint base class, the contact constraint and the solver itself.
// Known: the class and member function names (the original's symbols), the sizes (strides 0x90 /
// 0x130), the vtable order of SlConstraintBase and the members the solver, the physics manager and
// BallOnChain use; SlConstraintBallSocket's methods (the original's symbols) and its vtable.
// Assumed: the member names.
#include "SlPhysics/Common/SlPhysicsSolverConstraint.h"
#include "SlBodyTimeStepClass.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlCoreLockable.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlPhysTransformRateClass.h"
#include "SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class SlBody;
class SlCollisionPoint;
class SlCollisionResult;
namespace SlSimdMath { class SlVector4; }

// How strongly a constraint moves each of its two bodies (1: fully, 0: not at all). A constraint
// keeps one (all 1 at construction); SlPhysicsSolverConstraint::Setup copies it, a null one
// meaning all 1.
class SlPhysicsReaction
{
public:
	float m_linearFactorA;                  // +0x0
	float m_linearFactorB;                  // +0x4
	float m_angularFactorA;                 // +0x8
	float m_angularFactorB;                 // +0xC
};

// A joint between two bodies (SlConstraintBallSocket is the one the game makes). The physics
// manager asks each active one (m_active) for its solver rows every step.
class SlConstraintBase : public SlCoreLockable
{
public:
	SlConstraintBase()
	{
		m_pBodyA = 0;
		m_pBodyB = 0;
		m_reaction.m_linearFactorA = 1.0f;
		m_reaction.m_linearFactorB = 1.0f;
		m_reaction.m_angularFactorA = 1.0f;
		m_reaction.m_angularFactorB = 1.0f;
		m_active = 0;
	}
	virtual ~SlConstraintBase();                                    // 0x004CC200 (deleting 0x004CC1C0)
	// adds the constraint's rows to the solver's array, set up for this step
	virtual void SetupSolve(SlCoreArray<SlPhysicsSolverConstraint >& constraints, const SlBodyTimeStep& step) = 0;
	// the side of the constraint the body is on reset (SlBody::ResetConstraints)
	virtual void ResetConstraint(unsigned int bodyIsB);             // 0x004CC6B0
	virtual void OnResetConstraint(unsigned int bodyIsB);           // 0x004CC700

	void ResetRelativeRotation();                                   // 0x004CC260
	void SetBodies(SlBody* bodyA, SlBody* bodyB);               // 0x004CC720

	// the lockable base (held while the constraint is reset) sits at +0x10: the vfptr is padded to the
	// class's 16-byte alignment
	SlSimdMath::SlMatrix4 m_relativeRotation;     // +0x20 (ResetRelativeRotation)
	SlPhysicsReaction m_reaction;         // +0x60
	SlBody* m_pBodyA;                     // +0x70
	SlBody* m_pBodyB;                     // +0x74
	int m_active;                           // +0x78
};

// A ball and socket joint: a pivot in each body's space (in the world for a missing body) held
// together by three rows, one along each world axis.
class SlConstraintBallSocket : public SlConstraintBase
{
public:
	SlConstraintBallSocket();                                       // 0x004CB780 (deleting destructor 0x004CB800)
	virtual ~SlConstraintBallSocket() {}                            // inline: resets the vptr in the deleting destructor
	virtual void SetupSolve(SlCoreArray<SlPhysicsSolverConstraint >& constraints, const SlBodyTimeStep& step);   // 0x004CB880
	virtual void OnResetConstraint(unsigned int bodyIsB);           // 0x004CBAC0

	void InternalSolveSetup(SlCoreArray<SlPhysicsSolverConstraint >& constraints, const SlBodyTimeStep& step,
		const SlSimdMath::SlVector4& axisX, const SlSimdMath::SlVector4& axisY,
		const SlSimdMath::SlVector4& axisZ);  // 0x004CB8B0 (the array in EAX, the rest on the stack)
	void SetPivots(const SlSimdMath::SlVector4& pivotA, const SlSimdMath::SlVector4& pivotB);   // 0x004CB840

	SlSimdMath::SlVector4 m_pivotA;       // +0x80 in body A's space
	SlSimdMath::SlVector4 m_pivotB;       // +0x90 in body B's space
	SlSimdMath::SlVector4 m_worldArmA;    // +0xA0 the pivot turned to the world (from A's centre)
	SlSimdMath::SlVector4 m_worldArmB;    // +0xB0
};

// The solver's rows for one contact point: along the normal and (while the point has friction)
// across it, the friction row limited by the normal impulse times the point's coefficient.
class SlPhysicsSolverContactConstraint
{
public:
	void Setup(SlCollisionPoint* point, const SlBodyTimeStep& step);   // 0x0043B200

	SlPhysicsSolverConstraint m_normal;   // +0x000
	SlPhysicsSolverConstraint m_friction; // +0x090
	SlCollisionPoint* m_pPoint;           // +0x120
	int m_hasFriction;                      // +0x124
};

// The sequential impulse solver: a contact constraint per touching point and the rows the
// constraints add, iterated, the impulses written back to the points and the velocity changes to
// the bodies. The ms_bIgnore* switches (debug variables) leave out a kind of row.
class SlPhysicsSolver
{
public:
	enum
	{
		kPhase_SetUp = 0,
		kPhase_Normal = 1,
		kPhase_Friction = 2,
		kPhase_BodyConstraints = 3,
		kPhase_Penetration = 4,
		kPhase_WriteResults = 5
	};

	SlPhysicsSolver() : m_phase(kPhase_SetUp) {}
	~SlPhysicsSolver()
	{
	}

	void Reserve(unsigned int count);                               // 0x00437890 (the solver in ESI, the count in EAX)
	void SolveSetupContacts(SlCollisionResult* result, const SlBodyTimeStep& step);    // 0x00437930 (the solver in EAX)
	void SolveSetupConstraint(SlConstraintBase* constraint, const SlBodyTimeStep& step);  // 0x00437A60 (the constraint in ECX, the step in EDX)
	void SolveApplyImpulses(SlPhysicsSolverConstraint& constraint, float impulse, SlPhysTransformRate& rateA, SlPhysTransformRate& rateB);  // 0x00437FD0
	void SolveConstraint(SlPhysicsSolverConstraint& constraint);  // 0x00437E20
	void SolvePenetration(SlPhysicsSolverConstraint& constraint); // 0x00437F00
	void SolveAllConstraints(const SlBodyTimeStep& step, unsigned int iterations);   // 0x00437AF0 (the solver in ESI; the step is not passed)
	void WriteSolverResults();                                      // 0x00437C50 (the solver in EDX)
	static float GetRelativeVelocity(SlCollisionPoint* point);    // 0x00438090

	static int ms_bIgnoreFriction;          // 0x00E9A8B8
	static int ms_bIgnoreNormal;            // 0x00E9A8BC
	static int ms_bIgnorePenetration;       // 0x00E9A8C0
	static int ms_bIgnoreBodyConstraints;   // 0x00E9A8C4

	SlCoreArray<SlPhysicsSolverContactConstraint > m_contacts;     // +0x00
	SlCoreArray<SlPhysicsSolverConstraint > m_constraints;         // +0x0C
	int m_phase;                            // +0x18 what the solver is doing (kPhase_*)
};
