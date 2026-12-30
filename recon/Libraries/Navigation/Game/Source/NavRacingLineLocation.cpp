#include "SlMemory/Common/SlMemory.h"
#include "NavObjectCluster.h"
#include "NavObjectInstance.h"
#include "NavRacingLineLocation.h"
#include "SeCore/Common/SeClockManager.h"
#include "SeCore/Common/SeTickRate.h"
#include "NavRacingLineTracker.h"
#include "NavSpatialGroup.h"
#include "Navigation.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "CheckForBestParams.h"
#include "Libraries/Navigation/Common/Source/Line3.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Navigation/Common/Source/SplineCatmullRom.h"
#include <math.h>
#include <string.h>
#include <algorithm>
#include <float.h>

namespace
{
	typedef Siff::NavData::NavRacingLine Line;
	typedef Siff::NavData::NavRacingLineSeg Seg;
	typedef Siff::NavData::NavWaypointLink Link;
	typedef Siff::NavData::NavWaypoint Waypoint;

	const unsigned int kWaypointFlag_NoRespot = 2;

	const int kMaxUnlimitedSearches = 99999;

	// the distance on to the target line's segment where the two lines meet: the line's distance
	// there (past the end of a lap when it wrapped) from the start distance, plus the distance
	// already walked, taken from the target segment's distance (wrapped by the line's length)
	float DistanceToJoin(const Line* line, const Siff::NavData::NavRacingLineRef* lineRef, const Line* target,
		const Siff::NavData::NavRacingLineRef* targetRef, float start, float distance)
	{
		float reached = line->GetSegment(lineRef->m_segment)->m_trackDist;
		if (reached < start)
		{
			reached = line->m_length + reached;
		}
		const float travelled = reached - start;
		float result = target->GetSegment(targetRef->m_segment)->m_trackDist - (travelled + distance);
		if (result < 0.0f)
		{
			result = result + line->m_length;
		}
		return result;
	}

	// the segment after "index" (wrapping on a looped line, clamped otherwise)
	int NextSegment(const Line* line, int index)
	{
		if (line->m_looped == 0)
		{
			return index >= static_cast<int>(line->m_count) - 1 ? index : index + 1;
		}
		return (index + 1) % static_cast<int>(line->m_count);
	}

	int PreviousSegment(const Line* line, int index)
	{
		if (line->m_looped == 0)
		{
			return index < 1 ? 0 : index - 1;
		}
		return (static_cast<int>(line->m_count) - 1 + index) % static_cast<int>(line->m_count);
	}
}

int g_NavRacingLineLocation_ClusterPass = 1;  // 0x00BBF888
int NavRacingLineLocation::ms_iBigSearchRequests;  // 0x00E9AA1C
int NavRacingLineLocation::ms_iBigSearchRequestMax;  // 0x00E9AA20
int NavRacingLineLocation::ms_iBigSearchRequestRecentPeak;  // 0x00E9AA24

NavRacingLineLocation::NavRacingLineLocation()
{
	m_cachedHeight = 0;
	Clear();
}

void NavRacingLineLocation::Clear()
{
	m_across = 0.0f;
	m_along = 0.0f;
	m_position = g_SlVector4_Zero;
	m_pLine = 0;
	m_segment = 0;
	m_pLink = 0;
	SlSimdMath::SlVec(g_SlVector4_XAxis).Store(m_acrossDirection);
	m_edgeStart = g_SlVector4_Zero;
	m_useWaypointHeights = 0;
}

float NavRacingLineLocation::GetTrackDist() const
{
	Line* const line = m_pLine;
	if (line == 0 || line->m_pSegments == 0)
	{
		return 0.0f;
	}
	const Link* const link = line->m_pSegments[m_segment].m_pLink;
	float endDistance = link->m_pTo->m_trackDist;
	if (endDistance == 0.0f)
	{
		// the last link ends at the full track length
		endDistance = Siff::NavData::Navigation::s_pNavigation->m_trackLength;
	}
	const float along = m_along;
	return (1.0f - along) * link->m_pFrom->m_trackDist + endDistance * along;
}

float NavRacingLineLocation::GetTrackDistInMetres() const
{
	Line* const line = m_pLine;
	if (line == 0 || line->m_pSegments == 0)
	{
		return 0.0f;
	}
	const Seg* const segment = &line->m_pSegments[m_segment];
	return segment->m_length * m_along + segment->m_trackDist;
}

NavRacingLineLocation* NavRacingLineLocation::AdjustAcrossSeg(float* distance)
{
	using namespace SlSimdMath;
	Line* const line = m_pLine;
	if (line == 0)
	{
		return this;
	}

	const int index = m_segment;
	const int next = NextSegment(line, index);
	const Link* const linkA = line->m_pSegments[index].m_pLink;
	const Link* const linkB = line->m_pSegments[next].m_pLink;

	// the cross section of the track at this point along the segment
	const SlVec right = SlVec::Splat(1.0f - m_along) * linkA->m_crossSectionStart + SlVec::Splat(m_along) * linkB->m_crossSectionStart;
	const float margin = linkB->m_minCrossSection * m_along + linkA->m_minCrossSection * (1.0f - m_along);
	const SlVec left = SlVec::Splat(1.0f - m_along) * linkA->m_crossSectionEnd + SlVec::Splat(m_along) * linkB->m_crossSectionEnd;
	const SlVec span = left - right;
	const float farMargin = 1.0f - margin;
	const float width = Sqrt(Sum3(span * span)).X();

	// move across, keeping inside the margins; what could not be moved stays in *distance
	const float moved = *distance / width;
	const float across = moved + m_across;
	m_across = across;
	if (across < margin)
	{
		const float shortfall = margin - across;
		*distance = shortfall * width + *distance;
		m_across = margin;
	}
	else if (farMargin < across)
	{
		const float excess = m_across - farMargin;
		*distance -= excess * width;
		m_across = farMargin;
	}

	const float a = m_across;
	(SlVec::Splat(a) * left + SlVec::Splat(1.0f - a) * right).Store(m_position);
	return this;
}

float NavRacingLineLocation::GetTrackWidth() const
{
	Line* const line = m_pLine;
	if (line != 0)
	{
		const int index = m_segment;
		const int next = NextSegment(line, index);
		return line->m_pSegments[next].m_pLink->m_width * m_along +
			(1.0f - m_along) * line->m_pSegments[index].m_pLink->m_width;
	}
	return 0.0f;
}

float NavRacingLineLocation::GetDistanceToClosestTrackEdge(unsigned int) const
{
	if (m_pLine == 0)
	{
		return 0.0f;
	}
	const float width = GetTrackWidth();
	const float fromOneEdge = width * m_across;
	const float fromOtherEdge = width - fromOneEdge;
	if (fabsf(fromOneEdge) > fabsf(fromOtherEdge))
	{
		return fromOtherEdge;
	}
	return fromOneEdge;
}

Siff::NavData::NavRacingLineRef* NavRacingLineLocation::FindRacingLineRef(const Siff::NavData::NavRacingLine* line) const
{
	const Link* const link = m_pLink;
	if (link != 0)
	{
		const unsigned int count = link->m_numLines;
		const Siff::NavData::NavRacingLineRef* const entries = link->m_pLines;
		for (unsigned int i = 0; i < count; ++i)
		{
			if (entries[i].m_pLine == line)
			{
				return &link->m_pLines[i];
			}
		}
	}
	return 0;
}

float NavRacingLineLocation::GetRacingLineOffset(unsigned int which) const
{
	Line* const line = m_pLine;
	if (line != 0)
	{
		const int index = m_segment;
		const int next = NextSegment(line, index);
		const float lineHere = which == 0 ? line->m_pSegments[index].m_across : line->m_pSegments[index].m_safeAcross;
		const float lineNext = which == 0 ? line->m_pSegments[next].m_across : line->m_pSegments[next].m_safeAcross;
		const float width = GetTrackWidth();
		const float blend = m_along * lineNext + (1.0f - m_along) * lineHere;
		const float offset = m_across - blend;
		return width * offset;
	}
	return 0.0f;
}

int NavRacingLineLocation::GetWaypointIndex() const
{
	Line* const line = m_pLine;
	if (line != 0)
	{
		const Waypoint* const waypoint = line->m_pSegments[m_segment].m_pLink->m_pFrom;
		if (waypoint != 0)
		{
			return static_cast<int>(waypoint - Siff::NavData::Navigation::s_pNavigation->m_pWaypoints);
		}
	}
	return -1;
}

int NavRacingLineLocation::DoesRacingLineHaveRefToTargetRacingLine(const Siff::NavData::NavRacingLine* line) const
{
	if (line == m_pLine)
	{
		return 1;
	}
	return FindRacingLineRef(line) != 0;  // (m_pLink's in the original, without a test for no link)
}

// The distance along another racing line. On the location's own line it is the distance in
// metres, on a line through the location's link it is measured along that line; otherwise the
// way ahead is walked to the merge waypoint where the target line joins (from the start of the
// location's segment) and the rest of the segment is taken off.
float NavRacingLineLocation::GetDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine* line) const
{
	const Line* const own = m_pLine;
	if (own == 0)
	{
		return 0.0f;
	}
	if (line == own)
	{
		if (own->m_pSegments == 0)
		{
			return 0.0f;
		}
		const Seg* const segment = &own->m_pSegments[m_segment];
		return segment->m_length * m_along + segment->m_trackDist;
	}
	const Siff::NavData::NavRacingLineRef* const ref = m_pLink->FindRacingLineRef(line);
	if (ref != 0)
	{
		return line->GetSegment(ref->m_segment)->m_length * m_along + line->GetSegment(ref->m_segment)->m_trackDist;
	}
	const float distance = FindDistanceOnTargetRacingLine(own, line, m_pLink, 0.0f);
	return distance - (1.0f - m_along) * own->GetSegment(m_segment)->m_length;
}

// From the link on the line, the waypoint where lines merge ahead (the link's from waypoint's,
// its to waypoint's or the next one's): when the target line comes in (or goes out) there and
// the line meets it there, the distance to the target line's segment; otherwise on along the
// line through the merge waypoint's first link (the distance in metres when the line does not
// go on).
float NavRacingLineLocation::FindDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine* line, const Siff::NavData::NavRacingLine* target,
	const Siff::NavData::NavWaypointLink* link, float distance) const
{
	if (line == 0 || target == 0 || link == 0)
	{
		return 0.0f;
	}
	const float start = line->GetSegment(link->FindRacingLineRef(line)->m_segment)->m_trackDist;
	const Waypoint* merge = link->m_pFrom->m_pMergeWaypoint;
	if (merge == 0)
	{
		merge = link->m_pTo->m_pMergeWaypoint;
		if (merge == 0)
		{
			merge = link->m_pTo->m_pLinks->m_pTo->m_pMergeWaypoint;
			if (merge == 0)
			{
				return 0.0f;
			}
		}
	}
	const unsigned int incoming = merge->m_incomingCount;
	if (incoming > 1)
	{
		for (unsigned int i = 0; i < incoming; ++i)
		{
			const Siff::NavData::NavRacingLineRef* const targetRef = merge->m_ppIncoming[i]->FindRacingLineRef(target);
			if (targetRef != 0)
			{
				const Siff::NavData::NavRacingLineRef* lineRef = 0;
				for (unsigned int j = 0; j < merge->m_linkCount && lineRef == 0; ++j)
				{
					lineRef = merge->m_pLinks[j].FindRacingLineRef(line);
				}
				for (unsigned int j = 0; j < incoming && lineRef == 0; ++j)
				{
					lineRef = merge->m_ppIncoming[j]->FindRacingLineRef(line);
				}
				if (lineRef != 0)
				{
					return DistanceToJoin(line, lineRef, target, targetRef, start, distance);
				}
				break;
			}
		}
	}
	const unsigned int outgoing = merge->m_linkCount;
	if (outgoing > 1)
	{
		for (unsigned int i = 0; i < outgoing; ++i)
		{
			const Siff::NavData::NavRacingLineRef* const targetRef = merge->m_pLinks[i].FindRacingLineRef(target);
			if (targetRef != 0)
			{
				const Siff::NavData::NavRacingLineRef* lineRef = 0;
				for (unsigned int j = 0; j < incoming && lineRef == 0; ++j)
				{
					lineRef = merge->m_ppIncoming[j]->FindRacingLineRef(line);
				}
				for (unsigned int j = 0; j < outgoing && lineRef == 0; ++j)
				{
					lineRef = merge->m_pLinks[j].FindRacingLineRef(line);
				}
				if (lineRef != 0)
				{
					return DistanceToJoin(line, lineRef, target, targetRef, start, distance);
				}
				break;
			}
		}
	}
	if (outgoing == 0)
	{
		return 0.0f;
	}
	const Siff::NavData::NavRacingLineRef* ref = 0;
	for (unsigned int i = 0; i < outgoing && ref == 0; ++i)
	{
		ref = merge->m_pLinks[i].FindRacingLineRef(line);
	}
	if (ref == 0)
	{
		return GetTrackDistInMetres();
	}
	float reached = line->GetSegment(ref->m_segment)->m_trackDist;
	if (reached < start)
	{
		reached = line->m_length + reached;
	}
	const Link* const next = merge->m_pLinks;
	return FindDistanceOnTargetRacingLine(next->m_pLines[0].m_pLine, target, next, (reached - start) + distance);
}

// The world position on the surface: the surface points across the track on this segment's link
// and on the next segment's (the same segment at the end of an open line, wrapping round on a
// looped one), blended by the position along the segment.
NavRacingLineLocation* NavRacingLineLocation::LocalToWorldSurface()
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return this;
	}
	const int segment = m_segment;
	int next;
	if (line->m_looped == 0)
	{
		next = segment < static_cast<int>(line->m_count) - 1 ? segment + 1 : segment;
	}
	else
	{
		next = (segment + 1) % static_cast<int>(line->m_count);
	}
	const Seg* const segments = line->m_pSegments;
	// the two links' surface points, blended along the segment
	const SlSimdMath::SlVector4 from = segments[segment].m_pLink->GetPositionOnSurface(m_across, 0);
	const SlSimdMath::SlVector4 to = segments[next].m_pLink->GetPositionOnSurface(m_across, 0);
	const float along = m_along;
	m_position = SlSimdMath::SlVec::Splat(1.0f - along) * from + SlSimdMath::SlVec::Splat(along) * to;
	return this;
}

// with no positions given, the location's own across and along are used.
void NavRacingLineLocation::GetMatrixOnSurface(SlSimdMath::SlMatrix4* matrix) const
{
	GetMatrixOnSurface(matrix, m_across, m_along);
}

// The distances to the track edges: the position across the track times its width (from
// GetTrackWidth, which interpolates the width) and the rest of the width.
int NavRacingLineLocation::GetDistanceFromTrackEdges(float& fromFirst, float& fromSecond, unsigned int) const
{
	fromFirst = 0.0f;
	fromSecond = 0.0f;
	if (m_pLine == 0)
	{
		return 0;
	}
	const float width = GetTrackWidth();
	const float first = m_across * width;
	fromFirst = first;
	fromSecond = width - first;
	return 1;
}

// the right edge (m_edgeStart), the direction across to the left edge (normalised over
// x, y, z) and the world position at the place across
NavRacingLineLocation* NavRacingLineLocation::LocalToWorld()
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return this;
	}
	const int index = m_segment;
	const Link* const from = line->m_pSegments[index].m_pLink;
	const Link* const to = line->m_pSegments[NextSegment(line, index)].m_pLink;
	const float along = m_along;
	using namespace SlSimdMath;
	const SlVec right = SlVec::Splat(along) * SlVec(to->m_crossSectionStart) + SlVec::Splat(1.0f - along) * SlVec(from->m_crossSectionStart);
	const SlVec left = SlVec::Splat(along) * SlVec(to->m_crossSectionEnd) + SlVec::Splat(1.0f - along) * SlVec(from->m_crossSectionEnd);
	right.Store(m_edgeStart);
	(left - right).Store(m_acrossDirection);
	Normalise3(SlVec(m_acrossDirection)).Store(m_acrossDirection);
	const float across = m_across;
	(SlVec::Splat(across) * left + SlVec::Splat(1.0f - across) * right).Store(m_position);
	return this;
}

// the links' own direction, blended and normalised
void NavRacingLineLocation::GetTrackDir(SlSimdMath::SlVector4* direction) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return;
	}
	const int index = m_segment;
	const float along = m_along;
	SlSimdMath::Normalise3(SlSimdMath::SlVec::Splat(along) *
		SlSimdMath::SlVec(line->m_pSegments[NextSegment(line, index)].m_pLink->m_direction) + SlSimdMath::SlVec::Splat(1.0f - along) *
		SlSimdMath::SlVec(line->m_pSegments[index].m_pLink->m_direction)).Store(*direction);
}

// the track up: the from waypoints' stored vectors, blended and normalised
void NavRacingLineLocation::GetTrackUp(SlSimdMath::SlVector4* up) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return;
	}
	const int index = m_segment;
	const float along = m_along;
	const Waypoint* const from = line->m_pSegments[index].m_pLink->m_pFrom;
	const Waypoint* const to = line->m_pSegments[NextSegment(line, index)].m_pLink->m_pFrom;
	SlSimdMath::Normalise3(SlSimdMath::SlVec::Splat(along) * SlSimdMath::SlVec(to->m_side) + SlSimdMath::SlVec::Splat(1.0f - along) * SlSimdMath::SlVec(from->m_side)).Store(*up);
}

void NavRacingLineLocation::GetTrackSide(SlSimdMath::SlVector4* side) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return;
	}
	const int index = m_segment;
	SlSimdMath::Normalise3(SlSimdMath::SlVec::Splat(m_along) *
		SlSimdMath::Cross3(SlSimdMath::SlVec(line->m_pSegments[NextSegment(line, index)].m_pLink->m_pFrom->m_side),
		SlSimdMath::SlVec(line->m_pSegments[NextSegment(line, index)].m_pLink->m_direction)) + SlSimdMath::SlVec::Splat(1.0f - m_along) *
		SlSimdMath::Cross3(SlSimdMath::SlVec(line->m_pSegments[index].m_pLink->m_pFrom->m_side),
		SlSimdMath::SlVec(line->m_pSegments[index].m_pLink->m_direction))).Store(*side);
}

// the world position for the location's place across and along, without changing the location
// (its stored position when it has no racing line)
SlSimdMath::SlVector4 NavRacingLineLocation::GetWorldPosInTrackSpace() const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return m_position;
	}
	const int index = m_segment;
	const Link* const from = line->m_pSegments[index].m_pLink;
	const Link* const to = line->m_pSegments[NextSegment(line, index)].m_pLink;
	using namespace SlSimdMath;
	const SlVec left = SlVec::Splat(m_along) * SlVec(to->m_crossSectionEnd) + SlVec::Splat(1.0f - m_along) * SlVec(from->m_crossSectionEnd);
	const SlVec right = SlVec::Splat(m_along) * SlVec(to->m_crossSectionStart) + SlVec::Splat(1.0f - m_along) * SlVec(from->m_crossSectionStart);
	return SlVec::Splat(m_across) * left + SlVec::Splat(1.0f - m_across) * right;
}

// the side of the segment's link, from its two waypoints' sides blended along (the stored
// position when there is no racing line)
SlSimdMath::SlVector4 NavRacingLineLocation::GetUpInTrackSpace() const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return m_position;
	}
	const Link* const link = line->m_pSegments[m_segment].m_pLink;
	return SlSimdMath::Normalise3(SlSimdMath::SlVec::Splat(m_along) * SlSimdMath::SlVec(link->m_pTo->m_side) +
		SlSimdMath::SlVec::Splat(1.0f - m_along) * SlSimdMath::SlVec(link->m_pFrom->m_side));
}

// Points across the racing line at the location's place along it, the distance from the
// surface and the on-track test, from the racing line's NavRacingLine::GetPositionOnSurface
// and GetPointOnCrossSection.
SlSimdMath::SlVector4 NavRacingLineLocation::GetPositionOnRacinglineSurface(float across, SlSimdMath::SlVector4* normal) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		if (normal != 0)
		{
			*normal = g_SlVector4_YAxis;
		}
		return g_SlVector4_Zero;
	}
	SlSimdMath::SlVector4 point = g_SlVector4_Zero2;
	line->GetPositionOnSurface(m_segment, across, across, m_along, &point, normal);
	return point;
}

SlSimdMath::SlVector4 NavRacingLineLocation::GetPointOnCrossSection(float across, SlSimdMath::SlVector4* normal) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		if (normal != 0)
		{
			*normal = g_SlVector4_YAxis;
		}
		return g_SlVector4_Zero;
	}
	SlSimdMath::SlVector4 point = g_SlVector4_Zero2;
	line->GetPointOnCrossSection(m_segment, across, across, m_along, &point, normal);
	return point;
}

// the distance from the racing line's point at the place across to the stored position,
// negative when the position lies on the cross section's side
float NavRacingLineLocation::GetDistanceFromSurface() const
{
	const float across = m_across;
	SlSimdMath::SlVec surface;
	SlSimdMath::SlVector4 point;
	Line* const line = m_pLine;
	if (line == 0)
	{
		surface = SlSimdMath::SlVec(::g_SlVector4_Zero);
	}
	else
	{
		point = ::g_SlVector4_Zero2;
		line->GetPointOnCrossSection(m_segment, across, across, m_along, &point, 0);
		surface = SlSimdMath::SlVec(point);
	}
	const SlSimdMath::SlVec offset = surface - SlSimdMath::SlVec(m_position);
	float distance = SlSimdMath::Sqrt(SlSimdMath::LengthSq3(offset)).X();
	// the same vector takes the track up
	GetTrackUp(&point);
	if (SlSimdMath::Dot3(SlSimdMath::SlVec(point), offset).X() > 0.0f)
	{
		distance = -distance;
	}
	return distance;
}

// inside the track's width (by the margin) and, when limits are given (not 3.4e38), between
// `below` under and `above` over the surface along the cross section
int NavRacingLineLocation::IsOnTrack(float margin, float below, float above) const
{
	using namespace SlSimdMath;
	const float across = m_across;
	if (m_pLine == 0)
	{
		return 0;
	}
	const float low = margin + 0.0f;
	const float high = 1.0f - margin;
	if (!(across >= low && across <= high))
	{
		return 0;
	}
	if (above != FLT_MAX || below != FLT_MAX)
	{
		const SlVector4 point = GetPointOnCrossSection(across, 0);
		SlVector4 side;
		GetTrackUp(&side);
		const float height = Dot3(SlVec(m_position) - SlVec(point), SlVec(side)).X();
		if (height < -below || above < height)
		{
			return 0;
		}
	}
	return 1;
}

float NavRacingLineLocation::GetTrackSpeedMps(const SlSimdMath::SlVector4& velocity) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return 0.0f;
	}
	const SlSimdMath::SlVector4& direction = line->m_pSegments[m_segment].m_pLink->m_direction;
	return SlSimdMath::Dot3(SlSimdMath::SlVec(direction), SlSimdMath::SlVec(velocity)).X();
}

// The smooth point on a segment (a Catmull-Rom spline through the previous, this, the next and
// the one after segments' positions), and the respot positions: a copy in the middle
// of the track, moved past the segments whose from waypoint forbids respotting (flag 2).

SlSimdMath::SlVector4 NavRacingLineLocation::GetSmoothPointOnRacingLine(unsigned int segment, float t) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return g_SlVector4_Zero;
	}
	const int index = static_cast<int>(segment);
	const int previous = PreviousSegment(line, index);
	const int next = NextSegment(line, index);
	const int afterNext = NextSegment(line, next);
	SlSimdMath::SlVector4 point;
	SplineCatmullRom(&point, line->m_pSegments[previous].m_position, line->m_pSegments[index].m_position,
		line->m_pSegments[next].m_position, line->m_pSegments[afterNext].m_position, t);
	return point;
}

void NavRacingLineLocation::GetForwardRespotPosition(NavRacingLineLocation* respot) const
{
	if (respot == 0 || respot->m_pLine == 0)
	{
		return;
	}
	*respot = *this;
	respot->m_across = 0.5f;
	const Line* const line = respot->m_pLine;
	if ((line->m_pSegments[respot->m_segment].m_pLink->m_pFrom->m_flags & kWaypointFlag_NoRespot) != 0)
	{
		respot->m_along = 0.0f;
		int index = NextSegment(line, m_segment);
		respot->m_segment = index;
		// (steps: not in the original, which went round for ever when no waypoint this way allows a respot)
		for (int steps = static_cast<int>(line->m_count); steps > 0 && (line->m_pSegments[index].m_pLink->m_pFrom->m_flags & kWaypointFlag_NoRespot) != 0; --steps)
		{
			index = NextSegment(line, index);
			respot->m_segment = index;
		}
	}
	respot->m_pLink = line->m_pSegments[respot->m_segment].m_pLink;
}

void NavRacingLineLocation::GetBackwardRespotPosition(NavRacingLineLocation* respot) const
{
	if (respot == 0 || respot->m_pLine == 0)
	{
		return;
	}
	*respot = *this;
	respot->m_across = 0.5f;
	const Line* const line = respot->m_pLine;
	if ((line->m_pSegments[respot->m_segment].m_pLink->m_pFrom->m_flags & kWaypointFlag_NoRespot) != 0)
	{
		respot->m_along = 0.99f;
		int index = PreviousSegment(line, m_segment);
		respot->m_segment = index;
		for (int steps = static_cast<int>(line->m_count); steps > 0 && (line->m_pSegments[index].m_pLink->m_pFrom->m_flags & kWaypointFlag_NoRespot) != 0; --steps)  // (as above)
		{
			index = PreviousSegment(line, index);
			respot->m_segment = index;
		}
	}
	respot->m_pLink = line->m_pSegments[respot->m_segment].m_pLink;
}

// the frame on the racing line surface at a place across and along: the track direction (row 2), the surface normal
// (row 1), their cross product (row 0) and the surface point (row 3); nothing without a racing line.
void NavRacingLineLocation::GetMatrixOnSurface(SlSimdMath::SlMatrix4* matrix, float across, float along) const
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return;
	}
	SlSimdMath::SlVector4 point;
	SlSimdMath::SlVector4 normal;
	SlSimdMath::SlVector4 direction;
	point = g_SlVector4_Zero2;
	normal = g_SlVector4_YAxis;
	SlSimdMath::SlVec(g_SlVector4_ZAxis).Store(direction);
	GetTrackDir(&direction);
	line->GetPositionOnSurface(m_segment, across, across, along, &point, &normal);
	matrix->row[2] = direction;
	matrix->row[0] = Cross3(normal, direction);
	matrix->row[1] = normal;
	matrix->row[3] = point;
}

// a world position to the location: the segment stays; the place along it is where the position lies between the two
// links' planes, the place across where it lies between the cross section's ends at that place (m_edgeStart and the
// direction across, normalised); the link is the segment's.
void NavRacingLineLocation::WorldToLocal(const SlSimdMath::SlVector4& world)
{
	Line* const line = m_pLine;
	if (line == 0)
	{
		return;
	}
	using namespace SlSimdMath;
	m_position = world;
	const int index = m_segment;
	Link* const from = line->m_pSegments[index].m_pLink;
	const Link* const to = line->m_pSegments[NextSegment(line, index)].m_pLink;
	m_pLink = from;
	const float a = Dot3(SlVec(m_position), SlVec(from->m_forward)).X() - from->m_planeDistance;
	const float b = Dot3(SlVec(to->m_forward), SlVec(m_position)).X() - to->m_planeDistance;
	m_along = a / (a - b);
	const float s = 1.0f - m_along;
	const SlVec right = SlVec::Splat(s) * from->m_crossSectionStart + SlVec::Splat(m_along) * to->m_crossSectionStart;
	const SlVec left = SlVec::Splat(s) * from->m_crossSectionEnd + SlVec::Splat(m_along) * to->m_crossSectionEnd;
	const SlVec span = left - right;
	right.Store(m_edgeStart);
	span.Store(m_acrossDirection);
	Normalise3(SlVec(m_acrossDirection)).Store(m_acrossDirection);
	m_across = Dot3(SlVec(m_position) - right, span).X() / Dot3(span, span).X();
}

// The navigation objects ahead: every link within `distance` keeps the trackers in its spatial
// group (visited once per pass). A tracker joins the cluster when it is on a racing line, its
// type is not masked out by the flags (one bit per type), the flags do not exclude it (0x10000
// with its flag 4, 0x20000 with its flag 1) and its object mask meets the cluster's mask for its
// type.
void NavRacingLineLocation::AddInstancesToCluster(NavObjectCluster* cluster, float distance, unsigned int flags) const
{
	const int pass = g_NavRacingLineLocation_ClusterPass;
	++g_NavRacingLineLocation_ClusterPass;
	Line* const line = m_pLine;
	unsigned int index = static_cast<unsigned int>(m_segment);
	for (; distance > 0.0f; distance -= line->m_pSegments[static_cast<int>(index)].m_pLink->m_length, index = (index + 1) % line->m_count)
	{
		const Link* const link = line->m_pSegments[static_cast<int>(index)].m_pLink;
		Siff::NavData::NavSpatialGroup* const group = link->m_pSpatialGroup;
		if (group == 0 || group->m_visitPass == pass)
		{
			continue;
		}
		for (NavRacingLineTracker* instance = group->m_pFirstTracker; instance != 0; instance = instance->m_pNextInGroup)
		{
			bool excluded = false;
			if ((flags & NavObjectCluster::kSearch_SkipLevel4) != 0 && (static_cast<unsigned char>(instance->m_navObjectInfo.m_flags) & NavObjectInfo::kFlag_Level4) != 0)
			{
				excluded = true;
			}
			if ((flags & NavObjectCluster::kSearch_SkipLevel1) != 0 && (static_cast<unsigned char>(instance->m_navObjectInfo.m_flags) & NavObjectInfo::kFlag_Level1) != 0)
			{
				excluded = true;
			}
			if (instance->m_location.m_pLine == 0)
			{
				excluded = true;
			}
			const int type = instance->m_navObjectInfo.m_type;
			if ((flags & (1u << type)) != 0)
			{
				excluded = true;
			}
			if (type != -1 && (instance->m_navObjectInfo.m_objectMask & cluster->m_typeMasks[type]) != 0 && !excluded)
			{
				cluster->AddInstance(instance);
			}
		}
		group->m_visitPass = pass;
	}
}

// The point a distance down the racing line (back up it for a negative distance), from this
// location's segment and place along it, through the segments' lengths. With a location
// to fill, the point is made a location on the segment reached (adjusted across) and its
// position returned; without a racing line that location is cleared and the point is zero.
SlSimdMath::SlVector4 NavRacingLineLocation::GetPointDownRacingLine(float distance, NavRacingLineLocation* location, float* across) const
{
	int backwards = 0;
	if (distance < 0.0f)
	{
		distance = distance * -1.0f;
		backwards = 1;
	}
	Line* const line = m_pLine;
	if (line == 0)
	{
		if (location != 0)
		{
			location->Clear();
		}
		return g_SlVector4_Zero;
	}
	int segment = m_segment;
	const float left = backwards ? line->m_pSegments[segment].m_length * m_along : (1.0f - m_along) * line->m_pSegments[segment].m_length;
	if (distance > left)
	{
		distance -= left;
		if (!backwards)
		{
			segment = (segment + 1) % static_cast<int>(line->m_count);
		}
		else if (--segment < 0)
		{
			segment += static_cast<int>(line->m_count);
		}
		while (distance > line->m_pSegments[segment].m_length)
		{
			distance -= line->m_pSegments[segment].m_length;
			if (!backwards)
			{
				segment = (segment + 1) % static_cast<int>(line->m_count);
			}
			else if (--segment < 0)
			{
				segment += static_cast<int>(line->m_count);
			}
		}
		const float t = backwards ? 1.0f - distance / line->m_pSegments[segment].m_length : distance / line->m_pSegments[segment].m_length;
		const SlSimdMath::SlVector4 point = GetSmoothPointOnRacingLine(static_cast<unsigned int>(segment), t);
		if (location == 0)
		{
			return point;
		}
		location->m_pLine = line;
		location->m_segment = segment;
		location->m_pLink = line->m_pSegments[segment].m_pLink;
		location->WorldToLocal(point);
		location->AdjustAcrossSeg(across);
		return location->m_position;
	}
	const float t = backwards ? m_along - distance / line->m_pSegments[segment].m_length : distance / line->m_pSegments[segment].m_length + m_along;
	const SlSimdMath::SlVector4 point = GetSmoothPointOnRacingLine(static_cast<unsigned int>(segment), t);
	if (location == 0)
	{
		return point;
	}
	location->m_pLine = line;
	location->m_segment = m_segment;
	location->m_pLink = line->m_pSegments[m_segment].m_pLink;
	location->WorldToLocal(point);
	location->AdjustAcrossSeg(across);
	return location->m_position;
}

// the searches this update; the recent peak starts again every two seconds
void NavRacingLineLocation::ClearBigSearchRequestCount()
{
	ms_iBigSearchRequests = 0;
	if (SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % SeTickRate::TicksIn(2.0f) == 0)
	{
		ms_iBigSearchRequestRecentPeak = 0;
	}
}

// Finding the segment a position is on. A segment holds the position when it lies on or past the
// plane of its own link (its forward direction, through the link's from waypoint) and not past
// the plane of the next segment's link, and the waypoint's line flags pass the include / exclude
// masks (an include mask of -1 passes all). The distance is then the squared distance to the
// nearest point of the link's cross section (from its start to its end, clamped).
//
// UpdatePositionInternal searches outwards from the current segment, alternately forwards and
// backwards, for at most the given number of tries (0x7FFFFFFF: unlimited, counted in
// ms_iBigSearchRequests with the most at ms_iBigSearchRequestMax, giving up past kMaxUnlimitedSearches). A segment that
// holds the position is taken when, if asked, the position lies across the track (0 .. 1) and its
// height over the surface is within the waypoint's limits (above and below, when the location
// uses them and the waypoint has them) or else within the given height; failing
// that, the nearest segment that held the position is taken. Returns whether one was found.
int NavRacingLineLocation::CheckForBest(const SlSimdMath::SlVector4& position, Siff::NavData::NavRacingLine* racingLine, int segment, float& bestDistance,
	int& best, unsigned int include, unsigned int exclude)
{
	const float closest = bestDistance;
	const Line* const line = racingLine;
	const Link* const link = line->m_pSegments[segment].m_pLink;
	const int next = NextSegment(line, segment);
	if (include != 0xFFFFFFFF && ((include & link->m_pFrom->m_lineFlags) == 0 || (exclude & link->m_pFrom->m_lineFlags) != 0))
	{
		return 0;
	}
	const SlSimdMath::SlVec zero = SlSimdMath::SlVec(SlSimdMath::SlSimdFloat(0.0f));
	if (!(SlSimdMath::Dot3(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(link->m_pFrom->m_position), SlSimdMath::SlVec(link->m_forward)).X() >= zero.X()))
	{
		return 0;
	}
	const Link* const nextLink = line->m_pSegments[next].m_pLink;
	if (!(SlSimdMath::Dot3(SlSimdMath::SlVec(position) - SlSimdMath::SlVec(nextLink->m_pFrom->m_position), SlSimdMath::SlVec(nextLink->m_forward)).X() <= zero.X()))
	{
		return 0;
	}
	const float t = Line3::GetClosestPointOnLine(link->m_crossSectionStart, link->m_crossSectionEnd, position);
	const float distance = SlSimdMath::LengthSq3(SlSimdMath::SlVec(position)
		- SlSimdMath::SlVec(Line3::GetPointOnLineLimited(link->m_crossSectionStart, link->m_crossSectionEnd, t))).X();
	if (closest > distance)
	{
		bestDistance = distance;
		best = segment;
	}
	return 1;
}

int NavRacingLineLocation::CheckForBest(CheckForBestParams& params)
{
	const Line* const line = params.m_pLine;
	if (line == 0)
	{
		return 0;
	}
	const float bestDistance = params.m_bestDistance;
	const float bestBehindDistance = params.m_bestBehindDistance;
	const Link* const link = line->m_pSegments[params.m_segment].m_pLink;
	const int next = NextSegment(line, params.m_segment);
	if (params.m_include != 0xFFFFFFFF && ((params.m_include & link->m_pFrom->m_lineFlags) == 0 || (params.m_exclude & link->m_pFrom->m_lineFlags) != 0))
	{
		return 0;
	}
	const SlSimdMath::SlVec zero = SlSimdMath::SlVec(SlSimdMath::SlSimdFloat(0.0f));
	if (!(SlSimdMath::Dot3(SlSimdMath::SlVec(params.m_position) - SlSimdMath::SlVec(link->m_pFrom->m_position), SlSimdMath::SlVec(link->m_forward)).X() >= zero.X()))
	{
		return 0;
	}
	const Link* const nextLink = line->m_pSegments[next].m_pLink;
	if (!(SlSimdMath::Dot3(SlSimdMath::SlVec(params.m_position) - SlSimdMath::SlVec(nextLink->m_pFrom->m_position), SlSimdMath::SlVec(nextLink->m_forward)).X() <= zero.X()))
	{
		return 0;
	}
	bool behind = false;
	if ((params.m_options & CheckForBestParams::kOption_CheckFacing) != 0
		&& SlSimdMath::Dot3(SlSimdMath::SlVec(link->m_pFrom->m_side), SlSimdMath::SlVec(params.m_up)).X() < 0.0f)
	{
		behind = true;
	}
	const float t = Line3::GetClosestPointOnLine(link->m_crossSectionStart, link->m_crossSectionEnd, params.m_position);
	const float distance = SlSimdMath::LengthSq3(SlSimdMath::SlVec(params.m_position)
		- SlSimdMath::SlVec(Line3::GetPointOnLineLimited(link->m_crossSectionStart, link->m_crossSectionEnd, t))).X();
	if (behind)
	{
		if (bestBehindDistance > distance)
		{
			params.m_bestBehindDistance = distance;
			params.m_bestBehind = params.m_segment;
		}
		return 0;
	}
	if (bestDistance > distance)
	{
		params.m_bestDistance = distance;
		params.m_best = params.m_segment;
	}
	return 1;
}

int NavRacingLineLocation::UpdatePositionInternal(float heightLimit, int tries, int, unsigned int checkHeight)
{
	if (tries == 0x7FFFFFFF)
	{
		if (ms_iBigSearchRequests >= kMaxUnlimitedSearches)
		{
			return 0;
		}
		++ms_iBigSearchRequests;
		ms_iBigSearchRequestMax = std::max(ms_iBigSearchRequestMax, ms_iBigSearchRequests);
	}
	Line* const line = m_pLine;
	if (line == 0)
	{
		return 0;
	}
	const int count = static_cast<int>(line->m_count);
	if (static_cast<unsigned int>(count) <= static_cast<unsigned int>(m_segment))
	{
		m_segment = 0;
	}
	int backward = m_segment;
	int forward = (backward + 1) % static_cast<int>(line->m_count);
	CheckForBestParams params;
	params.m_bestDistance = FLT_MAX;
	params.m_bestBehindDistance = FLT_MAX;
	params.m_up = SlSimdMath::SlVec(0.0f, 1.0f, 0.0f, 0.0f);
	params.m_position = m_position;
	int goBack = 1;
	params.m_best = -1;
	params.m_include = 0xFFFFFFFF;
	params.m_bestBehind = -1;
	params.m_pLine = line;
	params.m_segment = backward;
	params.m_exclude = 0;
	params.m_options = 0;
	if (count <= 0)
	{
		return 0;
	}
	for (int i = 0; i < count && 0 < tries; ++i)
	{
		if (CheckForBest(params) != 0)
		{
			NavRacingLineLocation candidate;
			candidate.m_pLine = line;
			candidate.m_segment = params.m_segment;
			candidate.WorldToLocal(m_position);
			if (checkHeight != 0 && candidate.m_across >= 0.0f && candidate.m_across <= 1.0f)
			{
				const SlSimdMath::SlVector4 surface = candidate.GetWorldPosInTrackSpace();
				const SlSimdMath::SlVector4 up = candidate.GetUpInTrackSpace();
				const float height = SlSimdMath::Dot3(SlSimdMath::SlVec(candidate.m_position) - SlSimdMath::SlVec(surface), SlSimdMath::SlVec(up)).X();
				const Line* const ownLine = m_pLine;
				const Seg* const segmentRecord = static_cast<unsigned int>(params.m_segment) < ownLine->m_count ? &ownLine->m_pSegments[params.m_segment] : 0;
				const Waypoint* const waypoint = segmentRecord->m_pLink->m_pFrom;
				bool within;
				if (m_useWaypointHeights != 0 && waypoint->m_heightAbove > 0.0f)
				{
					within = -waypoint->m_heightBelow < height && height < waypoint->m_heightAbove;
				}
				else
				{
					within = -heightLimit < height && height < heightLimit;
				}
				if (within)
				{
					m_segment = params.m_segment;
					WorldToLocal(m_position);
					return 1;
				}
			}
		}
		const Line* const ownLine = m_pLine;
		const int ownCount = static_cast<int>(ownLine->m_count);
		if (goBack != 0)
		{
			backward = (ownCount - 1 + backward) % ownCount;
			params.m_segment = forward;
		}
		else
		{
			forward = (forward + 1) % ownCount;
			params.m_segment = backward;
		}
		goBack = goBack == 0;
		--tries;
	}
	if (params.m_best < 0)
	{
		return 0;
	}
	m_segment = params.m_best;
	WorldToLocal(m_position);
	return 1;
}

// The object's extents at this location: its radius (and its combined radius with the observer) up
// and down the track's up direction (the cross of the waypoint side with the link direction,
// blended between this segment's link and the next one's), its radius either side, and the edge
// flags when the combined radius takes it off the track (1: past the start of the cross section,
// 2: past its end). Off the racing lines a fixed unit box.
void NavRacingLineLocation::CalculateSides(NavObjectInstance* instance) const
{
	using namespace SlSimdMath;
	const Siff::NavData::NavRacingLine* const line = m_pLine;
	if (line == 0)
	{
		(SlVec(m_position) - SlVec(g_SlVector4_XAxis)).Store(instance->m_acrossRadiusPlus);
		(SlVec(m_position) + SlVec(g_SlVector4_XAxis)).Store(instance->m_acrossRadiusMinus);
		(SlVec(m_position) - SlVec(g_SlVector4_XAxis)).Store(instance->m_acrossCombinedPlus);
		(SlVec(m_position) + SlVec(g_SlVector4_XAxis)).Store(instance->m_acrossCombinedMinus);
		(SlVec(m_position) + SlVec(g_SlVector4_YAxis)).Store(instance->m_upRadiusPlus);
		(SlVec(m_position) - SlVec(g_SlVector4_YAxis)).Store(instance->m_upRadiusMinus);
		return;
	}
	const int index = m_segment;
	const int next = NextSegment(line, index);
	const float t = m_along;
	const float s = 1.0f - t;
	const Siff::NavData::NavWaypointLink* const from = line->m_pSegments[index].m_pLink;
	const Siff::NavData::NavWaypointLink* const to = line->m_pSegments[next].m_pLink;
	const SlVec up = Normalise3(Cross3(SlVec(to->m_pFrom->m_side), SlVec(to->m_direction)) * SlVec::Splat(t) +
		Cross3(SlVec(from->m_pFrom->m_side), SlVec(from->m_direction)) * SlVec::Splat(s));
	const float width = m_pLine->m_pSegments[next].m_pLink->m_width * t + m_pLine->m_pSegments[index].m_pLink->m_width * s;
	const SlVec reach = SlVec(instance->m_combinedRadius) / SlVec(SimdFloat(width));

	const SlVec radiusUp = SplatX(SlVec(instance->m_radius)) * up;
	(SlVec(m_position) + radiusUp).Store(instance->m_acrossRadiusPlus);
	(SlVec(m_position) - radiusUp).Store(instance->m_acrossRadiusMinus);
	const SlVec combinedUp = SplatX(SlVec(instance->m_combinedRadius)) * up;
	(SlVec(m_position) + combinedUp).Store(instance->m_acrossCombinedPlus);
	(SlVec(m_position) - combinedUp).Store(instance->m_acrossCombinedMinus);

	const SlVec radiusSide = SplatX(SlVec(instance->m_radius)) * m_pLine->m_pSegments[m_segment].m_pLink->m_pFrom->m_side;
	instance->m_upRadiusPlus = m_position;
	instance->m_upRadiusMinus = m_position;
	(SlVec(instance->m_upRadiusMinus) - radiusSide).Store(instance->m_upRadiusMinus);
	(SlVec(instance->m_upRadiusPlus) + radiusSide).Store(instance->m_upRadiusPlus);

	const SlVec across = SlVec(SimdFloat(m_across));
	if (0.0f > (across - reach).X())
	{
		instance->m_edgeFlags |= NavObjectInstance::kEdge_Left;
	}
	if (1.0f < (across + reach).X())
	{
		instance->m_edgeFlags |= NavObjectInstance::kEdge_Right;
	}
}

// Falling at that velocity, how long until the racer is level with a waypoint ahead on the line, up to
// 2000 metres on. The time is taken back by how far below the waypoint it would be; 0 for none.
float NavRacingLineLocation::EstimateTimeToLanding(const SlSimdMath::SlVector4& velocity, const SlSimdMath::SlVector4& gravity, float clearance) const
{
	using namespace SlSimdMath;
	const Line* line = m_pLine;
	if (line == 0)
	{
		return 0.0f;
	}
	__declspec(align(16)) float flat[4];
	SlVec(velocity).Store(flat);
	flat[1] = 0.0f;
	const float riseSpeed = velocity.Y();
	unsigned int next = (static_cast<unsigned int>(m_segment) + 1) % line->m_count;
	float distance = (1.0f - m_along) * line->m_pSegments[m_segment].m_length;
	const float fallRate = gravity.Y();
	const float startHeight = m_position.Y();
	const float speed = Sqrt(LengthSq3(SlVec(flat))).X();
	if (distance < 2000.0)
	{
		const double halfFallRate = fallRate * 0.5;
		do
		{
			const Waypoint* const waypoint = line->m_pSegments[next].m_pLink->m_pFrom;
			__declspec(align(16)) float offset[4];
			(SlVec(waypoint->m_position) - SlVec(m_position)).Store(offset);
			offset[1] = 0.0f;
			const float time = Sqrt(LengthSq3(SlVec(offset))).X() / speed;
			const float height = static_cast<float>(time * riseSpeed + startHeight + halfFallRate * time * time);
			if ((waypoint->m_flags & Siff::NavData::NavWaypoint::kWaypointFlag_NoLanding) == 0 && waypoint->m_position.Y() + clearance > height)
			{
				const float below = waypoint->m_position.Y() - height;
				if (below > 0.001f)
				{
					const float part = below / (startHeight - height);
					if (part > 0.0f)
					{
						return (1.0f - part) * time;
					}
				}
				return 0.0f;
			}
			line = m_pLine;
			distance = line->m_pSegments[next].m_length + distance;
			next = (next + 1) % line->m_count;
		} while (distance < 2000.0);
	}
	return 0.0f;
}
