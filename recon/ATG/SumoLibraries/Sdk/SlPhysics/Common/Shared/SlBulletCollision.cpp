#include "SlMemory/Common/SlMemory.h"
#include "SlBulletCollision.h"
#include "SlCollisionWorldClasses.h"

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"

// A fast body can pass through a surface between two steps: a ray from its last position to its current
// one finds what it would have missed, and a contact is added for it at the hit, the body's end of it at
// least a little behind the surface so that the contact is solved. The point has no bounce or friction
// and is dropped at the next refresh.
void SlBulletCollision::UserCollisionDetect(unsigned int collisionMask)
{
	using namespace SlSimdMath;

	if (collisionMask == 0 || m_pBody->m_pShape == 0)
	{
		return;
	}
	const SlVector4 direction = SlVec(m_pBody->m_pShape->m_aabb.m_centre) - SlVec(m_lastPosition);
	if (!(Dot3(SlSimdMath::SlVec(direction), SlSimdMath::SlVec(direction)).X() > 0.0f))
	{
		return;
	}
	if (m_ray.RayCast(m_lastPosition, direction, 0xFFFFFFFF, m_pBody, 0, 0.0f, collisionMask) == 0)
	{
		return;
	}
	const SlCollisionRayCastResult* const hit = m_ray.m_pResults;
	if (hit->m_hit == 0 || hit->m_pObject == 0 || (hit->m_material[0] & collisionMask) == 0)
	{
		return;
	}
	SlCollisionResultInfo info;
	info.m_pObjectA = m_pBody;
	info.m_pObjectB = hit->m_pObject;
	info.m_pShapeA = m_pBody->m_pShape;
	info.m_pShapeB = hit->m_pObject->m_pShape;
	SlCollisionResult* const result = m_pBody->m_pWorld->m_pResultPairManager->AddResult(info);

	const SlVec point(hit->m_point);
	const SlVec normal(hit->m_normal);
	SlCollisionPointContact contact;
	SlVec bodyEnd = SlVec(m_lastPosition) + SlVec(direction);
	float depth = Dot3(point - bodyEnd, normal).X();
	if (0.1f > depth)
	{
		bodyEnd = normal * -0.1f + point;
		depth = Dot3(point - bodyEnd, normal).X();
	}
	point.Store(contact.m_pointB);
	normal.Store(contact.m_normal);
	bodyEnd.Store(contact.m_pointA);
	contact.m_depth = depth;
	contact.m_material[0] = hit->m_material[0];
	contact.m_material[1] = hit->m_material[1];
	contact.m_material[2] = hit->m_material[2];
	contact.m_material[3] = hit->m_material[3];
	contact.m_onTriangle = 0;

	SlCollisionPoint* const added = result->AddNewPoint(hit->m_pObject, contact);
	if (added != 0)
	{
		added->m_userTag = &m_ray;
		added->m_debugColour = SlColourStatic<SlColourRGBA>::RED.m_packed;
		added->m_restitution = 0.0f;
		added->m_friction = 0.0f;
		added->m_impulseScale[2] = 0.0f;
		added->m_impulseScale[3] = 0.0f;
		added->m_invalid = 1;
	}
}
