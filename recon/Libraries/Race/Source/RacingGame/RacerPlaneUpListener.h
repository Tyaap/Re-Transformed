#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlPhysics/Common/Shared/SlAeroplaneUpAxisListener.h"

class SlAeroplane;
namespace SlSimdMath { class SlVector4; }

class Racer;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace Siff { namespace NavData { class NavWaypoint; }}

class RacerPlaneUpListener : public SlAeroplaneUpAxisListener
{
public:
	virtual void Reset(SlAeroplane&) override; // 0x007D34D0
	virtual const SlSimdMath::SlVector4* Update(float, SlAeroplane&) override; // 0x007D3820

	RacerPlaneUpListener(Racer* racer);  // 0x007D3530
	void BlendWaypointsUpVector(SlSimdMath::SlVector4& up, Siff::NavData::NavWaypoint* from, Siff::NavData::NavWaypoint* to);  // 0x007D3620
	unsigned int FindFlightMarker(Siff::NavData::NavRacingLine* line, int start, int direction);  // 0x007D3760

	unsigned int m_nextMarker; // +0x4
	unsigned int m_prevMarker; // +0x8
	Siff::NavData::NavRacingLine* m_pLine; // +0xC
	unsigned int m_lastSegment; // +0x10
	unsigned int m_segment; // +0x14
	SlSimdMath::SlVector4 m_planePosition; // +0x20
	SlSimdMath::SlVector4 m_up; // +0x30
	Racer* m_pRacer; // +0x40
	int m_blending; // +0x44
	unsigned int m_blendNextMarkers[2]; // +0x48
	unsigned int m_blendPrevMarkers[2]; // +0x50
	Siff::NavData::NavRacingLine* m_blendLines[2]; // +0x58
	float m_blend; // +0x60
};
