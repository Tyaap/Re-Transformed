#pragma once
#include "NavObjectInstance.h"
#include "NavObjectRoute.h"
#include "eNavObjectType.h"

class NavObjectSearchSlice;
class NavRacingLineTracker;

class NavObjectCluster
{
public:
	// m_searchMask / m_extraSearchMask: bit (1 << eNavObjectType) leaves the trackers of that type out of the
	// search; kSearch_SkipLevel4 / kSearch_SkipLevel1 leave out the trackers with that bit in their NavObjectInfo
	// level (m_flags & 0xF). Guessed: the names.
	enum
	{
		kSearch_SkipCarPods = 1 << eNavObjectType_CarPod,
		kSearch_SkipBoatPods = 1 << eNavObjectType_BoatPod,
		kSearch_SkipPlanePods = 1 << eNavObjectType_PlanePod,
		kSearch_SkipCarOnly = 1 << eNavObjectType_CarOnly,
		kSearch_SkipBoatOnly = 1 << eNavObjectType_BoatOnly,
		kSearch_SkipPlaneOnly = 1 << eNavObjectType_PlaneOnly,
		kSearch_SkipLevel4 = 0x10000,
		kSearch_SkipLevel1 = 0x20000
	};

	void DropLowerPriorityObject(NavRacingLineTracker* tracker);  // 0x004E74E0
	void AddInstance(NavRacingLineTracker* tracker);  // 0x004E75D0
	void ProjectForwards();  // 0x004E7760
	void PlotRoute(float* lineOffset);  // 0x004E7CE0
	NavObjectInstance* SortInstances(NavObjectInstance* list);  // 0x004E7970
	NavObjectSearchSlice* AddSlice();  // 0x004E7B90
	NavObjectSearchSlice* InsertSlice(NavObjectSearchSlice* before);  // 0x004E7C20
	void Clear();  // 0x004E7420
	~NavObjectCluster() { Clear(); }
	void SetSearchFlags(unsigned int flags) { m_searchMask |= flags; }
	void ClearSearchFlags(unsigned int flags) { m_searchMask &= ~flags; }
	NavObjectCluster();  // 0x004E73B0
	void OnUpdate(NavRacingLineTracker* tracker, float speed, float* lineOffset);  // 0x004E7440

	NavObjectInstance* m_pInstances; // +0x0
	NavRacingLineTracker* m_pTracker; // +0x4
	NavObjectSearchSlice* m_pFirstSlice; // +0x8
	NavObjectSearchSlice* m_pLastSlice; // +0xC
	float m_lookAheadTime; // +0x10
	float m_minLookAhead; // +0x14
	float m_maxLookAhead; // +0x18
	NavObjectRoute m_route; // +0x1C
	unsigned int m_updateTick; // +0x30
	unsigned int m_searchMask; // +0x34
	unsigned int m_extraSearchMask; // +0x38
	int m_useExtraSearchMask; // +0x3C
	unsigned int m_typeMasks[16]; // +0x40
	int m_searchMode; // +0x80
};
