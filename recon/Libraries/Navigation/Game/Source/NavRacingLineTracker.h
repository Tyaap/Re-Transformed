#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimd.h"
#include "NavObjectInfo.h"
#include "NavRacingLineLocation.h"
#include <float.h>

class FindRacingLineParams;
class NavObjectCluster;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace Siff { namespace NavData { class NavRacingLineRef; }}
namespace Siff { namespace NavData { class NavRacingLineSeg; }}
namespace Siff { namespace NavData { class NavSpatialGroup; }}
namespace Siff { namespace NavData { class NavWaypointLink; }}
namespace SlSimdMath { class SlVector4; }

class NavRacingLineTracker
{
public:
	// m_ignoreFlags: 1 and 2 both time out by m_ignoreTimers (nothing here sets them). Guessed: the names.
	enum
	{
		kIgnore_None = 0,
		kIgnore_Timed = 1,
		kIgnore_Timed2 = 2
	};

	float GetTrackDistanceToNextJunction() const;  // 0x004E38A0
	Siff::NavData::NavRacingLineRef* FindRacingLineRef(Siff::NavData::NavRacingLine* line) const;  // 0x004E34B0
	Siff::NavData::NavRacingLineSeg* GetCurrentSeg() const;  // 0x004E2F90
	Siff::NavData::NavRacingLineSeg* GetOffsetSegFromCurrent(int offset) const;  // 0x004E2FD0
	Siff::NavData::NavRacingLineSeg* GetNextSeg() const;  // 0x004E2FB0
	NavRacingLineTracker();  // 0x004E1860
	~NavRacingLineTracker();  // 0x004E1A90
	void RemoveFromToGlobalList();  // 0x004E1AB0
	void Reset();  // 0x004E1AF0
	int PickRandomSafeRacingLine(FindRacingLineParams& params);  // 0x004E1C10
	int GetTrackDir(SlSimdMath::SlVector4* direction) const;  // 0x004E2430
	void SetFixedRacingLine(Siff::NavData::NavRacingLine* line, unsigned int segment, unsigned int limitSearch);  // 0x004E2480
	void UpdatePositionInternal(const SlSimdMath::SlVector4& position, unsigned int force);  // 0x004E24C0
	void RemoveTrackerFromWaypointLink();  // 0x004E2670
	void UpdateWaypointLinkAssociation();  // 0x004E26D0
	void RemoveTrackerFromSpatialGroup();  // 0x004E2720
	void UpdateSpatialGroupAssociation();  // 0x004E2780
	void UpdateRespotPostion();  // 0x004E27D0
	void UpdatePosition(const SlSimdMath::SlVector4& position, unsigned int force);  // 0x004E2830
	float GetTrackDist() const;  // 0x004E2980
	float GetTrackDistTo(const NavRacingLineTracker* other) const;  // 0x004E29A0
	float GetTrackDistToMetres(const NavRacingLineLocation* target) const;  // 0x004E2A20
	float GetTrackDistToMetres(const NavRacingLineTracker* other) const;  // 0x004E2B00
	float GetTrackDistTo(float target) const;  // 0x004E2B20
	SlSimdMath::SlVector4 GetSmoothPointOnRacingLine(const NavRacingLineLocation& location, unsigned int segment, float t) const;  // 0x004E2B60
	SlSimdMath::SlVector4 GetSmoothPointOnSafeRacingLine(const NavRacingLineLocation& location, unsigned int segment, float t) const;  // 0x004E2C00
	SlSimdMath::SlVector4 GetPointDownRacingLine(float distance, NavRacingLineLocation* location, float* offset, NavRacingLineTracker* other, int safe) const;  // 0x004E2CA0
	Siff::NavData::NavWaypointLink* GetCurrentWaypointLink() const;  // 0x004E3000
	void ClearRespot();  // 0x004E3010
	void SetRespotPosition(SlSimdMath::SlVector4& position, unsigned int force);  // 0x004E3020
	int GetRespotPosition(SlSimdMath::SlVector4* position, SlSimdMath::SlVector4* direction, SlSimdMath::SlVector4* up, float* width);  // 0x004E30C0
	int IsOnTrack(float a, float b, float c) const;  // 0x004E3440
	SlSimdMath::SlVector4 GetWorldPos() const;  // 0x004E3470
	void AddInstancesToCluster(NavObjectCluster* cluster, float range) const;  // 0x004E34E0
	int IsLowerPriority(const NavRacingLineTracker* other) const;  // 0x004E3550
	float GetTrackSpeedMps() const;  // 0x004E35B0
	float GetRacingLineOffset() const;  // 0x004E3670
	float EstimateTimeToLanding(const SlSimdMath::SlVector4& velocity, const SlSimdMath::SlVector4& gravity, float time) const;  // 0x004E36A0
	void UpdateIgnoreFlags();  // 0x004E36D0
	float GetDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine* line) const;  // 0x004E3720
	void SelectShortestRacingLineFromCurrentLink(unsigned int wantedFlags, unsigned int excludedFlags);  // 0x004E3730
	int PickRandomRacingLineFromCurrentWaypoint(unsigned int wanted, unsigned int unwanted);  // 0x004E37C0

	NavRacingLineLocation m_location; // +0x0
	NavRacingLineLocation m_lastLocation; // +0x50
	unsigned int m_canRespot; // +0xA0
	unsigned int m_respotSet; // +0xA4
	SlSimdMath::SlVector4 m_respotPosition; // +0xB0
	Siff::NavData::NavRacingLine* m_pFixedLine; // +0xC0
	unsigned int m_fixedSegment; // +0xC4
	unsigned int m_fixedLimitSearch; // +0xC8
	const Siff::NavData::NavRacingLine* m_pLastLine; // +0xCC
	unsigned int m_lineMask; // +0xD0
	float m_maxSpeedMps; // +0xD4
	float m_unknownD8; // +0xD8
	NavObjectInfo m_navObjectInfo; // +0xE0
	unsigned int m_respotPending; // +0x130
	float m_heightLimit; // +0x134
	unsigned int m_useWaypointHeights; // +0x138
	unsigned int m_lookAhead; // +0x13C
	unsigned int m_targetWaypoint; // +0x140
	unsigned int m_randomPickPhase; // +0x144
	unsigned int m_randomPickInterval; // +0x148
	unsigned int m_lastUpdateTick; // +0x14C
	SlSimdMath::SlVector4 m_lastPosition; // +0x150
	SlSimdMath::SlVector4 m_frameMovement; // +0x160
	NavRacingLineTracker* m_pPrevInLink; // +0x170
	NavRacingLineTracker* m_pNextInLink; // +0x174
	Siff::NavData::NavSpatialGroup* m_pSpatialGroup; // +0x178
	NavRacingLineTracker* m_pPrevInGroup; // +0x17C
	NavRacingLineTracker* m_pNextInGroup; // +0x180
	float m_ignoreTimers[8]; // +0x184
	int m_ignoreFlags[8]; // +0x1A4
	NavRacingLineTracker* m_pNext; // +0x1C4

	static void ClearRandomSearchRequestCount();
	static void DetachAll();  // not in the original
	static NavRacingLineTracker* ms_pGlobalList;  // 0x00E9AA08
	static int ms_iTrackers;  // 0x00E9AA0C
	static int ms_iRandomSearchRequests;  // 0x00E9AA10
	static int ms_iRandomSearchRequestMax;  // 0x00E9AA14
	static int ms_iRandomSearchRequestRecentPeak;  // 0x00E9AA18
};

extern unsigned int g_NavRandom_Index;  // 0x00E9A300

namespace Siff { namespace NavData { class NavRacingLine; }}

class FindRacingLineParams
{
public:
	// m_options: of several candidate lines take the shortest / the longest (else a random one); check the
	// waypoints face m_up (CheckForBestParams::kOption_CheckFacing). Guessed: the names.
	enum
	{
		kOption_Shortest = 0x1,
		kOption_Longest = 0x2,
		kOption_CheckFacing = 0x4
	};

	FindRacingLineParams()  // 0x004E17A0 out of line where not inlined: no position, world up, any surface (-1) with no flags (twice), no limits (FLT_MAX twice), four candidates
	{
		SlSimdMath::SlVec::Zero().Store(m_position);
		m_trackDist = 0.0f;
		m_maxTrackDistance = 0.0f;
		m_heightAbove = FLT_MAX;
		m_up = g_SlVector4_YAxis;
		m_heightBelow = FLT_MAX;
		m_lineMask = -1;
		m_lineExcludeMask = 0;
		m_pCurrentLine = 0;
		m_lineMaskPicked = -1;
		m_lineExcludeMaskPicked = 0;
		m_options = kOption_CheckFacing;
		m_takeFirst = 0;
	}

	SlSimdMath::SlVector4 m_position; // +0x0
	SlSimdMath::SlVector4 m_up; // +0x10
	unsigned int m_lineMask; // +0x20
	unsigned int m_lineExcludeMask; // +0x24
	unsigned int m_lineMaskPicked; // +0x28
	unsigned int m_lineExcludeMaskPicked; // +0x2C
	float m_trackDist; // +0x30
	float m_maxTrackDistance; // +0x34
	const Siff::NavData::NavRacingLine* m_pCurrentLine; // +0x38
	float m_heightAbove; // +0x3C
	float m_heightBelow; // +0x40
	unsigned int m_options; // +0x44
	int m_takeFirst; // +0x48
};
