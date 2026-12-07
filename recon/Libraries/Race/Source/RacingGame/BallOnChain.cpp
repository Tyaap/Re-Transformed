#include "BallOnChain.h"
#include "Libraries/Race/Source/RacingGame/CollisionTypes.h"
#include "BallOnChainCollisionListener.h"
#include "RacerCollisionListener.h"
#include "SeSceneGraph/Common/SeGraphNode.h"
#include "SeSceneGraph/Common/SeTransform.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsSolverClasses.h"
#include "SlPhysics/Common/Shared/SlPhysicsArray.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <stdio.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/World.h"
#include "Libraries/Race/Source/WeaponManager.h"
#include "WeaponObject.h"
#include "WeaponObject_Blast.h"
#include "SlPhysics/Common/Shared/CarPhysics.h"
#include "SlPhysics/Common/Shared/SlBoatPhysics.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"

#include "SeCore/Common/SeNodeBase.inl"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include <math.h>
#include "RaceHandler.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/RacingGame/eVehicleTypes.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// The ball and chain one racer can drag behind its vehicle: a sphere body (m_pBall), up to four
// chain link bodies (m_pLinks, their count in m_numLinks) and the ball and socket joints that join
// them (m_pConstraints, one more than the links: vehicle - link 0 - ... - last link - ball).
// m_anchorVelocity holds the velocity of the anchor point on the vehicle body, m_anchorPosition
// its world position.
//
// Guesses: the k* names, the
// locals, the names of the new members (link nodes and transforms, pivots).

static SlSimdMath::SlVector4 s_vBallInertia = SlSimdMath::SlVec(0.1f, 1.0f, 0.1f, 0.0f);          // 0x00C54EB0
static SlSimdMath::SlVector4 s_vChainLinkInertia = SlSimdMath::SlVec(0.01f, 20.0f, 0.01f, 0.0f);  // 0x00C54EC0

namespace
{
	const unsigned int kMaxLinks = 4;
	const unsigned int kMaxConstraints = 5;
	const unsigned int kMaxLinkNodes = 5;

	const float kBallBaseRadius = 0.38314f;
	const float kBallMass = 1000.0f;
	const float kChainLinkMass = 10.0f;
	const float kAngularDampingBall = 0.5f;
	const float kAngularDampingChain = 0.1f;
	const float kDragCoefficient = 0.0022f;
	const float kDefaultBallRadius = 0.35f;
	const float kLinkRadius = 0.02f;
	const unsigned int kChainUserFlags = kBodyUser_Chain;
	const unsigned int kBallCollisionFlags = CollisionTypes_World | CollisionTypes_Unknown4 | CollisionTypes_Racer | CollisionTypes_Unknown20 | CollisionTypes_Unknown40;

	const float kGravity = -9.81f;
	const float kUpDamping = 0.95f;
	const float kFallDamping = 0.75f;
	const float kSideDamping = 0.75f;
}

// into the world: the five constraints, the four chain link bodies and the ball's body
void BallOnChain::AddToWorld()
{
	for (unsigned int i = 0; i < 5; ++i)
	{
		SlConstraintBase* const constraint = m_pConstraints[i];
		if (constraint != 0)
		{
			SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddConstraint(constraint);
		}
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlBody* const link = m_pLinks[i];
		if (link != 0)
		{
			SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddDynamicBody(link);
		}
	}
	SlBody* const ball = m_pBall;
	if (ball != 0)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->AddDynamicBody(ball);
	}
}

void BallOnChain::RemoveFromWorld()
{
	for (unsigned int i = 0; i < 5; ++i)
	{
		SlConstraintBase* const constraint = m_pConstraints[i];
		if (constraint != 0)
		{
			SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveConstraint(constraint);
		}
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		SlBody* const link = m_pLinks[i];
		if (link != 0)
		{
			SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(link);
		}
	}
	SlBody* const ball = m_pBall;
	if (ball != 0)
	{
		SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->RemoveBody(ball);
	}
}

// Drag on the ball: speed squared * 0.0022 * pi/2 * mass, against the direction of travel.
void BallOnChain::ApplySphereDrag()
{
	using namespace SlSimdMath;
	SlBody* const ball = m_pBall;
	const SlVec velocity(ball->m_velocity.m_linear);
	const SlVec inverse = SplatX(InvLength(Dot3(velocity, velocity)));
	const float speed = (Dot3(velocity, velocity) * inverse).X();
	const float drag = static_cast<float>(speed * kDragCoefficient * speed * kHalfPi * ball->m_mass);
	const SlVector4 force = SlVec::Splat(-drag) * (inverse * velocity);
	ball->AddWorldForce(force);
}

BallOnChain::~BallOnChain()
{
	for (unsigned int i = 0; i < kMaxConstraints; ++i)
	{
		SlPhysicsAllocator::Destruct(m_pConstraints[i]);
		m_pConstraints[i] = 0;
	}
	for (unsigned int i = 0; i < kMaxLinks; ++i)
	{
		SlPhysicsAllocator::Destruct(m_pLinks[i]);
		m_pLinks[i] = 0;
	}
	SlPhysicsAllocator::Destruct(m_pBall);
	m_pBall = 0;
}

// Mass, inertia and damping of the ball (scaled with its radius) and the links, then the
// constraint softness: the first joint has none, the last one takes the ball/link mass ratio.
void BallOnChain::UpdateSystemSetup()
{
	SlBody* const ball = m_pBall;
	const float ratio = static_cast<SlCollShapeSphere*>(ball->m_pShape)->m_radius / kBallBaseRadius;
	ball->SetMass(ratio * kBallMass);
	(SlSimdMath::SlVec::Splat(ratio) * SlSimdMath::SlVec(s_vBallInertia)).Store(ball->m_localInertia);
	ball->m_hasLocalInertia = 1;
	ball->SetMass(ball->m_mass);
	ball->m_angularDamping = kAngularDampingBall;
	ball->m_linearDamping = 0.0f;
	ball->m_useGravity = 0;
	for (unsigned int i = 0; i < m_numLinks; ++i)
	{
		SlBody* const link = m_pLinks[i];
		if (link != 0)
		{
			link->SetMass(kChainLinkMass);
			link->m_localInertia = s_vChainLinkInertia;
			link->m_hasLocalInertia = 1;
			link->SetMass(link->m_mass);
			link->m_angularDamping = kAngularDampingChain;
			link->m_linearDamping = 0.0f;
			link->m_useGravity = 0;
		}
	}
	const unsigned int numLinks = m_numLinks;
	for (unsigned int i = 0; i < numLinks + 1; ++i)
	{
		if (i == 0)
		{
			SlConstraintBallSocket* const constraint = m_pConstraints[0];
			constraint->m_reaction.m_angularFactorA = 0.0f;
			constraint->m_reaction.m_linearFactorA = 0.0f;
		}
		else if (i == numLinks)
		{
			SlConstraintBallSocket* const constraint = m_pConstraints[i];
			const float massRatio = constraint->m_pBodyA->m_inverseMass * constraint->m_pBodyB->m_mass;
			const float scale = massRatio * 0.25f;
			m_pConstraints[i]->m_reaction.m_linearFactorB = scale > 1.0f ? scale : 1.0f;
			m_pConstraints[i]->m_reaction.m_angularFactorB = scale > 1.0f ? scale : 1.0f;
		}
	}
}

// Puts the ball and the links back at the anchor: they take the anchor point's velocity and its
// world position is refreshed.
void BallOnChain::Reset()
{
	m_blend = 0.0f;
	m_blendTarget = 0.0f;
	// the model's body pointer is read through a reference (re-read after the stores)
	SlBody* const& vehicle = m_pVehicleModel->m_pBody;
	if (vehicle == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	SlSimdMath::SlVector4& anchorVelocity = m_anchorVelocity;
	SlVec(g_SlVector4_Zero).Store(m_anchorPosition);
	SlVec(g_SlVector4_Zero).Store(anchorVelocity);
	const SlConstraintBallSocket* const first = m_pConstraints[0];
	if (first != 0)
	{
		// velocity of the pivot: angular velocity x pivot + linear velocity
		const SlVec spin = Cross3(SlVec(vehicle->m_velocity.m_angular), SlVec(first->m_worldArmA));
		spin.Store(anchorVelocity);
		(spin + SlVec(vehicle->m_velocity.m_linear)).Store(anchorVelocity);
		// world position of the pivot
		TransformPoint(SlVec(m_pConstraints[0]->m_worldArmA), m_pVehicleModel->m_pBody->m_shapeTransform).Store(m_anchorPosition);
	}
	m_pVehicleModel->m_pBody->ResetConstraints();
	for (unsigned int i = 0; i < m_numLinks; ++i)
	{
		SlBody* const link = m_pLinks[i];
		if (link != 0)
		{
			link->SetLinearVelocity(anchorVelocity);
		}
	}
	SlBody* const ball = m_pBall;
	if (ball != 0)
	{
		ball->SetLinearVelocity(anchorVelocity);
	}
}

// Contacts of the ball with something the racer's vehicle does not collide with get no impulse.
void BallOnChainCollisionListener::OnPreSolveSetup(SlCollisionResult* result, const SlBodyTimeStep&)
{
	const unsigned int interested = RacerCollisionListener::GetVehicleInterestedCollisionMaterials(m_pRacer);
	for (unsigned int i = 0; i < result->m_points.m_count; ++i)
	{
		SlCollisionPoint* const point = &result->m_points.m_pData[i];
		const SlCollisionObject* other = point->m_pObjectA;
		if ((other->m_userFlags & kBodyUser_Chain) != 0)
		{
			other = point->m_pObjectB;
		}
		if ((static_cast<unsigned char>(other->m_userFlags) & 0x70) == 0 &&
			(interested & RacerCollisionListener::RemoveIgnoredFlags(point->m_material[0])) == 0)
		{
			float* const impulse = point->m_impulseScale;
			impulse[0] = 0.0f;
			impulse[1] = 0.0f;
			impulse[2] = 0.0f;
			impulse[3] = 0.0f;
		}
	}
}

// Turns the bodies and the joints on or off; the ball is put back at the anchor when it comes on.
void BallOnChain::SetEnabled(unsigned int enabled)
{
	SlBody* const ball = m_pBall;
	const unsigned int ballFlags = ball->m_stateFlags;
	ball->SetActive(enabled);
	for (unsigned int i = 0; i < kMaxLinks; ++i)
	{
		if (m_pLinks[i] != 0)
		{
			m_pLinks[i]->SetActive(enabled);
		}
	}
	for (unsigned int i = 0; i < kMaxConstraints; ++i)
	{
		SlConstraintBallSocket* const constraint = m_pConstraints[i];
		if (constraint != 0)
		{
			constraint->m_active = enabled;
		}
	}
	if ((ballFlags & 1) == 0 && enabled != 0)
	{
		Reset();
	}
}

void BallOnChain::Update(float dt)
{
	using namespace SlSimdMath;
	if (m_pVehicleModel->m_pBody == 0 || (m_pVehicleModel->m_pBody->m_stateFlags & SlBody::kState_Active) == 0)
	{
		return;
	}
	if (m_blend == 0.0f || m_blend == 1.0f)
	{
		const WeaponObject* const weapon = RaceHandler::m_pWorld->m_pWeaponManager->FindExistingWeapon(m_pRacer, ::kWPN_BLAST);
		const bool armed = weapon != 0 && weapon->m_pBlast->m_state == 0;
		if (((m_pRacer->m_statusController.m_activeStatusMask & ::status_Shield) == 0 && !armed) ||
			m_pRacer->m_driveMode != ::eDriveMode_Car)
		{
			m_blendTarget = 0.0f;
		}
		else
		{
			m_blendTarget = 1.0f;
		}
	}
	SlMoveTowards(&m_blend, m_blendTarget, dt * 6.0f);

	// the anchor: the first joint's pivot on the vehicle
	const SlConstraintBallSocket* const first = m_pConstraints[0];
	TransformPoint(SlVec(first->m_worldArmA), m_pVehicleModel->m_pBody->m_shapeTransform).Store(m_anchorPosition);
	SlVector4 velocity;
	velocity = SlVec(m_pVehicleModel->m_pBody->m_velocity.m_linear);
	if (first != 0)
	{
		m_pVehicleModel->m_pBody->GetVelocityAtOffset(first->m_worldArmA, velocity);
	}
	SlVector4 change;
	change = SlVec(velocity) - SlVec(m_anchorVelocity);

	// the racer's up axis
	Racer* const racer = m_pRacer;
	SlVec up;
	switch (racer->m_driveMode)
	{
	default:
		up = SlVec(static_cast<CarPhysics*>(racer->m_models[::eVehicleType_Car].m_pBody)->m_appliedGravity) * SlVec(-1.0f, -1.0f, -1.0f, -1.0f);
		break;
	case ::eDriveMode_Plane:
		up = SlVec(static_cast<SlAeroplane*>(racer->m_models[::eVehicleType_Plane].m_pBody)->m_trackFrame.row[1]);
		break;
	case ::eDriveMode_Boat:
	{
		const BoatPhysics* const boat = static_cast<BoatPhysics*>(racer->m_models[::eVehicleType_Boat].m_pBody);
		up = SlVec(boat->m_waterSurface.m_found != 0 ? boat->m_waterSurface.m_usedNormal : g_SlVector4_YAxis);
		break;
	}
	}
	up = Normalise3(up);

	// the chain's weight under the world's gravity
	float gravity;
	if (racer->GetPhysicsBody() == 0)
	{
		gravity = kGravity;
	}
	else
	{
		const SlBody* const body = m_pRacer->GetPhysicsBody();
		const float scale = body->m_pManager != 0 ? body->m_pManager->m_gravityScale : 1.0f;
		gravity = body->m_inverseMassScale * kGravity * scale;
	}
	for (unsigned int i = 0; i < m_numLinks; ++i)
	{
		SlBody* const link = m_pLinks[i];
		const SlVector4 force(SlVec::Splat(link->m_mass * gravity) * up);
		link->AddWorldForce(force);
	}
	{
		const SlVector4 force(SlVec::Splat(m_pBall->m_mass * gravity) * up);
		m_pBall->AddWorldForce(force);
	}

	// the change of the anchor's velocity, damped, taken by the links and the ball
	const float along = Dot3(SlVec(change), up).X();
	const SlVec alongUp = SlVec::Splat(along) * up;
	const SlVec across = SlVec(change) - alongUp;
	const float upDamping = 0.0f < along ? kUpDamping : kFallDamping;
	const SlVec damped = SlVec::Splat(kSideDamping) * across + SlVec::Splat(upDamping) * alongUp;
	for (unsigned int i = 0; i < m_numLinks; ++i)
	{
		SlBody* const link = m_pLinks[i];
		if (link != 0)
		{
			link->SetLinearVelocity(SlVector4(SlVec(link->m_velocity.m_linear) + damped));
		}
	}
	SlBody* const ball = m_pBall;
	if (ball != 0)
	{
		ball->SetLinearVelocity(SlVector4(damped + SlVec(ball->m_velocity.m_linear)));
	}
	m_anchorVelocity = velocity;

	// the link nodes, with every joint locked
	const unsigned int count = m_numLinks + 1;
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pConstraints[i]->Lock();
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		const SlConstraintBallSocket* const constraint = m_pConstraints[i];
		SlMatrix4 previous;
		CopyMatrix(previous, m_linkTransforms[i]);
		const SlMatrix4& a = constraint->m_pBodyA->m_shapeTransform;
		const SlMatrix4& b = constraint->m_pBodyB->m_shapeTransform;
		// body B in body A's frame
		SlMatrix4 relative;
		InverseRotate(SlVec(b.row[0]), a).Store(relative.row[0]);
		InverseRotate(SlVec(b.row[1]), a).Store(relative.row[1]);
		InverseRotate(SlVec(b.row[2]), a).Store(relative.row[2]);
		SlVec position = InverseTransformPoint(b.row[3], a);
		// the end joints: at their pivots
		const SlSimdMath::SlVector4* pivot = 0;
		if (i == 0)
		{
			pivot = &m_firstLinkPivot;
		}
		else if (i == m_numLinks)
		{
			pivot = &m_ballPivotOffset;
		}
		if (pivot != 0)
		{
			const SlVec point(*pivot);
			position = SplatY(point) * SlVec(relative.row[1]) + SplatX(point) * SlVec(relative.row[0]) +
				(SplatZ(point) * SlVec(relative.row[2]) + position);
		}
		// the gap between the joint's two pivots closed
		const SlVec gap = TransformPoint(SlVec(constraint->m_pivotA), a) - TransformPoint(SlVec(constraint->m_pivotB), b);
		(position + InverseRotate(gap, a)).Store(relative.row[3]);

		SlVec row0(relative.row[0]);
		SlVec row1(relative.row[1]);
		SlVec row2(relative.row[2]);
		SlVec row3(relative.row[3]);
		if (0.0f < m_blend)
		{
			if (m_blend < 1.0f)
			{
				const float t = m_blend;
				SlVector4 stored;
				SlVector4 simulated;
				{
					SlSimdMath::SlVector4& rotation = stored;
					const float m00 = previous.row[0].X(), m01 = previous.row[0].Y(), m02 = previous.row[0].Z();
					const float m10 = previous.row[1].X(), m11 = previous.row[1].Y(), m12 = previous.row[1].Z();
					const float m20 = previous.row[2].X(), m21 = previous.row[2].Y(), m22 = previous.row[2].Z();
					const float trace = m22 + m00 + m11;
					if (0.0f < trace)
					{
						const float root = sqrtf(trace + 1.0f);
						const float k = 0.5f / root;
						rotation.X() = k * (m12 - m21);
						rotation.Y() = (m20 - m02) * k;
						rotation.Z() = (m01 - m10) * k;
						rotation.W() = 0.5f * root;
					}
					else if (m11 < m00 && m22 < m00)
					{
						const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
						const float k = 0.5f / root;
						rotation.X() = root * 0.5f;
						rotation.Y() = k * (m10 + m01);
						rotation.Z() = (m02 + m20) * k;
						rotation.W() = (m12 - m21) * k;
					}
					else if (m11 > m22)
					{
						const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
						const float k = 0.5f / root;
						rotation.X() = k * (m10 + m01);
						rotation.Y() = root * 0.5f;
						rotation.Z() = (m21 + m12) * k;
						rotation.W() = (m20 - m02) * k;
					}
					else
					{
						const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
						const float k = 0.5f / root;
						rotation.X() = k * (m02 + m20);
						rotation.Y() = (m21 + m12) * k;
						rotation.Z() = root * 0.5f;
						rotation.W() = (m01 - m10) * k;
					}
				}
				{
					SlSimdMath::SlVector4& rotation = simulated;
					const float m00 = relative.row[0].X(), m01 = relative.row[0].Y(), m02 = relative.row[0].Z();
					const float m10 = relative.row[1].X(), m11 = relative.row[1].Y(), m12 = relative.row[1].Z();
					const float m20 = relative.row[2].X(), m21 = relative.row[2].Y(), m22 = relative.row[2].Z();
					const float trace = m22 + m00 + m11;
					if (0.0f < trace)
					{
						const float root = sqrtf(trace + 1.0f);
						const float k = 0.5f / root;
						rotation.X() = k * (m12 - m21);
						rotation.Y() = (m20 - m02) * k;
						rotation.Z() = (m01 - m10) * k;
						rotation.W() = 0.5f * root;
					}
					else if (m11 < m00 && m22 < m00)
					{
						const float root = sqrtf(((m00 + 1.0f) - m11) - m22);
						const float k = 0.5f / root;
						rotation.X() = root * 0.5f;
						rotation.Y() = k * (m10 + m01);
						rotation.Z() = (m02 + m20) * k;
						rotation.W() = (m12 - m21) * k;
					}
					else if (m11 > m22)
					{
						const float root = sqrtf(((m11 + 1.0f) - m00) - m22);
						const float k = 0.5f / root;
						rotation.X() = k * (m10 + m01);
						rotation.Y() = root * 0.5f;
						rotation.Z() = (m21 + m12) * k;
						rotation.W() = (m20 - m02) * k;
					}
					else
					{
						const float root = sqrtf(((m22 + 1.0f) - m00) - m11);
						const float k = 0.5f / root;
						rotation.X() = k * (m02 + m20);
						rotation.Y() = (m21 + m12) * k;
						rotation.Z() = root * 0.5f;
						rotation.W() = (m01 - m10) * k;
					}
				}
				SlVec from = SlVec(simulated);
				float cosine = Dot4(from, SlVec(stored)).X();
				if (0.0f > cosine)
				{
					cosine = -cosine;
					from = SlVec::Zero() - from;
				}
				float fromWeight;
				float toWeight;
				if (static_cast<double>(cosine) < kSlerpLimit)
				{
					const float angle = acosf(cosine);
					const float inverse = 1.0f / sinf(angle);
					fromWeight = sinf((1.0f - t) * angle) * inverse;
					toWeight = sinf(angle * t) * inverse;
				}
				else
				{
					fromWeight = 1.0f - t;
					toWeight = t;
				}
				SlVector4 blended;
				blended = SlVec::Splat(toWeight) * SlVec(stored) + SlVec::Splat(fromWeight) * from;
				QuaternionRows(blended, row0, row1, row2);
				SlVector4 origin;
				origin = Lerp(SlVec(relative.row[3]), SlVec(previous.row[3]), m_blend);
				origin.W() = 1.0f;
				row3 = SlVec(origin);
			}
			else
			{
				row0 = SlVec(previous.row[0]);
				row1 = SlVec(previous.row[1]);
				row2 = SlVec(previous.row[2]);
				row3 = SlVec(previous.row[3]);
			}
		}
		SeInstanceTransformNode* const node = m_pLinkNodes[i];
		node->SignalDirty();
		node->m_bLocalChanged = 1;
		row0.Store(node->m_local.row[0]);
		row1.Store(node->m_local.row[1]);
		row2.Store(node->m_local.row[2]);
		row3.Store(node->m_local.row[3]);
	}
	for (unsigned int i = 0; i < count; ++i)
	{
		m_pConstraints[i]->Unlock();
	}
	ApplySphereDrag();
}

// Builds the chain under the vehicle's model node: the nodes "chain0<chain>_link01".."05" found
// below it give the links (their transforms kept, the first one's offset from its parent is the
// anchor on the vehicle; the vehicle model is put back to its definition's transforms then), each
// link a thin y cylinder of the distance to the node before it, then "chain0<chain>_linkend" sizes
// the ball (its distance below the last link, 0.35 without the node). Ball and socket joints join
// vehicle, links and ball, each pivot half a link from the link's centre.
void BallOnChain::CreatePhysicsConstraints(SeInstanceTransformNode* root, unsigned int chain)
{
	using namespace SlSimdMath;
	SePtr<SeGraphNode> found;
	SePtr<SeInstanceTransformNode> node;
	unsigned int count = 0;
	SlVector4 parentPosition;
	SlMatrix4A transform;
	SlVector4 offsets[kMaxLinkNodes];      // from the node before (the first: from its parent)
	SlVector4 pivots[kMaxLinkNodes];       // the top of each link in its own space
	SlVector4 positions[kMaxLinkNodes];
	char name[20];
	for (unsigned int i = 0; i < kMaxLinkNodes; ++i)
	{
		sprintf_s(name, sizeof(name), "chain0%d_link0%d", chain, i + 1);
		found = root->FindNodeByName(name);
		if (found.Get() != 0)
		{
			node = SePtr<SeInstanceTransformNode>(found);
			m_pLinkNodes[count] = node.Get();
			if (i == 0)
			{
				const SePtr<SeInstanceTransformNode> parent(node->GetParent());
				parentPosition = SlVec(parent->m_world.row[3]);
				VehicleModel_ResetTransformsToDefinition(found);
			}
			SlSimdMath::SlMatrix4& linkTransform = m_linkTransforms[count];
			linkTransform.row[0] = node->m_local.row[0];
			linkTransform.row[1] = node->m_local.row[1];
			linkTransform.row[2] = node->m_local.row[2];
			linkTransform.row[3] = node->m_local.row[3];
			positions[i] = SlVec(node->m_world.row[3]);
			if (i == 0)
			{
				offsets[0] = SlVec(positions[0].m) - SlVec(parentPosition.m);
			}
			else
			{
				offsets[i] = SlVec(positions[i].m) - SlVec(positions[i - 1].m);
				const float length = Sqrt(Dot3(SlVec(offsets[i].m), SlVec(offsets[i].m))).X();
				offsets[i] = SlVec(0.0f, -length, 0.0f, 0.0f);
			}
			++count;
		}
	}

	SlVec(SlSimdMath::cXAxis).Store(transform.r0);
	SlVec(SlSimdMath::cYAxis).Store(transform.r1);
	SlVec(SlSimdMath::cZAxis).Store(transform.r2);
	SlVec(SlSimdMath::cWAxis).Store(transform.r3);
	m_numLinks = count - 1;
	for (unsigned int i = 0; i < m_numLinks; ++i)
	{
		SlVec(positions[i].m).Store(transform.r3);
		offsets[i + 1] = 0.5f * SlVec(offsets[i + 1].m);
		pivots[i] = -1.0f * SlVec(offsets[i + 1].m);
		if (i == 0)
		{
			SlVec(pivots[0].m).Store(m_firstLinkPivot);
		}
		SlCollShapeCylinder* const shape = SlPhysicsAllocator::Construct<SlCollShapeCylinder>();
		shape->m_collisionFlags = 0;
		shape->m_collisionType = 0;
		shape->m_radius = kLinkRadius;
		shape->m_axis = 1;
		shape->m_halfHeight = pivots[i].Y();
		m_pLinks[i] = SlPhysicsAllocator::Construct<SlBody>();
		m_pLinks[i]->m_stateFlags |= SlCollisionObjectBase::kState_KeepInBroadphase;
		m_pLinks[i]->SetShape(shape);
		m_pLinks[i]->SetSleepState(SlBody::kSleep_Held);
		m_pLinks[i]->m_userFlags = kChainUserFlags;
		m_pLinks[i]->SetWorldTransform(transform.AsMatrix4());
	}

	sprintf_s(name, sizeof(name), "chain0%d_linkend", chain);
	found = root->FindNodeByName(name);
	node = SePtr<SeInstanceTransformNode>(found);
	float radius = kDefaultBallRadius;
	if (node.Get() != 0)
	{
		const unsigned int last = m_numLinks;
		const SlVec toEnd = SlVec(node->m_world.row[3]) - SlVec(positions[last].m) + 2.0f * SlVec(pivots[last - 1].m);
		radius = Sqrt(Dot3(toEnd, toEnd)).X();
	}
	const unsigned int last = m_numLinks;
	pivots[last] = SlVec(0.0f, pivots[last - 1].Y() + radius, 0.0f, 0.0f);
	SlVec(positions[last].m).Store(transform.r3);
	(SlVec(pivots[last].m) - SlVec(pivots[last - 1].m)).Store(m_ballPivotOffset);
	SlCollShapeSphere* const sphere = SlPhysicsAllocator::Construct<SlCollShapeSphere>();
	sphere->m_radius = radius;
	sphere->m_collisionFlags = kBallCollisionFlags;
	sphere->m_collisionType = CollisionTypes_Racer;
	m_pBall = SlPhysicsAllocator::Construct<SlBody>();
	m_pBall->m_stateFlags |= SlCollisionObjectBase::kState_KeepInBroadphase;
	m_pBall->SetShape(sphere);
	m_pBall->SetSleepState(SlBody::kSleep_Held);
	m_pBall->m_userFlags = kChainUserFlags;
	m_pBall->SetWorldTransform(transform.AsMatrix4());
	m_pBall->SetCollisionListener(&m_collisionListener);

	for (unsigned int i = 0; i < count; ++i)
	{
		SlBody* const bodyA = i == 0 ? m_pVehicleModel->m_pBody : m_pLinks[i - 1];
		SlBody* const bodyB = i == m_numLinks ? m_pBall : m_pLinks[i];
		const SlVector4 pivotA = offsets[i];
		SlConstraintBallSocket* const constraint = SlPhysicsAllocator::Construct<SlConstraintBallSocket>();
		constraint->SetBodies(bodyA, bodyB);
		constraint->SetPivots(pivotA, pivots[i]);
		constraint->m_active = 1;
		constraint->ResetConstraint(1);
		m_pConstraints[i] = constraint;
	}
	UpdateSystemSetup();
	m_pVehicleModel->m_pBody->ResetConstraints();
}

// Everything empty (identity link transforms, zero vectors), then the chain is built.
BallOnChain::BallOnChain(VehicleModel* model, Racer* racer, SeInstanceTransformNode* root, int chain)
	: m_pVehicleModel(model), m_pRacer(racer), m_collisionListener(racer)
{
	using namespace SlSimdMath;
	m_blend = 0.0f;
	m_blendTarget = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_anchorPosition);
	SlVec(g_SlVector4_Zero).Store(m_anchorVelocity);
	for (unsigned int i = 0; i < kMaxLinkNodes; ++i)
	{
		SlSimdMath::SlMatrix4& linkTransform = m_linkTransforms[i];
		SlVec(SlSimdMath::cXAxis).Store(linkTransform.row[0]);
		SlVec(SlSimdMath::cYAxis).Store(linkTransform.row[1]);
		SlVec(SlSimdMath::cZAxis).Store(linkTransform.row[2]);
		SlVec(SlSimdMath::cWAxis).Store(linkTransform.row[3]);
		m_pConstraints[i] = 0;
		m_pLinkNodes[i] = 0;
	}
	for (unsigned int i = 0; i < kMaxLinks; ++i)
	{
		m_pLinks[i] = 0;
	}
	m_pBall = 0;
	m_numLinks = 0;
	SlVec(g_SlVector4_Zero).Store(m_firstLinkPivot);
	SlVec(g_SlVector4_Zero).Store(m_ballPivotOffset);
	CreatePhysicsConstraints(root, chain);
}
