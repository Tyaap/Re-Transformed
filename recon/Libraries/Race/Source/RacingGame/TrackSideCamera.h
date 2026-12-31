#pragma once
#include "TrackSideCameraCollisionListener.h"
#include "SlPhysics/Common/Shared/SlCameraTrackSide.h"

namespace SlSimdMath { class SlVector4; }

class TrackSideCamera : public SlCameraTrackSide
{
public:
	virtual ~TrackSideCamera(); // 0x00766710
	virtual int OnFindNewPosition(SlSimdMath::SlVector4& position, SlSimdMath::SlVector4& up, float); // 0x00766790
	virtual int OnGetIsCameraValid(); // 0x007665A0
	virtual int OnDistanceToFar(float distance); // 0x00766380
	virtual float OnGetShakeIntensity(); // 0x007663B0

	void SetParameters(float randomRangeMax, float randomRangeMin, float invalidDistance, float tooFarDistance);  // 0x00766630
	TrackSideCamera();  // 0x007666A0

	TrackSideCameraCollisionListener m_listener; // +0x280
	int m_currentShake; // +0x288
	float m_randomRangeMax; // +0x28C
	float m_randomRangeMin; // +0x290
	float m_invalidDistance; // +0x294
	float m_tooFarDistance; // +0x298
	int m_useModelTracker; // +0x29C
	char m_unknown2A0[0x10]; // up to the class size 0x2B0
};
