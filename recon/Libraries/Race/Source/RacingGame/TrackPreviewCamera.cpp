// The track preview camera keeps a racing line tracker and a few vectors and matrices it
// sets up.
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "TrackPreviewCamera.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Track.h"
#include "SlInput/Common/SlInputDevices.h"
#include "SlInput/Common/SlPadChannelState.h"
#include "SlInput/Common/SlInputDevice.h"
#include "SlPhysics/Common/Camera/SlCameraInfoClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SeCore/Common/SeTickRate.h"
#include "RaceHandler.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

// the tracker made, an identity orientation, an identity grid matrix and the side
// and direction set to y and z
TrackPreviewCamera::TrackPreviewCamera() : ::SlCameraBase("TrackPreviewCamera")
{
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(&m_unknown80);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)).Store(m_gridMatrix.row[0]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)).Store(m_gridMatrix.row[1]);
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(m_gridMatrix.row[2]);
	SlSimdMath::SlVec(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)).Store(m_gridMatrix.row[3]);
	m_started = 0;
	m_side = g_SlVector4_YAxis;
	SlSimdMath::SlVec(_mm_set_ps(0.0f, 1.0f, 0.0f, 0.0f)).Store(m_dir);
}

TrackPreviewCamera::~TrackPreviewCamera()
{
}

// the first time the navigation data is there, the camera starts at the first grid position on a random safe racing
// line. A pad's X, Y or B button picks another random safe line for the car, the plane or the boat, each excluding
// the other two kinds. Each frame it flies toward the line's centre 10 units ahead (pushed twice the track side up)
// at the move speed (60 a second), looking 30 units ahead, with the side and direction eased 10% a frame.
void TrackPreviewCamera::OnUpdate(float dt)
{
	static float fMoveSpeed = 60.0f;  // 0x00BA7E98
	using namespace SlSimdMath;
	if (m_started == 0)
	{
		if (Siff::NavData::Navigation::s_pNavigation == 0)
		{
			return;
		}
		RaceHandler::m_pTrack->GetGridPosition(0, m_gridMatrix);
		FindRacingLineParams params;
		params.m_position = m_gridMatrix.row[3];
		m_tracker.PickRandomSafeRacingLine(params);
		m_tracker.UpdatePosition(m_gridMatrix.row[3], 0);
		m_tracker.m_location.GetTrackUp(&m_side);
		m_tracker.m_location.GetTrackDir(&m_dir);
		m_started = 1;
	}
	if (g_pInputDevices->size() > 0)
	{
		SlInputDevice* const device = (*g_pInputDevices)[0];
		if (device != 0)
		{
			FindRacingLineParams params;
			params.m_position = m_gridMatrix.row[3];
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_X) != 0)
			{
				params.m_lineMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Car;
				params.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Car;
				params.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Boat;
				params.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Boat;
				m_tracker.PickRandomSafeRacingLine(params);
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_Y) != 0)
			{
				params.m_lineMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Plane;
				params.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Plane;
				params.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Car | Siff::NavData::NavRacingLine::eLineFlag_Boat;
				params.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Car | Siff::NavData::NavRacingLine::eLineFlag_Boat;
				m_tracker.PickRandomSafeRacingLine(params);
			}
			if ((device->m_pPadChannels[device->GetCleanedFocusChannelRead(10)].m_pressed & SlGamepadButton_B) != 0)
			{
				params.m_lineMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Boat;
				params.m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Boat;
				params.m_lineExcludeMaskPicked = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Car;
				params.m_lineExcludeMask = Siff::NavData::NavRacingLine::eLineFlag_Plane | Siff::NavData::NavRacingLine::eLineFlag_Car;
				m_tracker.PickRandomSafeRacingLine(params);
			}
		}
	}
	NavRacingLineLocation ahead;
	float distance;
	m_tracker.GetPointDownRacingLine(10.0f, &ahead, &distance, 0, 0);
	SlVector4 target;
	SetW(SlVec(ahead.GetPointOnCrossSection(0.5f, 0)), SlVec(1.0f, 1.0f, 1.0f, 1.0f)).Store(target);
	SlVector4 side;
	m_tracker.m_location.GetTrackUp(&side);
	(2.0f * SlVec(side)).Store(side);
	(SlVec(side) + SlVec(target)).Store(target);
	const SlVec toTarget = SlVec(target) - SlVec(m_gridMatrix.row[3]);
	m_tracker.GetPointDownRacingLine(30.0f, &ahead, &distance, 0, 0);
	SlVector4 lookDir;
	(SlVec(ahead.GetPointOnCrossSection(0.5f, 0)) + SlVec(side) - SlVec(m_gridMatrix.row[3])).Store(lookDir);
	const SlVec move = Normalise3(toTarget) * SlVec::Splat(fMoveSpeed * dt);
	(move + SlVec(m_info.m_position)).Store(m_info.m_position);
	(SlVec(m_gridMatrix.row[3]) + move).Store(m_gridMatrix.row[3]);
	m_tracker.UpdatePosition(m_gridMatrix.row[3], 0);
	m_tracker.m_location.GetTrackUp(&side);
	const float kEase = 6.3216f;  // a second (the original's tenth of the way an update)
	const float share = SeTickRate::FractionPerSecond(kEase, dt);
	(share * (SlVec(side) - SlVec(m_side)) + SlVec(m_side)).Store(m_side);
	(share * (SlVec(lookDir) - SlVec(m_dir)) + SlVec(m_dir)).Store(m_dir);
	(SlVec(m_dir) + SlVec(m_info.m_position)).Store(m_info.m_lookAt);
	m_info.m_up = m_side;
}
