#pragma once
// Hand-written (docs/Overrides.csv: hand). SlPhysics' rigid body: a collision object that moves.
// Known: the vtable names and order (the original's SlBody vtable), the size (0x2F0, the constructor's allocation) and the
// members the constructor, Reset, the integrators and the solver use. Assumed: the member names.
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "SlPhysics/Common/Shared/SlPhysTransformRateClass.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"

class SlBodyTimeStep;
class SlCollShape;
class SlConstraintBase;
class SlPhysicsManager;
namespace SlSimdMath { class SlVector4; }

class SlBody : public SlCollisionObject
{
public:
	enum
	{
		kState_Asleep = 0x2,
		kState_Static = 0x4,
		kState_Frozen = 0x8
	};
	enum
	{
		kSleep_Asleep = 0,
		kSleep_Awake = 2,
		kSleep_Held = 3,            // set by the ball and chain, aeroplane and boat set-up (name guessed)
		kSleep_Never = 4
	};
	// the state bits read as ints (inline; Guessed: the names)
	int IsDynamic() const { return (m_stateFlags & kState_Static) == 0; }
	int IsUnfrozen() const { return (m_stateFlags & kState_Frozen) == 0; }

	SlBody();                                                       // 0x0042DE00
	virtual ~SlBody();                                              // 0x0042E0C0 (deleting 0x0042E010)
	virtual void SetWorldTransform(const SlSimdMath::SlMatrix4& matrix);   // 0x0042DBD0
	virtual void SetShape(SlCollShape* shape);                    // 0x0042DC30
	virtual SlBody* GetAsPhysicsBody();                           // 0x004014E0 (folded: return this)
	virtual const SlBody* GetAsPhysicsBody() const;               // 0x004014E0 (the same body)
	virtual void Reset();                                           // 0x0042E140
	virtual void ApplyAllExternalForces(const SlBodyTimeStep& step);  // 0x0042E650
	virtual void PrePhysics(float) {}
	virtual void Integrate(const SlBodyTimeStep& step);           // 0x0042E6E0
	virtual void PostPhysics(float) {}
	virtual void InitFromPhysicsBody(SlBody* other);               // 0x0042E310
	virtual void UpdateVelocity(float dt);                          // 0x0042ED00
	virtual void UpdatePosition(float dt);                          // 0x0042ED50
	virtual void SetMass(float mass);                               // 0x0042E260

	// the local inertia tensor (per unit mass) when one is given, then the mass again: a header
	// function, no copy (name guessed)
	void SetLocalInertia(const SlSimdMath::SlVector4* tensor)
	{
		if (tensor != 0)
		{
			m_localInertia = *tensor;
		}
		m_hasLocalInertia = tensor != 0;
		SetMass(m_mass);
	}

	void ResetWorldTransform(const SlSimdMath::SlMatrix4& transform);   // 0x004A5E50 (the transform set with the history reset)
	// a new velocity wakes a sleeping body that is no longer still (inline: in line in Ball::Reset)
	void SetLinearVelocity(const SlSimdMath::SlVector4& velocity)
	{
		m_velocity.m_linear = velocity;
		if ((m_stateFlags & kState_Asleep) != 0)
		{
			if (m_sleepState != kSleep_Never && BodyPracticallyStill() == 0 && m_sleepState != kSleep_Awake)
			{
				m_sleepTimer = 0.0f;
				m_sleepState = kSleep_Awake;
				m_stateFlags &= ~kState_Asleep;
			}
		}
	}
	void SetAngularVelocity(const SlSimdMath::SlVector4& velocity)
	{
		m_velocity.m_angular = velocity;
		if ((m_stateFlags & kState_Asleep) != 0)
		{
			if (m_sleepState != kSleep_Never && BodyPracticallyStill() == 0 && m_sleepState != kSleep_Awake)
			{
				m_sleepTimer = 0.0f;
				m_sleepState = kSleep_Awake;
				m_stateFlags &= ~kState_Asleep;
			}
		}
	}
	float GetGravityForce() const;                                  // 0x0042DDD0 (descriptive)
	void AddWorldTorque(const SlSimdMath::SlVector4& force, const SlSimdMath::SlVector4& arm);   // 0x0042E3C0
	void AddWorldForce(const SlSimdMath::SlVector4& force);             // 0x0042E410
	void AddWorldForce(const SlSimdMath::SlVector4& force, const SlSimdMath::SlVector4& arm);   // 0x0042E440
	void ClearForces();                                             // 0x0042E4B0
	void ApplyBodyTorqueImpulse(const SlSimdMath::SlVector4& impulse, const SlSimdMath::SlVector4& arm);   // 0x0042E4E0
	void ApplyBodyWorldImpulse(const SlSimdMath::SlVector4& impulse, const SlSimdMath::SlVector4& arm);   // 0x0042E580
	void UpdateMaxImpulse(const SlSimdMath::SlVector4& impulse);  // 0x0042E5E0
	void PredictLinearVelocity(SlPhysTransformRate& rate, float dt, const SlSimdMath::SlVector4& force) const;    // 0x0042E740
	void PredictAngularVelocity(SlPhysTransformRate& rate, float dt, const SlSimdMath::SlVector4& torque) const;  // 0x0042E8A0
	void PredictTransform(SlSimdMath::SlMatrix4& out, const SlPhysTransformRate& rate, float dt);         // 0x0042EA20
	void UpdateBaseClassTransform(unsigned int force);        // 0x0042EDE0
	void SetWorldTransformInternal(const SlSimdMath::SlMatrix4& transform, unsigned int atCentreOfMass);   // 0x0042EF90
	float GetImpulseDenominator(const SlSimdMath::SlVector4& point, const SlSimdMath::SlVector4& normal) const;   // 0x0042F490
	int BodyPracticallyStill();                                     // 0x0042F540
	void RemoveConstraint(SlConstraintBase* constraint);          // 0x0042FCA0
	void ResetConstraints();                                        // 0x0042FD00
	// a new sleep state, the body woken (inline everywhere)
	void SetSleepState(int state)
	{
		if (m_sleepState != state)
		{
			m_stateFlags &= ~kState_Asleep;
			m_sleepTimer = 0.0f;
			m_sleepState = state;
		}
	}
	void GetVelocityAtOffset(const SlSimdMath::SlVector4& offset, SlSimdMath::SlVector4& velocity) const;   // 0x004375C0
	// the solver's gathered velocity change made the velocity
	void SolverWriteVelocities();                                    // in line on the PC (/GL)
	// the velocity that moves previous to current (the time scale's x is 1 / the time step)
	void GetRateFromTransforms(const SlSimdMath::SlMatrix4& current, const SlSimdMath::SlMatrix4& previous,
		const SlSimdMath::SlVector4& timeScale, SlPhysTransformRate& rate);   // 0x0042F5D0

	SlSimdMath::SlMatrix4 m_bodyTransform;        // +0xF0 at the centre of mass
	SlSimdMath::SlVector4 m_scale;                // +0x130 the axis lengths (1)
	SlSimdMath::SlMatrix4 m_previousTransform;    // +0x140
	SlPhysTransformRate m_velocity;               // +0x180 linear, then angular
	SlPhysTransformRate m_impulseVelocity;        // +0x1A0 the velocity change gathered by the solver
	SlPhysTransformRate m_correction;             // +0x1C0 the position correction, added for one step
	SlSimdMath::SlMatrix4 m_inertia;              // +0x1E0
	SlSimdMath::SlMatrix4 m_inverseInertia;       // +0x220
	SlSimdMath::SlVector4 m_localInertia;         // +0x260 the setup's tensor (per unit mass)
	SlSimdMath::SlVector4 m_maxImpulse;           // +0x270
	SlSimdMath::SlVector4 m_force;                // +0x280
	SlSimdMath::SlVector4 m_torque;               // +0x290
	SlCoreArray<SlConstraintBase* > m_constraints;    // +0x2A0
	SlPhysicsManager* m_pManager;                 // +0x2AC the manager the body was added to (its gravity scale)
	float m_linearDamping;                          // +0x2B0
	float m_angularDamping;                         // +0x2B4
	float m_mass;                                   // +0x2B8
	float m_inverseMass;                            // +0x2BC
	float m_inverseMassScale;                       // +0x2C0 (1)
	int m_integrationSubSteps;                     // +0x2C4 integration steps per physics step (1)
	int m_trackImpulse;                             // +0x2C8
	int m_useGravity;                               // +0x2CC
	int m_hasLocalInertia;                          // +0x2D0
	int m_sleepState;                               // +0x2D4
	float m_sleepTimer;                             // +0x2D8
	float m_sleepLinearSq;                          // +0x2DC
	float m_sleepAngularSq;                         // +0x2E0
};
