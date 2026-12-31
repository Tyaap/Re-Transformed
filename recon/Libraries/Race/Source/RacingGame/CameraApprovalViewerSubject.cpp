#include "CameraApprovalViewerSubject.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "SlInput/Common/SlPadChannelState.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/Racer.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/Driver.h"
#include "GameStateViewer.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

namespace
{
	enum EViewerAnalog
	{
		kAnalog_LeftX = 0,
		kAnalog_LeftY = 1,
		kAnalog_RightX = 3,
		kAnalog_RightY = 4,
		kAnalog_LeftTrigger = 14,
		kAnalog_RightTrigger = 16
	};
}

float CameraApprovalViewerSubject::m_fYaw = -0.13f;  // 0x00BA7894
float CameraApprovalViewerSubject::m_fPitch = 0.28f;  // 0x00BA7954
float CameraApprovalViewerSubject::m_fZoom = -7.5f;  // 0x00BA79C0
float CameraApprovalViewerSubject::m_fHeight = 0.6f;  // 0x00BA79C4
float CameraApprovalViewerSubject::m_fWidth = 1.26f;  // 0x00BA79C8
float CameraApprovalViewerSubject::m_fRoll;  // 0x00C540F8

void SlCameraSubject::ResetFrameVars()
{
	m_shake = g_SlVector4_Zero;
	m_boostLevel = 0;
}

void SlCameraSubject::ClearState()
{
	using namespace SlSimdMath;
	m_twist = 0;
	m_lookBehind = 0;
	m_boostShake = 0;
	m_twistTan = 0;
	m_airTime = 0;
	m_slipAngle = 0;
	SlVec(g_SlVector4_Zero).Store(m_velocity);
	m_steer = 0;
	m_revFraction = 0.0f;
	m_boostAmount = 0;
	SlVec(g_SlVector4_Zero).Store(m_impulse);
	SlVec(g_SlVector4_Zero).Store(m_vectorF0);
	SlVec(1.0f, 1.0f, 1.0f, 0.0f).Store(m_size);
	m_sideHit = 0;
	SlVec(g_SlVector4_Zero).Store(m_lookBackTarget);
	m_brake = 0.0f;
	m_lookingBack = 0;
	m_lagBlend = 0;
	SlVec(g_SlVector4_Zero).Store(m_shake);
	m_sliding = 0;
	m_slopeAngle = 0;
	SlVec(cYAxis).Store(m_up);
	m_boostLevel = 0;
	m_drifting = 0;
	SlVec(cXAxis).Store(m_transform.row[0]);
	SlVec(cYAxis).Store(m_transform.row[1]);
	SlVec(cZAxis).Store(m_transform.row[2]);
	SlVec(g_SlVector4_WAxis).Store(m_transform.row[3]);
}

void CameraApprovalViewerSubject::SetParameters(bool zoomEnabled, bool rollEnabled, bool panButtonEnabled,
	float deadZone, float minZoom, float maxZoom, float zoomSpeed,
	float minPitch, float maxPitch, float turnSpeed, float minPan,
	float maxPan, float panSpeed, float rollSpeed)
{
	m_deadZone = deadZone;
	m_zoomEnabled = zoomEnabled;
	m_minZoom = minZoom;
	m_rollEnabled = rollEnabled;
	m_maxZoom = maxZoom;
	m_panButtonEnabled = panButtonEnabled;
	m_zoomSpeed = zoomSpeed;
	m_minPitch = minPitch;
	m_maxPitch = maxPitch;
	m_turnSpeed = turnSpeed;
	m_minPan = minPan;
	m_maxPan = maxPan;
	m_panSpeed = panSpeed;
	m_rollSpeed = rollSpeed;
}

CameraApprovalViewerSubject::CameraApprovalViewerSubject(Racer* racer)
{
	m_pCollisionObject = 0;
	m_pOwner = 0;
	m_unknownD0 = 0;
	ClearState();
	m_pRacer = racer;
}

// Update: the first pad steers the viewer camera. Its right stick X turns it (the yaw kept in
// (-pi, pi], following the viewer's turntable while that runs), the right stick Y tilts it
// (clamped pitch); with the pan button enabled and the right trigger held, the left stick pans the view
// (both clamped to the pan range), otherwise, with zoom enabled, the left stick Y zooms (clamped
// unless "nozoomlimits" is on the command line). The triggers roll it. Stick values inside the
// dead zone are ignored. The transform is the racer's position (identity without a racer), turned
// by yaw then pitch (and roll when enabled), moved by the pan and zoom along its own axes.
void CameraApprovalViewerSubject::Update(float dt)
{
	m_twist = 0;
	m_twistTan = 0;
	SlInputDevice* const pad = SlInput::GetInputDevice(0);
	const float turn = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[kAnalog_RightX];
	const float tilt = -pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[kAnalog_RightY];
	const float zoom = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[kAnalog_LeftY];
	const float pan = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[kAnalog_LeftX];
	const float rightTrigger = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[kAnalog_RightTrigger];
	const float leftTrigger = pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_analogs[kAnalog_LeftTrigger];
	const unsigned int panHeld = (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_repeating & SlGamepadButton_RightShoulder) != 0;

	if (g_OrbitalCamera > 0.0f)
	{
		m_fYaw = g_OrbitalCamera;
		if (static_cast<double>(kPi) < m_fYaw)
		{
			m_fYaw = static_cast<float>(m_fYaw - static_cast<double>(kTwoPi));
		}
		if (m_fYaw < -static_cast<double>(kPi))
		{
			m_fYaw = static_cast<float>(m_fYaw + static_cast<double>(kTwoPi));
		}
	}
	if (turn < -m_deadZone || m_deadZone < turn)
	{
		m_fYaw = m_fYaw + dt * m_turnSpeed * turn;
		if (static_cast<double>(kPi) < m_fYaw)
		{
			m_fYaw = static_cast<float>(m_fYaw - static_cast<double>(kTwoPi));
		}
		if (m_fYaw < -static_cast<double>(kPi))
		{
			m_fYaw = static_cast<float>(m_fYaw + static_cast<double>(kTwoPi));
		}
	}
	if (tilt < -m_deadZone || m_deadZone < tilt)
	{
		m_fPitch = tilt * m_turnSpeed * dt + m_fPitch;
		if (m_maxPitch < m_fPitch)
		{
			m_fPitch = m_maxPitch;
		}
		if (m_fPitch < m_minPitch)
		{
			m_fPitch = m_minPitch;
		}
	}
	if (m_panButtonEnabled != 0 && panHeld != 0)
	{
		if (zoom < -m_deadZone || m_deadZone < zoom)
		{
			m_fHeight = zoom * m_panSpeed * dt + m_fHeight;
			if (m_fHeight < m_minPan)
			{
				m_fHeight = m_minPan;
			}
			else if (m_maxPan < m_fHeight)
			{
				m_fHeight = m_maxPan;
			}
		}
		if (pan < -m_deadZone || m_deadZone < pan)
		{
			m_fWidth = m_fWidth - dt * m_panSpeed * pan;
			if (m_fWidth < m_minPan)
			{
				m_fWidth = m_minPan;
			}
			else if (m_maxPan < m_fWidth)
			{
				m_fWidth = m_maxPan;
			}
		}
	}
	else if (m_zoomEnabled != 0 && (zoom < -m_deadZone || m_deadZone < zoom))
	{
		m_fZoom = zoom * m_zoomSpeed * dt + m_fZoom;
		if (SeApp::ms_pSingleton->FindCommandLineArg("nozoomlimits") == 0)
		{
			if (m_fZoom < m_minZoom)
			{
				m_fZoom = m_minZoom;
			}
			else if (m_maxZoom < m_fZoom)
			{
				m_fZoom = m_maxZoom;
			}
		}
	}

	using namespace SlSimdMath;
	const SlVec x(1.0f, 0.0f, 0.0f, 0.0f);
	const SlVec y(0.0f, 1.0f, 0.0f, 0.0f);
	const SlVec z(0.0f, 0.0f, 1.0f, 0.0f);
	const SlVec w(0.0f, 0.0f, 0.0f, 1.0f);
	SlMatrix4 identity;
	x.Store(identity.row[0]);
	y.Store(identity.row[1]);
	z.Store(identity.row[2]);
	w.Store(identity.row[3]);
	SlMatrix4* const transform = &m_transform;
	if (m_pRacer == 0)
	{
		x.Store(transform->row[0]);
		y.Store(transform->row[1]);
		z.Store(transform->row[2]);
		w.Store(transform->row[3]);
	}
	else
	{
		SlBody* const body = m_pRacer->GetPhysicsBody();
		const SlVec position(body->m_worldTransform.row[3]);
		transform->row[0] = identity.row[0];
		transform->row[1] = identity.row[1];
		transform->row[2] = identity.row[2];
		transform->row[3] = identity.row[3];
		position.Store(m_transform.row[3]);
		m_pCollisionObject = body;
	}

	const float roll = rightTrigger - leftTrigger;
	if (roll < -m_deadZone || m_deadZone < roll)
	{
		m_fRoll = roll * m_rollSpeed * dt + m_fRoll;
	}
	SlMatrix4_PreRotateY(transform, m_fYaw);
	SlMatrix4_PreRotateX(transform, m_fPitch);
	if (m_rollEnabled != 0)
	{
		SlMatrix_RotateLocalZ(*transform, m_fRoll);
	}
	// the pan and zoom, along the turned axes
	const SlVec offset(m_fWidth, m_fHeight, m_fZoom, 0.0f);
	(SplatY(offset) * SlVec(transform->row[1]) + SplatX(offset) * SlVec(transform->row[0]) + SplatZ(offset) * SlVec(transform->row[2]) + SlVec(m_transform.row[3]))
		.Store(m_transform.row[3]);
	SetW(SlVec(m_transform.row[3]), SlVec(cOne)).Store(m_transform.row[3]);
}

void SlCameraSubject::Reset()
{
	SlCameraSubject::ClearState();
}

void SlCameraSubject::Update(float)
{
}

void CameraApprovalViewerSubject::Reset()
{
}

CameraApprovalViewerSubject::~CameraApprovalViewerSubject()
{
}
