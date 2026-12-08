// A collision point is 0x120 bytes (0x110 used, 16-byte aligned).
// A new point starts with no impulses, full impulse scales, no age and a green debug
// colour; any point takes the contact's triangle, normal, depth, local points and material,
// then is brought up to date (its world points, normal and materials worked out again).
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlCore/Common/SlColourStatic.h"

void SlCollisionPoint::AddNewPoint(SlCollisionObject* objectA, SlCollisionObject* objectB, const SlCollisionPointContact& contact, unsigned int isNew)
{
	if (isNew != 0)
	{
		m_userTag = 0;
		m_age = 0.0f;
		m_isNew = 1;
		for (int i = 0; i < 4; ++i)
		{
			m_impulseScale[i] = 1.0f;
		}
		m_debugColour = SlColourStatic<SlColourRGBA>::GREEN.m_packed;
		m_ageFrames = 0;
		m_hasTangent = 0;
		m_invalid = 0;
		m_userState = 0;
		m_normalImpulse = 0.0f;
		m_tangentImpulse = 0.0f;
	}
	m_normal = contact.m_normal;
	m_depth = contact.m_depth;
	m_localA = contact.m_pointA;
	m_localB = contact.m_pointB;
	for (int i = 0; i < 4; ++i)
	{
		m_material[i] = contact.m_material[i];
	}
	m_onTriangle = contact.m_onTriangle;
	m_triangle[0] = contact.m_triangle[0];
	m_triangle[1] = contact.m_triangle[1];
	m_triangle[2] = contact.m_triangle[2];
	m_pObjectA = objectA;
	m_pObjectB = objectB;
	UpdatePoint(0, 1);
}

// the local points carried into the world; the normal (when asked) from the first to the second;
// the depth is how far apart they are along it; the materials (when asked) the shapes' products
void SlCollisionPoint::UpdatePoint(unsigned int updateNormal, unsigned int updateMaterials)
{
	using namespace SlSimdMath;
	const SlCollisionObject* const a = m_pObjectA;
	const SlCollisionObject* const b = m_pObjectB;
	TransformPoint(SlVec(m_localA), a->m_shapeTransform).Store(m_worldA);
	TransformPoint(SlVec(m_localB), b->m_shapeTransform).Store(m_worldB);
	if (updateNormal != 0)
	{
		(SlVec(m_worldB) - m_worldA).Store(m_normal);
		Normalise3(SlVec(m_normal)).Store(m_normal);
	}
	(SlVec(m_worldA) - a->m_shapeTransform.row[3]).Store(m_relativeA);
	m_depth = Dot3(SlVec(m_worldB) - m_worldA, SlVec(m_normal)).X();
	(SlVec(m_worldB) - b->m_shapeTransform.row[3]).Store(m_relativeB);
	if (updateMaterials != 0)
	{
		const float restitutionA = m_pObjectA->m_pShape != 0 ? m_pObjectA->m_pShape->m_restitution : 1.0f;
		const float restitutionB = m_pObjectB->m_pShape != 0 ? m_pObjectB->m_pShape->m_restitution : 1.0f;
		const float frictionA = m_pObjectA->m_pShape != 0 ? m_pObjectA->m_pShape->m_friction : 1.0f;
		const float frictionB = m_pObjectB->m_pShape != 0 ? m_pObjectB->m_pShape->m_friction : 1.0f;
		m_restitution = restitutionA * restitutionB;
		m_friction = frictionA * frictionB;
	}
}

int SlCollisionPoint::HasNoImpulse() const
{
	const float* const impulse = m_impulseScale;
	return impulse[0] == 0.0f && impulse[1] == 0.0f && impulse[2] == 0.0f && impulse[3] == 0.0f;
}
