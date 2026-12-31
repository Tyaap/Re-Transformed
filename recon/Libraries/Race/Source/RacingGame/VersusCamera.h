#pragma once
#include "CameraApprovalViewerSubject.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

class Racer;
namespace SlSimdMath { class SlVector4; }

class VersusCamera : public SlCameraBase
{
public:
	virtual ~VersusCamera(); // 0x0088C850
	virtual void OnUpdate(float); // 0x0088CB40

	VersusCamera(Racer* racer);  // 0x0088C630
	void GetTargetPos(SlSimdMath::SlVector4& target, float dt);  // 0x0088C730
	void CheckCamerPos(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& lookAt);  // 0x0088C8E0

	float m_target[4]; // +0x80
	CameraApprovalViewerSubject m_subject; // +0x90
	Racer* m_pRacer; // +0x200
};
