#pragma once
// SlBulletCollision (the original's SlBulletCollision.cpp): a body's continuous collision
// probe, a ray from its last position to its current one (StoreCurrPosition / Reset /
// UserCollisionDetect / UpdateInWorld / UpdateSAPVisibility; 0x280 bytes). The car, boat and plane
// bodies construct it. Its only virtual function is the destructor; the body comes first, then the position and
// the ray.
// Guessed: the member names.
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlPhysics/Common/SlCollShapeClasses.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class SlBulletCollision
{
public:
	explicit SlBulletCollision(SlBody& body)
	{
		m_pBody = &body;
	}
	virtual ~SlBulletCollision()
	{
		m_pBody = 0;
	}

	// where the body's shape is now (the origin without one): the probe's next start
	void StoreCurrPosition()
	{
		Reset();
	}

	// the probe starts again from where the body's shape is (the origin without one)
	void Reset()
	{
		const SlCollShape* const shape = m_pBody->m_pShape;
		const SlSimdMath::SlVector4* const position = shape != 0 ? &shape->m_aabb.m_centre : &g_SlVector4_Zero;
		m_lastPosition = *position;
	}

	void UserCollisionDetect(unsigned int collisionMask);  // 0x004CEAB0
	// forwards the SAP visibility to the ray
	void UpdateSAPVisibility(unsigned int visible)
	{
		m_ray.UpdateSAPVisibility(visible);
	}

	SlBody* m_pBody; // +0x10
	SlSimdMath::SlVector4 m_lastPosition; // +0x20 where the body was at the last step
	SlCollisionRay m_ray; // +0x30 from the last position to the current one
};
