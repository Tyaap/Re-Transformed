#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "CollisionTypes.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "CameraApprovalViewerSubject.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "VersusCamera.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/SlCollisionPhantomClasses.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionInstance.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include "SeCore/Common/SeTickRate.h"
#include <math.h>
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const float kLookBack = -10.0f;
	const float kEase = 13.3886f;  // a second (SeTickRate::FractionPerSecond; the original's 0.2 an update)
	const float kDistance = 20.0f;
	const float kHeight = 3.0f;
}

VersusCamera::VersusCamera(Racer* racer) : ::SlCameraBase("Versus_Camera"), m_subject(racer)
{
	m_pRacer = racer;
	m_subject.m_pOwner = racer;
	SetSubject(&m_subject, true);
	m_subject.SetParameters(true, false, true, 0.1f, -20.0f, -1.0f, 4.0f, -(kHalfPi - 0.1f), kHalfPi - 0.1f, 1.0f, -2.0f, 2.0f, 1.0f, 1.0f);
}

void VersusCamera::GetTargetPos(SlSimdMath::SlVector4& target, float dt)
{
	using SlSimdMath::SlVec;
	SlVec out = SlSimdMath::SlVec(SlSimdMath::cZero);
	Racer* const racer = m_pRacer;
	if (racer != 0 && &racer->m_lineTracker != 0)
	{
		const float across = racer->m_lineTracker.m_location.m_across;
		NavRacingLineLocation location;
		float along;
		m_pRacer->m_lineTracker.GetPointDownRacingLine(kLookBack, &location, &along, 0, 0);
		location.m_across = across;
		const SlSimdMath::SlVector4 point = SlVec(location.LocalToWorldSurface()->m_position);
		if (static_cast<int>(m_subjectChanged) != 0)
		{
			SlSimdMath::SlVec(point).Store(m_target);
		}
		const float ease = SeTickRate::FractionPerSecond(kEase, dt);
		for (int i = 0; i < 3; ++i)
		{
			m_target[i] = m_target[i] + (point[i] - m_target[i]) * ease;
		}
		out = SlVec(m_target);
	}
	out.Store(target);
}

VersusCamera::~VersusCamera()
{
}

void VersusCamera::CheckCamerPos(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& lookAt)
{
	using namespace SlSimdMath;
	if (m_pCollision == 0)
	{
		return;
	}
	const SlVec direction = SlVec(position) - SlVec(lookAt);
	const SlVec unit = Normalise3(direction);
	const SlVector4 ray = (unit + direction) + unit;
	const SlVector4 end = SlVec(lookAt) + SlVec(ray);
	SlVec reached;
	if (m_pCollision->m_ray.RayCast(lookAt, ray, CollisionTypes_World | CollisionTypes_Unknown200, 0, 0, 0.0f, 0xFFFFFFFF) != 0)
	{
		reached = SlVec(m_pCollision->m_ray.m_pResults->m_point);
	}
	else
	{
		reached = SlVec(end);
	}
	reached = reached - Normalise3(reached - lookAt) * SlVec::Splat(2.0f);
	const SlVector4 probe = SetW(reached, SlVec(cOne));
	WaterSurfaceProperties water(1);
	SlVector4 below = SlVec(probe);
	below.Y() = below.Y() - 1.0f;
	if (Racer::GetWaterProperties3(below, water) != 0 && water.m_surface.Y() > below.Y())
	{
		below = SetY(SlVec(below), SlVec(water.m_surface));
	}
	below.Y() = below.Y() + 1.0f;
	position = below;
}

void VersusCamera::OnUpdate(float dt)
{
	using namespace SlSimdMath;
	const SlBody* const body = m_pRacer->GetPhysicsBody();
	const SlVector4 up = body->m_worldTransform.row[1];
	const SlVector4 position = body->m_worldTransform.row[3];
	SlVector4 target;
	GetTargetPos(target, dt);
	SlVector4 camera = Normalise3(SlVec(position) - SlVec(target)) * SlVec::Splat(kDistance) + SlVec(position) + SlVec::Splat(kHeight) * SlVec(up);
	SlVector4 lookAt = SlVec::Splat(kHeight) * SlVec(up) + SlVec(position);
	CheckCamerPos(camera, lookAt);
	m_info.m_up = up;
	m_info.m_position = camera;
	m_info.m_lookAt = lookAt;
}
