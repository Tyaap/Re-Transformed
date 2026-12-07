#include "CameraApprovalViewerSubject.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlInput.h"
#include "ATG/SumoLibraries/Sdk/SlInput/Common/SlPadChannelState.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SeCore/Common/SeApp.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "Libraries/Race/Source/Driver.h"
#include "Libraries/Race/Source/RacingGame/GameStateViewer.h"
#include "SlMaths/Common/SlMathsConstants.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_approvalViewerYaw = -0.13f;           // 0x00BA7894
float g_approvalViewerPitch = 0.28f;         // 0x00BA7954
float g_approvalViewerZoom = -7.5f;          // 0x00BA79C0
float g_approvalViewerPanUp = 0.6f;         // 0x00BA79C4
float g_approvalViewerPanSide = 1.26f;       // 0x00BA79C8
float CameraApprovalViewerSubject::m_fRoll;      // 0x00C540F8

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
// Update: the first pad steers the viewer camera. Its left stick X turns it (the yaw kept in
// (-pi, pi], following the viewer's turntable while that runs), the left stick Y tilts it
// (clamped pitch); with the pan button enabled and button 14 held the right stick pans the view
// (both clamped to the pan range), otherwise, with zoom enabled, the right stick Y zooms (clamped
// unless "nozoomlimits" is on the command line). The triggers roll it. Stick values inside the
// dead zone are ignored. The transform is the racer's position (identity without a racer), turned
// by yaw then pitch (and roll when enabled), moved by the pan and zoom along its own axes.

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
	SlVec(_mm_setr_ps(1.0f, 1.0f, 1.0f, 0.0f)).Store(m_size);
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
	const unsigned int panHeld = (pad->m_pPadChannels[pad->GetCleanedFocusChannelRead(10)].m_repeating & SlGamepadButton_RightTrigger) != 0;

	if (g_ViewerTurntableTime > 0.0f)
	{
		g_approvalViewerYaw = g_ViewerTurntableTime;
		if (static_cast<double>(kPi) < g_approvalViewerYaw)
		{
			g_approvalViewerYaw = static_cast<float>(g_approvalViewerYaw - static_cast<double>(kTwoPi));
		}
		if (g_approvalViewerYaw < -static_cast<double>(kPi))
		{
			g_approvalViewerYaw = static_cast<float>(g_approvalViewerYaw + static_cast<double>(kTwoPi));
		}
	}
	if (turn < -m_deadZone || m_deadZone < turn)
	{
		g_approvalViewerYaw = g_approvalViewerYaw + dt * m_turnSpeed * turn;
		if (static_cast<double>(kPi) < g_approvalViewerYaw)
		{
			g_approvalViewerYaw = static_cast<float>(g_approvalViewerYaw - static_cast<double>(kTwoPi));
		}
		if (g_approvalViewerYaw < -static_cast<double>(kPi))
		{
			g_approvalViewerYaw = static_cast<float>(g_approvalViewerYaw + static_cast<double>(kTwoPi));
		}
	}
	if (tilt < -m_deadZone || m_deadZone < tilt)
	{
		g_approvalViewerPitch = tilt * m_turnSpeed * dt + g_approvalViewerPitch;
		if (m_maxPitch < g_approvalViewerPitch)
		{
			g_approvalViewerPitch = m_maxPitch;
		}
		if (g_approvalViewerPitch < m_minPitch)
		{
			g_approvalViewerPitch = m_minPitch;
		}
	}
	if (m_panButtonEnabled != 0 && panHeld != 0)
	{
		if (zoom < -m_deadZone || m_deadZone < zoom)
		{
			g_approvalViewerPanUp = zoom * m_panSpeed * dt + g_approvalViewerPanUp;
			if (g_approvalViewerPanUp < m_minPan)
			{
				g_approvalViewerPanUp = m_minPan;
			}
			else if (m_maxPan < g_approvalViewerPanUp)
			{
				g_approvalViewerPanUp = m_maxPan;
			}
		}
		if (pan < -m_deadZone || m_deadZone < pan)
		{
			g_approvalViewerPanSide = g_approvalViewerPanSide - dt * m_panSpeed * pan;
			if (g_approvalViewerPanSide < m_minPan)
			{
				g_approvalViewerPanSide = m_minPan;
			}
			else if (m_maxPan < g_approvalViewerPanSide)
			{
				g_approvalViewerPanSide = m_maxPan;
			}
		}
	}
	else if (m_zoomEnabled != 0 && (zoom < -m_deadZone || m_deadZone < zoom))
	{
		g_approvalViewerZoom = zoom * m_zoomSpeed * dt + g_approvalViewerZoom;
		if (SeApp::ms_pSingleton->FindCommandLineArg("nozoomlimits") == 0)
		{
			if (g_approvalViewerZoom < m_minZoom)
			{
				g_approvalViewerZoom = m_minZoom;
			}
			else if (m_maxZoom < g_approvalViewerZoom)
			{
				g_approvalViewerZoom = m_maxZoom;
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
	SlMatrix4_PreRotateY(transform, g_approvalViewerYaw);
	SlMatrix4_PreRotateX(transform, g_approvalViewerPitch);
	if (m_rollEnabled != 0)
	{
		SlMatrix_RotateLocalZ(*transform, m_fRoll);
	}
	// the pan and zoom, along the turned axes
	const SlVec offset(g_approvalViewerPanSide, g_approvalViewerPanUp, g_approvalViewerZoom, 0.0f);
	(SplatY(offset) * SlVec(transform->row[1]) + SplatX(offset) * SlVec(transform->row[0]) + SplatZ(offset) * SlVec(transform->row[2]) + SlVec(m_transform.row[3]))
		.Store(m_transform.row[3]);
	SetW(SlVec(m_transform.row[3]), SlVec(cOne)).Store(m_transform.row[3]);
}

// 0x004BE700: forwards to SlCameraSubject::ClearState (0x004BE710)
void SlCameraSubject::Reset()
{
	this->::SlCameraSubject::ClearState();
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
