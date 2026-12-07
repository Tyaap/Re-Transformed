// elsewhere Serialise (SlCameraSaveLoad.cpp).
// The chase camera: the base view, its parameters and the component instances it
// runs each frame: the field of view, the Euler angles, the acceleration lag
//, the impacts, the shakes, the rubber neck, the target slide
// and the boost; the collision instance is the base's.
// Differs by design: the component arguments are written as ordinary calls.
#include "SlMemory/Common/SlMemory.h"
#include "SlCameraChase.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionInstance.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCommonClass.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternion.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

#include <math.h>

namespace
{
	// the up the Euler component rolls toward
	const SlSimdMath::SlVector4 kWorldUp = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
}

SlCameraChase::SlCameraChase(const char* name)
	: ::SlCameraBase(name)
{
}

SlCameraChase::~SlCameraChase()
{
}

// With a subject: the Euler angles give the frame's rotation, the subject's position its origin;
// the parameters' target and the eye behind and above it (the distance at the base elevation) are
// moved by the target slide, the jump height and the impacts in that frame, the impact shake turns
// the frame, the shakes move the eye and turn the frame. The view takes the eye, the target and the
// frame's up, the field of view (the eye pulled in by its distance factor) and the clip planes; the
// acceleration lag and the boost move the eye and the target, which are then taken out of the frame
// into the world. The free look turns them, the rubber neck may take over (unless the subject
// changed: then it is reset), else the collision keeps the eye clear.
void SlCameraChase::OnUpdate(float dt)
{
	using namespace SlSimdMath;
	if (m_pSubject == 0)
	{
		return;
	}
	SlCameraComponentCommon common;
	common.m_dt = dt;
	common.m_pSubject = m_pSubject;
	common.m_subjectChanged = m_subjectChanged;
	m_eulerInstance.Update(dt, m_pSubject, m_subjectChanged, m_params.m_eulerDef, kWorldUp);

	// the frame: the Euler rotation at the subject's position
	SlQuaternion rotation;
	SlCameraComponentEulerInstance::GetQuaternionfromEulers(rotation, m_eulerInstance.m_heading, m_eulerInstance.m_bank,
		m_eulerInstance.m_attitude);
	SlVec r0, r1, r2;
	QuaternionRows(rotation, r0, r1, r2);
	SlMatrix4A frame;
	r0.Store(frame.r0);
	r1.Store(frame.r1);
	r2.Store(frame.r2);
	SetW(SlVec(m_pSubject->m_transform.row[3]), SlVec(cOne)).Store(frame.r3);

	// the target and the eye behind it
	SlVector4 target = SlVec(m_params.m_vTarget);
	const float elevation = -m_params.m_fBaseElevation;
	const float back = sinf(elevation) * m_params.m_fDistanceOffset;
	const float up = cosf(elevation) * m_params.m_fDistanceOffset;
	SlVector4 eye = SlVec(0.0f, back, up, 0.0f) + SlVec(target);
	m_targetSlideInstance.Update(common, target, m_params.m_targetSlideDef);
	const unsigned int collided = m_pCollision != 0 ? m_pCollision->m_collided : 0;
	m_accelInstance.UpdateJumpHeightOffset(common, frame.AsMatrix4(), eye, m_info.m_lookAt, m_params.m_accelDef, collided);
	m_impactInstance.UpdateImpactShake(common, frame.AsMatrix4(), eye, m_params.m_impactDef);
	Multiply(m_impactInstance.m_shakeMatrix, SlMat(frame.AsMatrix4())).Store(frame.AsMatrix4());
	m_shakeInstance.UpdateCollisionBump(common, eye, m_params.m_shakeDef);
	m_shakeInstance.UpdateCollisionLean(common, eye, m_params.m_shakeDef);
	m_shakeInstance.UpdateSpeedShake(common, frame.AsMatrix4(), m_params.m_shakeDef);

	// the view
	m_info.m_position = eye;
	m_info.m_lookAt = target;
	m_info.m_up = frame.r1;
	m_fovInstance.UpdateFOV(m_subjectChanged, m_pSubject, m_params.m_fovDef, dt);
	float pull = 0.0f;
	m_fovInstance.UpdateFOVDistance(pull, m_pSubject, m_params.m_fovDef);
	m_info.m_position.Z() = m_info.m_position.Z() - pull * m_info.m_position.Z();
	m_info.m_fov = m_fovInstance.m_fov;
	m_info.m_nearClip = m_params.m_fNearPlane;
	m_info.m_farClip = m_params.m_fFarPlane;
	m_accelInstance.UpdatePositionAcceleration(common, m_info.m_position, m_info.m_lookAt, m_params.m_accelDef);
	m_boostInstance.UpdateBoost(common, m_info.m_position, m_info.m_lookAt, m_info.m_fov, m_params.m_boostDef);
	TransformPoint(SlVec(m_info.m_position), frame.AsMatrix4()).Store(m_info.m_position);
	TransformPoint(SlVec(m_info.m_lookAt), frame.AsMatrix4()).Store(m_info.m_lookAt);
	m_eulerInstance.UpdateFreeLook(common, m_info.m_lookAt, common.m_pSubject->m_transform.row[3], m_info.m_position, m_info.m_up,
		common.m_pSubject->m_transform.row[1]);

	// the rubber neck, else the collision
	const float distance = m_params.m_fDistanceOffset;
	if (m_subjectChanged == 0)
	{
		if (m_rubberNeckInstance.Update(dt, m_pSubject, 0, m_info, distance, m_params.m_rubberNeckDef) != 0)
		{
			return;
		}
	}
	else
	{
		m_rubberNeckInstance.m_lookingBack = 0;
		m_rubberNeckInstance.m_time = 0.0f;
		m_rubberNeckInstance.m_state = 0;
	}
	if (m_pCollision != 0)
	{
		m_pCollision->Update(common, m_info, m_params.m_collisionDef);
	}
}
