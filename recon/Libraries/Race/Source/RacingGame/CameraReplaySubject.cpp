#include "CameraReplaySubject.h"
#include "CameraApprovalViewerSubject.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlPadChannelState.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/Driver.h"
#include "ReplayCamera.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float CameraReplaySubject::m_fYaw = -0.13f;  // 0x00BB421C  (-0.13)
float CameraReplaySubject::m_fPitch = 0.28f;  // 0x00BB42DC  (0.28)
float CameraReplaySubject::m_fWidth = 1.26f;  // 0x00BB4350  (1.26)

CameraReplaySubject::CameraReplaySubject(Racer* racer)
{
	m_pCollisionObject = 0;
	m_pOwner = 0;
	m_unknownD0 = 0;
	ClearState();
	m_pRacer = racer;
}

// the three switches and the eleven tuning values
void CameraReplaySubject::SetParameters(bool zoomEnabled, bool roll, bool panButtonEnabled, float deadZone, float minZoom, float maxZoom,
	float backSpeed, float pitchMin, float pitchMax, float turnSpeed,
	float offsetMin, float offsetMax, float moveSpeed, float rollSpeed)
{
	m_deadZone = deadZone;
	m_zoomEnabled = zoomEnabled;
	m_minZoom = minZoom;
	m_roll = roll;
	m_maxZoom = maxZoom;
	m_panButtonEnabled = panButtonEnabled;
	m_backSpeed = backSpeed;
	m_pitchMin = pitchMin;
	m_pitchMax = pitchMax;
	m_turnSpeed = turnSpeed;
	m_offsetMin = offsetMin;
	m_offsetMax = offsetMax;
	m_moveSpeed = moveSpeed;
	m_rollSpeed = rollSpeed;
}

void CameraReplaySubject::Update(float dt)
{
	m_twist = 0;
	m_twistTan = 0;
	dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;
	SlInputDevice* const pad = SlInput::GetInputDevice(0);
	if (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[16] > 0.25f)
	{
		dt = dt * 4.0f;
	}
	if (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[14] > 0.25f)
	{
		dt = dt * 0.25f;
	}
	const float turnX = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[3];
	const float turnY = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[4];
	const float moveY = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[1];
	const float moveX = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[0];
	const unsigned int raise = (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_repeating & SlGamepadButton_RightShoulder) != 0;

	if (turnX < -m_deadZone || m_deadZone < turnX)
	{
		m_fYaw = m_fYaw + dt * m_turnSpeed * turnX;
		if (m_fYaw > static_cast<double>(kPi))
		{
			m_fYaw = m_fYaw - kTwoPi;
		}
		if (m_fYaw < -static_cast<double>(kPi))
		{
			m_fYaw = m_fYaw + kTwoPi;
		}
	}
	if (turnY < -m_deadZone || m_deadZone < turnY)
	{
		m_fPitch = m_fPitch - dt * m_turnSpeed * turnY;
		if (m_pitchMax < m_fPitch)
		{
			m_fPitch = m_pitchMax;
		}
		if (m_fPitch < m_pitchMin)
		{
			m_fPitch = m_pitchMin;
		}
	}
	if (raise != 0 && (moveY < -m_deadZone || m_deadZone < moveY))
	{
		m_fHeight = m_moveSpeed * moveY * dt + m_fHeight;
		if (m_fHeight < m_offsetMin)
		{
			m_fHeight = m_offsetMin;
		}
		else if (m_offsetMax < m_fHeight)
		{
			m_fHeight = m_offsetMax;
		}
	}
	if (moveX < -m_deadZone || m_deadZone < moveX)
	{
		m_fWidth = m_fWidth - dt * m_moveSpeed * moveX;
		if (m_fWidth < m_offsetMin)
		{
			m_fWidth = m_offsetMin;
		}
		else if (m_offsetMax < m_fWidth)
		{
			m_fWidth = m_offsetMax;
		}
	}
	if (raise == 0 && (moveY < -m_deadZone || m_deadZone < moveY))
	{
		m_fZoom = moveY * m_backSpeed * dt + m_fZoom;
	}

	const SlSimdMath::SlMat identity = SlSimdMath::SlMat::Identity();
	SlSimdMath::SlMatrix4* const frame = &m_transform;
	if (m_pRacer == 0)
	{
		identity.Store(*frame);
	}
	else
	{
		SlBody* const body = m_pRacer->GetPhysicsBody();
		const __m128 position = SlSimdMath::SlVec(body->m_worldTransform.row[3]).m;
		identity.Store(*frame);
		SlSimdMath::SlVec(position).Store(m_transform.row[3]);
		m_pCollisionObject = body;
	}

	float roll = 0.0f;
	if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(0)].m_pressed & SlGamepadButton_DPadRight) != 0)
	{
		roll = m_rollSpeed * dt + 0.0f;
	}
	if ((pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(0)].m_pressed & SlGamepadButton_DPadLeft) != 0)
	{
		roll = roll - m_rollSpeed * dt;
	}
	g_ReplayCamera_Roll = g_ReplayCamera_Roll + roll;
	SlMatrix4_PreRotateY(frame, m_fYaw);
	SlMatrix4_PreRotateX(frame, m_fPitch);
	if (m_roll)
	{
		SlMatrix_RotateLocalZ(*frame, g_ReplayCamera_Roll);
	}
}

void CameraReplaySubject::Reset()
{
}
