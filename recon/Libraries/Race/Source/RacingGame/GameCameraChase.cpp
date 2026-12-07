
#include "Libraries/Race/Source/RacingGame/GameCameraComponentElevation.h"
#include "SlPhysics/Common/Camera/SlCameraSaveLoad.h"
#include "SlPhysics/Common/SlXML.h"
#include "GameCameraChase.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "Track.h"

#include "Libraries/Race/Source/ControlScheme.h"
#include "SlInput/Common/SlGamepad.h"
#include "Libraries/Race/Source/GameDatabase.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCommonClass.h"
#include "SlPhysics/Common/Shared/SlCameraComponentCollisionInstance.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollisionObjectClasses.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlCollShapeClasses.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlQuaternionSimd.h"
#include <math.h>
#include "RaceHandler.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

class SlXMLAttribute;

// the elevation values, the two impact definitions and the drift and weapon values
GameCameraChaseDef::GameCameraChaseDef()
{
	m_mFYawLookSteerScale = -0.2f;
	m_unknown4 = 0.05f;
	m_driftYScale = 0.5f;
	m_driftXTargetOffset = 0.0f;
	m_driftXPositionOffset = 3.0f;
	m_driftCameraBlendTime = 1.5f;
	m_unknown18 = 2.5f;
	m_driftLevelCameraShake[0] = 0.0f;
	m_driftLevelCameraShake[1] = 0.4f;
	m_driftLevelCameraShake[2] = 0.7f;
	m_driftLevelCameraShake[3] = 1.0f;
	m_mFWeaponChaseOffset = 5.0f;
	m_mFWeaponChaseOffsetTime = 0.5f;
}

void GameCameraChaseDef::Serialise(SlXMLAttribute* parent, unsigned int flags)
{
	SlXML::AccessF32(parent, "m_fYawLookSteerScale", &m_mFYawLookSteerScale, flags, -1.0f, 1.0f, 0.01f);
	SlXML::AccessGap(parent, "Drift", flags);
	SlXML::AccessF32(parent, "Drift_Y_Scale", &m_driftYScale, flags, 0.0f, 1.0f, 0.01f);
	SlXML::AccessF32(parent, "Drift_X_Target_Offset", &m_driftXTargetOffset, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "Drift_X_Position_Offset", &m_driftXPositionOffset, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "Drift_Camera_Blend_Time", &m_driftCameraBlendTime, flags, 0.05f, 10.0f, 0.05f);
	SlXML::AccessF32(parent, "Drift_Level_1_Camera_Shake", &m_driftLevelCameraShake[1], flags, 0.0f, 3.0f, 0.05f);
	SlXML::AccessF32(parent, "Drift_Level_2_Camera_Shake", &m_driftLevelCameraShake[2], flags, 0.0f, 3.0f, 0.05f);
	SlXML::AccessF32(parent, "Drift_Level_3_Camera_Shake", &m_driftLevelCameraShake[3], flags, 0.0f, 3.0f, 0.05f);
	SlXML::AccessGap(parent, "Weapons", flags);
	SlXML::AccessF32(parent, "m_fWeaponChaseOffset", &m_mFWeaponChaseOffset, flags, 0.0f, 10.0f, 0.01f);
	SlXML::AccessF32(parent, "m_fWeaponChaseOffsetTime", &m_mFWeaponChaseOffsetTime, flags, 0.0f, 5.0f, 0.01f);
	m_elevationDef.Serialise(parent, flags);
	m_weaponImpactDef.Serialise("WeaponImpactDef", parent, flags);
	m_eventImpactDef.Serialise("EventImpactDef", parent, flags);
}

// The camera's collision ray is in the physics world for the camera's lifetime.
GameCameraChase::GameCameraChase(const char* name, Racer* racer, int index)
	: SlCameraChase(name)
{
	m_yawLook = 0.0f;
	m_lastHitState = 0;
	m_tiltRollSpring.m_stiffness = 1.0f;
	m_tiltRollSpring.m_damping = 1.0f;
	m_tiltRollSpring.m_maxSpeed = 3.4028235e+37f;
	m_tiltRollSpring.m_maxOffset = 3.4028235e+37f;
	m_tiltRollSpring.m_speed = 0.0f;
	m_tiltRollSpring.m_offset = 0.0f;
	m_info.m_nearClip = 0.2f;
	m_pRacer = racer;
	m_info.m_farClip = 20000.0f;
	m_cameraIndex = index;
	SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_world.Add(&m_ray);
}

GameCameraChase::~GameCameraChase()
{
	if (m_ray.m_pWorld != 0)
	{
		m_ray.m_pWorld->Remove(&m_ray);
	}
}

int g_GameCameraChase_UseElevation;                                   // 0x00C4E46C

namespace
{
	const float kQuarterTurn = 1.5707964f;
}

void GameCameraChase::OnUpdate(float dt)
{
	static float k_POWER = 2.5f;                                            // 0x00B96360
	using namespace SlSimdMath;
	if (m_pSubject == 0)
	{
		return;
	}
	if (m_subjectChanged != 0)
	{
		m_blendFrames = 0;
		m_blendFlags = 0;
		m_driftBlend = 0.0f;
		m_transitionState = 0;
		m_extraDistance = 0.0f;
		m_tiltRollSpring.m_speed = 0.0f;
		m_tiltRollSpring.m_offset = 0.0f;
	}
	SlCameraComponentCommon common;
	common.m_dt = dt;
	common.m_pSubject = m_pSubject;
	common.m_subjectChanged = m_subjectChanged;
	const float savedDistance = m_params.m_fDistanceOffset;
	const SlVector4 savedTarget = SlVec(m_params.m_vTarget);
	const float savedElevation = m_params.m_fBaseElevation;
	SlCameraComponentEulerDef eulerDef = m_params.m_eulerDef;
	m_params.m_fDistanceOffset = m_extraDistance + m_params.m_fDistanceOffset;

	// the drift blend
	float driftPosition = 0.0f;
	float driftTarget = 0.0f;
	const bool allStar = (m_pRacer->m_statusController.m_activeStatusMask & ::status_AllStar) != 0 &&
		m_pRacer->GetAllStarDriveMode() != ::eDriveMode_Plane;
	if ((m_cameraIndex == 1 || m_cameraIndex == 3) && !allStar)
	{
		float amount = static_cast<float>(fabsf(static_cast<SlAeroplane*>(m_pRacer->m_models[::eVehicleType_Plane].m_pBody)->m_trackRoll) / static_cast<double>(kHalfPi));
		amount = (amount < 0.0f ? 0.0f : (amount > 1.0f ? 1.0f : amount));
		amount = fabsf(amount);
		if (m_driftBlend < amount)
		{
			m_driftBlend = amount;
		}
		else if (m_pRacer->IsHoldingDrift() == 0)
		{
			m_driftBlend = m_driftBlend - 1.0f / m_chaseDef.m_driftCameraBlendTime * dt;
			if (amount > m_driftBlend)
			{
				m_driftBlend = amount;
			}
		}
		m_driftBlend = (m_driftBlend < 0.0f ? 0.0f : (m_driftBlend > 1.0f ? 1.0f : m_driftBlend));
		const float eased = 1.0f - (static_cast<float>(cos(static_cast<float>(static_cast<float>(pow(m_driftBlend, k_POWER)) * static_cast<double>(kPi)))) + 1.0f) * 0.5f;
		driftPosition = eased * m_chaseDef.m_driftXPositionOffset;
		driftTarget = m_chaseDef.m_driftXTargetOffset * eased;
		const float lower = 1.0f - eased * m_chaseDef.m_driftYScale;
		m_params.m_fBaseElevation = lower * m_params.m_fBaseElevation;
		m_params.m_vTarget.Y() = lower * m_params.m_vTarget.Y();
	}

	// the track's additional roll
	if (RaceHandler::m_pTrack != 0 && RaceHandler::m_pTrack->m_pInfo != 0)
	{
		const float roll = RaceHandler::m_pTrack->m_pInfo->m_additionalCameraRoll;
		if (roll != 0.0f)
		{
			const float sign = !(roll < 0.0f) ? 1.0f : -1.0f;
			eulerDef.m_fRollAngleFromSteering = sign * (fabsf(eulerDef.m_fRollAngleFromSteering) + fabsf(roll));
		}
	}

	// a new hit's impact shake
	const SlCameraComponentImpactDef* impactDef = &m_params.m_impactDef;
	if (m_pRacer->m_hitState != Racer::kHitState_None)
	{
		switch (m_pRacer->m_hitState)
		{
		case Racer::kHitState_Weapon:
			impactDef = &m_chaseDef.m_weaponImpactDef;
			break;
		case Racer::kHitState_Event:
			impactDef = &m_chaseDef.m_eventImpactDef;
			break;
		case Racer::kHitState_Shake:
			if (m_pRacer->m_pShakeParams != 0)
			{
				impactDef = m_pRacer->m_pShakeParams;
			}
			break;
		}
		if (m_lastHitState == 0)
		{
			m_impactInstance.TriggerImpactShake(common, *impactDef, 1.0f);
		}
		m_lastHitState = m_pRacer->m_hitState;
	}

	// the frame: the Euler rotation at the subject's position
	m_eulerInstance.Update(dt, m_pSubject, m_subjectChanged, eulerDef, m_pSubject->m_up);
	SlVector4 rotation;
	const SlVector4& euler = m_eulerInstance.m_target;
	rotation = SlVec(euler.X(), euler.Y(), euler.Z(), euler.W());
	SlVec r0, r1, r2;
	QuaternionRows(rotation, r0, r1, r2);
	SlMatrix4A frame;
	r0.Store(frame.r0);
	r1.Store(frame.r1);
	r2.Store(frame.r2);
	SlVec(cWAxis).Store(frame.r3);
	SetW(SlVec(m_pSubject->m_transform.row[3]), SlVec(cOne)).Store(frame.r3);
	if (m_cameraIndex == 1 || m_cameraIndex == 3)
	{
		m_shakeInstance.UpdateGenericShake(common, frame.AsMatrix4(), m_params.m_genShakeDef,
			m_chaseDef.m_driftLevelCameraShake[m_pRacer->GetCurrentDriftLevel()]);
	}
	float pull = 0.0f;
	m_fovInstance.UpdateFOV(m_subjectChanged, m_pSubject, m_params.m_fovDef, dt);
	m_fovInstance.UpdateFOVDistance(pull, m_pSubject, m_params.m_fovDef);
	float elevation = m_params.m_fBaseElevation;
	const float distance = m_params.m_fDistanceOffset;
	const float fov = m_fovInstance.m_fov;
	const SlCameraComponentCollisionDef collisionDef = m_params.m_collisionDef;
	if (g_GameCameraChase_UseElevation != 0)
	{
		m_elevation.Update(dt, m_pRacer, m_pSubject, m_subjectChanged, m_chaseDef.m_elevationDef);
		elevation = m_elevation.CalcOffsetElevation(m_chaseDef.m_elevationDef, elevation);
	}

	// the target and the eye behind it, turned by the look-steer yaw
	SlVector4 target = SlVec(m_params.m_vTarget);
	elevation = -elevation;
	const float up = sinf(elevation) * distance;
	const float back = cosf(elevation) * distance;
	const float yaw = m_yawLook * m_chaseDef.m_mFYawLookSteerScale;
	SlVector4 eye = SlVec(sinf(yaw) * back, up, cosf(yaw) * back, 0.0f) + SlVec(target);

	// the pitch of the racer's side axis
	const SlSimdMath::SlMatrix4& transform = m_pSubject->m_transform;
	const SlVec side = Normalise3(Cross3(SlVec(m_pSubject->m_up), SlVec(transform.row[2])));
	const float cosine = ((Dot3(SlVec(transform.row[0]), side).X()) < -1.0f ? -1.0f : ((Dot3(SlVec(transform.row[0]), side).X()) > 1.0f ? 1.0f : (Dot3(SlVec(transform.row[0]), side).X())));
	const float angle = acosf(cosine);
	const float sign = Dot3(SlVec(transform.row[1]), side).X() > 0.0f ? 1.0f : -1.0f;
	const float pitch = ((-sign * angle / kQuarterTurn) < -1.0f ? -1.0f : ((-sign * angle / kQuarterTurn) > 1.0f ? 1.0f : (-sign * angle / kQuarterTurn)));
	if (driftPosition != 0.0f)
	{
		eye.X() = eye.X() - pitch * driftPosition;
	}

	const unsigned int collided = m_pCollision != 0 ? m_pCollision->m_collided : 0;
	m_accelInstance.UpdateJumpHeightOffset(common, frame.AsMatrix4(), eye, m_info.m_lookAt, m_params.m_accelDef, collided);
	m_impactInstance.UpdateImpactShake(common, frame.AsMatrix4(), eye, *impactDef);
	Multiply(m_impactInstance.m_shakeMatrix, SlMat(frame.AsMatrix4())).Store(frame.AsMatrix4());
	if (m_impactInstance.m_shakeAmplitude == 0.0f)
	{
		m_pRacer->m_hitState = 0;
		m_lastHitState = 0;
	}
	m_shakeInstance.UpdateCollisionBump(common, eye, m_params.m_shakeDef);
	m_shakeInstance.UpdateCollisionLean(common, eye, m_params.m_shakeDef);
	m_shakeInstance.UpdateSpeedShake(common, frame.AsMatrix4(), m_params.m_shakeDef);

	// the view
	m_info.m_farClip = m_params.m_fFarPlane;
	m_info.m_position = eye;
	m_info.m_nearClip = m_params.m_fNearPlane;
	m_info.m_lookAt = target;
	m_info.m_up = frame.r1;
	m_info.m_position.Z() = m_info.m_position.Z() - pull * m_info.m_position.Z();
	m_info.m_fov = fov;
	m_accelInstance.UpdatePositionAcceleration(common, m_info.m_position, m_info.m_lookAt, m_params.m_accelDef);
	m_boostInstance.UpdateBoost(common, m_info.m_position, m_info.m_lookAt, m_info.m_fov, m_params.m_boostDef);
	if (m_params.m_mFRollTargetXOffset != 0.0f)
	{
		m_info.m_lookAt.X() = m_info.m_lookAt.X() - (m_params.m_mFRollTargetXOffset + driftTarget) * pitch;
	}
	TransformPoint(SlVec(m_info.m_position), frame.AsMatrix4()).Store(m_info.m_position);
	TransformPoint(SlVec(m_info.m_lookAt), frame.AsMatrix4()).Store(m_info.m_lookAt);

	// the free look (its up off the side axis for the drift kinds), the lag and the collision
	SlVector4 lookUp = SlVec(transform.row[1]);
	if (m_cameraIndex == 1 || m_cameraIndex == 3)
	{
		lookUp = Normalise3(SlVec(lookUp) - Dot3Splat(SlVec(lookUp), side) * side);
	}
	SlVector4 focus = SlVec(transform.row[3]);
	if (m_pSubject->m_pCollisionObject != 0 && m_pSubject->m_pCollisionObject->m_pShape != 0)
	{
		focus = SlVec(m_pSubject->m_pCollisionObject->m_pShape->m_aabb.m_centre);
	}
	m_eulerInstance.UpdateFreeLook(common, m_info.m_lookAt, focus, m_info.m_position, m_info.m_up, lookUp);
	m_accelInstance.UpdateWorldUpPositionLag(common, m_info.m_position, m_info.m_lookAt, m_params.m_accelDef);
	if (collisionDef.m_bEnabled != 0 && m_pCollision != 0)
	{
		m_pCollision->Update(common, m_info, collisionDef);
	}

	// the tilt roll
	float tilt = 0.0f;
	if (m_pRacer->m_control != EControlType_AI && m_pRacer->m_control != EControlType_RemoteAI && m_pRacer->IsInPreRaceState() == 0 &&
		m_pRacer->IsUsingTiltControls())
	{
		SlInputDevice* const pad = m_pRacer->GetGamepad();
		const ControlScheme* const scheme = m_pRacer->GetControlScheme();
		const double right = scheme->GetInputAmount(::eControlFunction_MotionRight, pad, ::eControlButtonType_Down, 0);
		tilt = static_cast<float>((right - scheme->GetInputAmount(::eControlFunction_MotionLeft, pad, ::eControlButtonType_Down, 0)) * 360.0f);
	}
	const RacerHoverSetup::ControlSchemeSetup* const handling = m_pRacer->GetHandlingParams();
	const float damping = (sqrtf(handling->m_tiltCameraRollStiffness) + sqrtf(handling->m_tiltCameraRollStiffness)) * handling->m_tiltCameraRollDamping;
	const float clamped = (tilt < (-handling->m_tiltSteerRange) ? (-handling->m_tiltSteerRange) : (tilt > handling->m_tiltSteerRange ? handling->m_tiltSteerRange : tilt));
	const float roll = handling->m_tiltCameraRoll * clamped;
	SlCameraSpring& spring = m_tiltRollSpring;
	spring.m_stiffness = handling->m_tiltCameraRollStiffness;
	spring.m_damping = damping;
	spring.m_maxSpeed = handling->m_tiltCameraRollMaxSpeed;
	spring.m_maxOffset = handling->m_tiltSteerRange;
	spring.Update(dt, roll);
	const SlVec view = Normalise3(SlVec(m_info.m_lookAt) - SlVec(m_info.m_position));
	const float rollAngle = static_cast<float>(m_tiltRollSpring.m_offset * static_cast<double>(kDegreesToRadians));
	SlVector4 spin;
	spin = QuaternionAxisAngle(view, rollAngle * 0.5f);
	SlVec s0, s1, s2;
	QuaternionRows(spin, s0, s1, s2);
	m_params.m_fBaseElevation = savedElevation;
	m_params.m_fDistanceOffset = savedDistance;
	const SlVec viewUp(m_info.m_up);
	(SplatY(viewUp) * s1 + SplatX(viewUp) * s0 + SplatZ(viewUp) * s2).Store(m_info.m_up);
	m_params.m_vTarget = savedTarget;
}
