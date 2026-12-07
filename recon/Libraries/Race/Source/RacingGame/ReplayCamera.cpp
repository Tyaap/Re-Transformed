// The replay camera ("Replay_Camera") follows its racer through a replay subject (a CameraApprovalViewerSubject set up
// to orbit at 0.15 .. 20 behind, 4 up, +-1.47 rad). Each update the subject moves; the camera then sits 7.5 behind the
// subject's frame and, when a racer is picked to look at (a value other than the one the code holds), turns to it and
// moves 1.26 across and 0.6 up; the camera's position, target and up follow, rolled by a helper. The old update places
// the camera in the racer's body frame instead.
#include "CameraApprovalViewerSubject.h"
#include "CameraReplaySubject.h"
#include "RaceHandler.h"
#include "Libraries/Race/Source/RaceNetReplay.h"
#include "Libraries/Race/Source/Racer.h"
#include "ReplayCamera.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include <new>

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4Helpers.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

float g_ReplayCamera_Roll;                                                   // 0x00C57340
float g_ReplayCamera_Back = -7.5f;                                    // 0x00BB4348  (-7.5)
float g_ReplayCamera_Up = 0.6f;                                       // 0x00BB434C  (0.6)

ReplayCamera::ReplayCamera(Racer* racer)
	: ::SlCameraBase("Replay_Camera"),
	m_replaySubject(racer)
{
	m_pRacer = racer;
	m_replaySubject.m_pOwner = racer;
	SetSubject(&m_replaySubject, true);
	m_replaySubject.SetParameters(true, false, true, 0.15f, -20.0f, -1.0f, 4.0f, -1.4707963f, 1.4707963f, 1.0f, -2.0f, 2.0f, 1.0f, 1.0f);
}

ReplayCamera::~ReplayCamera()
{
}

namespace
{
	// the subject moves through its vtable (slot 1)
	// kept: the call through the vtable, as the original makes it (on the member itself VC10 binds it directly)
	inline void UpdateSubject(SlCameraSubject* subject, float dt)
	{
		subject->Update(dt);
	}
}

void ReplayCamera::OnUpdateOld(float dt)
{
	using namespace SlSimdMath;
	UpdateSubject(&m_replaySubject, dt);
	const SlMatrix4& body = m_pRacer->GetPhysicsBody()->m_worldTransform;
	const SlMatrix4& subject = m_replaySubject.m_transform;
	const SlMat rows(body);
	const SlVec at = rows.r[3];
	const SlVec offset(g_ReplayCamera_Across, -g_ReplayCamera_Up, g_ReplayCamera_Back, 0.0f);
	const SlVec d = at - SetW(TransformNormal(offset, subject) + SlVec(subject.row[3]), SlVec(cOne));
	const SlVec position = TransformNormal(d, rows) + at;
	const SlVec look = TransformNormal(SlVec(subject.row[2]), rows);
	SlMatrix4 frame;
	rows.Store(frame);
	SlMatrix_RotateLocalZ(frame, g_ReplayCamera_Roll);
	m_info.m_up = frame.row[1];
	position.Store(m_info.m_position);
	(position - look).Store(m_info.m_lookAt);
}

void ReplayCamera::OnUpdate(float dt)
{
	using namespace SlSimdMath;
	if (RaceNetReplay::ms_ReplayCamCurrentRacer == RaceNetReplay::ms_ReplayCamTargetRacer)
	{
		OnUpdateOld(dt);
		return;
	}
	UpdateSubject(&m_replaySubject, dt);
	// behind the subject, along its own axes
	const SlMatrix4& subject = m_replaySubject.m_transform;
	const SlVec back(_mm_setr_ps(0.0f, 0.0f, g_ReplayCamera_Back, 0.0f));
	const SlVec subjectUp(subject.row[1]);
	const SlVec subjectSide(subject.row[0]);
	const SlVec subjectForward(subject.row[2]);
	SlMatrix4A frame;
	subjectUp.Store(frame.r1);
	subjectSide.Store(frame.r0);
	const SlVector4 ones = SlVec(cOne);
	subjectForward.Store(frame.r2);
	SetW(SplatY(back) * subjectUp + SplatX(back) * subjectSide + SplatZ(back) * subjectForward + SlVec(subject.row[3]), SlVec(ones)).Store(frame.r3);
	SlMatrix_RotateLocalZ(frame.AsMatrix4(), g_ReplayCamera_Roll);
	SlVec(frame.r1).Store(m_info.m_up);
	const SlVec behind(frame.r3);
	behind.Store(m_info.m_position);
	(behind + SlVec(frame.r2)).Store(m_info.m_lookAt);
	const int index = RaceNetReplay::ms_ReplayCamTargetRacer;
	if (RaceHandler::m_ppCar == 0 || index < 0 || index >= RaceHandler::m_iNumCarsInRace || RaceHandler::m_ppCar[index] == 0)
	{
		return;
	}
	// turned to the racer the camera is moving to, then lifted and moved across
	const SlVector4 target = RaceHandler::m_ppCar[index]->GetPhysicsBody()->m_worldTransform.row[3];
	Racer* const racer = RaceHandler::m_ppCar == 0 || index >= RaceHandler::m_iNumCarsInRace ? 0 : RaceHandler::m_ppCar[index];
	const SlVector4 up = racer->GetPhysicsBody()->m_worldTransform.row[1];
	const SlVector4 direction = SlVec(target) - SlVec(m_info.m_position);
	SlMatrix4_FromDirection(&frame.AsMatrix4(), direction, up, m_info.m_position);
	const SlVec shift(_mm_setr_ps(g_ReplayCamera_Across, g_ReplayCamera_Up, 0.0f, 0.0f));
	const SlVec offset = SplatY(shift) * SlVec(frame.r1) + SplatX(shift) * SlVec(frame.r0) + SplatZ(shift) * SlVec(frame.r2);
	const SlVec moved = SetW(SlVec(frame.r3) + offset, SlVec(ones));
	(SlVec(m_info.m_position) + offset).Store(m_info.m_position);
	moved.Store(frame.r3);
	SlMatrix_RotateLocalZ(frame.AsMatrix4(), g_ReplayCamera_Roll);
	SlVec(frame.r1).Store(m_info.m_up);
	(SlVec(m_info.m_position) + SlVec(frame.r2)).Store(m_info.m_lookAt);
}
