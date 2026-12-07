// The camera's collision: a collision listener holding a phantom sphere
// and a ray. Each update the ray from the target to the eye pulls the eye in front of what
// it hits, the phantom at the eye pushes it out of what it overlaps (OnAddPoint), the eye is kept a
// minimum distance from the target, and unless the camera jumped the eye blends from where it was
// to where the collision put it, in the subject's space, while the blend time (restarted by every
// hit) lasts. The listener may give the push direction, the callback sees points,
// ray hits and may move the eye itself.
// Differs by design: DoRayCast, DoBlending and DoMinDistCheck are written as ordinary members.
#include "SlMemory/Common/SlMemory.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollision.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlCameraComponentCollisionInstance.h"
#include "SlCameraComponentCommonClass.h"
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "SlPhysicsArray.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include <string.h>

#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionListener.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"

namespace
{
	// the push turned around (the phantom is the second object)
	const SlSimdConst::Vec4 kMinusOne = { { -1.0f, -1.0f, -1.0f, -1.0f } };

	// v kept within -limit .. limit
	void ClampToLimit(float& v, float limit)
	{
		if (v < -limit)
		{
			v = -limit;
		}
		else if (limit < v)
		{
			v = limit;
		}
	}
}

SlCameraComponentCollisionInstance::SlCameraComponentCollisionInstance()
{
	m_rayCollisionMask = 0xFFFFFFFF;
	m_pSphere = SlPhysicsAllocator::Construct<SlCollShapeSphere >();
	m_pSphere->m_radius = 0.5f;
	m_phantom.m_debugColour = SlColourStatic<SlColourRGBA>::MAGENTA.m_packed;
	m_phantom.SetName("CameraCollision");
	SlCollisionObject& phantom = m_phantom;
	phantom.SetShape(m_pSphere);
	phantom.SetCollisionListener(this);
	m_rayCollisionFlags = 0xFFFFFFFF;
	m_pListener = 0;
	m_pCallback = 0;
	SlSimdMath::SlVec(_mm_setzero_ps()).Store(m_resolvedPosition);
}

// out of the world (the sphere is not freed)
SlCameraComponentCollisionInstance::~SlCameraComponentCollisionInstance()
{
	if (m_phantom.m_pWorld != 0)
	{
		m_phantom.m_pWorld->Remove(&m_phantom);
	}
	if (m_ray.m_pWorld != 0)
	{
		m_ray.m_pWorld->Remove(&m_ray);
	}
	m_pSphere = 0;
	m_pListener = 0;
	m_pCallback = 0;
}

void SlCameraComponentCollisionInstance::SetName(const char* name, const char* rayName)
{
	m_phantom.SetName(name);
	m_ray.SetName(rayName);
}

// into the manager's world with the phantom's (and its shape's) collision type and flags and the
// ray's flags, or out of it
void SlCameraComponentCollisionInstance::AddCollisionToWorld(SlPhysicsManager* manager, unsigned int add, unsigned int rayFlags,
	unsigned int flags, unsigned int type)
{
	m_rayCollisionFlags = rayFlags;
	if (add != 0)
	{
		m_phantom.SetCollisionType(type);
		m_phantom.SetCollisionFlags(flags);
		m_phantom.m_pShape->SetAllShapesCollisionType(type);
		m_phantom.m_pShape->m_collisionFlags = flags;
		m_ray.SetCollisionType(type);
		m_ray.SetCollisionFlags(rayFlags);
		manager->m_world.Add(&m_phantom);
		manager->m_world.Add(&m_ray);
		return;
	}
	manager->m_world.Remove(&m_phantom);
	manager->m_world.Remove(&m_ray);
}

void SlCameraComponentCollisionInstance::Update(const SlCameraComponentCommon& common, SlCameraInfo& info,
	const SlCameraComponentCollisionDef& def)
{
	using namespace SlSimdMath;
	if (def.m_bEnabled == 0)
	{
		return;
	}
	if (common.m_subjectChanged != 0 && common.m_pSubject != 0)
	{
		m_blendTime = 0.0f;
		InverseTransformPoint(info.m_position, common.m_pSubject->m_transform).Store(m_localPosition);
	}
	m_pCommon = &common;
	m_pInfo = &info;
	m_pDef = &def;
	m_collided = 0;
	const SlVector4 eye = SlVec(info.m_position);
	DoRayCast(info.m_lookAt);

	// the phantom at the eye
	SlMatrix4A transform;
	SlMat::IdentityRows().Store(transform);
	transform.r3 = m_pInfo->m_position;
	SlCollisionObject& phantom = m_phantom;
	phantom.SetWorldTransform(transform.AsMatrix4());
	m_pSphere->m_radius = m_pDef->m_fSphereSize;
	SlVec(g_SlVector4_Zero).Store(m_overlapOffset);
	m_phantom.InternalCheckPairs(1);
	if (m_pCallback != 0)
	{
		m_pCallback->OnCustomCollision(m_pInfo, this);
	}
	if (def.m_bSimpleMinDistCheck != 0)
	{
		DoMinDistCheckSimple();
	}
	else
	{
		DoMinDistCheck();
	}

	// blend to where the collision put the eye, else start from there
	m_resolvedPosition = m_pInfo->m_position;
	if (def.m_bDontBlend == 0 && common.m_subjectChanged == 0)
	{
		m_pInfo->m_position = eye;
		DoBlending();
	}
	else
	{
		InverseTransformPoint(info.m_position, common.m_pSubject->m_transform).Store(m_localPosition);
	}
	m_pInfo = 0;
	m_pCommon = 0;
	m_pDef = 0;
}

// A point of the phantom against the world (not the subject's own object when the definition says
// so): the callback sees it; one with an impulse and a depth starts the blend (once a frame) and
// pushes the eye out along the point's normal by its depth (away from the other object), unless the
// listener gives the push.
void SlCameraComponentCollisionInstance::OnAddPoint(SlCollisionPoint* point)
{
	using namespace SlSimdMath;
	if (m_pDef == 0)
	{
		return;
	}
	if (m_pCallback != 0)
	{
		m_pCallback->OnAddPoint(point);
	}
	if (point->HasNoImpulse() || point->m_depth < 0.0f)
	{
		return;
	}
	SlCollisionObject* const objectA = point->m_pObjectA;
	SlCollisionObject* const objectB = point->m_pObjectB;
	if (m_pDef->m_bIgnoreSubjectCollision != 0)
	{
		SlCollisionObject* const subject = m_pCommon->m_pSubject->m_pCollisionObject;
		if (objectA == subject || objectB == subject)
		{
			return;
		}
	}
	if (m_collided == 0)
	{
		m_collided = 1;
		m_blendTime = m_pDef->m_fTimeAllowedToBlend;
	}
	SlVector4 push = SlVec(g_SlVector4_Zero);
	if (m_pListener == 0 || m_pListener->GetMovementDir(*this, push, objectA, objectB, point) == 0)
	{
		push = SlVec::Splat(point->m_depth) * SlVec(point->m_normal);
		if (objectB == &m_phantom)
		{
			push = ConstantAt(&kMinusOne) * SlVec(push);
		}
	}
	UpdatePhantomOverlap(push);
}

// the eye moved by what of the push is not yet applied this frame, each of x, y and z no further
// than the push and never back against it
void SlCameraComponentCollisionInstance::UpdatePhantomOverlap(const SlSimdMath::SlVector4& push)
{
	using namespace SlSimdMath;
	const SlVec p(push);
	SlVector4 step = p - SlVec(m_overlapOffset);
	const SlVector4 limit = Abs(p);
	ClampToLimit(step.X(), limit.X());
	ClampToLimit(step.Y(), limit.Y());
	ClampToLimit(step.Z(), limit.Z());
	const int against = MoveMask(CmpLe(p * SlVec(step), SlVec(cZero)));
	if ((against & 1) != 0)
	{
		step.X() = 0.0f;
	}
	if ((against & 2) != 0)
	{
		step.Y() = 0.0f;
	}
	if ((against & 4) != 0)
	{
		step.Z() = 0.0f;
	}
	(SlVec(m_pInfo->m_position) + SlVec(step)).Store(m_pInfo->m_position);
	(SlVec(step) + SlVec(m_overlapOffset)).Store(m_overlapOffset);
}

// the ray from the target to the eye (ignoring the subject): unless the callback rejects the hit,
// the eye goes to the hit point a little off the surface and the blend restarts
void SlCameraComponentCollisionInstance::DoRayCast(const SlSimdMath::SlVector4& from)
{
	using namespace SlSimdMath;
	if (m_pDef->m_bUseRayCast == 0)
	{
		return;
	}
	const SlVector4 direction = SlVec(m_pInfo->m_position) - SlVec(from);
	if (m_ray.RayCast(from, direction, m_rayCollisionFlags, m_pCommon->m_pSubject->m_pCollisionObject, 0, 0.0f, m_rayCollisionMask) == 0)
	{
		return;
	}
	if (m_pCallback != 0 && !m_pCallback->OnRayHit(*m_ray.m_pResults))
	{
		SlCollisionRayBase& ray = m_ray;
		ray.ClearCachedTris();
		return;
	}
	m_pInfo->m_position = m_ray.m_pResults->m_point;
	(SlVec::Splat(0.1f) * SlVec(m_ray.m_pResults->m_normal) + SlVec(m_pInfo->m_position)).Store(m_pInfo->m_position);
	m_blendTime = m_pDef->m_fTimeAllowedToBlend;
}

// after a ray hit: an eye nearer the target than the minimum goes out to it along the same line
void SlCameraComponentCollisionInstance::DoMinDistCheckSimple()
{
	using namespace SlSimdMath;
	if (m_ray.m_pResults->m_hit == 0)
	{
		return;
	}
	SlCameraInfo& info = *m_pInfo;
	const SlVec offset = SlVec(info.m_position) - SlVec(info.m_lookAt);
	const float minDistanceSq = m_pDef->m_fMinDistToFocalPoint * m_pDef->m_fMinDistToFocalPoint;
	const float lengthSq = LengthSq3(offset).X();
	if (lengthSq < minDistanceSq)
	{
		(Normalise3(offset) * SlVec::Splat(m_pDef->m_fMinDistToFocalPoint) + SlVec(info.m_lookAt)).Store(info.m_position);
	}
}

// after a ray hit: an eye nearer the target than the minimum slides along the hit surface (away
// from the target's side, across the line to it) until it is the minimum distance away
void SlCameraComponentCollisionInstance::DoMinDistCheck()
{
	using namespace SlSimdMath;
	const SlCollisionRayCastResult* const hit = m_ray.m_pResults;
	if (hit->m_hit == 0)
	{
		return;
	}
	const SlVec offset = SlVec(m_pInfo->m_position) - SlVec(m_pInfo->m_lookAt);
	const float minDistanceSq = m_pDef->m_fMinDistToFocalPoint * m_pDef->m_fMinDistToFocalPoint;
	const float lengthSq = LengthSq3(SlVec(m_pInfo->m_position) - SlVec(m_pInfo->m_lookAt)).X();
	if (lengthSq < minDistanceSq)
	{
		const SlVec normal(hit->m_normal);
		SlVec across = Cross3(normal, offset);
		const float acrossSq = LengthSq3(across).X();
		if (acrossSq <= 0.0f)
		{
			across = SlVec::Splat(-1.0f) * SlVec(g_SlVector4_YAxis);
		}
		const SlVec slide = Normalise3(Cross3(across, normal));
		const float along = -Dot3(Normalise3(offset), slide).X() * Sqrt(LengthSq3(offset)).X();
		const float distance = sqrtf(along * along - (Sqrt(LengthSq3(offset)).X() * Sqrt(LengthSq3(offset)).X() - minDistanceSq)) + along;
		(SlVec::Splat(distance) * slide + SlVec(m_pInfo->m_position)).Store(m_pInfo->m_position);
	}
}

// While the blend time lasts the eye moves from where it was (kept in the subject's space) toward
// where the collision put it, each axis by its distance scaled from 1 (blend just started) to the
// blend speed for the step; then it follows the collision.
void SlCameraComponentCollisionInstance::DoBlending()
{
	using namespace SlSimdMath;
	if (m_blendTime <= 0.0f)
	{
		m_pInfo->m_position = m_resolvedPosition;
		InverseTransformPoint(m_pInfo->m_position, m_pCommon->m_pSubject->m_transform).Store(m_localPosition);
		return;
	}
	const SlCameraComponentCommon& common = *m_pCommon;
	if (common.m_dt > 0.0f)
	{
		const SlCameraComponentCollisionDef& def = *m_pDef;
		const SlVector4 target = InverseTransformPoint(m_resolvedPosition, common.m_pSubject->m_transform);
		const SlVector4 distance = Abs(SlVec(target) - SlVec(m_localPosition));
		float blend = 1.0f;
		if (def.m_fTimeAllowedToBlend != 0.0f)
		{
			blend = m_blendTime / def.m_fTimeAllowedToBlend;
			if (blend < 0.0f)
			{
				blend = 0.0f;
			}
			else if (1.0f < blend)
			{
				blend = 1.0f;
			}
		}
		const float scale = (1.0f - blend) + blend * def.m_fBlendSpeed * common.m_dt;
		float x = m_localPosition.X();
		float y = m_localPosition.Y();
		float z = m_localPosition.Z();
		SlMoveTowards(&x, target.X(), distance.X() * scale);
		SlMoveTowards(&y, target.Y(), distance.Y() * scale);
		SlMoveTowards(&z, target.Z(), distance.Z() * scale);
		m_localPosition.X() = x;
		m_localPosition.Y() = y;
		m_localPosition.Z() = z;
		m_blendTime = m_blendTime - m_pCommon->m_dt;
		TransformPoint(SlVec(m_localPosition), m_pCommon->m_pSubject->m_transform).Store(m_pInfo->m_position);
	}
}
