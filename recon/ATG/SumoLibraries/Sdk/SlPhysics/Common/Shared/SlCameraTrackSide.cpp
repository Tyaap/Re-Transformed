// The trackside camera ("Trackside_Camera") stands somewhere beside the track and turns to follow
// its subject. A derived camera finds the positions (OnFindNewPosition, with the up there); a shot
// lasts at least the minimum time on camera, and a new one is looked for when the subject is too
// far (OnDistanceToFar) or out of sight. A new position counts when the subject can be seen from it
// (the collision's ray) and is not too close. The camera looks at the subject (lifted by the target
// offset), its field of view keeps the subject's width (times the width multiplier) in view, and a
// speed shake (the derived camera's intensity, fading by the falloff per second) rocks its matrix.
// Differs by design: they are ordinary members here.
#include "SlMemory/Common/SlMemory.h"
#include "SlCameraComponentCollisionInstance.h"
#include "SlCameraComponentCommonClass.h"
#include "SlPhysics/Common/Camera/SlCameraSubject.h"
#include "SlCameraTrackSide.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Camera/SlSharedFloats.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "SlMaths/Common/SlMathsConstants.h"

namespace
{
	const float kNoLimit = 3.4028235e+37f;
	const float kNewShotTime = 0.01f;
	const float kMinShake = 0.01f;
	// the view's height over width (9 / 16) and radians to degrees, as the build's double constants
	const double kAspect = 1.0 / 1.7777778f;
}

SlCameraTrackSide::SlCameraTrackSide()
	: SlCameraBase("Trackside_Camera")
	, m_hold(0.0f)
	, m_timeOnShot(0.0f)
	, m_distance(0.0f)
	, m_hasShot(0)
	, m_canSee(0)
	, m_lastPosition(SlSimdMath::SlVec(g_SlVector4_Origin))
	, m_up(SlSimdMath::SlVec(g_SlVector4_YAxis))
	, m_matrix(::g_SlMatrix4_Identity)
	, m_shakeIntensity(0.0f)
	, m_shot(0)
{
	// the trackside camera's own shake
	m_def.m_shakeDef.m_fSpeedMinSpeed = 0.0f;
	m_def.m_shakeDef.m_fSpeedPerlinNoise.m_uPerlinOctaves = 2;
	m_def.m_collisionDef.m_bIgnoreSubjectCollision = 1;
	m_def.m_shakeDef.m_fSpeedMaxSpeed = 1.0f;
	m_def.m_shakeDef.m_fSpeedRateAtMaxSpeed = 45.0f;
	m_def.m_shakeDef.m_fSpeedMaxAngleAtMaxShake = 6.0f;
	m_def.m_shakeDef.m_fSpeedFocalDistance = 6.0f;
	m_def.m_shakeDef.m_fSpeedPerlinNoise.m_fYawScale = 0.1f;
	m_def.m_shakeDef.m_fSpeedPerlinNoise.m_fPitchScale = g_SlSharedFloat_0_3;
	m_def.m_shakeDef.m_fSpeedPerlinNoise.m_fRollScale = 0.8f;
	m_def.m_shakeDef.m_fSpeedPerlinNoise.m_fSmooth = 0.6f;
	m_def.m_shakeDef.m_fSpeedPerlinNoise.m_fPerlinPersistence = 0.1f;
}

void SlCameraTrackSide::OnUpdate(float dt)
{
	using namespace SlSimdMath;
	if (m_subjectChanged != 0)
	{
		m_shot = 0;
		m_timeOnShot = kNoLimit;
		m_distance = kNoLimit;
		m_hold = 0.0f;
	}
	m_info.m_position = m_lastPosition;
	if (m_hold > 0.0f)
	{
		m_hold -= dt;
	}
	if (m_timeOnShot > m_def.m_fMinTimeOnCamera && m_hold <= 0.0f && (OnDistanceToFar(m_distance) != 0 || m_hasShot == 0))
	{
		FindNewPosition(dt);
	}
	else
	{
		m_timeOnShot += dt;
	}

	// look at the subject, lifted along the up
	m_info.m_lookAt = m_pSubject->m_transform.row[3];
	(SlVec::Splat(m_def.m_fTargetOffsetY) * SlVec(m_info.m_up) + SlVec(m_info.m_lookAt)).Store(m_info.m_lookAt);
	UpdateMatrix();
	UpdateShake(dt);
	m_distance = Sqrt(LengthSq3(SlVec(m_info.m_position) - SlVec(m_pSubject->m_transform.row[3]))).X();
	if (m_pCollision != 0 && m_hasShot != 0)
	{
		m_canSee = GetCanSeeTarget();
		if (m_canSee != 0)
		{
			m_canSee = OnGetIsCameraValid();
		}
		if (m_canSee == 0 && m_timeOnShot > m_def.m_fMinTimeOnCamera)
		{
			m_hasShot = 0;
			m_timeOnShot = 0.0f;
		}
	}
	UpdateInfo();
}

// the matrix looking from the position at the target, its side square to the up
void SlCameraTrackSide::UpdateMatrix()
{
	using namespace SlSimdMath;
	SlVector4 direction = SlVec(m_info.m_lookAt) - SlVec(m_info.m_position);
	const SlVector4 side = Normalise3(Cross3(Cross3(SlVec(direction), SlVec(m_up)), SlVec(direction)));
	SlMatrix4_FromDirection(&m_matrix, direction, side, m_info.m_position);
}

// the shake: the intensity fades, the derived camera's (0 to 1) takes over when larger
void SlCameraTrackSide::UpdateShake(float dt)
{
	using namespace SlSimdMath;
	const float previous = m_shakeIntensity;
	const float faded = m_shakeIntensity - m_def.m_fShakeFalloffPerSec * dt;
	m_shakeIntensity = faded;
	if (faded < 0.0f)
	{
		m_shakeIntensity = 0.0f;
	}
	const float intensity = OnGetShakeIntensity() < 0.0f ? 0.0f : (OnGetShakeIntensity() > 1.0f ? 1.0f : OnGetShakeIntensity());
	const float shake = intensity < m_shakeIntensity ? m_shakeIntensity : intensity;
	m_shakeIntensity = shake;
	if (shake > kMinShake)
	{
		const float speed = static_cast<float>(Sqrt(LengthSq3(SlVec(m_pSubject->m_velocity))).X() * static_cast<double>(kMetresPerSecondToMph));
		SlMatrix4A shakeMatrix;
		SlMat::IdentityRows().Store(shakeMatrix);
		// the shake is at its full rate when the speed over the intensity reaches the maximum
		m_def.m_shakeDef.m_fSpeedMaxSpeed = speed / shake;
		SlCameraComponentCommon common;
		common.m_dt = dt;
		common.m_pSubject = m_pSubject;
		common.m_subjectChanged = previous == 0.0f;
		m_shakeInstance.UpdateSpeedShake(common, shakeMatrix.AsMatrix4(), m_def.m_shakeDef);
		Multiply(SlMat(shakeMatrix.AsMatrix4()), m_matrix).Store(m_matrix);
	}
}

// the view from the matrix; the field of view keeps the subject's width in view
void SlCameraTrackSide::UpdateInfo()
{
	using namespace SlSimdMath;
	m_info.m_up = m_matrix.row[1];
	m_info.m_position = m_matrix.row[3];
	(SlVec(m_matrix.row[2]) + SlVec(m_matrix.row[3])).Store(m_info.m_lookAt);
	float angle = m_pSubject->m_size.Z() * m_def.m_fSubjectWidthMul;
	angle = static_cast<float>(angle * 0.5);
	angle = angle / m_distance;
	angle = atanf(angle);
	angle = angle + angle;
	angle = tanf(angle);
	angle = static_cast<float>(angle * kAspect);
	angle = atanf(angle);
	m_info.m_fov = static_cast<float>(angle * static_cast<double>(kRadiansToDegrees));
	const float fov = fabsf(m_info.m_fov);
	if (fov < m_def.m_fMinFov)
	{
		m_info.m_fov = m_def.m_fMinFov;
	}
	else
	{
		m_info.m_fov = m_def.m_fMaxFov < fov ? m_def.m_fMaxFov : fov;
	}
}

// a new shot: the derived camera's position, kept when the subject can be seen from it and is not
// too close
void SlCameraTrackSide::FindNewPosition(float dt)
{
	using namespace SlSimdMath;
	SlVec(g_SlVector4_Zero).Store(m_info.m_position);
	const int found = OnFindNewPosition(m_info.m_position, m_up, dt);
	m_timeOnShot = kNewShotTime;
	m_hasShot = found;
	if (found != 0)
	{
		m_info.m_lookAt = m_pSubject->m_transform.row[3];
		(SlVec::Splat(1.0f) * SlVec(m_info.m_up) + SlVec(m_info.m_lookAt)).Store(m_info.m_lookAt);
		if (m_pCollision != 0)
		{
			SlCameraComponentCommon common;
			common.m_dt = dt;
			common.m_pSubject = m_pSubject;
			m_def.m_collisionDef.m_bUseRayCast = 1;
			m_def.m_collisionDef.m_bDontBlend = 1;
			common.m_subjectChanged = 1;
			m_pCollision->Update(common, m_info, m_def.m_collisionDef);
		}
		m_hasShot = GetCanSeeTarget();
		m_distance = Sqrt(LengthSq3(SlVec(m_info.m_position) - SlVec(m_pSubject->m_transform.row[3]))).X();
		if (m_distance < m_def.m_fNewCameraMinSubjectDist)
		{
			m_hasShot = 0;
		}
	}
	if (m_hasShot == 0)
	{
		m_timeOnShot = 0.0f;
	}
	m_shakeIntensity = 0.0f;
	++m_shot;
	m_canSee = 1;
	m_lastPosition = m_info.m_position;
}

// nothing in the way from the position to the target
int SlCameraTrackSide::GetCanSeeTarget()
{
	using namespace SlSimdMath;
	if (m_pCollision == 0)
	{
		return 0;
	}
	const SlVector4 direction = SlVec(m_info.m_lookAt) - SlVec(m_info.m_position);
	return m_pCollision->m_ray.RayCast(m_info.m_position, direction, m_def.m_rayCollisionFlags, m_pSubject->m_pCollisionObject, 0, 0.0f,
		m_pCollision->m_rayCollisionMask) == 0;
}

// a shot is set up and there is hold time left on it
bool SlCameraTrackSide::IsHoldingShot() const
{
	return m_hasShot != 0 && m_hold <= 0.0f;
}
