#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "OrbitalCamera.h"
#include "Racer.h"
#include "SlPhysics/Common/SlBodyClass.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathUtils.h"
#include "VehicleAudioTweaks.h"
#include <new>
#include "SlMaths/Common/SlMathsConstants.h"

using SlSimdMath::SlVector4;

OrbitalCamera::OrbitalCamera(Racer* racer) : ::SlCameraBase("Orbital_Camera"), m_subject(racer)
{
	m_pRacer = racer;
	m_subject.m_pOwner = racer;
	SetSubject(&m_subject, true);
	m_subject.SetParameters(true, false, true, 0.1f, -20.0f, -1.0f, 4.0f, -(kHalfPi - 0.1f), kHalfPi - 0.1f, 1.0f, -2.0f, 2.0f, 1.0f, 1.0f);
}

// (the subject member is destroyed automatically)
OrbitalCamera::~OrbitalCamera()
{
}

void OrbitalCamera::OnUpdate(float dt)
{
	using namespace SlSimdMath;
	CameraApprovalViewerSubject* const subject = &m_subject;

	subject->Update(dt);

	const SlBody* const body = m_pRacer->GetPhysicsBody();
	const SlMatrix4& from = body->m_worldTransform;
	const SlVec xAxis(from.row[0]);
	const SlVec yAxis(from.row[1]);
	const SlVec zAxis(from.row[2]);
	const SlVec position(from.row[3]);

	const SlVec offset(subject->m_transform.row[2]);   // eye offset from the target, in the body's axes
	const SlVec fromPivot = position - subject->m_transform.row[3];

	// both vectors are taken through the body's axes; this happens before the axes are turned below
	const SlVector4 target = (SplatY(fromPivot) * yAxis + SplatX(fromPivot) * xAxis) + SplatZ(fromPivot) * zAxis + position;
	const SlVector4 offsetZ = SplatZ(offset) * zAxis;
	const SlVector4 offsetXY = SplatY(offset) * yAxis + SplatX(offset) * xAxis;

	SlMatrix4R transform;
	xAxis.Store(transform.row[0]);
	yAxis.Store(transform.row[1]);
	zAxis.Store(transform.row[2]);
	position.Store(transform.row[3]);
	// the roll angle the subject's Update accumulates
	SlMatrix_RotateLocalZ(transform.AsMatrix4(), CameraApprovalViewerSubject::m_fRoll);

	SlVec(transform.row[1]).Store(m_info.m_up);
	m_info.m_position = target;
	(SlVec(target) - (SlVec(offsetXY) + SlVec(offsetZ))).Store(m_info.m_lookAt);
}
