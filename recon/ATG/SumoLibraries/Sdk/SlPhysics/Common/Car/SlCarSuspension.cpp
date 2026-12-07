// A car's suspension: a ray cast down from just above the wheel's hard point (PreCalcExtension) finds
// the ground; the hit (or, in the low detail mode, the plane through one hit) gives the extension,
// clamped to the setup's travel, and the contact handed to the wheel (CalculateContact). The spring
// (its strength blends from the full-extension value to the full-compression one) and the damper,
// limited to the spring's force, push the body along the contact normal (CalcForces, ApplyForces).
// Ground beyond full extension still counts once touched when its material is in the setup's
// suspension flags. With the hard collision on, the wheel and the bottom of its travel add their own
// contact points against the hit object (UserCollisionDetectFullCompression).
//
// Calling conventions: whole-program optimisation passes the suspension (and some arguments) in
// registers; written as ordinary members (differs by design). Reset is inlined into CarPhysics::Reset, the constructor into the parts' constructor, InternalPostCalcExtension
// into PostCalcExtension.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Car/SlCarSuspension.h"
#include "CarSuspensionSetup.h"
#include "SlPhysics/Common/Car/SlCarWheel.h"
#include "SlPhysics/Common/Car/SlCarSetupSaveLoad.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/Shared/SlCollisionWorldClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlCarPhysics.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

using namespace SlSimdMath;

float g_SlCarSuspension_rayStartOffset = -0.5f;   // 0x00BC1CF0  -0.5: the ray starts this far along the down axis (above the hard point)

namespace
{
	const float kRayStartLift = 0.5f;
	const float kRayExtraLength = 10.0f;
}

// the velocity of a point fixed to a body, less that of the same point on another body (when given)
SlVector4 GetRelativeVelocity(const SlVector4& point, SlBody* body, SlBody* other)
{
	SlVec velocity = Cross3(SlVec(body->m_velocity.m_angular), SlVec(point) - SlVec(body->m_shapeTransform.row[3])) + SlVec(body->m_velocity.m_linear);
	SlVector4 result = velocity;
	if (other != 0)
	{
		velocity = velocity - (Cross3(SlVec(other->m_velocity.m_angular), SlVec(point) - SlVec(other->m_shapeTransform.row[3])) + SlVec(other->m_velocity.m_linear));
		result = velocity;
	}
	return result;
}

CarSuspension::~CarSuspension()
{
	m_pBody = 0;
	m_pSetup = 0;
	m_pWheel = 0;
	m_pRayGroup = 0;
}

void CarSuspension::OnCreate(CarWheel* wheel, CarWheelSetup* setup, SlCollisionRayGroup& rays)
{
	m_pRayGroup = &rays;
	const unsigned int index = rays.m_rays.Add();
	m_pWheel = wheel;
	m_pSetup = setup;
	m_rayIndex = index;
	m_extension = setup->m_suspension.m_mFMaxLength;
	m_extensionSpeed = 0.0f;
	m_groundGap = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_localForce);
	m_fullCompressionContact = 0;
	m_fullExtensionContact = 0;
	m_inContact = 0;
	SlVec(g_SlVector4_Zero).Store(m_localContact);
	m_hasTouched = 0;
	UpdateSetup(0);
}

void CarSuspension::UpdateSetup(unsigned int flags)
{
	const float maxLength = m_pSetup->m_suspension.m_mFMaxLength;
	const float radius = m_pSetup->m_mFWheelRadiusGraphical;
	m_stickyMaterials = flags;
	m_reach = maxLength + radius;
	m_rayLength = m_reach + kRayStartLift + kRayExtraLength;
	m_minExtensionRatio = (radius + kRayStartLift) / m_rayLength;
	m_maxExtensionRatio = (maxLength + kRayStartLift + radius) / m_rayLength;
	m_rayStartToWheel = m_minExtensionRatio * m_rayLength;
}

void CarSuspension::PreCalcExtension(unsigned int lowDetail)
{
	SlBody* const body = m_pBody;
	const CarWheelSetup* const setup = m_pSetup;
	(SlVec::Splat(-1.0f) * SlVec(body->m_shapeTransform.row[1])).Store(m_down);
	const SlVec hardPoint = TransformPoint(SlVec(setup->m_suspension.m_mVHardPoint), body->m_worldTransform);
	hardPoint.Store(m_hardPoint);
	if (lowDetail == 0)
	{
		const unsigned int index = m_rayIndex;
		const unsigned int mask = setup->m_suspension.m_groundMaterials;
		SlCollisionRayGroup* const rays = m_pRayGroup;
		const SlVec down(m_down);
		(SlVec::Splat(g_SlCarSuspension_rayStartOffset) * down + hardPoint).Store(rays->m_rays[index].m_start);
		(SlVec::Splat(m_rayLength) * down).Store(rays->m_rays[index].m_direction);
		rays->m_rays[index].m_needsCast = 1;
		rays->m_rays[index].m_collisionMask = mask;
		const SlCollisionRayCastResult* const hit = m_pRayGroup->m_rays[m_rayIndex].m_pResults;
		if (hit->m_hit != 0 && hit->m_distance > m_maxExtensionRatio + m_minExtensionRatio)
		{
			m_pRayGroup->ClearCachedTri(m_rayIndex);
		}
	}
}

void CarSuspension::PostCalcExtension(unsigned int lowDetail, const SlCollisionRayCastResult* result)
{
	m_extension = m_pSetup->m_suspension.m_mFMaxLength;
	if (result != 0 && (result->m_material[0] & m_pSetup->m_suspension.m_groundMaterials) == 0)
	{
		result = 0;
	}
	m_pContactBody = 0;
	m_surface = 0;
	m_surfaceType = 0;
	if (m_pWheel->m_active != 0 && result != 0)
	{
		// the ray result copied member by member (the padding left alone)
		m_result.m_triangle0 = result->m_triangle0;
		m_result.m_triangle1 = result->m_triangle1;
		m_result.m_triangle2 = result->m_triangle2;
		m_result.m_point = result->m_point;
		m_result.m_normal = result->m_normal;
		m_result.m_material[0] = result->m_material[0];
		m_result.m_material[1] = result->m_material[1];
		m_result.m_material[2] = result->m_material[2];
		m_result.m_material[3] = result->m_material[3];
		m_result.m_distance = result->m_distance;
		m_result.m_onTriangle = result->m_onTriangle;
		m_result.m_hit = result->m_hit;
		m_result.m_pObject = result->m_pObject;
		m_result.m_sapHandle = result->m_sapHandle;
		const SlVec point(result->m_point);
		SlVector4 contact;
		float gap;
		if (lowDetail != 0)
		{
			// the plane through the hit: the hard point dropped onto it
			const SlVec normal(result->m_normal);
			const SlVec offset = SlVec(m_hardPoint) - point;
			const float distance = Dot3(normal, offset).X();
			contact = (offset - SlVec::Splat(distance) * normal) + point;
			const float extension = distance - m_pSetup->m_mFWheelRadiusGraphical;
			const float maxLength = m_pSetup->m_suspension.m_mFMaxLength;
			if (!(maxLength > extension) && (m_hasTouched == 0 || (result->m_material[0] & m_stickyMaterials) == 0))
			{
				gap = extension - maxLength;
			}
			else
			{
				m_hasTouched = 1;
				m_extension = (extension < 0.0f ? 0.0f : (extension > maxLength ? maxLength : extension));
				m_surface = result->m_material[0];
				m_surfaceType = result->m_material[1];
				gap = 0.0f;
			}
		}
		else
		{
			// the ray's hit: the contact lifted by the surface's height
			const float height = m_pWheel->m_surfaceHeight;
			contact = SlVec::Splat(height) * SlVec(result->m_normal) + point;
			float ratio = (result->m_distance * m_rayLength - m_pWheel->m_surfaceHeight) / m_rayLength;
			if (ratio < 0.0f)
			{
				ratio = 0.0f;
			}
			else if (ratio > 1.0f)
			{
				ratio = 1.0f;
			}
			if (!(m_maxExtensionRatio > ratio) && (m_hasTouched == 0 || (result->m_material[0] & m_stickyMaterials) == 0))
			{
				gap = (ratio - m_maxExtensionRatio) * m_rayLength;
			}
			else
			{
				m_hasTouched = 1;
				if (m_maxExtensionRatio <= ratio)
				{
					m_extension = m_pSetup->m_suspension.m_mFMaxLength;
				}
				else if (!(m_minExtensionRatio > ratio))
				{
					m_extension = ratio * m_rayLength - m_rayStartToWheel;
				}
				else
				{
					m_extension = 0.0f;
				}
				m_surface = result->m_material[0];
				m_surfaceType = result->m_material[1];
				gap = 0.0f;
			}
		}
		m_groundGap = gap;
		SlCollShape* const shape = m_pBody->m_pShape;
		if (shape != 0)
		{
			TransformPoint(SlVec(contact), shape->GetInverseWorldTransform()).Store(m_localContact);
		}
		else
		{
			const SlSimdMath::SlMatrix4& world = shape->m_worldTransform;
			const SlMatN inverse = InverseN(SlMatN(SlVec(world.row[0]), SlVec(world.row[1]), SlVec(world.row[2]), SlVec(world.row[3])));
			const SlVec point(contact);
			((SplatX(point) * inverse.r0 + SplatY(point) * inverse.r1) + (SplatZ(point) * inverse.r2 + inverse.r3)).Store(m_localContact);
		}
		if (result->m_pObject != 0)
		{
			m_pContactBody = result->m_pObject->GetAsPhysicsBody();
		}
		m_contactNormal = result->m_normal;
		m_inContact = 1;
	}
	else
	{
		m_result.m_distance = 1000000.0f;
		m_result.m_hit = 0;
		m_groundGap = 10.0f;
		m_surface = 0;
		m_surfaceType = 0;
		m_pContactBody = 0;
		(SlVec(m_down) * SlVec(g_SlVector4_NegativeOne)).Store(m_contactNormal);
		SlVec::Zero().Store(m_localContact);
		m_inContact = 0;
		TransformPoint(SlVec(m_pSetup->m_suspension.m_mVHardPoint), m_pBody->m_worldTransform).Store(m_hardPoint);
	}
	(SlVec::Splat(-m_extension) * SlVec(m_pBody->m_worldTransform.row[1]) + SlVec(m_hardPoint)).Store(m_contactPoint);
}

void CarSuspension::CalculateContact(float dt)
{
	m_pWheel->SetContact(m_contactNormal, m_contactPoint, m_pContactBody, m_surface, m_surfaceType, dt);
	if (dt != 0.0f)
	{
		const CarWheel* const wheel = m_pWheel;
		const SlVec up(wheel->m_up);
		const float speed = Dot3(SlVec(wheel->m_pointVelocity) - SlVec(wheel->m_groundVelocity), up).X();
		const float along = Dot3(SlVec(m_down), up).X();
		if (along != 0.0f)
		{
			m_extensionSpeed = 1.0f / along * speed;
			return;
		}
	}
	m_extensionSpeed = 0.0f;
}

void CarSuspension::CalcForces()
{
	const float maxLength = m_pSetup->m_suspension.m_mFMaxLength;
	const float strengthAtMin = m_pSetup->m_suspension.m_mFSpringStrengthAtMin;
	const float strengthAtMax = m_pSetup->m_suspension.m_mFSpringStrengthAtMax;
	const float damping = m_pSetup->m_suspension.m_mFSpringDamping;
	m_springForce = 0.0f;
	m_extraForce = 0.0f;
	m_dampingForce = 0.0f;
	if (m_pWheel->m_surface != 0 && m_pWheel->m_surfaceAssumed == 0)
	{
		float extension = 1.0f;
		if (maxLength != 0.0f)
		{
			extension = m_extension / maxLength;
		}
		const float spring = -((1.0f - extension) * strengthAtMin + strengthAtMax * extension);
		m_springForce = spring;
		const float damper = -damping * m_extensionSpeed;
		m_dampingForce = damper;
		const float limit = fabsf(spring);
		const float lowest = -limit;
		m_dampingForce = (damper < lowest ? lowest : (damper > limit ? limit : damper));
	}
	SlVec(0.0f, -(m_dampingForce + m_springForce + 0.0f), 0.0f, 0.0f).Store(m_localForce);
}

void CarSuspension::ApplyForces()
{
	SlBody* const body = m_pBody;
	const SlVec normal(m_contactNormal);
	const SlVec arm = SlVec(m_pWheel->m_contactPoint) - SlVec(body->m_shapeTransform.row[3]);
	const SlVec world = TransformNormal(SlVec(m_localForce), body->m_shapeTransform);
	const SlVec force = Dot3Splat(world, normal) * normal;
	const unsigned int dynamic = body->IsDynamic();
	if (dynamic != 0)
	{
		(SlVec(body->m_force) + force).Store(body->m_force);
		(Cross3(arm, force) + SlVec(body->m_torque)).Store(body->m_torque);
	}
}

void CarSuspension::UserCollisionDetectFullCompression(unsigned int lowDetail, SlCollisionWorld& world, unsigned int hardCollision)
{
	m_fullCompressionContact = 0;
	m_fullExtensionContact = 0;
	if (m_pWheel->m_active == 0 || m_result.m_hit == 0 || m_result.m_pObject == 0)
	{
		return;
	}
	SlBody* const other = m_result.m_pObject->GetAsPhysicsBody();
	SlBody* const body = m_pBody;
	const CarWheelSetup* const setup = m_pSetup;
	SlVector4 hardPoint = TransformPoint(SlVec(setup->m_suspension.m_mVHardPoint), body->m_worldTransform);
	const SlVector4 contact = TransformPoint(SlVec(m_localContact), body->m_worldTransform);
	const SlVector4 down = SlVec::Splat(-1.0f) * SlVec(body->m_shapeTransform.row[1]);
	SlCollisionPointContact point;
	if (hardCollision != 0 && lowDetail == 0 && m_extension <= 0.0f &&
		(setup->m_suspension.m_groundMaterials & m_result.m_material[0]) != 0)
	{
		// fully compressed: the bottom of the wheel against the ground
		const SlVector4 radius = SlVec(_mm_set_ss(setup->m_mFWheelRadiusGraphical));
		const SlVector4 velocity = GetRelativeVelocity(contact, body, other);
		if (Dot3(SlVec(m_result.m_normal), SlVec(velocity)).X() <= 0.0f)
		{
			SlCollisionResultInfo info;
			info.m_pObjectA = body;
			info.m_pObjectB = m_result.m_pObject;
			info.m_pShapeA = body->m_pShape;
			info.m_pShapeB = m_result.m_pObject->m_pShape;
			SlCollisionResult* const collision = world.m_pResultPairManager->AddResult(info);
			const SlVec normal = Normalise3(SlVec(m_result.m_normal));
			const SlVector4 bottom = SplatX(SlVec(radius)) * SlVec(down) + SlVec(hardPoint);
			point.m_material[0] = m_result.m_material[0];
			point.m_material[1] = m_result.m_material[1];
			point.m_material[2] = m_result.m_material[2];
			point.m_material[3] = m_result.m_material[3];
			point.m_pointA = bottom;
			point.m_depth = Dot3(SlVec(contact) - SlVec(bottom), normal).X();
			point.m_onTriangle = 0;
			point.m_pointB = contact;
			normal.Store(point.m_normal);
			CarPhysics_AddUserContactPoint(m_result.m_pObject, &point, collision, m_pBody, SlColourStatic<SlColourRGBA>::YELLOW.m_packed);
			m_fullCompressionContact = 1;
		}
	}
	if (setup->m_suspension.m_mFMaxLength <= m_extension && m_hasTouched != 0 &&
		(m_stickyMaterials & m_result.m_material[0]) != 0 && (m_pSetup->m_suspension.m_groundMaterials & m_result.m_material[0]) != 0)
	{
		// fully extended on sticky ground: the bottom of the travel held against it
		const float reach = m_pSetup->m_mFWheelRadiusGraphical + m_pSetup->m_suspension.m_mFMaxLength;
		const SlVector4 bottom = SlVec::Splat(reach) * SlVec(down) + SlVec(hardPoint);
		const SlVector4 velocity = GetRelativeVelocity(bottom, m_pBody, other);
		const SlVector4 normal = SlVec(m_result.m_normal) * SlVec(g_SlVector4_NegativeOne);
		if (Dot3(SlVec(velocity), SlVec(normal)).X() <= 0.0f)
		{
			SlCollisionResultInfo info;
			info.m_pObjectA = m_pBody;
			info.m_pObjectB = m_result.m_pObject;
			info.m_pShapeA = m_pBody->m_pShape;
			info.m_pShapeB = m_result.m_pObject->m_pShape;
			const float depth = Dot3(SlVec(bottom) - SlVec(contact), SlVec(normal)).X();
			SlCollisionResult* const collision = world.m_pResultPairManager->AddResult(info);
			point.m_depth = depth;
			point.m_material[0] = m_result.m_material[0];
			point.m_material[1] = m_result.m_material[1];
			point.m_material[2] = m_result.m_material[2];
			point.m_material[3] = m_result.m_material[3];
			point.m_pointA = bottom;
			point.m_pointB = contact;
			point.m_normal = normal;
			point.m_onTriangle = 0;
			CarPhysics_AddUserContactPoint(m_result.m_pObject, &point, collision, m_pBody, SlColourStatic<SlColourRGBA>::RED.m_packed);
			m_fullExtensionContact = 1;
		}
	}
}

// the extension at which the spring carries a force: none without travel; with an even spring,
// the full travel when the force is beyond its strength
float CarSuspension::GetExtensionAtForce(float force, const CarSuspensionSetup& setup)
{
	const float strengthAtMin = setup.m_mFSpringStrengthAtMin;
	const float strengthAtMax = setup.m_mFSpringStrengthAtMax;
	const float maxLength = setup.m_mFMaxLength;
	force = fabsf(force);
	if (maxLength == 0.0f)
	{
		return maxLength;
	}
	const float range = strengthAtMax - strengthAtMin;
	if (range == 0.0f)
	{
		return strengthAtMax < force ? maxLength : 0.0f;
	}
	return maxLength * ((force - strengthAtMin) / range);
}
