#include "Libraries/Race/Source/RacingGame/CameraApprovalViewerSubject.h"
#include "OrbitalCamera.h"
#include "Libraries/Race/Source/Racer.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlBodyClass.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMathUtils.h"
#include <new>
#include "Libraries/Race/Source/VehicleAudioTweaks.h"

using SlSimdMath::SlVector4;

// 0x00C540F8: an angle CameraApprovalViewerSubject::Update accumulates and applies in the same way.

OrbitalCamera::OrbitalCamera(Racer* racer) : ::SlCameraBase("Orbital_Camera"), m_subject(racer)
{
	m_pRacer = racer;
	m_subject.m_pOwner = racer;
	SetSubject(static_cast<SlCameraSubject*>(&m_subject), true);
	m_subject.SetParameters(true, false, true, 0.1f, -20.0f, -1.0f, 4.0f, -1.4707963f, 1.4707963f, 1.0f, -2.0f, 2.0f, 1.0f, 1.0f);
}

// (the subject member is destroyed automatically)
OrbitalCamera::~OrbitalCamera()
{
}

// Constructor:
// SlCameraBase("Orbital_Camera"), then the OrbitalCamera vtable is stored;
// m_subject is constructed with CameraApprovalViewerSubject(racer);
// m_pRacer = racer;
// the racer is also the subject's owner (m_subject.m_pOwner);
// SetSubject(&m_subject, true);
// m_subject.SetParameters(true, false, true, 0.1f, -20.0f, -1.0f, 4.0f, -1.4707963f, 1.4707963f,
// 1.0f, -2.0f, 2.0f, 1.0f, 1.0f);
// The deleting destructor stores the vtable, destroys m_subject
// (~CameraApprovalViewerSubject), then the SlCameraBase part, and frees the object when asked to:
// an empty body in the source.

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
	SlMatrix_RotateLocalZ(transform.AsMatrix4(), CameraApprovalViewerSubject::m_fRoll);

	SlVec(transform.row[1]).Store(m_info.m_up);
	m_info.m_position = target;
	(SlSimdMath::SlVec(target) - (SlSimdMath::SlVec(offsetXY) + SlSimdMath::SlVec(offsetZ))).Store(m_info.m_lookAt);
}
