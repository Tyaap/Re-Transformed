#pragma once
#include "NavRacingLineLocation.h"
#include "SlMaths/Common/SlVector4.h"

class NavRacingLineTracker;
namespace SlSimdMath { class SlVector4; }

class NavObjectInstance
{
public:
	// m_edgeFlags: the object reaches over the edge of the line on this side. Guessed: the names.
	enum
	{
		kEdge_Left = 1,
		kEdge_Right = 2,
		kEdge_Above = 4,
		kEdge_Below = 8
	};

	void CalculateSides();  // forwards to m_location
	void Clear();  // 0x004E6CF0
	int ProjectForwards(NavRacingLineTracker* tracker, NavRacingLineLocation* out);  // 0x004E6DA0
	static NavObjectInstance* Allocate();  // 0x004E7360
	static unsigned int ms_uiAllocatedInstances;  // 0x00E9AA28
	static unsigned int ms_uiAllocatedInstancesMax;  // 0x00E9AA2C
	static NavObjectInstance ms_aPool[256];  // 0x00EC2050
	NavObjectInstance();  // 0x004E6C90

	SlSimdMath::SlVector4 m_acrossRadiusPlus; // +0x0
	SlSimdMath::SlVector4 m_acrossRadiusMinus; // +0x10
	SlSimdMath::SlVector4 m_acrossCombinedPlus; // +0x20
	SlSimdMath::SlVector4 m_acrossCombinedMinus; // +0x30
	SlSimdMath::SlVector4 m_upRadiusPlus; // +0x40
	SlSimdMath::SlVector4 m_upRadiusMinus; // +0x50
	SlSimdMath::SlVector4 m_radius; // +0x60
	SlSimdMath::SlVector4 m_combinedRadius; // +0x70
	unsigned int m_edgeFlags; // +0x80
	float m_priority; // +0x84
	int m_doNotProject; // +0x88
	NavRacingLineLocation m_location; // +0x90
	NavRacingLineTracker* m_pTracker; // +0xE0
	unsigned int m_userData; // +0xE4
	NavObjectInstance* m_pNext; // +0xE8
	float m_lookRange; // +0xEC
};
