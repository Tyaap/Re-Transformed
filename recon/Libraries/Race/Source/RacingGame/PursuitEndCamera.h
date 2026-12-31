#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Camera/SlCameraBase.h"

class NavRacingLineTracker;
class Racer;
class SlBody;
namespace SlSimdMath { class SlVector4; }

class PursuitEndCamera : public SlCameraBase
{
public:
	virtual ~PursuitEndCamera(); // 0x0088C2A0
	virtual void OnUpdate(float deltaTime); // 0x0088C500

	PursuitEndCamera(Racer* racer);  // 0x0088C270
	void GetTargetPos(SlSimdMath::SlVector4& result, float dt);  // 0x0088C2E0
	void CheckCamerPos(SlSimdMath::SlVector4& cameraPosition, SlSimdMath::SlVector4& targetPosition);  // 0x0088C3F0

	SlSimdMath::SlVector4 m_offset; // +0x80
	SlBody* m_pSubjectObject; // +0x90
	NavRacingLineTracker* m_pTracker; // +0x94
	Racer* m_pRacer; // +0x98
};
