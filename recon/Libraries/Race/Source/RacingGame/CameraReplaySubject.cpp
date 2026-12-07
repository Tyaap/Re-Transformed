#include "CameraReplaySubject.h"
#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "SeCore/Common/SeClockManager.h"
#include "SlInput/Common/SlInputDevice.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlPadChannelState.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/RacingGame/ReplayCamera.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

CameraReplaySubject::CameraReplaySubject(Racer* racer)
{
	m_pCollisionObject = 0;
	m_pOwner = 0;
	m_unknownD0 = 0;
	ClearState();
	m_pRacer = racer;
}

// the three switches and the eleven tuning values (the same code as the approval viewer's subject)
void CameraReplaySubject::SetParameters(bool zoomEnabled, bool roll, bool panButtonEnabled, float deadZone, float minZoom, float maxZoom,
	float backSpeed, float pitchMin, float pitchMax, float turnSpeed,
	float offsetMin, float offsetMax, float moveSpeed, float rollSpeed)
{
	m_deadZone = deadZone;
	m_unknown134 = zoomEnabled;
	m_unknown13C = minZoom;
	m_roll = roll;
	m_unknown140 = maxZoom;
	m_unknown136 = panButtonEnabled;
	m_backSpeed = backSpeed;
	m_pitchMin = pitchMin;
	m_pitchMax = pitchMax;
	m_turnSpeed = turnSpeed;
	m_offsetMin = offsetMin;
	m_offsetMax = offsetMax;
	m_moveSpeed = moveSpeed;
	m_rollSpeed = rollSpeed;
}

float g_ReplayCamera_Yaw = -0.13f;                                            // 0x00BB421C  (-0.13)
float g_ReplayCamera_Pitch = 0.28f;                                          // 0x00BB42DC  (0.28)
float g_ReplayCamera_Across = 1.26f;                                         // 0x00BB4350  (1.26)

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
	const unsigned int raise = (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_repeating & SlGamepadButton_RightTrigger) != 0;

	if (turnX < -m_deadZone || m_deadZone < turnX)
	{
		g_ReplayCamera_Yaw = g_ReplayCamera_Yaw + dt * m_turnSpeed * turnX;
		if (g_ReplayCamera_Yaw > static_cast<double>(kPi))
		{
			g_ReplayCamera_Yaw = g_ReplayCamera_Yaw - kTwoPi;
		}
		if (g_ReplayCamera_Yaw < -static_cast<double>(kPi))
		{
			g_ReplayCamera_Yaw = g_ReplayCamera_Yaw + kTwoPi;
		}
	}
	if (turnY < -m_deadZone || m_deadZone < turnY)
	{
		g_ReplayCamera_Pitch = g_ReplayCamera_Pitch - dt * m_turnSpeed * turnY;
		if (m_pitchMax < g_ReplayCamera_Pitch)
		{
			g_ReplayCamera_Pitch = m_pitchMax;
		}
		if (g_ReplayCamera_Pitch < m_pitchMin)
		{
			g_ReplayCamera_Pitch = m_pitchMin;
		}
	}
	if (raise != 0 && (moveY < -m_deadZone || m_deadZone < moveY))
	{
		g_ReplayCamera_Up = m_moveSpeed * moveY * dt + g_ReplayCamera_Up;
		if (g_ReplayCamera_Up < m_offsetMin)
		{
			g_ReplayCamera_Up = m_offsetMin;
		}
		else if (m_offsetMax < g_ReplayCamera_Up)
		{
			g_ReplayCamera_Up = m_offsetMax;
		}
	}
	if (moveX < -m_deadZone || m_deadZone < moveX)
	{
		g_ReplayCamera_Across = g_ReplayCamera_Across - dt * m_moveSpeed * moveX;
		if (g_ReplayCamera_Across < m_offsetMin)
		{
			g_ReplayCamera_Across = m_offsetMin;
		}
		else if (m_offsetMax < g_ReplayCamera_Across)
		{
			g_ReplayCamera_Across = m_offsetMax;
		}
	}
	if (raise == 0 && (moveY < -m_deadZone || m_deadZone < moveY))
	{
		g_ReplayCamera_Back = moveY * m_backSpeed * dt + g_ReplayCamera_Back;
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
	SlMatrix4_PreRotateY(frame, g_ReplayCamera_Yaw);
	SlMatrix4_PreRotateX(frame, g_ReplayCamera_Pitch);
	if (m_roll)
	{
		SlMatrix_RotateLocalZ(*frame, g_ReplayCamera_Roll);
	}
}

void CameraReplaySubject::Reset()
{
}
