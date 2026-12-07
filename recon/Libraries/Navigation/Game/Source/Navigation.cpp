#include "Libraries/Navigation/Game/Source/Navigation.h"

#include <string.h>

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include <windows.h>
#include "SumoHash.h"

#include "NavTrafficRoute.h"
#include "NavTrafficRouteNode.h"
#include "NavTrafficSpawn.h"
#include "NavBlockerMesh.h"
#include "NavSpatialGroup.h"
#include "NavStart.h"
#include <stdio.h>
#include "SeCore/Common/SeClockManager.h"

#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/SlPhysicsManagerClass.h"
#include <math.h>
#include <float.h>

#include "SlCore/Common/SlDebug.h"
#include "Libraries/Navigation/Game/Source/NavLoader.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineLocation.h"
#include "Libraries/Navigation/Game/Source/NavRacingLineTracker.h"
#include "ATG/SumoLibraries/Sdk/SlPhysics/Common/Shared/SlAeroplane.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "Libraries/Navigation/Common/Source/SplineCatmullRom.h"

Siff::NavData::Navigation* Siff::NavData::Navigation::s_pNavigation;                                           // 0x00E9A9D8  Siff::NavData::Navigation::s_pNavigation

namespace
{
	const unsigned int kNavRandom_Words = 624;
	const unsigned int kNavRandom_Shift = 397;
	const unsigned int kNavRandom_Twist = 0x9908B0DF;

	const unsigned int kNavigationVersion = 9;
	const float kDefaultHeightAbove = 10000.0f;

	const float kCrossSectionDelta = 0.001f;
	const float kCrossSectionLastBefore = 0.999f;

	const double kFractionLimit = 100.0;
	const float kMiddle = 0.5f;

	const float kStraightLimit = 0.01f;

	const float kSideMargin = 9.0f;
	const float kForceScale = 0.01f;
	const int kNeighbourPasses = 2;
	const int kSideRange = 9;
	const double kSideAverage = 11.0;
	const double kSideDistance = 25.0;
}

namespace Siff
{
	namespace NavData
	{
		int Navigation::GetRacingLineIndex(Siff::NavData::NavRacingLine* line) const
		{
			if (line == 0)
			{
				return -1;
			}
			return static_cast<int>(line - Siff::NavData::Navigation::s_pNavigation->m_pRacingLines);
		}

		float Navigation::GetTrackDistTo(float from, float to) const
		{
			float distance = to - from;
			const float half = static_cast<float>(m_trackLength * 0.5);
			if (distance > half)
			{
				while (distance > half)
				{
					distance = distance - m_trackLength;
				}
				return distance;
			}
			const float lower = -half;
			if (distance < lower)
			{
				while (distance < lower)
				{
					distance = distance + m_trackLength;
				}
			}
			return distance;
		}

		float Navigation::GetTrackDistToMetres(float from, float to, float length) const
		{
			float distance = to - from;
			const double half = length * 0.5;
			if (distance > half)
			{
				while (distance > half)
				{
					distance = distance - length;
				}
				return distance;
			}
			const double lower = -half;
			if (distance < lower)
			{
				while (distance < lower)
				{
					distance = distance + length;
				}
			}
			return distance;
		}

		float Navigation::AddTrackDist(float position, float add) const
		{
			float distance = position + add;
			if (distance > m_trackLength)
			{
				while (distance > m_trackLength)
				{
					distance = distance - m_trackLength;
				}
				return distance;
			}
			while (distance < 0.0f)
			{
				distance = distance + m_trackLength;
			}
			return distance;
		}
	}

// A racing line's segment (none past the last one), and the reference to a racing line through
// a link (none when the line does not pass through it).
	Siff::NavData::NavRacingLineSeg* NavData::NavRacingLine::GetSegment(unsigned int index) const
	{
		if (index < m_count)
		{
			return &m_pSegments[index];
		}
		return 0;
	}

	Siff::NavData::NavRacingLineRef* NavData::NavWaypointLink::FindRacingLineRef(const Siff::NavData::NavRacingLine* line) const
	{
		for (unsigned int i = 0; i < m_numLines; ++i)
		{
			if (m_pLines[i].m_pLine == line)
			{
				return &m_pLines[i];
			}
		}
		return 0;
	}
}

// the current grid name (16 bytes; FindGridPosition compares its first four inline, nothing in
// this build sets it, FixupPointers clears it)
char g_Navigation_GridName[16];                                             // 0x00E9A304

namespace Siff
{
	namespace NavData
	{
		Siff::NavData::NavTrackMarker* NavWaypoint::FindTrackMarker(Siff::NavData::NavTrackMarker::eType type) const
		{
			Siff::NavData::NavTrackMarker* const* const markers = m_pTrackMarkers;
			for (unsigned int i = 0; i < m_trackMarkerCount; ++i)
			{
				if (markers[i]->m_type == type)
				{
					return m_pTrackMarkers[i];
				}
			}
			return 0;
		}

		int NavRacingLine::GetNearestSeg(SlSimdMath::SlVector4& point)
		{
			using namespace SlSimdMath;
			int nearest = -1;
			SlSimdFloat best;
			SlVec(_mm_set_ss(FLT_MAX)).Store(best);
			const Siff::NavData::NavRacingLineSeg* segment = m_pSegments;
			for (int i = 0; i < static_cast<int>(m_count); ++i, ++segment)
			{
				const SlVec offset = SlVec(segment->m_position) - SlVec(point);
				SlSimdFloat squared;
				Dot3(offset, offset).Store(squared);
				if (_mm_cvtss_f32(squared.m_value) < _mm_cvtss_f32(best.m_value))
				{
					nearest = i;
					best = squared;
				}
			}
			return nearest;
		}

		Siff::NavData::NavTrackMarker* Navigation::FindGridPosition(unsigned int slot)
		{
			Siff::NavData::NavTrackMarker* found = 0;
			for (unsigned int i = 0; i < m_markerCount; ++i)
			{
				Siff::NavData::NavTrackMarker* const marker = &m_pMarkers[i];
				if (marker->m_nodeUid != slot)
				{
					continue;
				}
				const Siff::NavData::NavTrackMarker::eType type = marker->m_type;
				if (type == Siff::NavData::NavTrackMarker::eType_Grid)
				{
					found = marker;
				}
				else if (type == Siff::NavData::NavTrackMarker::eType_NamedGrid && g_Navigation_GridName[0] != '\0' && strcmp(marker->m_name, g_Navigation_GridName) == 0)
				{
					return &m_pMarkers[i];
				}
			}
			return found;
		}
	}

	void NavData::NavRacingLine::GetPosition(int segment, float across, float along, SlSimdMath::SlVector4* out) const
	{
		int next;
		if (m_looped == 0)
		{
			next = segment < static_cast<int>(m_count) - 1 ? segment + 1 : segment;
		}
		else
		{
			next = (segment + 1) % static_cast<int>(m_count);
		}
		const Siff::NavData::NavWaypointLink* const from = m_pSegments[segment].m_pLink;
		const Siff::NavData::NavWaypointLink* const to = m_pSegments[next].m_pLink;
		const float stay = 1.0f - along;
		const float inner = 1.0f - across;
		const SlSimdMath::SlVec start = SlSimdMath::SlVec(to->m_crossSectionStart) * along + SlSimdMath::SlVec(from->m_crossSectionStart) * stay;
		const SlSimdMath::SlVec end = SlSimdMath::SlVec(to->m_crossSectionEnd) * along + SlSimdMath::SlVec(from->m_crossSectionEnd) * stay;
		(end * inner + start * across).Store(*out);
	}

// The waypoints (0xB0 bytes, count) and the track markers (0x60 bytes, count; the type, the index of its group): a waypoint by index, the first
// marker of a type, the next marker of the same type after one (and of the same group when
// asked), and the number of markers of a type.
	Siff::NavData::NavWaypoint* NavData::Navigation::GetWaypoint(int index)
	{
		if (index < static_cast<int>(m_waypointCount))
		{
			return &m_pWaypoints[index];
		}
		return 0;
	}

	Siff::NavData::NavTrackMarker* NavData::Navigation::FindTrackMarker(Siff::NavData::NavTrackMarker::eType type) const
	{
		for (unsigned int i = 0; i < m_markerCount; ++i)
		{
			if (m_pMarkers[i].m_type == type)
			{
				return &m_pMarkers[i];
			}
		}
		return 0;
	}

	Siff::NavData::NavTrackMarker* NavData::Navigation::FindNextTrackMarker(void* marker, unsigned int sameGroup) const
	{
		Siff::NavData::NavTrackMarker* const markers = m_pMarkers;
		const Siff::NavData::NavTrackMarker* const after = static_cast<const Siff::NavData::NavTrackMarker*>(marker);
		for (unsigned int i = static_cast<unsigned int>(after - markers) + 1; i < m_markerCount; ++i)
		{
			const Siff::NavData::NavTrackMarker* const candidate = &markers[i];
			if (candidate->m_type == after->m_type && (sameGroup == 0 || candidate->m_nodeUid == after->m_nodeUid))
			{
				return &markers[i];
			}
		}
		return 0;
	}

	unsigned int NavData::Navigation::CountTrackMarkersOfType(Siff::NavData::NavTrackMarker::eType type) const
	{
		unsigned int count = 0;
		int left = static_cast<int>(m_markerCount);
		for (const Siff::NavData::NavTrackMarker* marker = m_pMarkers; left != 0; ++marker, --left)
		{
			if (marker->m_type == type)
			{
				++count;
			}
		}
		return count;
	}
}

// The navigation code's random numbers: a Mersenne twister of 624 words (the next
// word's index, NavRandom_Next in NavRacingLineTracker.cpp draws them). Seeding
// fills the words from the seed and regenerates them; each word is regenerated from itself, the
// next word and the word 397 on.
unsigned int g_NavRandom_State[624];                                 // 0x00E99940

void NavRandom_Refill()
{
	for (unsigned int i = 0; i < kNavRandom_Words; ++i)
	{
		unsigned int next = i + 1;
		if (next == kNavRandom_Words)
		{
			next = 0;
		}
		const unsigned int bits = ((g_NavRandom_State[next] ^ g_NavRandom_State[i]) & 0x7FFFFFFF) ^ g_NavRandom_State[i];
		unsigned int other = i + kNavRandom_Shift;
		if (other >= kNavRandom_Words)
		{
			other = i - (kNavRandom_Words - kNavRandom_Shift);
		}
		g_NavRandom_State[i] = g_NavRandom_State[other] ^ (bits >> 1);
		if ((bits & 1) != 0)
		{
			g_NavRandom_State[i] ^= kNavRandom_Twist;
		}
	}
}

void NavRandom_Seed(unsigned int seed)
{
	g_NavRandom_State[0] = seed;
	g_NavRandom_Index = 0;
	for (unsigned int i = 1; i < kNavRandom_Words; ++i)
	{
		g_NavRandom_State[i] = (g_NavRandom_State[i - 1] ^ (g_NavRandom_State[i - 1] >> 30)) * 0x6C078965 + i;
	}
	NavRandom_Refill();
}

char* g_Navigation_pBaseAddress;                                             // 0x00E9A9D4  g_pBaseAddress

namespace
{
	template <typename T>
	void FixupPointer(T*& pointer)
	{
		if (pointer != 0)
		{
			pointer = reinterpret_cast<T*>(reinterpret_cast<unsigned int>(pointer) + g_Navigation_pBaseAddress);
		}
	}

	// the same fixup with the base address already read
	template <typename T>
	void FixupPointer(T*& pointer, char* base)
	{
		if (pointer != 0)
		{
			pointer = reinterpret_cast<T*>(reinterpret_cast<unsigned int>(pointer) + base);
		}
	}
}

namespace Siff
{
	namespace NavData
	{
		void NavTri::FixupPointers()
		{
			for (int i = 0; i < 3; ++i)
			{
				FixupPointer(m_pCorners[i]);
				FixupPointer(m_pLinks[i]);
				FixupPointer(m_pEdgeNormals[i]);
			}
			FixupPointer(m_pPlanePoint);
		}

		void NavWaypoint::FixupPointers()
		{
			FixupPointer(m_ppIncoming);
			FixupPointer(m_pLinks);
			FixupPointer(m_pTrackMarkers);
			FixupPointer(m_pMergeWaypoint);
			for (unsigned int i = 0; i < m_linkCount; ++i)
			{
				m_pLinks[i].FixupPointers();
			}
			for (unsigned int i = 0; i < m_incomingCount; ++i)
			{
				FixupPointer(m_ppIncoming[i]);
			}
			for (unsigned int i = 0; i < m_trackMarkerCount; ++i)
			{
				FixupPointer(m_pTrackMarkers[i]);
			}
			m_scale = 1.0f;
		}

		void NavWaypointLink::FixupPointers()
		{
			char* const base = g_Navigation_pBaseAddress;
			FixupPointer(m_pFrom, base);
			FixupPointer(m_pTo, base);
			FixupPointer(m_pCrossSectionPoints, base);
			FixupPointer(m_pLines, base);
			FixupPointer(m_pSpatialGroup, base);
			for (unsigned int i = 0; i < m_numLines; ++i)
			{
				FixupPointer(m_pLines[i].m_pLine, base);
			}
			m_pFirstTracker = 0;
		}

// The navigation data is loaded as one block whose pointers are offsets from its start: fixing
// it up (once, version 9 only) adds the block's address (g_pBaseAddress) to each non-null one,
// record by record. The racing lines' segments, the traffic route nodes' distances along their
// route and the height above the track (10000 by default) are set up on the way; the turn types
// come last.
		void Navigation::FixupPointers()
		{
			if (m_fixedUp != 0)
			{
				return;
			}
			m_fixedUp = 1;
			g_Navigation_pBaseAddress = reinterpret_cast<char*>(this);
			NavRandom_Seed(GetTickCount());
			if (m_version != kNavigationVersion)
			{
				Siff::NavData::Navigation::s_pNavigation = 0;
				return;
			}
			SetNavigation(this);
			FixupPointer(m_pData40);
			FixupPointer(m_pData44);
			FixupPointer(m_pTris);
			FixupPointer(m_pWaypoints);
			FixupPointer(m_pRacingLines);
			FixupPointer(m_pMarkers);
			FixupPointer(m_pTrafficRoutes);
			FixupPointer(m_pTrafficSpawns);
			FixupPointer(m_pBlockerMeshes);
			FixupPointer(m_pData64);
			FixupPointer(m_pSpatialGroups);
			FixupPointer(m_pGridGroups);
			for (unsigned int i = 0; i < m_triCount; ++i)
			{
				m_pTris[i].FixupPointers();
			}
			for (unsigned int i = 0; i < m_waypointCount; ++i)
			{
				m_pWaypoints[i].FixupPointers();
			}
			for (unsigned int i = 0; i < m_lineCount; ++i)
			{
				Siff::NavData::NavRacingLine& line = m_pRacingLines[i];
				FixupPointer(line.m_pSegments);
				for (int segment = 0; segment < static_cast<int>(line.m_count); ++segment)
				{
					FixupPointer(line.m_pSegments[segment].m_pLink);
				}
			}
			for (unsigned int i = 0; i < m_markerCount; ++i)
			{
				Siff::NavData::NavTrackMarker& marker = m_pMarkers[i];
				FixupPointer(marker.m_pWaypoint);
				FixupPointer(marker.m_pLinkedMarker);
				g_Navigation_GridName[0] = '\0';
			}
			for (unsigned int i = 0; i < m_trafficRouteCount; ++i)
			{
				Siff::NavData::NavTrafficRoute& route = m_pTrafficRoutes[i];
				FixupPointer(route.m_pNodes);
				float distance = 0.0f;
				for (int node = 0; node < route.m_nodeCount; ++node)
				{
					route.m_pNodes[node].m_distance = distance;
					distance += route.m_pNodes[node].m_length;
				}
			}
			for (unsigned int i = 0; i < m_trafficSpawnCount; ++i)
			{
				FixupPointer(m_pTrafficSpawns[i].m_pData30);
			}
			for (unsigned int i = 0; i < m_blockerMeshCount; ++i)
			{
				FixupPointer(m_pBlockerMeshes[i].m_pData4);
			}
			for (unsigned int i = 0; i < m_spatialGroupCount; ++i)
			{
				Siff::NavData::NavSpatialGroup& group = m_pSpatialGroups[i];
				FixupPointer(group.m_pItems);
				for (unsigned int item = 0; item < group.m_itemCount; ++item)
				{
					FixupPointer(group.m_pItems[item]);
				}
			}
			for (unsigned int i = 0; i < m_numGridGroups; ++i)
			{
				FixupPointer(m_pGridGroups[i].m_pMarker);
			}
			if (m_heightAbove == 0.0f)
			{
				m_heightAbove = kDefaultHeightAbove;
			}
			CalcTurnTypes();
		}
	}
}

// Racing lines switched on and off by marker: the line switch markers (type 0x30) whose group is
// the hash of the name; the racing lines of each one's waypoint's first link lose (enable) or
// gain (disable) the disabled flag 0x80, and with the second argument 0x200 too. Each line is
// reported; the number of lines is returned.

unsigned int Navigation_sumohash(const unsigned char* k, unsigned int length)
{
	return SumoHash::Bytes(k, length);
}

namespace Siff
{
	namespace NavData
	{
		int Navigation::EnableRacingLinesUsingMarker(const char* name, unsigned int also200)
		{
			const unsigned int group = Navigation_sumohash(reinterpret_cast<const unsigned char*>(name), strlen(name));
			Siff::NavData::NavTrackMarker* marker = 0;
			for (unsigned int i = 0; i < m_markerCount; ++i)
			{
				if (m_pMarkers[i].m_type == Siff::NavData::NavTrackMarker::eType_LineSwitch && m_pMarkers[i].m_nodeUid == group)
				{
					marker = &m_pMarkers[i];
					break;
				}
			}
			int count = 0;
			while (marker != 0)
			{
				if (marker->m_pWaypoint != 0)
				{
					for (unsigned int i = 0; i < marker->m_pWaypoint->m_pLinks->m_numLines; ++i)
					{
						marker->m_pWaypoint->m_pLinks->m_pLines[i].m_pLine->m_flags &= ~Siff::NavData::NavRacingLine::eLineFlag_Disabled;
						if (also200 != 0)
						{
							marker->m_pWaypoint->m_pLinks->m_pLines[i].m_pLine->m_flags &= ~Siff::NavData::NavRacingLine::eLineFlag_Blocked;
						}
						++count;
						SlDebugPrintfNoLevel("%s(%d)\n", "..\\Source\\Navigation.cpp", 0x1202);
						SlDebugPrintf(SlDebugLevel_Info, "Enabled Racing Line %d using marker %s",
							Siff::NavData::Navigation::s_pNavigation->GetRacingLineIndex(marker->m_pWaypoint->m_pLinks->m_pLines[i].m_pLine), name);
					}
				}
				marker = static_cast<Siff::NavData::NavTrackMarker*>(FindNextTrackMarker(marker, 1));
			}
			return count;
		}

		int Navigation::DisableRacingLinesUsingMarker(const char* name, unsigned int also200)
		{
			const unsigned int group = Navigation_sumohash(reinterpret_cast<const unsigned char*>(name), strlen(name));
			Siff::NavData::NavTrackMarker* marker = 0;
			for (unsigned int i = 0; i < m_markerCount; ++i)
			{
				if (m_pMarkers[i].m_type == Siff::NavData::NavTrackMarker::eType_LineSwitch && m_pMarkers[i].m_nodeUid == group)
				{
					marker = &m_pMarkers[i];
					break;
				}
			}
			int count = 0;
			while (marker != 0)
			{
				if (marker->m_pWaypoint != 0)
				{
					for (unsigned int i = 0; i < marker->m_pWaypoint->m_pLinks->m_numLines; ++i)
					{
						marker->m_pWaypoint->m_pLinks->m_pLines[i].m_pLine->m_flags |= Siff::NavData::NavRacingLine::eLineFlag_Disabled;
						if (also200 != 0)
						{
							marker->m_pWaypoint->m_pLinks->m_pLines[i].m_pLine->m_flags |= Siff::NavData::NavRacingLine::eLineFlag_Blocked;
						}
						++count;
						SlDebugPrintfNoLevel("%s(%d)\n", "..\\Source\\Navigation.cpp", 0x1222);
						SlDebugPrintf(SlDebugLevel_Info, "Disabled Racing Line %d using marker %s",
							Siff::NavData::Navigation::s_pNavigation->GetRacingLineIndex(marker->m_pWaypoint->m_pLinks->m_pLines[i].m_pLine), name);
					}
				}
				marker = static_cast<Siff::NavData::NavTrackMarker*>(FindNextTrackMarker(marker, 1));
			}
			return count;
		}
	}
}

char g_Navigation_ExposedName[0x40];                                         // 0x00E9A318
int Siff::NavData::Navigation::ms_iNearestWaypointSearchRequests;            // 0x00E9A9F8
int Siff::NavData::Navigation::ms_iNearestWaypointSearchRequestRecentPeak;   // 0x00E9AA00

namespace Siff
{
	namespace NavData
	{
		int NavRacingLine::GetNext(int index) const
		{
			if (m_looped != 0)
			{
				return (index + 1) % static_cast<int>(m_count);
			}
			if (index < static_cast<int>(m_count) - 1)
			{
				return index + 1;
			}
			return index;
		}

// The current navigation (s_pNavigation) and its per-frame update. Setting it names its debug
// values "Navigation" (their group stays empty in this build); clearing it drops them. Each
// frame the search counters start again from zero (the most per frame is kept, and the most in
// the last 120 frames is cleared every 120 frames), then each 3D racing line still being built
// steps once: its forces worked out and applied.
		void Navigation::SetNavigation(Navigation* navigation)
		{
			Siff::NavData::Navigation::s_pNavigation = navigation;
			if (navigation != 0)
			{
				sprintf(g_Navigation_ExposedName, "Navigation");
				g_Navigation_ExposedValues = 0;
				if (SlPhysicsManager::ms_pConnectionListener != 0)
				{
					g_Navigation_ExposedValues = 0;
				}
			}
			else if (g_Navigation_ExposedValues != 0)
			{
				g_Navigation_ExposedValues = 0;
			}
		}

		// the searches this update; the recent peaks start again every 120th update
		void Navigation::ClearNearestWaypointSearchRequestCount()
		{
			ms_iNearestWaypointSearchRequests = 0;
			if (SeClockManager::ms_pSE_RTTI_SINGLETON->m_updateTicks % 120 == 0)
			{
				ms_iNearestWaypointSearchRequestRecentPeak = 0;
			}
		}

		void Navigation::Update()
		{
			NavRacingLineTracker::ClearRandomSearchRequestCount();
			NavRacingLineLocation::ClearBigSearchRequestCount();
			ClearNearestWaypointSearchRequestCount();
			if (Siff::NavData::Navigation::s_pNavigation != 0)
			{
				OnUpdate();
			}
		}

		void Navigation::OnUpdate()
		{
			Navigation* const navigation = Siff::NavData::Navigation::s_pNavigation;
			if (navigation->m_p3DRacingLines == 0)
			{
				return;
			}
			for (unsigned int i = 0; i < navigation->m_lineCount; ++i)
			{
				NavBuild3DRacingLine& line = navigation->m_p3DRacingLines[i];
				if (line.m_iterationsLeft > 0)
				{
					line.CalcForces();
					line.ApplyForcesAndConstraints();
					--line.m_iterationsLeft;
				}
			}
		}

		Siff::NavData::NavTrackMarker* Navigation::FindTrackMarkerLinkedTo(Siff::NavData::NavTrackMarker* linked, Siff::NavData::NavTrackMarker::eType type, unsigned int nodeUid) const
		{
			for (unsigned int i = 0; i < m_markerCount; ++i)
			{
				if (m_pMarkers[i].m_type == type && m_pMarkers[i].m_pLinkedMarker == linked && m_pMarkers[i].m_nodeUid == nodeUid)
				{
					return &m_pMarkers[i];
				}
			}
			return 0;
		}
	}

	namespace NavData
	{
// A position on the link's surface a fraction t of the way across, and the surface's up there:
// between the cross-section's ends, or between the two cross-section points either side of t
// (the last pair at the far end); the up is the forward direction crossed with the direction
// across, which between points blends the directions of the pieces before and after.
		SlSimdMath::SlVector4 NavWaypointLink::GetPointOnCrossSection(float t) const
		{
			const unsigned int count = m_numCrossSectionPoints;
			if (count <= 1)
			{
				return m_pFrom->m_position;
			}
			if (t <= 0.0f)
			{
				return m_pCrossSectionPoints[0];
			}
			if (t >= 1.0f)
			{
				return m_pCrossSectionPoints[count - 1];
			}
			const float step = 1.0f / (static_cast<float>(count) - 1.0f);
			const int index = static_cast<int>(t / step);
			const float frac = (t - static_cast<float>(index) * step) / step;
			const int last = static_cast<int>(count) - 1;
			if (index < last)
			{
				int previous = index - 1;
				if (previous < 0)
				{
					previous = 0;
				}
				int next = index + 1;
				if (next >= static_cast<int>(count))
				{
					next = last;
				}
				int afterNext = index + 2;
				if (afterNext >= static_cast<int>(count))
				{
					afterNext = last;
				}
				SlSimdMath::SlVector4 point;
				SplineCatmullRom(&point, m_pCrossSectionPoints[previous], m_pCrossSectionPoints[index],
					m_pCrossSectionPoints[next], m_pCrossSectionPoints[afterNext], frac);
				return point;
			}
			return m_pCrossSectionPoints[count - 1];
		}

		SlSimdMath::SlVector4 NavWaypointLink::GetCrossSectionUp(float t) const
		{
			using namespace SlSimdMath;
			double before = static_cast<double>(t) - kCrossSectionDelta;
			if (before < 0.0)
			{
				before = 0.0;
			}
			else if (before > kCrossSectionLastBefore)
			{
				before = kCrossSectionLastBefore;
			}
			double after = static_cast<double>(t) + kCrossSectionDelta;
			if (after < kCrossSectionDelta)
			{
				after = kCrossSectionDelta;
			}
			else if (after > 1.0)
			{
				after = 1.0;
			}
			const SlVector4 from = GetPointOnCrossSection(static_cast<float>(before));
			const SlVector4 to = GetPointOnCrossSection(static_cast<float>(after));
			const SlVec across = Normalise3(SlVec(from) - SlVec(to));
			return Cross3(SlVec(m_forward), across);
		}
	}
}

namespace
{
	inline int ClampIndex(int index, int last)
	{
		if (index < 0)
		{
			return 0;
		}
		if (index > last)
		{
			return last;
		}
		return index;
	}
}

namespace Siff
{
	namespace NavData
	{
		SlSimdMath::SlVector4* NavWaypointLink::GetPositionOnSurface(float t, SlSimdMath::SlVector4* position,
			SlSimdMath::SlVector4* up) const
		{
			using namespace SlSimdMath;
			const unsigned int count = m_numCrossSectionPoints;
			if (count < 2)
			{
				const SlVec end(m_crossSectionEnd);
				(SlVec::Splat(t) * end + SlVec::Splat(1.0f - t) * SlVec(m_crossSectionStart)).Store(*position);
				const SlVec across = Normalise3(end - SlVec(m_crossSectionStart));
				if (up != 0)
				{
					Cross3(across, SlVec(m_forward)).Store(*up);
				}
				return position;
			}
			const int last = static_cast<int>(count - 1);
			const float pieces = static_cast<float>(count - 1);
			int index = ClampIndex(static_cast<int>(floor(static_cast<double>(pieces * t))), last);
			int next = ClampIndex(index + 1, last);
			if (index == last)
			{
				--index;
			}
			else if (next == 0)
			{
				next = 1;
			}
			const float step = 1.0f / pieces;
			const float frac = (t - step * static_cast<float>(index)) / step;
			const float rest = 1.0f - frac;
			(SlVec::Splat(frac) * SlVec(m_pCrossSectionPoints[next]) + SlVec::Splat(rest) * SlVec(m_pCrossSectionPoints[index])).Store(*position);
			if (up == 0)
			{
				return position;
			}
			const SlVec piece = Normalise3(SlVec(m_pCrossSectionPoints[next]) - SlVec(m_pCrossSectionPoints[index]));
			const int previous = ClampIndex(index - 1, last);
			const int afterNext = ClampIndex(next + 1, last);
			SlVec before = piece;
			SlVec after = piece;
			if (previous < index)
			{
				before = SlVec(m_pCrossSectionPoints[index]) - SlVec(m_pCrossSectionPoints[previous]);
			}
			if (next < afterNext)
			{
				after = SlVec(m_pCrossSectionPoints[afterNext]) - SlVec(m_pCrossSectionPoints[next]);
			}
			const SlVec across = Normalise3(Normalise3(after) * SlVec::Splat(frac) + Normalise3(before) * SlVec::Splat(rest));
			Cross3(across, SlVec(m_forward)).Store(*up);
			return position;
		}
	}
}

// A position on a racing line's segment: a fraction across the segment's link and one across the
// next segment's link (each out of range, beyond 100 either way, taken as the middle), blended a
// fraction along the segment; the up blends the two links' ups. A segment off the line gives the
// origin (and an up of +x on the surface, +y on the cross-section).

namespace
{
	inline void Sanitise(float& fraction)
	{
		if (!(fraction > -kFractionLimit && fraction < kFractionLimit))
		{
			fraction = kMiddle;
		}
	}
}

namespace Siff
{
	namespace NavData
	{
		void NavRacingLine::GetPositionOnSurface(int segment, float across, float nextAcross, float along,
			SlSimdMath::SlVector4* position, SlSimdMath::SlVector4* up) const
		{
			using namespace SlSimdMath;
			Sanitise(across);
			Sanitise(nextAcross);
			Sanitise(along);
			if (segment < 0 || segment >= static_cast<int>(m_count))
			{
				SlVec(_mm_setzero_ps()).Store(*position);
				if (up != 0)
				{
					*up = g_SlVector4_XAxis;
				}
				return;
			}
			const NavWaypointLink* const nextLink = m_pSegments[GetNext(segment)].m_pLink;
			SlVector4 fromUp = SlVec::Splat(0.0f);
			SlVector4 toUp = SlVec::Splat(0.0f);
			SlVector4* fromUpOut = 0;
			SlVector4* toUpOut = 0;
			if (up != 0)
			{
				fromUpOut = &fromUp;
				toUpOut = &toUp;
			}
			SlVector4 from;
			SlVector4 to;
			m_pSegments[segment].m_pLink->GetPositionOnSurface(across, &from, fromUpOut);
			nextLink->GetPositionOnSurface(nextAcross, &to, toUpOut);
			const float rest = 1.0f - along;
			const SlVec point = SlVec::Splat(rest) * SlVec(from) + SlVec::Splat(along) * SlVec(to);
			if (up != 0)
			{
				Normalise3(SlVec::Splat(rest) * SlVec(fromUp) + SlVec::Splat(along) * SlVec(toUp)).Store(*up);
			}
			point.Store(*position);
		}

		void NavRacingLine::GetPointOnCrossSection(int segment, float across, float nextAcross, float along,
			SlSimdMath::SlVector4* point, SlSimdMath::SlVector4* up) const
		{
			using namespace SlSimdMath;
			Sanitise(across);
			Sanitise(nextAcross);
			Sanitise(along);
			if (segment < 0 || segment >= static_cast<int>(m_count))
			{
				SlVec(cZero).Store(*point);
				if (up != 0)
				{
					*up = g_SlVector4_YAxis;
				}
				return;
			}
			const NavWaypointLink* const link = m_pSegments[segment].m_pLink;
			const NavWaypointLink* const nextLink = m_pSegments[GetNext(segment)].m_pLink;
			const SlVector4 from = link->GetPointOnCrossSection(across);
			const SlVector4 to = nextLink->GetPointOnCrossSection(nextAcross);
			const float rest = 1.0f - along;
			(SlVec::Splat(rest) * SlVec(from) + SlVec::Splat(along) * SlVec(to)).Store(*point);
			if (up != 0)
			{
				const SlVector4 fromUp = link->GetCrossSectionUp(across);
				const SlVector4 toUp = nextLink->GetCrossSectionUp(nextAcross);
				Normalise3(SlVec::Splat(rest) * SlVec(fromUp) + SlVec::Splat(along) * SlVec(toUp)).Store(*up);
			}
		}
	}

// Where a racing line segment's position lies across its link: its distance from the start of the
// link's cross-section over the cross-section's width, moved by an offset (as a distance) and kept
// within 0 .. 1, then within the link's range.
	namespace NavData
	{
		float NavRacingLineSeg::GetRacingLineAcross(float* offset) const
		{
			using namespace SlSimdMath;
			const NavWaypointLink* const link = m_pLink;
			const SlVec fromStart = SlVec(m_position) - SlVec(link->m_crossSectionStart);
			const SlVec width = SlVec(link->m_crossSectionEnd) - SlVec(link->m_crossSectionStart);
			float across = Sqrt(LengthSq3(fromStart)).X() / Sqrt(LengthSq3(width)).X();
			if (*offset != 0.0f)
			{
				const float shift = *offset / Sqrt(LengthSq3(width)).X();
				across = shift + across;
				if (0.0f > across)
				{
					across = 0.0f;
				}
				else if (1.0f < across)
				{
					across = 1.0f;
				}
			}
			if (across < link->m_minCrossSection)
			{
				return link->m_minCrossSection;
			}
			if (across > link->m_maxCrossSection)
			{
				return link->m_maxCrossSection;
			}
			return across;
		}
	}

// Each racing line segment's turn type: the direction to the next segment crossed with the
// surface's up where the line crosses the link, against the direction to the segment after that -
// a right turn (2) beyond 0.01, a left turn (1) below -0.01, else straight (0). The lines are taken
// as looped.

	namespace NavData
	{
		void Navigation::CalcTurnTypes()
		{
			using namespace SlSimdMath;
			for (unsigned int i = 0; i < m_lineCount; ++i)
			{
				const NavRacingLine& line = m_pRacingLines[i];
				for (int index = 0; index < static_cast<int>(line.m_count); ++index)
				{
					const int count = static_cast<int>(line.m_count);
					NavRacingLineSeg& segment = line.m_pSegments[index];
					const int next = (index + 1) % count;
					const int afterNext = (next + 1) % count;
					const SlVec direction = Normalise3(SlVec(line.m_pSegments[next].m_position) - SlVec(segment.m_position));
					const SlVector4 up = segment.m_pLink->GetCrossSectionUp(segment.m_across);
					const SlVec ahead = Normalise3(SlVec(line.m_pSegments[afterNext].m_position) - SlVec(segment.m_position));
					const float turn = Dot3(Cross3(direction, SlVec(up)), ahead).X();
					if (turn > kStraightLimit)
					{
						segment.m_turnType = kTurn_Right;
					}
					else if (turn < -kStraightLimit)
					{
						segment.m_turnType = kTurn_Left;
					}
					else
					{
						segment.m_turnType = kTurn_Straight;
					}
				}
			}
		}
	}

	namespace NavData
	{
		void NavBuild3DRacingLineSeg::Shift(float distance)
		{
			const float width = m_pLink->m_width;
			if (!(width > FLT_EPSILON))
			{
				return;
			}
			const float margin = kSideMargin / width;
			float across = distance / width + m_across;
			if (!(margin < 0.5f))
			{
				across = 0.5f;
			}
			else if (across < margin)
			{
				across = margin;
			}
			else if (across > 1.0f - margin)
			{
				across = 1.0f - margin;
			}
			m_across = across;
			m_position = m_pLink->GetPointOnCrossSection(across);
		}

		void NavBuild3DRacingLine::CalcForces()
		{
			using namespace SlSimdMath;
			for (int pass = 1; pass <= kNeighbourPasses; ++pass)
			{
				float weight = 1.0f - static_cast<float>(pass - 1);
				weight = weight * weight;
				if (m_segmentCount <= 0)
				{
					continue;
				}
				const float strength = static_cast<float>(weight * static_cast<double>(kForceScale));
				for (int index = 0; index < m_segmentCount; ++index)
				{
					const int count = m_segmentCount;
					const int previous = (count - pass + index) % count;
					const int next = (index + 1 + pass - 1) % count;
					NavBuild3DRacingLineSeg& segment = m_pSegments[index];
					const SlVector4 up = segment.m_pLink->GetCrossSectionUp(segment.m_across);
					const SlVec side = Cross3(SlVec(m_pSegments[index].m_pLink->m_direction), SlVec(up));

					// pulled towards the line through the neighbours, which are pushed the other way
					const float toPrevious = Dot3(SlVec(m_pSegments[previous].m_position) - SlVec(m_pSegments[index].m_position), side).X();
					const float toNext = Dot3(SlVec(m_pSegments[next].m_position) - SlVec(m_pSegments[index].m_position), side).X();
					const float previousPull = toPrevious >= 0.0f ? toPrevious * toPrevious : -toPrevious * toPrevious;
					const float nextPull = toNext >= 0.0f ? toNext * toNext : -toNext * toNext;
					const float pull = nextPull + previousPull;
					(SlVec::Splat(strength) * side * SlVec::Splat(pull) + SlVec(m_pSegments[index].m_force)).Store(m_pSegments[index].m_force);
					(SlVec::Splat(strength) * side * SlVec::Splat(-previousPull) + SlVec(m_pSegments[previous].m_force)).Store(m_pSegments[previous].m_force);
					(SlVec::Splat(strength) * side * SlVec::Splat(-nextPull) + SlVec(m_pSegments[next].m_force)).Store(m_pSegments[next].m_force);

					// pushed off a side of the track the line keeps close to
					const NavBuild3DRacingLineSeg& self = m_pSegments[index];
					float fromStart = self.m_across * self.m_pLink->m_width;
					float fromEnd = (1.0f - self.m_across) * self.m_pLink->m_width;
					for (int k = 1; k <= kSideRange; ++k)
					{
						const NavBuild3DRacingLineSeg& before = m_pSegments[(count + index - k) % count];
						const NavBuild3DRacingLineSeg& after = m_pSegments[(index + k) % count];
						fromStart = before.m_across * before.m_pLink->m_width + fromStart;
						fromStart = after.m_across * after.m_pLink->m_width + fromStart;
						fromEnd = (1.0f - before.m_across) * before.m_pLink->m_width + fromEnd;
						fromEnd = (1.0f - after.m_across) * after.m_pLink->m_width + fromEnd;
					}
					fromStart = static_cast<float>(fromStart / kSideAverage);
					fromEnd = static_cast<float>(fromEnd / kSideAverage);
					if (fromStart < kSideDistance)
					{
						(SlVec::Splat(kForceScale) * side * SlVec::Splat(static_cast<float>(fromStart / kSideDistance))
							+ SlVec(m_pSegments[index].m_force)).Store(m_pSegments[index].m_force);
					}
					if (fromEnd < kSideDistance)
					{
						const float push = static_cast<float>(fromEnd / kSideDistance);
						(SlVec::Splat(kForceScale) * side * SlVec::Splat(-push)
							+ SlVec(m_pSegments[index].m_force)).Store(m_pSegments[index].m_force);
					}
				}
			}
		}

		void NavBuild3DRacingLine::ApplyForcesAndConstraints()
		{
			using namespace SlSimdMath;
			NavBuild3DRacingLineSeg* segment = m_pSegments;
			for (int index = 0; index < m_segmentCount; ++index, ++segment)
			{
				const SlVector4 up = segment->m_pLink->GetCrossSectionUp(segment->m_across);
				const SlVec side = Cross3(SlVec(segment->m_pLink->m_direction), SlVec(up));
				segment->Shift(Dot3(side, SlVec(segment->m_force)).X());
				SlVec(cZero).Store(segment->m_force);
			}
		}
	}

// EnableAllRacingLines: every racing line loses both disabled flags.
	void NavData::Navigation::EnableAllRacingLines()
	{
		for (unsigned int i = 0; i != m_lineCount; ++i)
		{
			m_pRacingLines[i].m_flags &= ~Siff::NavData::NavRacingLine::eLineFlag_Disabled;
			m_pRacingLines[i].m_flags &= ~Siff::NavData::NavRacingLine::eLineFlag_Blocked;
		}
	}
}
