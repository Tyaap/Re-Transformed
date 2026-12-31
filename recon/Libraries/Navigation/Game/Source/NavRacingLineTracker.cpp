#include "NavObjectCluster.h"
#include "NavRacingLineLocation.h"
#include "NavRacingLineTracker.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "NavSpatialGroup.h"
#include "Navigation.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "CheckForBestParams.h"
#include "SePhysics/Common/SePhysicsManager.h"
#include "SlPhysics/Common/SlPhysicsManagerClass.h"
#include "Libraries/Navigation/Common/Source/SplineCatmullRom.h"
#include <float.h>
#include <math.h>
#include <mutex>

const unsigned int kNavRandom_DefaultSeed = 5489;                            // the twister's usual seed

namespace
{
	const float kRespotLookAhead = 25.0f;
	const float kRespotLift = 1.0f;

	const int kMaxRandomSearches = 99999;
	const int kMaxCandidates = 128;

	// Not in the original: the global list and the links' and spatial groups' lists are changed by the main thread and by
	// the render thread (EntityVisibilityManager deletes its trackers there).
	std::mutex g_listMutex;
}

NavRacingLineTracker* NavRacingLineTracker::ms_pGlobalList;  // 0x00E9AA08
int NavRacingLineTracker::ms_iTrackers;  // 0x00E9AA0C
unsigned int g_NavRandom_Index;  // 0x00E9A300
int NavRacingLineTracker::ms_iRandomSearchRequests;  // 0x00E9AA10
int NavRacingLineTracker::ms_iRandomSearchRequestMax;  // 0x00E9AA14
int NavRacingLineTracker::ms_iRandomSearchRequestRecentPeak;  // 0x00E9AA18

NavRacingLineTracker::NavRacingLineTracker()
{
	m_navObjectInfo.m_radius = 0.0f;
	m_navObjectInfo.m_distanceBehind = 0.0f;
	m_navObjectInfo.m_cluster14 = 0;
	m_navObjectInfo.m_distanceAhead = 0.0f;
	m_navObjectInfo.m_flags = NavObjectInfo::kKind_Static | NavObjectInfo::kClass_Low | NavObjectInfo::kFlag_Inactive;
	m_navObjectInfo.m_priority = 0.0f;
	m_navObjectInfo.m_cluster18 = 0;
	m_navObjectInfo.m_type = -1;
	m_navObjectInfo.m_cluster1C = 0;
	m_navObjectInfo.m_objectMask = 0xFFFFFFFF;
	m_navObjectInfo.m_lookRange = 40.0f;
	SlSimdMath::SlVec::Zero().Store(m_navObjectInfo.m_velocity);
	m_lineMask = Siff::NavData::NavRacingLine::eLineFlag_Default;
	m_maxSpeedMps = 1.0f;
	m_pFixedLine = 0;
	m_pPrevInLink = 0;
	m_pNextInLink = 0;
	m_pNext = 0;
	m_frameMovement = g_SlVector4_Zero;
	m_heightLimit = 10.0f;
	m_lastPosition = g_SlVector4_Zero;
	m_lookAhead = 20;
	m_lastUpdateTick = 0;
	m_targetWaypoint = 0xFFFFFFFF;
	m_canRespot = 0;
	m_pSpatialGroup = 0;
	m_pPrevInGroup = 0;
	m_pNextInGroup = 0;
	m_pLastLine = 0;
	m_respotPending = 1;
	m_randomPickPhase = 0;
	m_randomPickInterval = 0;
	m_respotSet = 0;
	m_respotPosition = g_SlVector4_Zero2;
	m_useWaypointHeights = 0;
	m_ignoreTimers[0] = 0.0f;
	m_ignoreTimers[1] = 0.0f;
	m_ignoreTimers[2] = 0.0f;
	m_ignoreFlags[0] = kIgnore_None;
	m_ignoreTimers[3] = 0.0f;
	m_ignoreFlags[1] = kIgnore_None;
	m_ignoreFlags[2] = kIgnore_None;
	m_ignoreFlags[3] = kIgnore_None;
	m_ignoreTimers[4] = 0.0f;
	m_ignoreTimers[5] = 0.0f;
	m_ignoreTimers[6] = 0.0f;
	m_ignoreFlags[4] = kIgnore_None;
	m_ignoreTimers[7] = 0.0f;
	m_ignoreFlags[5] = kIgnore_None;
	m_ignoreFlags[6] = kIgnore_None;
	m_ignoreFlags[7] = kIgnore_None;
	m_unknownD8 = 0;
	m_fixedSegment = 0xFFFFFFFF;
	m_fixedLimitSearch = 0;
	const std::lock_guard<std::mutex> lock(g_listMutex);
	++ms_iTrackers;
	m_pNext = ms_pGlobalList;
	ms_pGlobalList = this;
}

NavRacingLineTracker::~NavRacingLineTracker()
{
	RemoveTrackerFromWaypointLink();
	RemoveTrackerFromSpatialGroup();
	RemoveFromToGlobalList();
}

void NavRacingLineTracker::RemoveFromToGlobalList()
{
	const std::lock_guard<std::mutex> lock(g_listMutex);
	// (the original put this tracker's successor at the head, which dropped every tracker ahead of it from the list)
	for (NavRacingLineTracker** next = &ms_pGlobalList; *next != 0; next = &(*next)->m_pNext)
	{
		if (*next == this)
		{
			*next = m_pNext;
			--ms_iTrackers;
			m_pNext = 0;
			return;
		}
	}
}

// Not in the original: every tracker taken off the navigation data, which is about to be freed. The track's, the
// weapon pods', the trigger phantoms' and the entity visibility's trackers are deleted after it, and each would write
// to its link and spatial group there.
void NavRacingLineTracker::DetachAll()
{
	const std::lock_guard<std::mutex> lock(g_listMutex);
	for (NavRacingLineTracker* tracker = ms_pGlobalList; tracker != 0; tracker = tracker->m_pNext)
	{
		if (tracker->m_location.m_pLink != 0)
		{
			tracker->m_location.m_pLink->m_pFirstTracker = 0;
		}
		if (tracker->m_pSpatialGroup != 0)
		{
			tracker->m_pSpatialGroup->m_pFirstTracker = 0;
		}
		tracker->m_pPrevInLink = 0;
		tracker->m_pNextInLink = 0;
		tracker->m_pPrevInGroup = 0;
		tracker->m_pNextInGroup = 0;
		tracker->m_pSpatialGroup = 0;
		tracker->m_location.Clear();
		tracker->m_lastLocation.Clear();
		tracker->m_pFixedLine = 0;
		tracker->m_pLastLine = 0;
	}
}

void NavRacingLineTracker::Reset()
{
	RemoveTrackerFromWaypointLink();
	RemoveTrackerFromSpatialGroup();
	m_location.Clear();
	m_lastLocation.Clear();
	m_pFixedLine = 0;
	m_pLastLine = 0;
	m_frameMovement = g_SlVector4_Zero;
	m_lastPosition = g_SlVector4_Zero;
	m_ignoreTimers[0] = 0.0f;
	m_ignoreTimers[1] = 0.0f;
	m_ignoreFlags[0] = kIgnore_None;
	m_ignoreTimers[2] = 0.0f;
	m_ignoreFlags[1] = kIgnore_None;
	m_ignoreTimers[3] = 0.0f;
	m_ignoreFlags[2] = kIgnore_None;
	m_ignoreTimers[4] = 0.0f;
	m_ignoreFlags[3] = kIgnore_None;
	m_ignoreTimers[5] = 0.0f;
	m_ignoreFlags[4] = kIgnore_None;
	m_ignoreTimers[6] = 0.0f;
	m_ignoreFlags[5] = kIgnore_None;
	m_ignoreTimers[7] = 0.0f;
	m_ignoreFlags[6] = kIgnore_None;
	m_ignoreFlags[7] = kIgnore_None;
	m_fixedSegment = 0xFFFFFFFF;
	m_fixedLimitSearch = 0;
}

int NavRacingLineTracker::GetTrackDir(SlSimdMath::SlVector4* direction) const
{
	if (m_location.m_pLine != 0)
	{
		m_location.GetTrackDir(direction);
		return 1;
	}
	if (m_lastLocation.m_pLine != 0)
	{
		m_lastLocation.GetTrackDir(direction);
		return 1;
	}
	return 0;
}

void NavRacingLineTracker::SetFixedRacingLine(Siff::NavData::NavRacingLine* line, unsigned int segment, unsigned int limitSearch)
{
	if (m_pFixedLine != line)
	{
		m_pFixedLine = line;
		m_pLastLine = 0;
		m_fixedSegment = segment;
		m_fixedLimitSearch = limitSearch;
	}
}

void NavRacingLineTracker::UpdateRespotPostion()
{
	// the flags of the waypoint link of the last valid segment: bit 1 = has a respot flag, bit 2 = its value
	const Siff::NavData::NavRacingLine* const line = m_lastLocation.m_pLine;
	if (line != 0)
	{
		const unsigned int flags = line->m_pSegments[m_lastLocation.m_segment].m_pLink->m_pFrom->m_flags;
		if ((flags & Siff::NavData::NavWaypoint::kWaypointFlag_NoRespot) != 0)
		{
			if (m_lastLocation.m_pLine == 0)
			{
				m_canRespot = 0;
				return;
			}
			m_canRespot = ((flags & 0xFF) & Siff::NavData::NavWaypoint::kWaypointFlag_CanRespot) != 0;
			return;
		}
	}
	m_canRespot = 0;
}

float NavRacingLineTracker::GetTrackDist() const
{
	if (m_location.m_pLine != 0)
	{
		return m_location.GetTrackDist();
	}
	if (m_lastLocation.m_pLine != 0)
	{
		return m_lastLocation.GetTrackDist();
	}
	return 0.0f;
}

Siff::NavData::NavRacingLineSeg* NavRacingLineTracker::GetCurrentSeg() const
{
	const Siff::NavData::NavRacingLine* const line = m_location.m_pLine;
	if (line != 0)
	{
		return &line->m_pSegments[m_location.m_segment];
	}
	return 0;
}

Siff::NavData::NavRacingLineSeg* NavRacingLineTracker::GetNextSeg() const
{
	const Siff::NavData::NavRacingLine* const line = m_location.m_pLine;
	if (line == 0)
	{
		return 0;
	}
	return &line->m_pSegments[(m_location.m_segment + 1) % line->m_count];
}

Siff::NavData::NavRacingLineSeg* NavRacingLineTracker::GetOffsetSegFromCurrent(int offset) const
{
	const Siff::NavData::NavRacingLine* const line = m_location.m_pLine;
	if (line != 0)
	{
		return &line->m_pSegments[static_cast<unsigned int>(m_location.m_segment + offset) % line->m_count];
	}
	return 0;
}

void NavRacingLineTracker::SetRespotPosition(SlSimdMath::SlVector4& position, unsigned int force)
{
	using namespace SlSimdMath;
	m_respotSet = 1;
	if (force == 0)
	{
		// keep whichever is nearer to the tracker
		const SlVec here(m_location.m_position);
		const SlVec candidate(position);
		if (LengthSq3(here - candidate).X() < LengthSq3(here - SlVec(m_respotPosition)).X())
		{
			candidate.Store(m_respotPosition);
		}
	}
	else
	{
		m_respotPosition = position;
	}
}

int NavRacingLineTracker::IsOnTrack(float a, float b, float c) const
{
	if (m_location.m_pLine != 0)
	{
		return m_location.IsOnTrack(a, b, c);
	}
	return 0;
}

Siff::NavData::NavRacingLineRef* NavRacingLineTracker::FindRacingLineRef(Siff::NavData::NavRacingLine* line) const
{
	if (m_location.m_pLine != 0)
	{
		return m_location.FindRacingLineRef(line);
	}
	if (m_lastLocation.m_pLine != 0)
	{
		return m_lastLocation.FindRacingLineRef(line);
	}
	return 0;
}

float NavRacingLineTracker::GetRacingLineOffset() const
{
	if (m_location.m_pLine != 0)
	{
		return m_location.GetRacingLineOffset(0);
	}
	if (m_lastLocation.m_pLine != 0)
	{
		return m_lastLocation.GetRacingLineOffset(0);
	}
	return 0.0f;
}

void NavRacingLineTracker::UpdateIgnoreFlags()
{
	for (int i = 0; i < 8; ++i)
	{
		switch (m_ignoreFlags[i])
		{
		case kIgnore_Timed:
		case kIgnore_Timed2:
			m_ignoreTimers[i] -= SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
			if (m_ignoreTimers[i] <= 0.0f)
			{
				m_ignoreFlags[i] = kIgnore_None;
			}
			break;
		}
	}
}

void NavRacingLineTracker::SelectShortestRacingLineFromCurrentLink(unsigned int wantedFlags, unsigned int excludedFlags)
{
	const Siff::NavData::NavWaypointLink* const link = m_location.m_pLink;
	Siff::NavData::NavRacingLine* line = m_location.m_pLine;
	if (link == 0 || line == 0)
	{
		return;
	}

	// the shortest of the link's lines with the wanted flags
	bool found = false;
	int segment = 0;
	const int count = static_cast<int>(link->m_numLines);
	const Siff::NavData::NavRacingLineRef* entry = link->m_pLines;
	for (int i = 0; count > i; ++i, ++entry)
	{
		Siff::NavData::NavRacingLine* const candidate = entry->m_pLine;
		const unsigned int flags = candidate->m_flags;
		if ((wantedFlags & flags) != 0 && (excludedFlags & flags) == 0 && line->m_length > candidate->m_length)
		{
			segment = static_cast<int>(entry->m_segment);
			found = true;
			line = candidate;
		}
	}
	if (found)
	{
		m_location.m_pLine = line;
		m_location.m_segment = segment;
	}
}

// Track distances to another tracker: each side's track distance is taken from its current
// location, else its last valid one, else 0, and the navigation wraps the
// difference into half a lap. The metres overload measures to the other tracker's location.
float NavRacingLineTracker::GetTrackDistTo(const NavRacingLineTracker* other) const
{
	const float to = other->GetTrackDist();
	const float from = GetTrackDist();
	return Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(from, to);
}

// how far ahead the location is, in metres: measured along this tracker's line, or along the
// location's line when only that one is referred to by this tracker's line (the line's length
// wraps it)
float NavRacingLineTracker::GetTrackDistToMetres(const NavRacingLineLocation* target) const
{
	const Siff::NavData::NavRacingLine* const line = m_location.m_pLine;
	if (line == 0)  // not in the original: the test
	{
		return 0.0f;
	}
	if (target->DoesRacingLineHaveRefToTargetRacingLine(line) == 0)
	{
		const Siff::NavData::NavRacingLine* const targetLine = target->m_pLine;
		if (m_location.DoesRacingLineHaveRefToTargetRacingLine(targetLine) != 0)
		{
			const float from = m_location.GetDistanceOnTargetRacingLine(targetLine);
			const float to = target->GetTrackDistInMetres();
			return Siff::NavData::Navigation::s_pNavigation->GetTrackDistToMetres(from, to, targetLine->m_length);
		}
	}
	const float from = m_location.GetTrackDistInMetres();
	const float to = target->GetDistanceOnTargetRacingLine(line);
	return Siff::NavData::Navigation::s_pNavigation->GetTrackDistToMetres(from, to, line->m_length);
}

float NavRacingLineTracker::GetDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine* line) const
{
	return m_location.GetDistanceOnTargetRacingLine(line);
}

float NavRacingLineTracker::GetTrackDistToMetres(const NavRacingLineTracker* other) const
{
	if (other == 0)
	{
		return 0.0f;
	}
	return GetTrackDistToMetres(&other->m_location);
}

// clears the respot flag
void NavRacingLineTracker::ClearRespot()
{
	m_respotSet = 0;
}

// the tracked position when the tracker is on a racing line, else the last
// location's position when it has one, else zero.
SlSimdMath::SlVector4 NavRacingLineTracker::GetWorldPos() const
{
	if (m_location.m_pLine != 0)
	{
		return m_location.m_position;
	}
	if (m_lastLocation.m_pLine != 0)
	{
		return m_lastLocation.m_position;
	}
	SlSimdMath::SlVector4 zero;
	zero = g_SlVector4_Zero;
	return zero;
}

// the location's estimate when the tracker follows a racing line; 0 otherwise.
float NavRacingLineTracker::EstimateTimeToLanding(const SlSimdMath::SlVector4& velocity, const SlSimdMath::SlVector4& gravity, float time) const
{
	if (m_location.m_pLine == 0)
	{
		return 0.0f;
	}
	return m_location.EstimateTimeToLanding(velocity, gravity, time);
}

// the link under the tracker while it is on a racing line.
Siff::NavData::NavWaypointLink* NavRacingLineTracker::GetCurrentWaypointLink() const
{
	if (m_location.m_pLine == 0)
	{
		return 0;
	}
	return m_location.m_pLink;
}

unsigned int NavRandom_Next()  // 0x004E17F0
{
	if (g_NavRandom_Index == 0xFFFFFFFF)
	{
		NavRandom_Seed(kNavRandom_DefaultSeed);
	}
	unsigned int value = g_NavRandom_State[g_NavRandom_Index] ^ (g_NavRandom_State[g_NavRandom_Index] >> 11);
	value ^= (value & 0xFF3A58AD) << 7;
	value ^= (value & 0xFFFFDF8C) << 15;
	if (++g_NavRandom_Index >= 624)
	{
		g_NavRandom_Index = 0;
		NavRandom_Refill();
	}
	return value ^ (value >> 18);
}

int NavRacingLineTracker::PickRandomRacingLineFromCurrentWaypoint(unsigned int wanted, unsigned int unwanted)
{
	const Siff::NavData::NavWaypointLink* const link = GetCurrentWaypointLink();
	if (m_location.m_pLine == 0)
	{
		return 0;
	}
	const int lines = static_cast<int>(link->m_numLines);
	int candidates[128];
	unsigned int count = 0;
	const Siff::NavData::NavRacingLineRef* entry = link->m_pLines;
	for (int i = 0; i != lines; ++i, ++entry)
	{
		if (128 <= count)
		{
			break;
		}
		const unsigned int flags = entry->m_pLine->m_flags;
		if ((wanted & flags) != 0 && (unwanted & flags) == 0)
		{
			candidates[count++] = i;
		}
	}
	if (count == 0)
	{
		return 0;
	}
	unsigned int pick = 0;
	if (1 < count)
	{
		pick = NavRandom_Next() % count;
	}
	const Siff::NavData::NavRacingLineRef& chosen = link->m_pLines[candidates[pick]];
	m_location.m_pLine = chosen.m_pLine;
	m_location.m_segment = static_cast<int>(chosen.m_segment);
	UpdatePosition(m_location.m_position, 1);
	return 1;
}

// The smooth (or safe) racing line point on a location's segment: a Catmull-Rom spline through
// the previous, this, the next and the one after segments' points (an open line stops at its
// ends).
SlSimdMath::SlVector4 NavRacingLineTracker::GetSmoothPointOnRacingLine(const NavRacingLineLocation& location, unsigned int segment, float t) const
{
	const Siff::NavData::NavRacingLine* const line = location.m_pLine;
	const int index = static_cast<int>(segment);
	const int previous = line->m_looped == 0 ? (index <= 0 ? 0 : index - 1) : (static_cast<int>(line->m_count) - 1 + index) % static_cast<int>(line->m_count);
	const int next = line->m_looped == 0 ? (index >= static_cast<int>(line->m_count) - 1 ? index : index + 1) : (index + 1) % static_cast<int>(line->m_count);
	const int afterNext = line->m_looped == 0 ? (next >= static_cast<int>(line->m_count) - 1 ? next : next + 1) : (next + 1) % static_cast<int>(line->m_count);
	const Siff::NavData::NavRacingLineSeg* const segments = line->m_pSegments;
	SlSimdMath::SlVector4 point;
	SplineCatmullRom(&point, segments[previous].m_position, segments[index].m_position, segments[next].m_position,
		segments[afterNext].m_position, t);
	return point;
}

SlSimdMath::SlVector4 NavRacingLineTracker::GetSmoothPointOnSafeRacingLine(const NavRacingLineLocation& location, unsigned int segment, float t) const
{
	const Siff::NavData::NavRacingLine* const line = location.m_pLine;
	const int index = static_cast<int>(segment);
	const int previous = line->m_looped == 0 ? (index <= 0 ? 0 : index - 1) : (static_cast<int>(line->m_count) - 1 + index) % static_cast<int>(line->m_count);
	const int next = line->m_looped == 0 ? (index >= static_cast<int>(line->m_count) - 1 ? index : index + 1) : (index + 1) % static_cast<int>(line->m_count);
	const int afterNext = line->m_looped == 0 ? (next >= static_cast<int>(line->m_count) - 1 ? next : next + 1) : (next + 1) % static_cast<int>(line->m_count);
	const Siff::NavData::NavRacingLineSeg* const segments = line->m_pSegments;
	SlSimdMath::SlVector4 point;
	SplineCatmullRom(&point, segments[previous].m_safePosition, segments[index].m_safePosition, segments[next].m_safePosition,
		segments[afterNext].m_safePosition, t);
	return point;
}

// the point that far along the racing line (backwards for a negative distance) from the tracker's place (another
// tracker's when given). The point is the smooth (or, when asked, the safe) racing line point there; with a location
// it is placed there (line, segment, link, across offset) and the location's point returned. Without a line the
// location is cleared and the point is zero.
SlSimdMath::SlVector4 NavRacingLineTracker::GetPointDownRacingLine(float distance, NavRacingLineLocation* location, float* offset, NavRacingLineTracker* other, int safe) const
{
	const bool backwards = distance < 0.0f;
	if (backwards)
	{
		distance = distance * -1.0f;
	}
	const NavRacingLineTracker* const tracker = other != 0 ? other : this;
	Siff::NavData::NavRacingLine* const line = tracker->m_location.m_pLine;
	if (line == 0)
	{
		if (location != 0)
		{
			location->Clear();
		}
		return g_SlVector4_Zero;
	}
	int segment = tracker->m_location.m_segment;
	const float along = tracker->m_location.m_along;
	const float length = line->m_pSegments[segment].m_length;
	const float remaining = (backwards ? along : 1.0f - along) * length;
	float t;
	if (!(distance > remaining))
	{
		t = backwards ? along - distance / length : distance / length + along;
	}
	else
	{
		distance -= remaining;
		if (!backwards)
		{
			segment = (segment + 1) % static_cast<int>(line->m_count);
		}
		else
		{
			--segment;
			if (segment < 0)
			{
				segment += static_cast<int>(line->m_count);
			}
		}
		while (line->m_pSegments[segment].m_length < distance)
		{
			distance -= line->m_pSegments[segment].m_length;
			if (!backwards)
			{
				segment = (segment + 1) % static_cast<int>(line->m_count);
			}
			else
			{
				--segment;
				if (segment < 0)
				{
					segment += static_cast<int>(line->m_count);
				}
			}
		}
		t = backwards ? 1.0f - distance / line->m_pSegments[segment].m_length : distance / line->m_pSegments[segment].m_length;
	}
	const SlSimdMath::SlVector4 point = safe == 0 ? GetSmoothPointOnRacingLine(tracker->m_location, static_cast<unsigned int>(segment), t)
		: GetSmoothPointOnSafeRacingLine(tracker->m_location, static_cast<unsigned int>(segment), t);
	if (location == 0)
	{
		return point;
	}
	location->m_pLine = line;
	location->m_segment = segment;
	location->m_pLink = line->m_pSegments[segment].m_pLink;
	location->WorldToLocal(point);
	location->AdjustAcrossSeg(offset);
	return location->m_position;
}

float NavRacingLineTracker::GetTrackDistTo(float target) const
{
	float distance;
	if (m_location.m_pLine != 0)
	{
		distance = m_location.GetTrackDist();
	}
	else if (m_lastLocation.m_pLine != 0)
	{
		distance = m_lastLocation.GetTrackDist();
	}
	else
	{
		distance = 0.0f;
	}
	return Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(distance, target);
}

void NavRacingLineTracker::RemoveTrackerFromWaypointLink()
{
	const std::lock_guard<std::mutex> lock(g_listMutex);
	if (m_location.m_pLink == 0)
	{
		return;
	}
	if (m_pPrevInLink == 0)
	{
		m_location.m_pLink->m_pFirstTracker = m_pNextInLink;
	}
	else
	{
		m_pPrevInLink->m_pNextInLink = m_pNextInLink;
	}
	if (m_pNextInLink != 0)
	{
		m_pNextInLink->m_pPrevInLink = m_pPrevInLink;
	}
	m_pPrevInLink = 0;
	m_pNextInLink = 0;
	m_location.m_pLink = 0;
}

void NavRacingLineTracker::UpdateWaypointLinkAssociation()
{
	Siff::NavData::NavWaypointLink* const link = m_location.m_pLine != 0 ? m_location.m_pLine->m_pSegments[m_location.m_segment].m_pLink : 0;
	if (link == 0)
	{
		return;
	}
	const std::lock_guard<std::mutex> lock(g_listMutex);
	NavRacingLineTracker*& head = link->m_pFirstTracker;
	m_pPrevInLink = 0;
	m_pNextInLink = head;
	if (head != 0)
	{
		head->m_pPrevInLink = this;
	}
	head = this;
	m_location.m_pLink = link;
}

void NavRacingLineTracker::RemoveTrackerFromSpatialGroup()
{
	const std::lock_guard<std::mutex> lock(g_listMutex);
	if (m_pSpatialGroup == 0)
	{
		return;
	}
	if (m_pPrevInGroup == 0)
	{
		m_pSpatialGroup->m_pFirstTracker = m_pNextInGroup;
	}
	else
	{
		m_pPrevInGroup->m_pNextInGroup = m_pNextInGroup;
	}
	if (m_pNextInGroup != 0)
	{
		m_pNextInGroup->m_pPrevInGroup = m_pPrevInGroup;
	}
	m_pPrevInGroup = 0;
	m_pNextInGroup = 0;
	m_pSpatialGroup = 0;
}

void NavRacingLineTracker::UpdateSpatialGroupAssociation()
{
	if (m_location.m_pLine == 0)
	{
		return;
	}
	Siff::NavData::NavSpatialGroup* const group = m_location.m_pLine->m_pSegments[m_location.m_segment].m_pLink->m_pSpatialGroup;
	if (group == 0)
	{
		return;
	}
	const std::lock_guard<std::mutex> lock(g_listMutex);
	NavRacingLineTracker*& head = group->m_pFirstTracker;
	m_pPrevInGroup = 0;
	m_pNextInGroup = head;
	if (head != 0)
	{
		head->m_pPrevInGroup = this;
	}
	head = this;
	m_pSpatialGroup = group;
}

float NavRacingLineTracker::GetTrackDistanceToNextJunction() const
{
	float distance = 0.0f;
	if (m_location.m_pLine != 0 && m_location.m_pLink != 0)
	{
		const Siff::NavData::NavWaypoint* const merge = m_location.m_pLink->m_pFrom->m_pMergeWaypoint;
		if (merge != 0)
		{
			distance = GetTrackDistTo(merge->m_trackDist);
		}
	}
	return distance;
}

// The tracker's speed along its racing line, in metres a second: its velocity (as set, flag
// 0x4000, or its last frame's movement) along the direction of its segment's link (0 between
// frames of no time and off the racing lines).
float NavRacingLineTracker::GetTrackSpeedMps() const
{
	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	if (clock->m_frameTime == 0.0f)
	{
		return 0.0f;
	}
	SlSimdMath::SlVector4 velocity;
	if (m_navObjectInfo.m_flags & NavObjectInfo::kFlag_HasVelocity)
	{
		velocity = SlSimdMath::SlVector4(m_navObjectInfo.m_velocity);
	}
	else
	{
		velocity = SlSimdMath::SlVec(m_frameMovement) / SlSimdMath::SlVec::Splat(clock->m_frameTime);
	}
	if (m_location.m_pLine != 0)
	{
		return m_location.GetTrackSpeedMps(velocity);
	}
	if (m_lastLocation.m_pLine != 0)
	{
		return m_lastLocation.GetTrackSpeedMps(velocity);
	}
	return 0.0f;
}

// Whether the other tracker's object gives way to this one's: a lower priority class (flags
// 0xF0), then a lower level in the class (0xF), then a lower object type.
int NavRacingLineTracker::IsLowerPriority(const NavRacingLineTracker* other) const
{
	const int otherClass = other->m_navObjectInfo.m_flags & NavObjectInfo::kClass_Mask;
	const int ownClass = m_navObjectInfo.m_flags & NavObjectInfo::kClass_Mask;
	if (otherClass < ownClass)
	{
		return 1;
	}
	if (otherClass > ownClass)
	{
		return 0;
	}
	const int otherLevel = other->m_navObjectInfo.m_flags & NavObjectInfo::kLevel_Mask;
	const int ownLevel = m_navObjectInfo.m_flags & NavObjectInfo::kLevel_Mask;
	if (otherLevel < ownLevel)
	{
		return 1;
	}
	if (otherLevel > ownLevel)
	{
		return 0;
	}
	return other->m_navObjectInfo.m_type < m_navObjectInfo.m_type;
}

// Adds the objects within range of the tracker (along its racing line, or its last one) to the cluster.
void NavRacingLineTracker::AddInstancesToCluster(NavObjectCluster* cluster, float range) const
{
	if (m_location.m_pLine != 0)
	{
		m_location.AddInstancesToCluster(cluster, range, cluster->m_useExtraSearchMask != 0 ? cluster->m_extraSearchMask | cluster->m_searchMask : cluster->m_searchMask);
	}
	else if (m_lastLocation.m_pLine != 0)
	{
		m_lastLocation.AddInstancesToCluster(cluster, range, cluster->m_useExtraSearchMask != 0 ? cluster->m_extraSearchMask | cluster->m_searchMask : cluster->m_searchMask);
	}
}

int NavRacingLineTracker::GetRespotPosition(SlSimdMath::SlVector4* position, SlSimdMath::SlVector4* direction,
	SlSimdMath::SlVector4* up, float* width)
{
	using namespace SlSimdMath;
	if (m_lastLocation.m_pLine == 0)
	{
		return 0;
	}
	NavRacingLineLocation location;
	location = m_lastLocation;
	if (m_respotSet != 0)
	{
		m_respotPending = 1;
		UpdatePosition(m_respotPosition, 0);
		location = m_location;
		m_respotSet = 0;
		if (location.m_pLine == 0)  // not in the original: the test (no racing line was found near the position)
		{
			return 0;
		}
		*position = location.m_position;
	}
	else
	{
		if (m_canRespot != 0)
		{
			location.GetForwardRespotPosition(&location);
		}
		else
		{
			location.GetBackwardRespotPosition(&location);
		}
		location.m_pLine->GetPositionOnSurface(location.m_segment, 0.5f, 0.5f, location.m_along, position, 0);
	}
	location.GetTrackDir(direction);
	const SlVector4 here = location.GetPointDownRacingLine(0.0f, 0, 0);
	NavRacingLineLocation ahead;
	float offset = 0.0f;
	location.GetPointDownRacingLine(kRespotLookAhead, &ahead, &offset);
	ahead.m_across = location.m_across;
	ahead.LocalToWorld();
	const SlVec toAhead = SlVec(ahead.m_position) - SlVec(here);
	toAhead.Store(*direction);
	const SlVec forward = Normalise3(toAhead);
	forward.Store(*direction);
	const Siff::NavData::NavWaypointLink* const link = location.m_pLine->m_pSegments[location.m_segment].m_pLink;
	const SlVec square = Cross3(Cross3(forward, SlVec(link->m_pFrom->m_side)), forward);
	square.Store(*up);
	const SlVec upright = Normalise3(square);
	upright.Store(*up);
	(upright * kRespotLift + SlVec(*position)).Store(*position);
	*width = link->m_pFrom->m_scale;
	return 1;
}

// the searches this update; the recent peak starts again every two seconds
void NavRacingLineTracker::ClearRandomSearchRequestCount()
{
	ms_iRandomSearchRequests = 0;
	if (SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % SeTickRate::TicksIn(2.0f) == 0)
	{
		ms_iRandomSearchRequestRecentPeak = 0;
	}
}

// the tracker re-placed on a racing line near the query's position. Every line the tracker and the query allow (and
// the query does not exclude) is searched for the segment nearest the position (only segments within the given track
// distance, when one is given); its location is noted as the nearest fallback (other than the current line), and kept
// as a candidate when the position lies across the track, near enough (under 400) and within the height limits. The
// current line is preferred as a fallback; of the other candidates the one alone, the shortest or longest line
// (options bits 0 and 1) or a random one is taken. Returns 1 when placed on a candidate, 2 on the nearest fallback, 0
// when nothing was found (the location cleared); searches are counted (at most 99999 before the counter is reset).
int NavRacingLineTracker::PickRandomSafeRacingLine(FindRacingLineParams& params)
{
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (navigation == 0)
	{
		return 0;
	}
	if (ms_iRandomSearchRequests >= kMaxRandomSearches)
	{
		m_location.Clear();
		return 0;
	}
	const int searches = ++ms_iRandomSearchRequests;
	if (ms_iRandomSearchRequestMax <= searches)
	{
		ms_iRandomSearchRequestMax = searches;
	}
	if (ms_iRandomSearchRequestRecentPeak <= searches)
	{
		ms_iRandomSearchRequestRecentPeak = searches;
	}
	m_location.m_position = params.m_position;
	m_location.m_segment = 0;
	NavRacingLineLocation lowest;
	NavRacingLineLocation highest;
	int count = 0;
	NavRacingLineLocation candidates[kMaxCandidates];
	NavRacingLineLocation current;
	NavRacingLineLocation nearest;
	float nearestDistance = FLT_MAX;
	int foundCurrent = 0;
	const unsigned int lines = navigation->m_lineCount;
	const Siff::NavData::NavRacingLine* line = navigation->m_pRacingLines;
	for (unsigned int i = 0; i < lines; ++i, ++line)
	{
		const unsigned int flags = line->m_flags;
		if ((m_lineMask & flags) == 0 || (params.m_lineMask & flags) == 0 || (params.m_lineExcludeMask & flags) != 0)
		{
			continue;
		}
		CheckForBestParams query;
		query.m_include = params.m_lineMaskPicked;
		query.m_bestDistance = FLT_MAX;
		query.m_position = params.m_position;
		query.m_bestBehindDistance = FLT_MAX;
		query.m_exclude = params.m_lineExcludeMaskPicked;
		query.m_best = -1;
		query.m_segment = 0;
		query.m_bestBehind = -1;
		query.m_pLine = line;
		query.m_options = (params.m_options & FindRacingLineParams::kOption_CheckFacing) != 0 ? CheckForBestParams::kOption_CheckFacing : 0;
		query.m_up = params.m_up;
		const int segments = static_cast<int>(line->m_count);
		for (int segment = 0; segment < segments; ++segment)
		{
			query.m_segment = segment;
			if (params.m_maxTrackDistance > 0.0f)
			{
				const float distance = fabs(Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(params.m_trackDist,
					line->m_pSegments[segment].m_pLink->m_pFrom->m_trackDist));
				if (distance > params.m_maxTrackDistance)
				{
					continue;
				}
			}
			NavRacingLineLocation::CheckForBest(query);
		}
		if (query.GetBestDistance() == FLT_MAX)
		{
			continue;
		}
		NavRacingLineLocation candidate;
		candidate.m_pLine = const_cast<Siff::NavData::NavRacingLine*>(line);
		candidate.m_segment = query.m_best == -1 && query.m_bestBehind != -1 ? query.m_bestBehind : query.m_best;
		candidate.WorldToLocal(params.m_position);
		if (line != params.m_pCurrentLine && query.GetBestDistance() < nearestDistance)
		{
			nearestDistance = query.GetBestDistance();
			nearest = candidate;
		}
		if (count < kMaxCandidates && candidate.m_across >= 0.0f && candidate.m_across <= 1.0f && query.GetBestDistance() < 400.0)
		{
			candidate.GetWorldPosInTrackSpace();
			if (candidate.IsOnTrack(0.0f, params.m_heightBelow, params.m_heightAbove) != 0)
			{
				if (line == params.m_pCurrentLine)
				{
					current = candidate;
					foundCurrent = 1;
					continue;
				}
				if (lowest.m_pLine == 0 || candidate.m_pLine->m_length < lowest.m_pLine->m_length)
				{
					lowest = candidate;
				}
				if (highest.m_pLine == 0 || highest.m_pLine->m_length < candidate.m_pLine->m_length)
				{
					highest = candidate;
				}
				candidates[count++] = candidate;
				if (params.m_takeFirst != 0)
				{
					break;
				}
			}
		}
	}
	RemoveTrackerFromWaypointLink();
	RemoveTrackerFromSpatialGroup();
	if (count == 1)
	{
		m_location = candidates[0];
		return 1;
	}
	if (count > 1)
	{
		if ((params.m_options & FindRacingLineParams::kOption_Shortest) != 0)
		{
			m_location = lowest;
			return 1;
		}
		if ((params.m_options & FindRacingLineParams::kOption_Longest) != 0)
		{
			m_location = highest;
			return 1;
		}
		m_location = candidates[NavRandom_Next() % static_cast<unsigned int>(count - 1)];
		return 1;
	}
	if (foundCurrent != 0)
	{
		m_location = current;
		return 1;
	}
	if (nearestDistance != FLT_MAX)
	{
		m_location = nearest;
		return 2;
	}
	m_location.Clear();
	return 0;
}

// the location moved to the new position. A fixed racing line not yet
// taken is put in place (at its given segment, kept when one is given; searched without limit
// when no look-ahead is wanted). Off the track's width a random safe line is picked again every
// m_randomPickInterval updates (on phase m_randomPickPhase). With a line the location follows it
// (without a search limit when moving fast enough (over 10) and the caller does
// not force it); without one, the first safe line found is taken.
void NavRacingLineTracker::UpdatePositionInternal(const SlSimdMath::SlVector4& position, unsigned int force)
{
	const unsigned int lookAhead = m_lookAhead;
	unsigned int keepSegment = 1;
	int searchLimit = lookAhead != 0 ? lookAhead : 0x7FFFFFFF;
	m_location.m_position = position;
	if (m_pFixedLine != 0 && m_location.m_pLine != m_pFixedLine)
	{
		m_location.m_pLine = m_pFixedLine;
		m_location.m_segment = m_fixedSegment != 0xFFFFFFFF ? m_fixedSegment : 0;
		keepSegment = m_fixedSegment != 0xFFFFFFFF;
		searchLimit = m_fixedLimitSearch != 0 ? lookAhead : 0x7FFFFFFF;
	}
	if (m_randomPickInterval != 0 && (m_location.m_across < 0.0f || m_location.m_across > 1.0f) &&
		SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % m_randomPickInterval == m_randomPickPhase)
	{
		FindRacingLineParams params;
		params.m_position = position;
		PickRandomSafeRacingLine(params);
	}
	if (m_location.m_pLine != 0)
	{
		m_location.m_useWaypointHeights = m_useWaypointHeights;
		if (SlSimdMath::Sqrt(SlSimdMath::LengthSq3(SlSimdMath::SlVec(m_frameMovement))).X() > 10.0f && force == 0)
		{
			m_location.UpdatePositionInternal(m_heightLimit, 0x7FFFFFFF, m_targetWaypoint, 0);
			return;
		}
		m_location.UpdatePositionInternal(m_heightLimit, searchLimit, m_targetWaypoint, keepSegment);
		return;
	}
	FindRacingLineParams params;
	params.m_position = position;
	params.m_options = FindRacingLineParams::kOption_CheckFacing;
	params.m_takeFirst = 1;
	PickRandomSafeRacingLine(params);
}

// the tick noted; while physics runs the frame's movement is measured, and a tracker
// still on the same racing line that has not moved is not searched again. The waypoint link and
// spatial group memberships follow the location; a location on the track (no height limits) is
// kept as the last good one; then the respot position and the ignore flags are updated.
void NavRacingLineTracker::UpdatePosition(const SlSimdMath::SlVector4& position, unsigned int force)
{
	using namespace SlSimdMath;
	m_lastUpdateTick = SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks;
	int update = 1;
	if (SePhysicsManager::ms_pSE_RTTI_SINGLETON->m_pPhysicsManager->m_running != 0)
	{
		(SlVec(position) - SlVec(m_lastPosition)).Store(m_frameMovement);
		m_lastPosition = position;
		if (m_location.m_pLine != 0 && m_location.m_pLine == m_pLastLine &&
			MoveMask(CmpEq(SlVec(m_frameMovement), SlVec(_mm_setzero_ps()))) == 0xF)
		{
			update = 0;
		}
	}
	m_pLastLine = m_location.m_pLine;
	if (update != 0)
	{
		UpdatePositionInternal(position, force);
	}
	if ((m_location.m_pLine != 0 ? m_location.m_pLine->m_pSegments[m_location.m_segment].m_pLink : 0) != m_location.m_pLink)
	{
		RemoveTrackerFromWaypointLink();
		UpdateWaypointLinkAssociation();
	}
	if ((m_location.m_pLine != 0 ? m_location.m_pLine->m_pSegments[m_location.m_segment].m_pLink->m_pSpatialGroup : 0) != m_pSpatialGroup)
	{
		RemoveTrackerFromSpatialGroup();
		UpdateSpatialGroupAssociation();
	}
	if (m_respotPending != 0 && m_location.m_pLine != 0 && m_location.IsOnTrack(-0.5f, FLT_MAX, FLT_MAX) != 0)
	{
		m_lastLocation = m_location;
	}
	UpdateRespotPostion();
	UpdateIgnoreFlags();
}

// the nearest segment's distance ahead, or the one facing away when only it was found
float CheckForBestParams::GetBestDistance() const
{
	if (m_bestDistance == FLT_MAX && m_bestBehindDistance != FLT_MAX)
	{
		return m_bestBehindDistance;
	}
	return m_bestDistance;
}
