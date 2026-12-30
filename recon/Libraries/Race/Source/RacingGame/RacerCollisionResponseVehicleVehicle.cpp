#include "RacerCollisionResponseVehicleVehicle.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/Racer.h"
#include "Libraries/Race/Source/RacerParams.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "Libraries/Race/Source/GameConfig.h"
#include "RacerCollisionListener.h"
#include "SlCore/Common/SlColourStatic.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>

class SlBodyTimeStep;

namespace
{
	const float kLevel = 0.707f;
	const float k_MAX_MUL = 1.5f;
	const float k_MAX_SPEED = 12.5f;
	const float kPushSeconds = 1.0f / 60.0f;  // not in the original: how long a shove acts
	// the tick of the last shove between two racers, whichever of them it moved (not in the original): the lower index first
	unsigned int g_VehicleVehicle_shoveTick[RaceHandler::kMaxRacers][RaceHandler::kMaxRacers] = {};
}

RacerCollisionResponseVehicleVehicle::RacerCollisionResponseVehicleVehicle(unsigned int value)
{
	m_keepLevel = value;
}

// the point's offsets along the ground only, as its local points
static void VehicleVehicle_FlattenPoint(SlCollisionPoint* point, const SlSimdMath::SlVector4& up)
{
	using namespace SlSimdMath;
	const SlVec upVector(up);
	SlVector4 local[2];
	for (unsigned int side = 0; side < 2; ++side)
	{
		const SlVector4& offset = side == 0 ? point->m_relativeA : point->m_relativeB;
		const SlMat axes((side == 0 ? point->m_pObjectA : point->m_pObjectB)->m_shapeTransform);
		const SlVec flat = SlVec(offset) - SplatX(Dot3(SlVec(offset), upVector)) * upVector;
		// the offset in the body's frame, keeping the flattened w
		InverseRotate(flat, axes).Store(local[side]);
	}
	point->m_localA = local[0];
	point->m_localB = local[1];
	point->UpdatePoint(0, 0);
}

// a body's box: the shape itself or a group's first box
SlCollShape* VehicleVehicle_GetBoxShape(SlCollShape* shape)
{
	if (shape == 0)
	{
		return 0;
	}
	const int type = static_cast<int>(shape->m_shapeType);
	if (type != 6)
	{
		return type == 0 ? shape : 0;
	}
	const SlCollShapeGroup* const group = static_cast<const SlCollShapeGroup*>(shape);
	const unsigned int count = group->m_children.m_count;
	const SlCollShapeGroupChild* const entries = group->m_children.m_pData;
	for (unsigned int i = 0; i < count; ++i)
	{
		SlCollShape* const child = entries[i].m_pShape;
		if (child->m_shapeType == 0)
		{
			return child;
		}
	}
	return 0;
}

unsigned int RacerCollisionResponseVehicleVehicle::Process(SlCollisionPoint* point, const SlSimdMath::SlVector4& up, SlBody*, const SlBodyTimeStep&)
{
	using namespace SlSimdMath;
	if (point->m_ageFrames == 1)
	{
		return 1;
	}
	SlBody* const bodyA = point->m_pObjectA->GetAsPhysicsBody();
	SlBody* const bodyB = point->m_pObjectB->GetAsPhysicsBody();
	Racer* const racerA = RaceHandler::GetCarWithPhysicsBody(bodyA);
	Racer* const racerB = RaceHandler::GetCarWithPhysicsBody(bodyB);
	if (racerA == 0 || racerB == 0)
	{
		return 0;
	}
	point->m_ageFrames = 1;
	if ((racerA->m_statusController.m_activeStatusMask & status_Immune) != 0 ||
		(racerB->m_statusController.m_activeStatusMask & status_Immune) != 0)
	{
		racerA->SetKeepMinimalImmunity();
		racerB->SetKeepMinimalImmunity();
		point->m_impulseScale[0] = 0.0f;
		point->m_impulseScale[1] = 0.0f;
		point->m_impulseScale[2] = 0.0f;
		point->m_impulseScale[3] = 0.0f;
		return 1;
	}

	const SlVec normal(point->m_normal);
	const RacerParams* const params = GameDatabase::m_pRacerParams;
	int level = fabsf(Dot3(SlVec(bodyA->m_shapeTransform.row[1]), normal).X()) > kLevel;
	const RacerCollisionListener* const pushesA = racerA->GetVehicleModel(static_cast<eVehicleTypes>(racerA->GetVehicleModelType())) == 0 ? 0
		: racerA->GetVehicleModel(static_cast<eVehicleTypes>(racerA->GetVehicleModelType()))->m_pListener;
	const RacerCollisionListener* const pushesB = racerB->GetVehicleModel(static_cast<eVehicleTypes>(racerB->GetVehicleModelType())) == 0 ? 0
		: racerB->GetVehicleModel(static_cast<eVehicleTypes>(racerB->GetVehicleModelType()))->m_pListener;
	const int keepLevel = m_keepLevel;
	if (level != 0 && keepLevel != 0 && Dot3(SlVec(bodyB->m_shapeTransform.row[1]), SlVec(bodyA->m_shapeTransform.row[1])).X() > kLevel)
	{
		SlCollShapeBox* const boxA = static_cast<SlCollShapeBox*>(VehicleVehicle_GetBoxShape(bodyA->m_pShape));
		SlCollShapeBox* const boxB = static_cast<SlCollShapeBox*>(VehicleVehicle_GetBoxShape(bodyB->m_pShape));
		if (boxA != 0 && boxB != 0 && bodyA->m_pWorld != 0)
		{
			// the boxes tested with the first one made tall
			SlVector4 extents;
			extents = boxA->m_halfExtents;
			const float height = extents.Y();
			extents.Y() = 25.0f;
			boxA->SetHalfExtents(extents);
			// the box test's penetration points become the collision point's
			class BoxResult : public SlCollisionResultInterface
			{
			public:
				explicit BoxResult(SlCollisionPoint* point) : m_point(point) {}
				virtual void AddPenetration(const SlCollisionResultInfo& info, const SlVector4&, const SlVector4& onA,
					const SlVector4& onB)
				{
					InverseTransformPoint(onA, info.m_pObjectA->m_shapeTransform).Store(m_point->m_localA);
					InverseTransformPoint(onB, info.m_pObjectB->m_shapeTransform).Store(m_point->m_localB);
					m_point->UpdatePoint(1, 0);
				}

				SlCollisionPoint* m_point; // +0x08
			};
			BoxResult result(point);
			SlCollisionAlgorithmData collision;
			collision.m_info.m_pObjectA = bodyA;
			collision.m_info.m_pObjectB = bodyB;
			collision.m_info.m_pShapeA = boxA;
			collision.m_info.m_pShapeB = boxB;
			collision.m_info.m_idA = 0;
			collision.m_info.m_idB = 0;
			collision.m_pTable = bodyA->m_pWorld->m_pAlgorithmTable;
			collision.m_pResultInterface = &result;
			collision.m_update = 1;
			{
				SlCollisionAlgorithmBoxBox boxBox;
				boxBox.ProcessCollision(collision);
				extents.Y() = height;
				boxA->SetHalfExtents(extents);
				level = fabsf(Dot3(SlVec(bodyA->m_shapeTransform.row[1]), SlVec(point->m_normal)).X()) > kLevel;
			}
		}
	}
	const bool overlap = level != 0 && keepLevel != 0;
	point->m_debugColour = SlColourStatic<SlColourRGBA>::GREEN.m_packed;
	bool moved = false;
	if (overlap)
	{
		// the cars' bounding spheres (their shapes' extents) overlapping: the point moved onto them
		const SlCollShape* const shapeA = bodyA->m_pShape;
		const SlCollShape* const shapeB = bodyB->m_pShape;
		const SlVec sizeA(shapeA->m_shapeType == 6 ? static_cast<const SlCollShapeGroup*>(shapeA)->m_localAABB.m_extent : shapeA->m_aabb.m_extent);
		const SlVec sizeB(shapeB->m_shapeType == 6 ? static_cast<const SlCollShapeGroup*>(shapeB)->m_localAABB.m_extent : shapeB->m_aabb.m_extent);
		const SlVec positionA(bodyA->m_shapeTransform.row[3]);
		const SlVec positionB(bodyB->m_shapeTransform.row[3]);
		const SlVec apart = positionA - positionB;
		const float radiusA = Sqrt(Dot3(sizeA, sizeA)).X();
		const float radiusB = Sqrt(Dot3(sizeB, sizeB)).X();
		if (Sqrt(Dot3(apart, apart)).X() - (radiusA + radiusB) <= 0.0f)
		{
			moved = true;
			const SlVec upVector(up);
			SlVec direction = apart;
			if (keepLevel != 0)
			{
				direction = apart - Dot3Splat(apart, upVector) * upVector;
			}
			direction = Normalise3(direction);
			SlVec onA = direction * -radiusA + positionA;
			SlVec onB = direction * radiusB + positionB;
			if (keepLevel != 0)
			{
				const float half = Dot3(apart, upVector).X() * 0.5f;
				onA -= upVector * half;
				onB += upVector * half;
			}
			SlVector4 worldA, worldB;
			onA.Store(worldA);
			onB.Store(worldB);
			SlVector4 localA, localB;
			InverseTransformPoint(worldA, bodyA->m_shapeTransform).Store(localA);
			InverseTransformPoint(worldB, bodyB->m_shapeTransform).Store(localB);
			point->SetLocalPoints(localA, localB, 1);
			point->m_friction = 0.0f;
			point->m_userState = 1;
			point->m_debugColour = SlColourStatic<SlColourRGBA>::BLUE.m_packed;
		}
	}
	if (!moved && keepLevel != 0)
	{
		VehicleVehicle_FlattenPoint(point, up);
	}

	// who is closing on whom
	SlVector4 velocityA, velocityB;
	SlVec(g_SlVector4_Zero).Store(velocityA);
	SlVec(g_SlVector4_Zero).Store(velocityB);
	bodyA->GetVelocityAtOffset(point->m_relativeA, velocityA);
	bodyB->GetVelocityAtOffset(point->m_relativeB, velocityB);
	const SlVec pointNormal(point->m_normal);
	const float closing = -Dot3(SlVec(velocityA), pointNormal).X() - Dot3(SlVec(velocityB), pointNormal).X();
	SlBody* pusher = bodyA;
	Racer* pusherRacer = racerA;
	SlBody* other = bodyB;
	Racer* otherRacer = racerB;
	float shareA = 1.0f;
	float shareB = 1.0f;
	if (closing < 0.0f)
	{
		shareB = 1.0f - params->m_collision.m_impactSpeedPreserve;
	}
	else if (closing > 0.0f)
	{
		shareA = 1.0f - params->m_collision.m_impactSpeedPreserve;
		other = bodyA;
		pusher = bodyB;
		otherRacer = racerA;
		pusherRacer = racerB;
	}
	float weightA = params->m_collision.m_weight.m_weightMul[racerA->m_pRacerInfo->m_pSetupOverrides->m_weightClass];
	float weightB = params->m_collision.m_weight.m_weightMul[racerB->m_pRacerInfo->m_pSetupOverrides->m_weightClass];
	const int slowdownA = racerA->GetLastKnownSlowdown();
	const int slowdownB = racerB->GetLastKnownSlowdown();
	if (slowdownA != -1 && slowdownA < 3 && racerA->GetTimeSinceLastKnownSlowdown() < params->m_collision.m_slowdownWeightTimer)
	{
		weightA *= params->m_collision.m_weight.m_slowdownWeightMul[slowdownA];
	}
	// (the second racer's slowdown is timed with the first racer's clock)
	if (slowdownB != -1 && slowdownB < 3 && racerA->GetTimeSinceLastKnownSlowdown() < params->m_collision.m_slowdownWeightTimer)
	{
		weightB *= params->m_collision.m_weight.m_slowdownWeightMul[slowdownB];
	}
	if ((racerA->m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		weightA *= params->m_collision.m_weight.m_allStarPowerWeightMul;
	}
	if ((racerB->m_statusController.m_activeStatusMask & status_AllStar) != 0)
	{
		weightB *= params->m_collision.m_weight.m_allStarPowerWeightMul;
	}
	if (racerA->IsUnderAiControl())
	{
		weightA *= params->m_collision.m_aiWeightMul;
	}
	if (racerB->IsUnderAiControl())
	{
		weightB *= params->m_collision.m_aiWeightMul;
	}
	const float massA = bodyA->m_mass * weightA;
	const float massB = bodyB->m_mass * weightB;
	if (shareA < shareB)
	{
		shareA *= massB / massA;
	}
	else if (shareB < shareA)
	{
		shareB *= massA / massB;
	}
	if (1.0f <= shareA)
	{
		shareA = 1.0f;
	}
	if (1.0f <= shareB)
	{
		shareB = 1.0f;
	}

	// the pusher's model's push directions raise the other car's share
	const RacerCollisionListener* const pushes = other == bodyA ? pushesB : pushesA;
	float raise = 0.0f;
	if (pushes != 0 && pushes->m_numNormals != 0)
	{
		float best = -1.0f;
		const unsigned int count = pushes->m_numNormals;
		for (unsigned int i = 0; i < count; ++i)
		{
			float along = Dot3(pointNormal, SlVec(pushes->m_normals[i])).X();
			if (pusher == bodyA)
			{
				along = -along;
			}
			if (along > 0.0f && best < along)
			{
				best = along;
			}
		}
		raise = best < 0.0f ? 0.0f : (1.0f < best ? 1.0f : best);
	}
	if (other == bodyA)
	{
		shareA = raise + (1.0f - raise) * shareA;
	}
	else
	{
		shareB = raise + (1.0f - raise) * shareB;
	}
	point->m_impulseScale[0] = shareA;
	point->m_impulseScale[1] = shareB;

	// the pusher on the ground is shoved sideways off the other car
	if (pusherRacer->GetTimeInAir() <= 0.0f)
	{
		const SlVec upVector(up);
		const SlVec positionApart = SlVec(bodyA->m_shapeTransform.row[3]) - bodyB->m_shapeTransform.row[3];
		const SlVec flatApart = Normalise3(positionApart - Dot3Splat(positionApart, upVector) * upVector);
		const SlVec otherVelocity(other->m_velocity.m_linear);
		const SlVec otherFlat = Normalise3(otherVelocity - Dot3Splat(otherVelocity, upVector) * upVector);
		const SlVec side = Normalise3(Cross3(upVector, otherFlat));
		const float sign = (other == bodyA ? -1.0f : 1.0f) * (Dot3(flatApart, side).X() < 0.0f ? -1.0f : 1.0f);
		const SlVec direction = side * sign;
		const float speedRatio = SlUnitRatio(Sqrt(Dot3(otherVelocity, otherVelocity)).X(), 0.0f, k_MAX_SPEED);
		const float push = fabsf(closing) * params->m_collision.m_sidePushRelVelScale;
		const float already = Dot3(SlVec(pusher->m_velocity.m_linear) - otherVelocity, direction).X();
		const float excess = push - already;
		float cap = params->m_collision.m_sidePushMaxSideSpeedMph * kMphToMetresPerSecond;
		if (!(cap < push))
		{
			cap = push;
		}
		float amount = excess < k_MAX_MUL ? k_MAX_MUL : (cap < excess ? cap : excess);
		// A shove is a change of speed: kPushSeconds of the force, given in one tick. While the cars stay in contact the next
		// one follows when that time is up (not in the original, whose update was that long). Each point of a contact shoves,
		// as in the original, so the shoves of one tick all count.
		const int low = racerA->m_index < racerB->m_index ? racerA->m_index : racerB->m_index;
		const int high = racerA->m_index < racerB->m_index ? racerB->m_index : racerA->m_index;
		unsigned int& lastShove = g_VehicleVehicle_shoveTick[low][high];
		const unsigned int ticks = SeTickRate::g_simTick - lastShove;
		if (ticks == 0 || static_cast<float>(ticks) * SeTickRate::Dt() > kPushSeconds * 0.99f)
		{
			lastShove = SeTickRate::g_simTick;
			amount *= kPushSeconds / SeTickRate::Dt();
		}
		else
		{
			amount = 0.0f;
		}
		amount *= speedRatio;
		if (pusherRacer->IsPlayerRacer() != 0 && otherRacer->IsUnderAiControl())
		{
			amount *= params->m_collision.m_aiWeightMul;
		}
		SlVector4 force;
		(direction * (params->m_collision.m_sidePushForceMul * amount * pusher->m_mass)).Store(force);
		pusher->AddWorldForce(force);
	}
	point->m_invalid = 1;
	point->m_impulseScale[2] = 0.0f;
	point->m_impulseScale[3] = 0.0f;
	return 1;
}

RacerCollisionResponseVehicleVehicle::~RacerCollisionResponseVehicleVehicle()
{
}

void RacerCollisionResponseVehicleVehicle::Reset()
{
}

void RacerCollisionResponseVehicleVehicle::Update(float)
{
}
