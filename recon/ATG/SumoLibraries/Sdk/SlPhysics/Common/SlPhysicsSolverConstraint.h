#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"

class SlBody;
class SlPhysicsReaction;
namespace SlSimdMath { class SlVector4; }

class SlPhysicsSolverConstraint
{
public:
	void GetBodyVelocitiesAlongConstraint(float& velocityA, float& velocityB);  // 0x00437610
	void GetBodyImpulseVelocitiesAlongConstraint(float& velocityA, float& velocityB);  // 0x004376E0
	void GetBodyCorrectionVelocitiesAlongConstraint(float& velocityA, float& velocityB);  // 0x004377C0
	void Setup(SlBody* bodyA, SlBody* bodyB, SlPhysicsReaction* reaction);  // 0x0043B610
	void SetupRelative(SlBody* bodyA, SlBody* bodyB, const SlSimdMath::SlVector4& direction, const SlSimdMath::SlVector4& armA,
		const SlSimdMath::SlVector4& armB, SlPhysicsReaction* reaction);  // 0x0043B6A0
	void SetImpulsePreviousApplied(float);  // 0x0043B720
	void UpdateJacobian(const SlSimdMath::SlVector4& armA, const SlSimdMath::SlVector4& armB);  // 0x0043B7E0
	void UpdateAngularComponent();  // 0x0043B8F0

	SlSimdMath::SlVector4 m_direction; // +0x0
	SlSimdMath::SlVector4 m_armCrossDirectionA; // +0x10
	SlSimdMath::SlVector4 m_directionCrossArmB; // +0x20
	SlSimdMath::SlVector4 m_angularComponentA; // +0x30
	SlSimdMath::SlVector4 m_angularComponentB; // +0x40
	SlBody* m_pBodyA; // +0x50
	SlBody* m_pBodyB; // +0x54
	float m_jacobian; // +0x58
	float m_invJacobian; // +0x5C
	float m_penetrationImpulse; // +0x60
	float m_impulsePreviousApplied; // +0x64
	float m_targetImpulse; // +0x68
	float m_penetrationTarget; // +0x6C
	float m_linearFactorA; // +0x70
	float m_linearFactorB; // +0x74
	float m_angularFactorA; // +0x78
	float m_angularFactorB; // +0x7C
	float m_impulseMin; // +0x80
	float m_impulseMax; // +0x84
};

// the solvers' unlimited impulse
const float kImpulseLimit = SL_F32_MAX;
