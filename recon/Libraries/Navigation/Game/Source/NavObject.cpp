// A cluster keeps the objects (instances, from a pool of 256) around its observing tracker each
// update and plots a route through them: slices across the track (from a pool of 256) at the
// observer, the waypoints ahead and each object, searched by NavObjectSearch (nodes from a pool of
// 256), giving route nodes (from a free list of 1024).
#include "Libraries/Navigation/Common/Source/NavMaths.h"
#include "NavObject.h"
#include "NavObjectCluster.h"
#include "NavObjectInstance.h"
#include "NavObjectRoute.h"
#include "NavObjectRouteNode.h"
#include "NavRacingLineLocation.h"
#include "NavRacingLineTracker.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "Navigation.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimdLength3.h"
#include <algorithm>
#include <math.h>
#include <string.h>

__declspec(align(16)) NavObjectInstance NavObjectInstance::ms_aPool[256];  // 0x00EC2050 (each constructed at start-up)
NavObjectRouteNode* NavObjectRouteNode::ms_pFree;  // 0x00E9AA50
int NavObjectRouteNode::ms_bInitalised;  // 0x00E9AA54
int NavObjectRouteNode::ms_iAllocated;  // 0x00E9AA48
int NavObjectRouteNode::ms_iAllocatedMax;  // 0x00E9AA4C

__declspec(align(16)) NavObjectSearchSlice NavObjectSearchSlice::ms_aPool[256];  // 0x00ED1050
unsigned int NavObjectSearchSlice::ms_uiAllocatedSlices;  // 0x00E9AA34
unsigned int NavObjectSearchSlice::ms_uiAllocatedSlicesMax;  // 0x00E9AA38
__declspec(align(16)) NavObjectSearchNode NavObjectSearchNode::ms_aPool[256];  // 0x00EDE050 (each constructed at start-up)
__declspec(align(16)) NavObjectRouteNode NavObjectRouteNode::ms_aRouteNodes[1024];  // 0x00EE0450 (each constructed at start-up)
unsigned int NavObjectSearchNode::ms_uiAllocatedNodes;  // 0x00E9AA40
unsigned int NavObjectSearchNode::ms_uiAllocatedNodesMax;  // 0x00E9AA44
int NavObjectSearchNode::ms_iNextValidationPass;  // 0x00E9AA3C
unsigned int NavObjectInstance::ms_uiAllocatedInstances;  // 0x00E9AA28
unsigned int NavObjectInstance::ms_uiAllocatedInstancesMax;  // 0x00E9AA2C

// A slice starts out unlinked and with everything zero (the up and heading vectors are set when it is used).
inline NavObjectSearchSlice::NavObjectSearchSlice()
{
	m_trackDist = 0.0f;
	m_type = eSliceType_None;
	m_flags = 0;
	m_pInstance = 0;
	const __m128 zero = SlSimdMath::SlVec(g_SlVector4_Zero).m;
	SlSimdMath::SlVec(zero).Store(m_left);
	SlSimdMath::SlVec(zero).Store(m_centre);
	SlSimdMath::SlVec(zero).Store(m_right);
	SlSimdMath::SlVec(zero).Store(m_across);
	SlSimdMath::SlVec(zero).Store(m_edgeStart);
	SlSimdMath::SlVec(zero).Store(m_edgeEnd);
	m_pPrev = 0;
	m_pNext = 0;
}

using SlSimdMath::SlVec;
using SlSimdMath::SlVector4;
using SlSimdMath::cZero;
using SlSimdMath::SimdFloat;
using SlSimdMath::cXAxis;
using SlSimdMath::cYAxis;
using SlSimdMath::SplatX;
using SlSimdMath::Cross3;
using SlSimdMath::Normalise3;
using SlSimdMath::Sqrt;
using SlSimdMath::LengthSq3;
using SlSimdMath::Dot3;
using SlSimdMath::MoveMask;
using SlSimdMath::CmpLe;
using SlSimdMath::AndNot;
using SlSimdMath::SignMask;
using SlSimdMath::cEpsilon;

// a navigation object as one tracker sees it (projected on to the tracker's own
// racing line), taken from a pool of 256 (high water kept).
NavObjectInstance::NavObjectInstance()
{
	Clear();
}

void NavObjectInstance::Clear()
{
	SlVec(g_SlVector4_Zero).Store(m_acrossRadiusPlus);
	SlVec(g_SlVector4_Zero).Store(m_acrossRadiusMinus);
	SlVec(g_SlVector4_Zero).Store(m_acrossCombinedPlus);
	SlVec(g_SlVector4_Zero).Store(m_acrossCombinedMinus);
	m_pTracker = 0;
	m_priority = 0.0f;
	m_lookRange = 0.0f;
	m_radius = SimdFloat(0.0f);
	m_combinedRadius = SimdFloat(0.0f);
	m_edgeFlags = 0;
	m_doNotProject = 0;
	m_userData = 0;
	m_pNext = 0;
}

NavObjectInstance* NavObjectInstance::Allocate()
{
	if (ms_uiAllocatedInstances >= 256)
	{
		return 0;
	}
	NavObjectInstance* const instance = &NavObjectInstance::ms_aPool[ms_uiAllocatedInstances];
	++ms_uiAllocatedInstances;
	ms_uiAllocatedInstancesMax = std::max(ms_uiAllocatedInstances, ms_uiAllocatedInstancesMax);
	instance->Clear();
	return instance;
}

// The object's extents at its location: its radius (and its combined radius with the observer) up
// and down the track's up direction (the cross of the waypoint side with the link direction,
// blended between this segment's link and the next one's), its radius either side, and the edge
// flags when the combined radius takes it off the track (1: past the start of the cross section,
// 2: past its end). Off the racing lines a fixed unit box.
void NavObjectInstance::CalculateSides()
{
	m_location.CalculateSides(this);
}

// Where the object's tracker will be, as seen from the observing tracker: its location moved on
// to the observer's racing line (taken as it is on the same line or one through its link, else
// found again from its world position). Then by the object's kind (kKind_Mask; a tracker not
// updated for 5 ticks counts as Static):
//   Static static: its look range down its own line (keeping its height for flag 0x2000);
//   Moving moving: moved on by its frame movement for the time the two meet;
//   SameLine on the same line: down its own line by its speed for the time they meet (half when it
//         has no type), other lines as moving;
//   Ignored ignored.
// 0 when there is nothing to project, 1 when *out is the predicted location, 2 when the object
// is out of reach (the caller drops it).
int NavObjectInstance::ProjectForwards(NavRacingLineTracker* tracker, NavRacingLineLocation* out)
{
	if (m_doNotProject != 0)
	{
		return 0;
	}
	NavRacingLineTracker* const other = m_pTracker;
	int onSameLine;
	if (tracker->m_location.m_pLine == other->m_location.m_pLine)
	{
		m_location = other->m_location;
		onSameLine = 1;
	}
	else
	{
		const Siff::NavData::NavRacingLineRef* const ref = other->FindRacingLineRef(tracker->m_location.m_pLine);
		if (ref != 0)
		{
			m_location = other->m_location;
			m_location.m_pLine = ref->m_pLine;
			m_location.m_segment = ref->m_segment;
			onSameLine = 1;
		}
		else
		{
			m_location = tracker->m_location;
			m_location.m_position = other->GetWorldPos();
			if (!m_location.UpdatePositionInternal(tracker->m_heightLimit, 10, -3, 1))
			{
				return 2;
			}
			onSameLine = 0;
		}
	}

	const SeClockManager* const clock = SeClockManager::ms_pSE_RTTI_SINGLETON;
	int kind = m_pTracker->m_navObjectInfo.m_flags & NavObjectInfo::kKind_Mask;
	if (m_pTracker->m_lastUpdateTick < clock->m_updateTicks - SeTickRate::TicksIn(5.0f / 60.0f))
	{
		kind = NavObjectInfo::kKind_Static;
	}
	if (!onSameLine && kind == NavObjectInfo::kKind_SameLine)
	{
		kind = NavObjectInfo::kKind_Moving;
	}
	switch (kind)
	{
	case NavObjectInfo::kKind_Moving:
	{
		*out = m_location;
		NavRacingLineTracker* const object = m_pTracker;
		const float distance = Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(tracker->GetTrackDist(), object->GetTrackDist());
		float time = NavMaths::LinearClosestApproach(0.0f, tracker->GetTrackSpeedMps(), distance, object->GetTrackSpeedMps());
		if (time <= -2.0f || time > 10.0f)
		{
			if (fabsf(distance) > 15.0)
			{
				return 2;
			}
			return 0;
		}
		if (time < 0.0f)
		{
			time = 0.0f;
		}
		else if (time > 3.0f)
		{
			time = 3.0f;
		}
		const float frameTime = SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime;
		(SlVec(object->m_frameMovement) / SlVec::Splat(frameTime) * SlVec::Splat(time) + out->m_position).Store(out->m_position);
		out->UpdatePositionInternal(tracker->m_heightLimit, 20, -3, 1);
		out->m_position = out->GetWorldPosInTrackSpace();
		return 1;
	}
	case NavObjectInfo::kKind_Static:
	{
		float offset = 0.0f;
		if (m_lookRange == 0.0f)
		{
			return 0;
		}
		other->GetPointDownRacingLine(m_lookRange, out, &offset, 0, 0);
		out->m_across = m_location.m_across;
		out->LocalToWorldSurface();
		if (m_pTracker->m_navObjectInfo.m_flags & NavObjectInfo::kFlag_InstanceSurface)
		{
			SlVector4 position = out->m_position;
			position.Y() = m_location.m_position.Y();
			m_location = *out;
			m_location.m_position = position;
			return 1;
		}
		m_location = *out;
		return 1;
	}
	case NavObjectInfo::kKind_SameLine:
	{
		*out = m_location;
		NavRacingLineTracker* const object = m_pTracker;
		const float objectSpeed = object->GetTrackSpeedMps();
		const float trackerSpeed = tracker->GetTrackSpeedMps();
		const float distance = Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(tracker->GetTrackDist(), object->GetTrackDist());
		float time = NavMaths::LinearClosestApproach(0.0f, trackerSpeed, distance, objectSpeed);
		if (distance < 6.0f)
		{
			time = 0.0f;
		}
		else
		{
			if (time <= -2.0f || time > 10.0f)
			{
				return 2;
			}
			if (time < 0.0f)
			{
				time = 0.0f;
			}
			else if (time > 2.0f)
			{
				time = 2.0f;
			}
		}
		if (object->m_navObjectInfo.m_type == eNavObjectType_Racer)
		{
			time = static_cast<float>(time * 0.5);
		}
		float offset = object->GetRacingLineOffset();
		object->GetPointDownRacingLine(time * objectSpeed + m_lookRange, out, &offset, 0, 0);
		return 1;
	}
	case NavObjectInfo::kKind_Ignored:
		return 0;
	default:
		return 2;
	}
}

NavObjectCluster::NavObjectCluster()
{
	m_lookAheadTime = 4.0f;
	m_minLookAhead = 0.0f;
	m_maxLookAhead = 500.0f;
	m_pInstances = 0;
	m_pTracker = 0;
	m_updateTick = 0;
	m_pFirstSlice = 0;
	m_pLastSlice = 0;
	m_searchMask = 0;
	m_extraSearchMask = 0;
	m_useExtraSearchMask = 0;
	memset(m_typeMasks, 0xFF, sizeof(m_typeMasks));
	m_searchMode = 0;
}

// Every node of the route goes back to the free list.
void NavObjectRoute::Clear()
{
	while (m_pFirst != 0)
	{
		NavObjectRouteNode* const node = m_pFirst;
		NavObjectRouteNode* const next = node->m_pNext;
		node->m_pNextFree = NavObjectRouteNode::ms_pFree;
		--NavObjectRouteNode::ms_iAllocated;
		m_pFirst = next;
		NavObjectRouteNode::ms_pFree = node;
	}
	m_pLast = 0;
	m_length = 0.0f;
	m_numNodes = 0;
}

// The cluster's view this update, for the observing tracker: the objects ahead of it as far as it
// can see in the look-ahead time at its speed (clamped), projected forwards, and the route through
// them; the instances go back to the pool afterwards.
void NavObjectCluster::OnUpdate(NavRacingLineTracker* tracker, float speed, float* lineOffset)
{
	m_pTracker = tracker;
	m_updateTick = SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks;
	if (tracker != 0)
	{
		const float range = std::min(std::max(m_lookAheadTime * speed, m_minLookAhead), m_maxLookAhead);
		tracker->AddInstancesToCluster(this, range);
		ProjectForwards();
		PlotRoute(lineOffset);
	}
	NavObjectInstance::ms_uiAllocatedInstances = 0;
	m_pInstances = 0;
}

// With the pool full: the instance of the lowest priority object goes when the new tracker's
// object outranks it.
void NavObjectCluster::DropLowerPriorityObject(NavRacingLineTracker* tracker)
{
	NavObjectInstance* lowest = 0;
	NavObjectInstance* beforeLowest = 0;
	NavObjectInstance* previous = 0;
	for (NavObjectInstance* instance = m_pInstances; instance != 0; instance = instance->m_pNext)
	{
		if (lowest == 0 || lowest->m_pTracker->IsLowerPriority(instance->m_pTracker))
		{
			beforeLowest = previous;
			lowest = instance;
		}
		previous = instance;
	}
	if (lowest != 0 && tracker->IsLowerPriority(lowest->m_pTracker))
	{
		if (beforeLowest != 0)
		{
			beforeLowest->m_pNext = lowest->m_pNext;
			lowest->m_pNext = 0;
			return;
		}
		m_pInstances = m_pInstances->m_pNext;
		lowest->m_pNext = 0;
	}
}

// Another tracker's object within its own range behind / ahead of the observer (not the observer
// itself, not one switched off by flag 2); one with a look range (flags 0x3000) gets a second
// instance projected that far.
void NavObjectCluster::AddInstance(NavRacingLineTracker* tracker)
{
	if (m_pTracker == tracker || (tracker->m_navObjectInfo.m_flags & NavObjectInfo::kFlag_Inactive) != 0)
	{
		return;
	}
	const float distance = m_pTracker->GetTrackDistTo(tracker);
	if (distance < tracker->m_navObjectInfo.m_distanceBehind || tracker->m_navObjectInfo.m_distanceAhead < distance)
	{
		return;
	}
	if (NavObjectInstance::ms_uiAllocatedInstances >= 256)
	{
		DropLowerPriorityObject(tracker);
	}
	NavObjectInstance* instance = NavObjectInstance::Allocate();
	if (instance != 0)
	{
		instance->m_pNext = m_pInstances;
		m_pInstances = instance;
		instance->m_doNotProject = 0;
		instance->m_pTracker = tracker;
		instance->m_radius = SimdFloat(tracker->m_navObjectInfo.m_radius);
		instance->m_priority = tracker->m_navObjectInfo.m_priority;
		(SlVec(SimdFloat(m_pTracker->m_navObjectInfo.m_radius)) + SlVec(instance->m_radius)).Store(instance->m_combinedRadius);
	}
	if (tracker->m_navObjectInfo.m_flags & (NavObjectInfo::kFlag_InstancePlain | NavObjectInfo::kFlag_InstanceSurface))
	{
		instance = NavObjectInstance::Allocate();
		if (instance != 0)
		{
			instance->m_pNext = m_pInstances;
			m_pInstances = instance;
			instance->m_doNotProject = 0;
			instance->m_pTracker = tracker;
			instance->m_radius = SimdFloat(tracker->m_navObjectInfo.m_radius);
			instance->m_priority = tracker->m_navObjectInfo.m_priority;
			(SlVec(SimdFloat(m_pTracker->m_navObjectInfo.m_radius)) + SlVec(instance->m_radius)).Store(instance->m_combinedRadius);
			instance->m_lookRange = tracker->m_navObjectInfo.m_lookRange;
		}
	}
}

// Each instance projected forwards on to the observer's racing line: a moved one is replaced by a
// new instance at its predicted location (at the head of the list, not projected again), one out
// of reach is dropped, the rest stay where they are; the sides of each are worked out.
void NavObjectCluster::ProjectForwards()
{
	NavObjectInstance* previous = 0;
	NavObjectInstance* instance = m_pInstances;
	while (instance != 0)
	{
		NavRacingLineLocation projected;
		switch (instance->ProjectForwards(m_pTracker, &projected))
		{
		case 1:
		{
			NavObjectInstance* const moved = NavObjectInstance::Allocate();
			if (moved == 0)
			{
				break;
			}
			NavObjectInstance* const next = instance->m_pNext;
			if (previous != 0)
			{
				previous->m_pNext = next;
			}
			else
			{
				m_pInstances = next;
			}
			moved->m_pNext = m_pInstances;
			m_pInstances = moved;
			moved->m_doNotProject = 1;
			moved->m_pTracker = instance->m_pTracker;
			moved->m_radius = instance->m_radius;
			moved->m_priority = instance->m_priority;
			moved->m_combinedRadius = instance->m_combinedRadius;
			moved->m_location = projected;
			moved->CalculateSides();
			instance->m_pNext = 0;
			instance = next;
			if (previous == 0)
			{
				previous = moved;
			}
			continue;
		}
		case 2:
		{
			NavObjectInstance* const next = instance->m_pNext;
			if (previous != 0)
			{
				previous->m_pNext = next;
			}
			else
			{
				m_pInstances = next;
			}
			instance->m_pNext = 0;
			instance = next;
			continue;
		}
		}
		instance->CalculateSides();
		previous = instance;
		instance = instance->m_pNext;
	}
}

// The slices go back to the pool and the route is emptied.
void NavObjectCluster::Clear()
{
	NavObjectSearchSlice::ms_uiAllocatedSlices = 0;
	m_pFirstSlice = 0;
	m_pLastSlice = 0;
	m_route.Clear();
}

// The instances in order along the track (a merge sort of the list: runs of 1, 2, 4... merged
// until one run is left).
NavObjectInstance* NavObjectCluster::SortInstances(NavObjectInstance* list)
{
	int size = 1;
	for (;;)
	{
		NavObjectInstance* left = list;
		NavObjectInstance* tail = 0;
		list = 0;
		int merges = 0;
		while (left != 0)
		{
			++merges;
			NavObjectInstance* right = left;
			int leftSize = 0;
			for (int i = 0; i < size; ++i)
			{
				++leftSize;
				right = right->m_pNext;
				if (right == 0)
				{
					break;
				}
			}
			int rightSize = size;
			while (leftSize > 0 || (rightSize > 0 && right != 0))
			{
				NavObjectInstance* next;
				if (leftSize == 0)
				{
					next = right;
					right = right->m_pNext;
					--rightSize;
				}
				else if (rightSize == 0 || right == 0)
				{
					next = left;
					left = left->m_pNext;
					--leftSize;
				}
				else if (Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(left->m_location.GetTrackDist(), right->m_location.GetTrackDist()) > 0.0f)
				{
					next = left;
					left = left->m_pNext;
					--leftSize;
				}
				else
				{
					next = right;
					right = right->m_pNext;
					--rightSize;
				}
				if (tail != 0)
				{
					tail->m_pNext = next;
				}
				else
				{
					list = next;
				}
				tail = next;
			}
			left = right;
		}
		tail->m_pNext = 0;
		if (merges <= 1)
		{
			return list;
		}
		size *= 2;
	}
}

// A new slice at the end of the cluster's slices.
NavObjectSearchSlice* NavObjectCluster::AddSlice()
{
	NavObjectSearchSlice* const slice = NavObjectSearchSlice::Allocate();
	if (slice == 0)
	{
		return 0;
	}
	if (m_pFirstSlice != 0)
	{
		if (m_pLastSlice != 0)
		{
			m_pLastSlice->m_pNext = slice;
		}
		slice->m_pPrev = m_pLastSlice;
		slice->m_pNext = 0;
		m_pLastSlice = slice;
		return slice;
	}
	m_pLastSlice = slice;
	m_pFirstSlice = slice;
	slice->m_pPrev = 0;
	slice->m_pNext = 0;
	return slice;
}

// A new slice before the given one (at the end without one).
NavObjectSearchSlice* NavObjectCluster::InsertSlice(NavObjectSearchSlice* before)
{
	NavObjectSearchSlice* const slice = NavObjectSearchSlice::Allocate();
	if (slice == 0)
	{
		return 0;
	}
	if (before != 0)
	{
		if (before->m_pPrev != 0)
		{
			before->m_pPrev->m_pNext = slice;
		}
		else
		{
			m_pFirstSlice = slice;
		}
		slice->m_pPrev = before->m_pPrev;
		slice->m_pNext = before;
		before->m_pPrev = slice;
		return slice;
	}
	if (m_pLastSlice != 0)
	{
		m_pLastSlice->m_pNext = slice;
		slice->m_pPrev = m_pLastSlice;
		slice->m_pNext = 0;
		m_pLastSlice = slice;
		return slice;
	}
	m_pLastSlice = slice;
	m_pFirstSlice = slice;
	slice->m_pPrev = 0;
	slice->m_pNext = 0;
	return slice;
}

// The route ahead of the observer: slices across the track at the observer and at each waypoint
// on its racing line up to 200 m ahead, the objects (sorted along the track) put in as slices of
// their own in order (each with its extents, which sides are blocked, and its heading when it has
// a velocity), then a search through the slices from the observer to the last one.
void NavObjectCluster::PlotRoute(float* lineOffset)
{
	const NavRacingLineTracker* const tracker = m_pTracker;
	if (tracker == 0)
	{
		return;
	}
	const NavRacingLineLocation* location = &tracker->m_location;
	if (location->m_pLine == 0)
	{
		location = &tracker->m_lastLocation;
		if (location->m_pLine == 0)
		{
			return;
		}
	}
	m_pInstances = m_pInstances != 0 ? SortInstances(m_pInstances) : 0;
	const Siff::NavData::NavRacingLine* const line = location->m_pLine;
	int index = location->m_segment;
	const float trackDist = location->GetTrackDistInMetres();
	const float lineLength = line->m_length;
	Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	if (line != 0)
	{
		NavObjectSearchSlice* const start = AddSlice();
		if (start == 0)
		{
			NavObjectSearchSlice::ms_uiAllocatedSlices = 0;
			m_pFirstSlice = 0;
			m_pLastSlice = 0;
			return;
		}
		const Siff::NavData::NavRacingLineSeg* const current = m_pTracker->GetCurrentSeg();
		if (current != 0)
		{
			start->m_type = NavObjectSearchSlice::eSliceType_Waypoint;
			start->m_centre = m_pTracker->GetWorldPos();
			start->m_flags = NavObjectSearchSlice::kSlice_Centre;
			start->m_trackDist = m_pTracker->GetTrackDist();
			start->m_edgeStart = current->m_pLink->m_farCrossSectionStart;
			start->m_edgeEnd = current->m_pLink->m_farCrossSectionEnd;
			start->m_up = current->m_pLink->m_pFrom->m_side;
			if (m_pTracker->m_navObjectInfo.m_flags & NavObjectInfo::kFlag_HasVelocity)
			{
				start->m_flags = NavObjectSearchSlice::kSlice_Centre | NavObjectSearchSlice::kSlice_HasHeading;
				start->m_heading = m_pTracker->m_navObjectInfo.m_velocity;
				Normalise3(SlVec(start->m_heading)).Store(start->m_heading);
				Cross3(SlVec(start->m_heading), SlVec(start->m_up)).Store(start->m_headingAcross);
			}
			Cross3(SlVec(current->m_pLink->m_direction), SlVec(start->m_up)).Store(start->m_across);
		}
		index = line->m_looped == 0 ? (index < static_cast<int>(line->m_count) - 1 ? index + 1 : index) : (index + 1) % static_cast<int>(line->m_count);
		const Siff::NavData::NavRacingLineSeg* segment = line->GetSegment(index);
		if (segment != 0)
		{
			float waypointDist = segment->m_pLink->m_pFrom->m_trackDist;
			float ahead = navigation->GetTrackDistToMetres(trackDist, segment->m_trackDist, lineLength);
			while (ahead > 0.0f && ahead < 200.0)
			{
				NavObjectSearchSlice* const slice = AddSlice();
				if (slice == 0)
				{
					NavObjectSearchSlice::ms_uiAllocatedSlices = 0;
					m_pFirstSlice = 0;
					m_pLastSlice = 0;
					return;
				}
				const SlVector4 position = segment->m_pLink->GetPositionOnSurface(segment->GetRacingLineAcross(lineOffset), 0);
				slice->m_trackDist = waypointDist;
				slice->m_type = NavObjectSearchSlice::eSliceType_Waypoint;
				slice->m_centre = position;
				slice->m_flags = NavObjectSearchSlice::kSlice_Centre;
				slice->m_edgeStart = segment->m_pLink->m_crossSectionStart;
				slice->m_edgeEnd = segment->m_pLink->m_crossSectionEnd;
				slice->m_up = segment->m_pLink->m_pFrom->m_side;
				index = line->m_looped == 0 ? (index < static_cast<int>(line->m_count) - 1 ? index + 1 : index) : (index + 1) % static_cast<int>(line->m_count);
				segment = line->GetSegment(index);
				waypointDist = segment->m_pLink->m_pFrom->m_trackDist;
				ahead = navigation->GetTrackDistToMetres(trackDist, segment->m_trackDist, lineLength);
				Cross3(SlVec(segment->m_pLink->m_direction), SlVec(slice->m_up)).Store(slice->m_across);
				if (index == static_cast<int>(line->m_count) - 1 && line->m_looped == 0)
				{
					break;
				}
			}
		}
	}

	NavObjectSearchSlice* slice = m_pFirstSlice;
	if (slice == 0)
	{
		return;
	}
	int objectSlices = 0;
	for (NavObjectInstance* instance = m_pInstances; instance != 0; instance = instance->m_pNext)
	{
		const float distance = instance->m_location.GetTrackDist();
		const float metres = m_pTracker->GetTrackDistToMetres(&instance->m_location);
		if (metres < 0.0f || metres > 200.0)
		{
			break;
		}
		while (navigation->GetTrackDistTo(slice->m_trackDist, distance) > 0.0f)
		{
			slice = slice->m_pNext;
			if (slice == 0)
			{
				break;
			}
		}
		if (slice == 0)
		{
			break;
		}
		NavObjectSearchSlice* const object = InsertSlice(slice);
		if (object == 0)
		{
			break;
		}
		object->m_pInstance = instance;
		object->m_left = instance->m_acrossCombinedPlus;
		object->m_right = instance->m_acrossCombinedMinus;
		++objectSlices;
		object->m_up = (instance->m_location.m_pLine != 0 ? instance->m_location.m_pLine->m_pSegments[instance->m_location.m_segment].m_pLink->m_pFrom : 0)->m_side;
		object->m_below = instance->m_upRadiusMinus;
		object->m_above = instance->m_upRadiusPlus;
		if ((instance->m_pTracker->m_navObjectInfo.m_flags & NavObjectInfo::kLevel_Mask) == 4)
		{
			(SlVec(object->m_right) + SlVec(object->m_left)).Store(object->m_centre);
			object->m_type = NavObjectSearchSlice::eSliceType_PassThrough;
			(SlVec::Splat(0.5f) * SlVec(object->m_centre)).Store(object->m_centre);
			object->m_flags = NavObjectSearchSlice::kSlice_Left | NavObjectSearchSlice::kSlice_Centre | NavObjectSearchSlice::kSlice_Right;
		}
		else
		{
			object->m_type = NavObjectSearchSlice::eSliceType_GoRound;
			object->m_flags = NavObjectSearchSlice::kSlice_Left | NavObjectSearchSlice::kSlice_Right;
			if (m_searchMode != 0)
			{
				object->m_flags = NavObjectSearchSlice::kSlice_Left | NavObjectSearchSlice::kSlice_Right | NavObjectSearchSlice::kSlice_Above | NavObjectSearchSlice::kSlice_Below;
			}
			if (metres < 100.0)
			{
				if (instance->m_pTracker->m_location.m_across > m_pTracker->m_location.m_across)
				{
					object->m_flags |= NavObjectSearchSlice::kSlice_AvoidRight;
				}
				else
				{
					object->m_flags |= NavObjectSearchSlice::kSlice_AvoidLeft;
				}
			}
		}
		if (instance->m_edgeFlags & NavObjectInstance::kEdge_Left)
		{
			object->m_flags |= NavObjectSearchSlice::kSlice_AvoidLeft;
		}
		if (instance->m_edgeFlags & NavObjectInstance::kEdge_Right)
		{
			object->m_flags |= NavObjectSearchSlice::kSlice_AvoidRight;
		}
		if (instance->m_edgeFlags & NavObjectInstance::kEdge_Above)
		{
			object->m_flags |= NavObjectSearchSlice::kSlice_AvoidAbove;
		}
		if (instance->m_edgeFlags & NavObjectInstance::kEdge_Below)
		{
			object->m_flags |= NavObjectSearchSlice::kSlice_AvoidBelow;
		}
		object->m_trackDist = distance;
		if (instance->m_pTracker->m_navObjectInfo.m_flags & NavObjectInfo::kFlag_HasVelocity)
		{
			object->m_flags |= NavObjectSearchSlice::kSlice_HasHeading;
			object->m_heading = instance->m_pTracker->m_navObjectInfo.m_velocity;
			Normalise3(SlVec(object->m_heading)).Store(object->m_heading);
			Cross3(SlVec(object->m_heading), SlVec(object->m_up)).Store(object->m_headingAcross);
		}
		Normalise3(SlVec(object->m_right) - SlVec(object->m_left)).Store(object->m_across);
		slice = object->m_pNext;
	}

	NavObjectSearch search;
	search.m_searchMode = m_searchMode;
	search.m_start = m_pTracker->GetWorldPos();
	search.m_goal = m_pLastSlice->GetPosition();
	search.GenerateRoute(&m_route, m_pFirstSlice, m_pLastSlice, objectSlices);
	NavObjectSearchSlice::ms_uiAllocatedSlices = 0;
	m_pFirstSlice = 0;
	m_pLastSlice = 0;
}

void NavObjectSearchSlice::Clear()
{
	SlVec(g_SlVector4_Zero).Store(m_left);
	SlVec(g_SlVector4_Zero).Store(m_centre);
	SlVec(g_SlVector4_Zero).Store(m_right);
	SlVec(g_SlVector4_Zero).Store(m_across);
	SlVec(g_SlVector4_Zero).Store(m_edgeStart);
	m_trackDist = 0.0f;
	SlVec(g_SlVector4_Zero).Store(m_edgeEnd);
	m_type = eSliceType_None;
	m_flags = 0;
	m_pInstance = 0;
	m_pPrev = 0;
	m_pNext = 0;
}

// Where a route through the slice goes: its centre (flag 2), between its two sides (flags 1 and
// 4), the one side it has, else the origin.
SlSimdMath::SlVector4 NavObjectSearchSlice::GetPosition() const
{
	const unsigned int flags = m_flags;
	if (flags & kSlice_Centre)
	{
		return SlVec(m_centre);
	}
	if ((flags & kSlice_Left) && (flags & kSlice_Right))
	{
		return (SlVec(m_right) + SlVec(m_left)) * SlVec::Splat(0.5f);
	}
	if (flags & kSlice_Left)
	{
		return SlVec(m_left);
	}
	if (flags & kSlice_Right)
	{
		return SlVec(m_right);
	}
	return SlVec(g_SlVector4_Zero);
}

// The point of the node's slice the node's choice goes through (left, centre, right, above,
// below).
SlSimdMath::SlVector4 NavObjectSearchNode::GetPosition() const
{
	switch (m_choice)
	{
	case NavChoice_Left:
		return SlVec(m_pSlice->m_left);
	case NavChoice_Centre:
		return SlVec(m_pSlice->m_centre);
	case NavChoice_Right:
		return SlVec(m_pSlice->m_right);
	case NavChoice_Above:
		return SlVec(m_pSlice->m_above);
	case NavChoice_Below:
		return SlVec(m_pSlice->m_below);
	default:
		return SlVec(g_SlVector4_Zero);
	}
}

// A search node starts cleared.
NavObjectSearchNode::NavObjectSearchNode()
{
	Clear();
}

void NavObjectSearchNode::Clear()
{
	m_costToGoal = 0.0f;
	m_costSoFar = 0.0f;
	m_totalCost = 0.0f;
	m_pParent = 0;
	m_pSlice = 0;
	m_choice = NavChoice_None;
	m_validationPass = 0;
	m_pPrev = 0;
	m_pNext = 0;
}

// The next free search node of the pool (cleared), none when all 256 are used.
NavObjectSearchNode* NavObjectSearchNode::Allocate()
{
	if (ms_uiAllocatedNodes >= 256)
	{
		return 0;
	}
	NavObjectSearchNode* const node = &NavObjectSearchNode::ms_aPool[ms_uiAllocatedNodes];
	++ms_uiAllocatedNodes;
	ms_uiAllocatedNodesMax = std::max(ms_uiAllocatedNodes, ms_uiAllocatedNodesMax);
	node->Clear();
	return node;
}

// The node in cost order (before the first one that costs more).
void NavObjectSearchOpenQueue::Push(NavObjectSearchNode* node)
{
	NavObjectSearchNode* const head = m_pHead;
	if (head == 0)
	{
		m_pHead = node;
		node->m_pPrev = 0;
		node->m_pNext = 0;
		return;
	}
	NavObjectSearchNode* last;
	for (NavObjectSearchNode* other = head; other != 0; other = other->m_pNext)
	{
		if (other->m_totalCost > node->m_totalCost)
		{
			if (other == head)
			{
				node->m_pPrev = 0;
				node->m_pNext = other;
				other->m_pPrev = node;
				m_pHead = node;
				return;
			}
			node->m_pPrev = other->m_pPrev;
			node->m_pNext = other;
			other->m_pPrev->m_pNext = node;
			other->m_pPrev = node;
			return;
		}
		last = other;
	}
	last->m_pNext = node;
	node->m_pNext = 0;
	node->m_pPrev = last;
}

// A route node starts cleared.
NavObjectRouteNode::NavObjectRouteNode()
{
	Clear();
}

void NavObjectRouteNode::Clear()
{
	SlVec(cZero).Store(m_position);
	SlVec(g_SlVector4_Zero).Store(m_across);
	m_trackDist = 0.0f;
	m_type = eRouteNodeType_None;
	m_pNext = 0;
	m_pNextFree = 0;
}

// Chains the static route nodes into the free list once.
void NavObjectRouteNode::Init()
{
	if (ms_bInitalised != 0)
	{
		return;
	}
	NavObjectRouteNode* previous = ms_pFree;
	for (int i = 0; i < 1024; ++i)
	{
		ms_aRouteNodes[i].m_pNextFree = previous;
		previous = &ms_aRouteNodes[i];
	}
	ms_pFree = previous;
	ms_bInitalised = 1;
}

// A route node from the free list (cleared), none when they are all used.
NavObjectRouteNode* NavObjectRouteNode::Allocate()
{
	Init();
	NavObjectRouteNode* const node = ms_pFree;
	if (node == 0)
	{
		return 0;
	}
	SlVec(g_SlVector4_Zero).Store(node->m_position);
	node->m_trackDist = 0.0f;
	SlVec(g_SlVector4_Zero).Store(node->m_across);
	node->m_type = eRouteNodeType_None;
	node->m_pNext = 0;
	NavObjectRouteNode* const next = node->m_pNextFree;
	node->m_pNextFree = 0;
	++ms_iAllocated;
	ms_pFree = next;
	ms_iAllocatedMax = std::max(ms_iAllocated, ms_iAllocatedMax);
	return node;
}

// A node at the end of the route (its length grows by the step to it).
void NavObjectRoute::Append(NavObjectRouteNode::eRouteNodeType type, const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& across, float trackDist)
{
	NavObjectRouteNode* end = m_pFirst;
	while (end != 0 && end->m_pNext != 0)
	{
		end = end->m_pNext;
	}
	NavObjectRouteNode* const node = NavObjectRouteNode::Allocate();
	if (node == 0)  // not in the original: the test
	{
		return;
	}
	++m_numNodes;
	node->m_position = position;
	node->m_across = across;
	node->m_trackDist = trackDist;
	node->m_type = type;
	node->m_pNext = 0;
	if (m_pLast != 0)
	{
		m_length = m_length + Sqrt(LengthSq3(SlVec(position) - SlVec(m_pLast->m_position))).X();
		m_pLast->m_pNext = node;
		m_pLast = node;
		return;
	}
	m_pFirst = node;
	m_pLast = node;
}

// A node at the start of the route (its length grows by the step from it).
void NavObjectRoute::Add(NavObjectRouteNode::eRouteNodeType type, const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& across, float trackDist)
{
	NavObjectRouteNode* const node = NavObjectRouteNode::Allocate();
	if (node == 0)  // not in the original: the test
	{
		return;
	}
	++m_numNodes;
	node->m_position = position;
	node->m_across = across;
	node->m_trackDist = trackDist;
	node->m_type = type;
	if (m_pFirst != 0)
	{
		m_length = m_length + Sqrt(LengthSq3(SlVec(position) - SlVec(m_pFirst->m_position))).X();
		node->m_pNext = m_pFirst;
		m_pFirst = node;
		return;
	}
	node->m_pNext = 0;
	m_pLast = node;
	m_pFirst = node;
}

// The point on the route at a track distance (and the direction across the route there): the
// first node at or beyond it, or a point between the two nodes around it, or the last node.
void NavObjectRoute::GetPointAtTrackDist(SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& position, float trackDist,
	SlSimdMath::SlVector4* direction) const
{
	using namespace SlSimdMath;
	const NavObjectRouteNode* const first = m_pFirst;
	if (first == 0)  // not in the original: a route without nodes leads nowhere
	{
		if (direction != 0)
		{
			*direction = g_SlVector4_Zero;
		}
		target = position;
		return;
	}
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	const NavObjectRouteNode* node = first;
	while (node != 0)
	{
		const NavObjectRouteNode* const next = node->m_pNext;
		if (next == 0)
		{
			break;
		}
		const float before = navigation->GetTrackDistTo(node->m_trackDist, trackDist);
		const float after = navigation->GetTrackDistTo(trackDist, next->m_trackDist);
		if (before < 0.0f)
		{
			if (direction != 0)
			{
				*direction = node->m_across;
			}
			target = node->m_position;
			return;
		}
		if (before >= 0.0f && after >= 0.0f)
		{
			const SlVec t = SlVec::Splat(before / (after + before));
			const SlVec at = (SlVec(next->m_position) - node->m_position) * t + node->m_position;
			if (direction != 0)
			{
				const SlVec toNext = SlVec(next->m_across) * t;
				const SlVec toPoint = SlVec::Splat(1.0f) - t;
				toPoint.Store(*direction);
				(SlVec(node->m_across) * toPoint + toNext).Store(*direction);
			}
			// the target's alignment with the first node's direction is worked out and not used
			const float unused = Dot3(Normalise3(at - position), SlVec(first->m_across)).X();
			at.Store(target);
			return;
		}
		node = next;
	}
	if (direction != 0)
	{
		*direction = m_pLast->m_across;
	}
	const SlVec end(m_pLast->m_position);
	const float unused = Dot3(Normalise3(end - position), SlVec(first->m_across)).X();
	end.Store(target);
}

SlSimdMath::SlVector4& NavObjectRoute::GetSteeringTargetUsingMeters(SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& position, float meters,
	SlSimdMath::SlVector4* direction, unsigned int* canBoost) const
{
	using namespace SlSimdMath;
	if (canBoost != 0)
	{
		*canBoost = 1;
	}
	const NavObjectRouteNode* node = m_pFirst;
	if (node == 0)  // not in the original, as in GetPointAtTrackDist
	{
		if (direction != 0)
		{
			*direction = g_SlVector4_Zero;
		}
		target = position;
		return target;
	}
	const SlVector4& firstAcross = node->m_across;
	while (node != 0 && node->m_pNext != 0)
	{
		switch (node->m_type)
		{
		case NavObjectRouteNode::eRouteNodeType_ObjectCentre:
			if (canBoost != 0)
			{
				*canBoost = 0;
			}
			break;
		case NavObjectRouteNode::eRouteNodeType_ObjectLeft:
			if (canBoost != 0)
			{
				*canBoost = 0;
			}
			break;
		case NavObjectRouteNode::eRouteNodeType_ObjectRight:
			if (canBoost != 0)
			{
				*canBoost = 0;
			}
			break;
		}
		const NavObjectRouteNode* const next = node->m_pNext;
		const SlVec d = SlVec(next->m_position) - node->m_position;
		const float length = Sqrt(Dot3(d, d)).X();
		meters = meters - length;
		if (meters < 0.0f)
		{
			const float t = fabsf(meters) / length;
			const SlVec at = Normalise3(d) * SlVec::Splat(meters) + next->m_position;
			if (direction != 0)
			{
				const SlVec toNext = SlVec::Splat(t) * next->m_across;
				const SlVec toPoint = SlVec::Splat(1.0f) - SlVec::Splat(t);
				toPoint.Store(*direction);
				(SlVec(node->m_across) * toPoint + toNext).Store(*direction);
			}
			at.Store(target);
			return target;
		}
		node = next;
	}
	const NavObjectRouteNode* const last = m_pLast;
	if (direction != 0)
	{
		*direction = last->m_across;
	}
	// the last node's alignment with the first node's direction is worked out and not used
	const SlVec end(m_pLast->m_position);
	const float unused = Dot3(Normalise3(end - position), SlVec(firstAcross)).X();
	end.Store(target);
	return target;
}

// The node taken next: the cheapest one, out of the queue.
inline NavObjectSearchNode* NavObjectSearchOpenQueue::Pop()
{
	NavObjectSearchNode* const node = m_pHead;
	if (node == 0)
	{
		return 0;
	}
	m_pHead = node->m_pNext;
	if (m_pHead != 0)
	{
		m_pHead->m_pPrev = 0;
	}
	node->m_pNext = 0;
	return node;
}

// The queued node going through a slice with a choice, if any.
inline NavObjectSearchNode* NavObjectSearchOpenQueue::Find(NavObjectSearchSlice* slice, NavObjectSearchNode::NavChoice choice) const
{
	for (NavObjectSearchNode* node = m_pHead; node != 0; node = node->m_pNext)
	{
		if (node->m_pSlice == slice && node->m_choice == choice)
		{
			return node;
		}
	}
	return 0;
}

inline void NavObjectSearchOpenQueue::RemoveNoDelete(NavObjectSearchNode* node)
{
	if (node->m_pPrev != 0)
	{
		node->m_pPrev->m_pNext = node->m_pNext;
	}
	else
	{
		m_pHead = node->m_pNext;
	}
	if (node->m_pNext != 0)
	{
		node->m_pNext->m_pPrev = node->m_pPrev;
	}
	node->m_pPrev = 0;
	node->m_pNext = 0;
}

inline void NavObjectSearchClosedList::Add(NavObjectSearchNode* node)
{
	node->m_pPrev = 0;
	node->m_pNext = m_pHead;
	if (m_pHead != 0)
	{
		m_pHead->m_pPrev = node;
	}
	m_pHead = node;
}

// The searched node going through a slice with a choice, if any.
inline NavObjectSearchNode* NavObjectSearchClosedList::Find(NavObjectSearchSlice* slice, NavObjectSearchNode::NavChoice choice) const
{
	for (NavObjectSearchNode* node = m_pHead; node != 0; node = node->m_pNext)
	{
		if (node->m_pSlice == slice && node->m_choice == choice)
		{
			return node;
		}
	}
	return 0;
}

inline void NavObjectSearchClosedList::RemoveNoDelete(NavObjectSearchNode* node)
{
	if (node->m_pPrev != 0)
	{
		node->m_pPrev->m_pNext = node->m_pNext;
	}
	else
	{
		m_pHead = node->m_pNext;
	}
	if (node->m_pNext != 0)
	{
		node->m_pNext->m_pPrev = node->m_pPrev;
	}
	node->m_pPrev = 0;
	node->m_pNext = 0;
}

// Every search node back to the pool.
inline void NavObjectSearchNode::FreeAll()
{
	ms_uiAllocatedNodes = 0;
}

// The kind of route node the node gives: by its slice, and for an object by the side taken.
inline NavObjectRouteNode::eRouteNodeType NavObjectSearchNode::GetRouteNodeType() const
{
	switch (m_pSlice->m_type)
	{
	case NavObjectSearchSlice::eSliceType_None:
		return NavObjectRouteNode::eRouteNodeType_None;
	case NavObjectSearchSlice::eSliceType_PassThrough:
		return NavObjectRouteNode::eRouteNodeType_ObjectCentre;
	case NavObjectSearchSlice::eSliceType_GoRound:
		if (m_choice == NavChoice_Left)
		{
			return NavObjectRouteNode::eRouteNodeType_ObjectLeft;
		}
		if (m_choice == NavChoice_Right)
		{
			return NavObjectRouteNode::eRouteNodeType_ObjectRight;
		}
		if (m_choice == NavChoice_Above)
		{
			return NavObjectRouteNode::eRouteNodeType_ObjectAbove;
		}
		if (m_choice == NavChoice_Below)
		{
			return NavObjectRouteNode::eRouteNodeType_ObjectBelow;
		}
		return NavObjectRouteNode::eRouteNodeType_Line;
	default:
		return NavObjectRouteNode::eRouteNodeType_Line;
	}
}

// Marks the node and the nodes it came from with a new validation pass.
inline void NavObjectSearchNode::ValidateParents()
{
	const int pass = ++ms_iNextValidationPass;
	m_validationPass = pass;
	for (NavObjectSearchNode* node = m_pParent; node != 0; node = node->m_pParent)
	{
		node->m_validationPass = pass;
	}
}

// The search starts through the first slice: its centre, or for an object each side (and above
// and below it when searching in 3D).
void NavObjectSearch::AddStartingSearchNodes(NavObjectSearchSlice* slice)
{
	NavObjectSearchNode* node;  // (the tests for no node left, here and in AddSucessor, are not in the original)
	switch (slice->m_type)
	{
	case NavObjectSearchSlice::eSliceType_PassThrough:
		node = NavObjectSearchNode::Allocate();
		if (node == 0)
		{
			return;
		}
		node->m_pSlice = slice;
		node->m_choice = NavObjectSearchNode::NavChoice_Centre;
		node->m_costSoFar = (SlVec(m_start) - slice->m_centre).Length3();
		node->m_costToGoal = (SlVec(m_goal) - slice->m_centre).Length3();
		node->m_pParent = 0;
		node->m_totalCost = node->m_costSoFar + node->m_costToGoal;
		m_openQueue.Push(node);
		break;
	case NavObjectSearchSlice::eSliceType_GoRound:
		node = NavObjectSearchNode::Allocate();
		if (node == 0)
		{
			return;
		}
		node->m_pSlice = slice;
		node->m_choice = NavObjectSearchNode::NavChoice_Left;
		node->m_costSoFar = (SlVec(m_start) - slice->m_left).Length3();
		node->m_costToGoal = (SlVec(m_goal) - slice->m_left).Length3();
		node->m_pParent = 0;
		node->m_totalCost = node->m_costSoFar + node->m_costToGoal;
		m_openQueue.Push(node);
		node = NavObjectSearchNode::Allocate();
		if (node == 0)
		{
			return;
		}
		node->m_pSlice = slice;
		node->m_choice = NavObjectSearchNode::NavChoice_Right;
		node->m_costSoFar = (SlVec(m_start) - slice->m_right).Length3();
		node->m_costToGoal = (SlVec(m_goal) - slice->m_right).Length3();
		node->m_pParent = 0;
		node->m_totalCost = node->m_costSoFar + node->m_costToGoal;
		m_openQueue.Push(node);
		if (m_searchMode != 0)
		{
			node = NavObjectSearchNode::Allocate();
			if (node == 0)
			{
				return;
			}
			node->m_pSlice = slice;
			node->m_choice = NavObjectSearchNode::NavChoice_Above;
			node->m_costSoFar = (SlVec(m_start) - slice->m_above).Length3();
			node->m_costToGoal = (SlVec(m_goal) - slice->m_above).Length3();
			node->m_pParent = 0;
			node->m_totalCost = node->m_costSoFar + node->m_costToGoal;
			m_openQueue.Push(node);
			node = NavObjectSearchNode::Allocate();
			if (node == 0)
			{
				return;
			}
			node->m_pSlice = slice;
			node->m_choice = NavObjectSearchNode::NavChoice_Below;
			node->m_costSoFar = (SlVec(m_start) - slice->m_below).Length3();
			node->m_costToGoal = (SlVec(m_goal) - slice->m_below).Length3();
			node->m_pParent = 0;
			node->m_totalCost = node->m_costSoFar + node->m_costToGoal;
			m_openQueue.Push(node);
		}
		break;
	case NavObjectSearchSlice::eSliceType_Waypoint:
		node = NavObjectSearchNode::Allocate();
		if (node == 0)
		{
			return;
		}
		node->m_pSlice = slice;
		node->m_choice = NavObjectSearchNode::NavChoice_Centre;
		node->m_costSoFar = (SlVec(m_start) - slice->m_centre).Length3();
		node->m_costToGoal = (SlVec(m_goal) - slice->m_centre).Length3();
		node->m_pParent = 0;
		node->m_totalCost = node->m_costSoFar + node->m_costToGoal;
		m_openQueue.Push(node);
		break;
	}
}

// The route through the slices: with no objects among them, straight through their centres;
// otherwise the cheapest path found from the first slice to the goal once it is within 80 m and
// in sight, or (none found) through the waypoint slices.
void NavObjectSearch::GenerateRoute(NavObjectRoute* route, NavObjectSearchSlice* first, NavObjectSearchSlice* goal, int objects)
{
	route->Clear();
	if (objects == 0)
	{
		for (NavObjectSearchSlice* slice = first; slice != 0; slice = slice->m_pNext)
		{
			route->Append(NavObjectRouteNode::eRouteNodeType_Line, slice->m_centre, slice->m_across, slice->m_trackDist);
		}
		route->m_complete = 1;
		NavObjectSearchNode::FreeAll();
		return;
	}
	AddStartingSearchNodes(first);
	while (m_openQueue.m_pHead != 0)
	{
		NavObjectSearchNode* node = m_openQueue.Pop();
		if (Siff::NavData::Navigation::s_pNavigation->GetTrackDistTo(node->m_pSlice->m_trackDist, goal->m_trackDist) < 80.0f &&
			IsVisible(node, goal, goal->GetPosition()))
		{
			route->Add(NavObjectRouteNode::eRouteNodeType_Line, m_goal, goal->m_across, goal->m_trackDist);
			for (; node != 0; node = node->m_pParent)
			{
				route->Add(node->GetRouteNodeType(), node->GetPosition(), node->m_pSlice->m_across, node->m_pSlice->m_trackDist);
			}
			route->m_complete = 1;
			NavObjectSearchNode::FreeAll();
			return;
		}
		AddSucessorNodes(node);
	}
	for (NavObjectSearchSlice* slice = first; slice != 0; slice = slice->m_pNext)
	{
		if (slice->m_type == NavObjectSearchSlice::eSliceType_Waypoint)
		{
			route->Append(NavObjectRouteNode::eRouteNodeType_Line, slice->m_centre, slice->m_across, slice->m_trackDist);
		}
	}
	route->m_complete = 0;
	NavObjectSearchNode::FreeAll();
}

// Whether a point of a later slice can be reached from the node in a straight line: no waypoint
// slice in between has both its edges on one side of the line, and no object slice in between
// spans it.
int NavObjectSearch::IsVisible(NavObjectSearchNode* node, NavObjectSearchSlice* slice, const SlSimdMath::SlVector4& position) const
{
	const NavObjectSearchSlice* const from = node->m_pSlice;
	const float along = Dot3(Normalise3(SlVec(position) - node->GetPosition()), SlVec(from->m_across)).X();
	for (const NavObjectSearchSlice* other = from->m_pNext; other != 0; other = other->m_pNext)
	{
		if (other == slice)
		{
			return 1;
		}
		switch (other->m_type)
		{
		case NavObjectSearchSlice::eSliceType_GoRound:
		{
			const float left = Dot3(Normalise3(SlVec(other->m_left) - node->GetPosition()), SlVec(from->m_across)).X();
			const float right = Dot3(Normalise3(SlVec(other->m_right) - node->GetPosition()), SlVec(from->m_across)).X();
			if (left < along && right > along)
			{
				return 0;
			}
			break;
		}
		case NavObjectSearchSlice::eSliceType_Waypoint:
		{
			const float start = Dot3(Normalise3(SlVec(other->m_edgeStart) - node->GetPosition()), SlVec(from->m_across)).X();
			const float end = Dot3(Normalise3(SlVec(other->m_edgeEnd) - node->GetPosition()), SlVec(from->m_across)).X();
			if (start > along || end < along)
			{
				return 0;
			}
			break;
		}
		}
	}
	return 1;
}

// Tries each way on from the node through the later slices: the centre of a car (type 1) or
// waypoint slice, each side of an object (and above and below it in 3D). Objects and cars more
// than 50 m on are only tried while no waypoint has been reached; past the last waypoint taken
// the search stops at the last slice. The node is then searched.
void NavObjectSearch::AddSucessorNodes(NavObjectSearchNode* node)
{
	NavObjectSearchSlice* slice = node->m_pSlice->m_pNext;
	const Siff::NavData::Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
	const NavObjectSearchSlice::eSliceType type = node->m_pSlice->m_type;
	if (type > NavObjectSearchSlice::eSliceType_None)
	{
		if (type <= NavObjectSearchSlice::eSliceType_GoRound)
		{
			int waypoint = 0;
			int added = 0;
			for (; slice != 0; slice = slice->m_pNext)
			{
				const float distance = navigation->GetTrackDistTo(node->m_pSlice->m_trackDist, slice->m_trackDist);
				int last = 0;
				if (slice->m_pNext == 0)
				{
					if (added)
					{
						break;
					}
					last = 1;
				}
				int result;
				switch (slice->m_type)
				{
				case NavObjectSearchSlice::eSliceType_PassThrough:
					if (waypoint && !(distance < 50.0))
					{
						continue;
					}
					result = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Centre, slice->m_centre);
					break;
				case NavObjectSearchSlice::eSliceType_GoRound:
					if (waypoint && !(distance < 50.0))
					{
						continue;
					}
					added = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Left, slice->m_left) || added;
					added = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Right, slice->m_right) || added;
					if (m_searchMode == 0)
					{
						continue;
					}
					added = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Above, slice->m_above) || added;
					result = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Below, slice->m_below);
					break;
				case NavObjectSearchSlice::eSliceType_Waypoint:
					if (!last && (waypoint || !(distance > 15.0)))
					{
						continue;
					}
					result = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Centre, slice->m_centre);
					waypoint = result;
					break;
				default:
					continue;
				}
				added = result || added;
			}
		}
		else if (type == NavObjectSearchSlice::eSliceType_Waypoint)
		{
			int waypoint = 0;
			int added = 0;
			for (; slice != 0; slice = slice->m_pNext)
			{
				const float distance = navigation->GetTrackDistTo(node->m_pSlice->m_trackDist, slice->m_trackDist);
				int last = 0;
				if (slice->m_pNext == 0)
				{
					if (added)
					{
						break;
					}
					last = 1;
				}
				int result;
				switch (slice->m_type)
				{
				case NavObjectSearchSlice::eSliceType_PassThrough:
					if (waypoint && !(distance < 50.0))
					{
						continue;
					}
					result = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Centre, slice->m_centre);
					break;
				case NavObjectSearchSlice::eSliceType_GoRound:
					if (waypoint && !(distance < 50.0))
					{
						continue;
					}
					added = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Left, slice->m_left) || added;
					added = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Right, slice->m_right) || added;
					if (m_searchMode == 0)
					{
						continue;
					}
					added = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Above, slice->m_above) || added;
					result = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Below, slice->m_below);
					break;
				case NavObjectSearchSlice::eSliceType_Waypoint:
					if (waypoint && slice->m_pPrev != 0 && !last)
					{
						continue;
					}
					result = AddSucessor(node, slice, NavObjectSearchNode::NavChoice_Centre, slice->m_centre);
					if (result && slice->m_pPrev != 0)
					{
						waypoint = 1;
					}
					break;
				default:
					continue;
				}
				added = result || added;
			}
		}
	}
	m_closedList.Add(node);
}

// A way on from the node through a point of a later slice, when it is in sight: costed by the
// distance, how far it turns from the node's heading (and its side of an object, against the
// sides blocked), and the slice's object priority. A cheaper way to the same point already found
// is kept; a dearer one is replaced.
int NavObjectSearch::AddSucessor(NavObjectSearchNode* node, NavObjectSearchSlice* slice, NavObjectSearchNode::NavChoice choice, const SlSimdMath::SlVector4& position)
{
	if (node == 0 || !IsVisible(node, slice, position))  // (the original tested the node last)
	{
		return 0;
	}
	float cost = 0.0f;
	if (node->m_pParent != 0 || (node->m_pSlice->m_flags & NavObjectSearchSlice::kSlice_HasHeading))
	{
		const NavObjectSearchSlice* const from = node->m_pSlice;
		const unsigned int flags = from->m_flags;
		SlVec heading;
		if (flags & NavObjectSearchSlice::kSlice_HasHeading)
		{
			heading = SlVec(from->m_heading);
		}
		else
		{
			heading = SlVec(node->GetPosition()) - SlVec(node->m_pParent->GetPosition());
		}
		const SlVec direction = SlVec(position) - SlVec(node->GetPosition());
		heading = (MoveMask(CmpLe(AndNot(SignMask(), heading - SlVec(g_SlVector4_Zero)), SlVec(cEpsilon))) & 7) == 7 ? SlVec(g_SlVector4_XAxis) : Normalise3(heading);
		const SlVec toPoint = (MoveMask(CmpLe(AndNot(SignMask(), direction - SlVec(g_SlVector4_Zero)), SlVec(cEpsilon))) & 7) == 7
			? SlVec(g_SlVector4_XAxis) : Normalise3(direction);
		const NavObjectSearchNode* const parent = node->m_pParent;
		const SlVec across = (flags & NavObjectSearchSlice::kSlice_HasHeading) ? SlVec(from->m_headingAcross) : SlVec(parent->m_pSlice->m_across);
		const float side = Dot3(across, toPoint).X();
		const NavObjectSearchNode::NavChoice nodeChoice = node->m_choice;
		if (nodeChoice == NavObjectSearchNode::NavChoice_Left && (flags & NavObjectSearchSlice::kSlice_AvoidLeft))
		{
			cost += 50.0;
		}
		if (nodeChoice == NavObjectSearchNode::NavChoice_Right && (flags & NavObjectSearchSlice::kSlice_AvoidRight))
		{
			cost += 50.0;
		}
		if (nodeChoice == NavObjectSearchNode::NavChoice_Above && (flags & NavObjectSearchSlice::kSlice_AvoidAbove))
		{
			cost += 50.0;
		}
		if (nodeChoice == NavObjectSearchNode::NavChoice_Below && (flags & NavObjectSearchSlice::kSlice_AvoidBelow))
		{
			cost += 50.0;
		}
		if (from->m_type != NavObjectSearchSlice::eSliceType_Waypoint || slice->m_type != NavObjectSearchSlice::eSliceType_Waypoint)
		{
			cost += fabsf(side) * 100.0f;
			if (0.0f > Dot3(toPoint, heading).X())
			{
				cost += 20.0;
			}
		}
		if (parent != 0 && parent->m_pSlice != 0 && from->m_type == NavObjectSearchSlice::eSliceType_GoRound)
		{
			switch (nodeChoice)
			{
			case NavObjectSearchNode::NavChoice_Left:
				cost = static_cast<float>(cost + (Dot3(SlVec(from->m_across), heading).X() > Dot3(toPoint, SlVec(from->m_across)).X() ? 150.0 : 50.0));
				break;
			case NavObjectSearchNode::NavChoice_Right:
				cost = static_cast<float>(cost + (Dot3(SlVec(from->m_across), heading).X() < Dot3(toPoint, SlVec(from->m_across)).X() ? 150.0 : 50.0));
				break;
			case NavObjectSearchNode::NavChoice_Above:
				cost = static_cast<float>(cost + (Dot3(SlVec(from->m_up), heading).X() < Dot3(toPoint, SlVec(from->m_up)).X() ? 15.0 : 5.0));
				break;
			case NavObjectSearchNode::NavChoice_Below:
				cost = static_cast<float>(cost + (Dot3(SlVec(from->m_up), heading).X() > Dot3(toPoint, SlVec(from->m_up)).X() ? 15.0 : 5.0));
				break;
			}
		}
	}
	cost = node->m_costSoFar + cost + (SlVec(position) - SlVec(node->GetPosition())).Length3();
	if (slice->m_pInstance != 0)
	{
		cost += slice->m_pInstance->m_pTracker->m_navObjectInfo.m_priority;
	}
	NavObjectSearchNode* const closed = m_closedList.Find(slice, choice);
	if (closed != 0 && closed->m_costSoFar <= cost)
	{
		return 1;
	}
	NavObjectSearchNode* successor = m_openQueue.Find(slice, choice);
	if (successor != 0)
	{
		if (successor->m_costSoFar <= cost)
		{
			return 1;
		}
		m_openQueue.RemoveNoDelete(successor);
	}
	else if (closed != 0)
	{
		m_closedList.RemoveNoDelete(closed);
		successor = closed;
	}
	else
	{
		successor = NavObjectSearchNode::Allocate();
		if (successor == 0)
		{
			return 0;
		}
	}
	successor->m_costSoFar = cost;
	successor->m_costToGoal = Sqrt(LengthSq3(SlVec(m_goal) - SlVec(position))).X();
	successor->m_totalCost = cost + successor->m_costToGoal;
	successor->m_pSlice = slice;
	successor->m_pParent = node;
	successor->m_choice = choice;
	successor->ValidateParents();
	m_openQueue.Push(successor);
	return 1;
}
