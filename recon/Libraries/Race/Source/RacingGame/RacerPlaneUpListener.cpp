// The plane's up axis follows the racing line: between two waypoints (position, side) the up
// vector is blended by how far along the segment the plane is (its projection, unsigned, clamped
// to 0..1). FindFlightMarker walks the line's segments from a start segment forwards or backwards
// (wrapping) to the first one whose waypoint carries a flight marker; -1 when there is none.
//
// Update follows the racer's racing line: the flight markers before and after the racer's segment
// are found again when the line changes or the racer passes one of them, and the up vector is
// blended between their waypoints (or taken from the one there is). When the racer moves onto
// another line the listener blends between the two lines for a while: both lines' closest segments
// to the plane weigh the two up vectors (the blend eases towards the weight of the line the plane
// is nearer, by 0.05 a step, ignoring the outer tenth), until the blend reaches the new line.
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "Libraries/Race/Source/Racer.h"
#include "RacerPlaneUpListener.h"
#include "SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/VehicleModel.h"
#include "NavTrackMarker.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "SlMaths/Common/SlSimd.h"
#include "SlMaths/Common/SlVector4.h"
#include "Libraries/Race/Source/VehicleAudioTweaks.h"
#include <float.h>
#include <math.h>
#include "SeCore/Common/SeTickRate.h"

namespace
{
	const unsigned int kNoMarker = 0xFFFFFFFF;
}

float g_RacerPlaneUpListener_BlendRate = 0.05f;  // 0x00B8FFF8
float g_RacerPlaneUpListener_BlendMargin = 0.1f;  // 0x00B8FFFC

// no flight markers yet (nor for either blended line), both up vectors straight up, then one
// update with no time passed
void RacerPlaneUpListener::Reset(SlAeroplane& plane)
{
	m_nextMarker = kNoMarker;
	m_prevMarker = kNoMarker;
	m_lastSegment = kNoMarker;
	m_segment = kNoMarker;
	m_pLine = 0;
	m_up = g_SlVector4_YAxis;
	m_blend = 0.0f;
	m_blendLines[1] = 0;
	m_blendLines[0] = 0;
	m_blending = 0;
	m_blendNextMarkers[1] = kNoMarker;
	m_blendNextMarkers[0] = kNoMarker;
	m_blendPrevMarkers[1] = kNoMarker;
	m_blendPrevMarkers[0] = kNoMarker;
	m_planePosition = g_SlVector4_YAxis;
	Update(0.0f, plane);
}

// The constructor: the racer, no flight markers (and none for either blended line), both up
// vectors straight up, no racing line, then a first update on the racer's plane body.
RacerPlaneUpListener::RacerPlaneUpListener(Racer* racer)
{
	m_pRacer = racer;
	SlAeroplane* const plane = static_cast<SlAeroplane*>(racer->m_models[eVehicleType_Plane].m_pBody);
	m_pLine = 0;
	m_nextMarker = kNoMarker;
	m_prevMarker = kNoMarker;
	m_lastSegment = kNoMarker;
	m_segment = kNoMarker;
	m_up.X() = 0.0f;
	m_up.Y() = 1.0f;
	m_up.Z() = 0.0f;
	m_up.W() = 0.0f;
	m_blend = 0.0f;
	m_blendLines[1] = 0;
	m_blendLines[0] = 0;
	m_blending = 0;
	m_planePosition.X() = 0.0f;
	m_planePosition.Y() = 1.0f;
	m_planePosition.Z() = 0.0f;
	m_planePosition.W() = 0.0f;
	m_blendNextMarkers[1] = kNoMarker;
	m_blendNextMarkers[0] = kNoMarker;
	m_blendPrevMarkers[1] = kNoMarker;
	m_blendPrevMarkers[0] = kNoMarker;
	Update(0.0f, *plane);
}

void RacerPlaneUpListener::BlendWaypointsUpVector(SlSimdMath::SlVector4& up, Siff::NavData::NavWaypoint* from, Siff::NavData::NavWaypoint* to)
{
	using namespace SlSimdMath;
	const SlVector4& a = from->m_position;
	const SlVec d = SlVec(to->m_position) - a;
	const SlVec inverse = SplatX(InvLength(Dot3(d, d)));
	const float length = (Dot3(d, d) * inverse).X();
	const float along = fabsf(Dot3(SlVec(m_planePosition) - a, inverse * d).X());
	float t;
	if (length > 0.0f)
	{
		t = along / length;
		t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
	}
	else
	{
		t = 0.0f;
	}
	const SlVector4& ua = from->m_side;
	((SlVec(to->m_side) - ua) * SlVec::Splat(t) + ua).Store(up);
}

unsigned int RacerPlaneUpListener::FindFlightMarker(Siff::NavData::NavRacingLine* line, int start, int direction)
{
	unsigned int found = kNoMarker;
	if (line == 0)
	{
		return kNoMarker;
	}
	const int step = direction > 0 ? 1 : -1;
	int index = start;
	if (step > 0)
	{
		index = start + 1;
	}
	const int count = static_cast<int>(line->m_count);
	for (int k = 0; k < count; ++k)
	{
		if (found != kNoMarker)
		{
			return found;
		}
		if (index < 0)
		{
			index = count - 1;
		}
		else if (index >= count)
		{
			index = 0;
		}
		const Siff::NavData::NavWaypoint* const waypoint = line->m_pSegments[static_cast<unsigned int>(index)].m_pLink->m_pFrom;
		const unsigned int markers = waypoint->m_trackMarkerCount;
		for (unsigned int m = 0; m < markers; ++m)
		{
			if (waypoint->m_pTrackMarkers[m]->m_type == Siff::NavData::NavTrackMarker::eType_Flight)
			{
				found = static_cast<unsigned int>(index);
				break;
			}
		}
		index += step;
	}
	return found;
}

const SlSimdMath::SlVector4* RacerPlaneUpListener::Update(float dt, SlAeroplane& plane)
{
	using namespace SlSimdMath;
	const Racer* const racer = m_pRacer;
	Siff::NavData::NavRacingLine* line = racer->m_lineTracker.m_location.m_pLine;
	if (line != m_pLine)
	{
		m_lastSegment = m_segment;
		m_pLine = line;
		m_segment = static_cast<unsigned int>(racer->m_lineTracker.m_location.m_segment);
		m_lastSegment = m_segment;
		m_prevMarker = FindFlightMarker(line, static_cast<int>(m_segment), -1);
		m_nextMarker = FindFlightMarker(line, static_cast<int>(m_segment), 1);
	}
	line = m_pLine;
	m_lastSegment = m_segment;
	m_segment = static_cast<unsigned int>(racer->m_lineTracker.m_location.m_segment);
	m_planePosition = plane.m_shapeTransform.row[3];
	m_up = g_SlVector4_YAxis;
	if (line == 0)
	{
		return &m_up;
	}

	// passing a flight marker finds the next pair
	if (dt > 0.0f)
	{
		const unsigned int segment = m_segment;
		const unsigned int last = m_lastSegment;
		if (last < segment)
		{
			if (m_nextMarker <= segment && last < m_nextMarker)
			{
				m_prevMarker = FindFlightMarker(line, static_cast<int>(segment), -1);
				m_nextMarker = FindFlightMarker(line, static_cast<int>(m_segment), 1);
			}
		}
		else if (segment < last && m_prevMarker <= last && segment < m_prevMarker)
		{
			m_nextMarker = FindFlightMarker(line, static_cast<int>(segment), 1);
			m_prevMarker = FindFlightMarker(line, static_cast<int>(m_segment), -1);
		}
	}
	if (m_nextMarker != kNoMarker && m_prevMarker != kNoMarker)
	{
		BlendWaypointsUpVector(m_up, line->m_pSegments[m_prevMarker].m_pLink->m_pFrom, line->m_pSegments[m_nextMarker].m_pLink->m_pFrom);
	}
	else if (m_nextMarker != kNoMarker)
	{
		m_up = line->m_pSegments[m_nextMarker].m_pLink->m_pFrom->m_side;
	}
	else if (m_prevMarker != kNoMarker)
	{
		m_up = line->m_pSegments[m_prevMarker].m_pLink->m_pFrom->m_side;
	}

	// the line the plane is on (0 the newer one, 1 the older one; -1 none)
	int side = -1;
	if (m_blending == 0)
	{
		m_blendPrevMarkers[1] = m_blendPrevMarkers[0];
		m_blendLines[1] = m_blendLines[0];
		m_blendNextMarkers[1] = m_blendNextMarkers[0];
		m_blendPrevMarkers[0] = m_prevMarker;
		m_blendNextMarkers[0] = m_nextMarker;
		m_blendLines[0] = m_pLine;
		if (m_blendLines[0] != 0 && m_blendLines[1] != 0 && m_blendLines[0] != m_blendLines[1]
			&& m_prevMarker != kNoMarker && m_nextMarker != kNoMarker
			&& m_blendPrevMarkers[1] != kNoMarker && m_blendNextMarkers[1] != kNoMarker)  // not in the original: the older line's test
		{
			m_blend = 0.0f;
			m_blending = 1;
			side = 0;
		}
	}
	else if (m_blendLines[0] == m_pLine)
	{
		side = 0;
	}
	else if (m_blendLines[1] == m_pLine)
	{
		side = 1;
	}
	else
	{
		side = m_blend > 0.5f ? 0 : 1;
		m_blending = 0;
	}
	const int other = 1 - side;
	// not in the original: a line left without a marker on one side ends the blend
	for (int k = 0; k < 2; ++k)
	{
		if (m_blendPrevMarkers[k] == kNoMarker || m_blendNextMarkers[k] == kNoMarker)
		{
			m_blending = 0;
		}
	}
	if (m_blending != 0)
	{
		float best[2] = { FLT_MAX, FLT_MAX };
		int bestSegment[2] = { -1, -1 };
		Siff::NavData::NavWaypoint* from[2];
		Siff::NavData::NavWaypoint* to[2];
		for (int k = 0; k < 2; ++k)
		{
			for (int segment = 0; segment < static_cast<int>(m_blendLines[k]->m_count); ++segment)
			{
				NavRacingLineLocation::CheckForBest(m_planePosition, m_blendLines[k], segment, best[k], bestSegment[k], 0x7FFFFFFF, 0);
			}
			from[k] = m_blendLines[k]->m_pSegments[m_blendPrevMarkers[k]].m_pLink->m_pFrom;
			to[k] = m_blendLines[k]->m_pSegments[m_blendNextMarkers[k]].m_pLink->m_pFrom;
		}
		if (m_blendNextMarkers[side] != m_nextMarker)
		{
			const int start = bestSegment[other];
			m_blendPrevMarkers[side] = m_prevMarker;
			m_blendNextMarkers[side] = m_nextMarker;
			Siff::NavData::NavRacingLine* const otherLine = m_blendLines[other];
			m_blendPrevMarkers[other] = FindFlightMarker(otherLine, start, -1);
			m_blendNextMarkers[other] = FindFlightMarker(otherLine, start, 1);
		}
		if (from[0] == from[1] && to[0] == to[1])
		{
			m_blending = 0;
		}
		else
		{
			const float nearness = best[1] / (best[0] + best[1]);
			const float margin = g_RacerPlaneUpListener_BlendMargin;
			const float target = (nearness - margin) / (1.0f - (margin + margin));
			const float rate = SeTickRate::FractionPerSecond(SeTickRate::RateOfShare(g_RacerPlaneUpListener_BlendRate), SeTickRate::Dt()); // (the original's share a step)
			float blend = rate * target + m_blend * (1.0f - rate);
			if (blend < 0.0f)
			{
				blend = 0.0f;
			}
			else if (1.0f < blend)
			{
				blend = 1.0f;
			}
			m_blend = blend;
			if ((side == 0 && blend == 1.0f) || (side == 1 && blend == 0.0f))
			{
				m_blending = 0;
			}
			else
			{
				SlVector4 ups[2];
				ups[side] = m_up;
				BlendWaypointsUpVector(ups[other], from[other], to[other]);
				const SlVec b = SlVec(ups[1]);
				((SlVec(ups[0]) - b) * SlVec::Splat(blend) + b).Store(m_up);
			}
		}
	}
	if (m_blending == 0 && 0 <= side)
	{
		m_blendPrevMarkers[other] = m_blendPrevMarkers[side];
		m_blendNextMarkers[other] = m_blendNextMarkers[side];
		m_blendLines[other] = m_blendLines[side];
	}
	return &m_up;
}
