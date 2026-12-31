// The layouts of the navigation data (.navpc). Its pointers have no relocations: Navigation::FixupPointers adds the data's address
// to the ones that are not 0.
#include "DataLayout.h"
#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Navigation/Game/Source/NavBlockerMesh.h"
#include "Libraries/Navigation/Game/Source/NavSpatialGroup.h"
#include "Libraries/Navigation/Game/Source/NavStart.h"
#include "Libraries/Navigation/Game/Source/NavTrafficRoute.h"
#include "Libraries/Navigation/Game/Source/NavTrafficSpawn.h"

namespace
{
	using namespace Siff::NavData;

	DC_MEMBERS(NavRacingLineRef)
	{
		DC_POINTER(NavRacingLineRef, m_pLine, 0x0),
		DC_PLAIN(NavRacingLineRef, m_segment, 0x4),
		DC_PLAIN(NavRacingLineRef, m_data, 0x8),
	};
	DC_LAYOUT(NavRacingLineRef, 0x10);

	DC_MEMBERS(NavWaypointLink)
	{
		DC_PLAIN(NavWaypointLink, m_direction, 0x0),
		DC_PLAIN(NavWaypointLink, m_crossSectionEnd, 0x10),
		DC_PLAIN(NavWaypointLink, m_crossSectionStart, 0x20),
		DC_PLAIN(NavWaypointLink, m_farCrossSectionStart, 0x30),
		DC_PLAIN(NavWaypointLink, m_farCrossSectionEnd, 0x40),
		DC_PLAIN(NavWaypointLink, m_forward, 0x50),
		DC_PLAIN(NavWaypointLink, m_planeDistance, 0x60),
		DC_PLAIN(NavWaypointLink, m_unknown64, 0x64),
		DC_PLAIN(NavWaypointLink, m_minCrossSection, 0x70),
		DC_PLAIN(NavWaypointLink, m_maxCrossSection, 0x74),
		DC_POINTER(NavWaypointLink, m_pFrom, 0x78),
		DC_POINTER(NavWaypointLink, m_pTo, 0x7C),
		DC_PLAIN(NavWaypointLink, m_length, 0x80),
		DC_PLAIN(NavWaypointLink, m_width, 0x84),
		DC_PLAIN(NavWaypointLink, m_numCrossSectionPoints, 0x88),
		DC_POINTER(NavWaypointLink, m_pCrossSectionPoints, 0x8C),
		DC_POINTER(NavWaypointLink, m_pFirstTracker, 0x90),
		DC_ARRAY(NavWaypointLink, m_pLines, 0x94, NavRacingLineRef, m_numLines),
		DC_PLAIN(NavWaypointLink, m_numLines, 0x98),
		DC_POINTER(NavWaypointLink, m_pSpatialGroup, 0x9C),
	};
	DC_LAYOUT(NavWaypointLink, 0xA0);

	DC_MEMBERS(NavWaypoint)
	{
		DC_PLAIN(NavWaypoint, m_position, 0x0),
		DC_PLAIN(NavWaypoint, m_up, 0x10),
		DC_PLAIN(NavWaypoint, m_side, 0x20),
		DC_PLAIN(NavWaypoint, m_unknown30, 0x30),
		DC_PLAIN(NavWaypoint, m_trackDist, 0x70),
		DC_PLAIN(NavWaypoint, m_flags, 0x74),
		DC_PLAIN(NavWaypoint, m_incomingCount, 0x78),
		DC_PLAIN(NavWaypoint, m_linkCount, 0x7C),
		DC_POINTER_ARRAY(NavWaypoint, m_ppIncoming, 0x80, m_incomingCount),
		DC_ARRAY(NavWaypoint, m_pLinks, 0x84, NavWaypointLink, m_linkCount),
		DC_PLAIN(NavWaypoint, m_scale, 0x88),
		DC_POINTER_ARRAY(NavWaypoint, m_pTrackMarkers, 0x8C, m_trackMarkerCount),
		DC_PLAIN(NavWaypoint, m_trackMarkerCount, 0x90),
		DC_PLAIN(NavWaypoint, m_heightAbove, 0x94),
		DC_PLAIN(NavWaypoint, m_heightBelow, 0x98),
		DC_PLAIN(NavWaypoint, m_lineFlags, 0x9C),
		DC_POINTER(NavWaypoint, m_pMergeWaypoint, 0xA0),
	};
	DC_LAYOUT(NavWaypoint, 0xB0);

	DC_MEMBERS(NavTri)
	{
		DC_PLAIN(NavTri, m_normal, 0x0),
		DC_POINTER(NavTri, m_pCorners, 0x10),
		DC_POINTER(NavTri, m_pLinks, 0x1C),
		DC_POINTER(NavTri, m_pEdgeNormals, 0x28),
		DC_PLAIN(NavTri, m_unknown34, 0x34),
		DC_POINTER(NavTri, m_pPlanePoint, 0x38),
	};
	DC_LAYOUT(NavTri, 0x40);

	DC_MEMBERS(NavRacingLineSeg)
	{
		DC_PLAIN(NavRacingLineSeg, m_position, 0x0),
		DC_PLAIN(NavRacingLineSeg, m_safePosition, 0x10),
		DC_PLAIN(NavRacingLineSeg, m_across, 0x20),
		DC_PLAIN(NavRacingLineSeg, m_safeAcross, 0x24),
		DC_POINTER(NavRacingLineSeg, m_pLink, 0x28),
		DC_PLAIN(NavRacingLineSeg, m_length, 0x2C),
		DC_PLAIN(NavRacingLineSeg, m_trackDist, 0x30),
		DC_PLAIN(NavRacingLineSeg, m_turnType, 0x34),
		DC_PLAIN(NavRacingLineSeg, m_unknown38, 0x38),
	};
	DC_LAYOUT(NavRacingLineSeg, 0x40);

	DC_MEMBERS(NavRacingLine)
	{
		DC_PLAIN(NavRacingLine, m_count, 0x0),
		DC_ARRAY(NavRacingLine, m_pSegments, 0x4, NavRacingLineSeg, m_count),
		DC_PLAIN(NavRacingLine, m_looped, 0x8),
		DC_PLAIN(NavRacingLine, m_flags, 0xC),
		DC_PLAIN(NavRacingLine, m_length, 0x10),
		DC_PLAIN(NavRacingLine, m_unknown14, 0x14),
	};
	DC_LAYOUT(NavRacingLine, 0x20);

	DC_MEMBERS(NavTrackMarker)
	{
		DC_PLAIN(NavTrackMarker, m_position, 0x0),
		DC_PLAIN(NavTrackMarker, m_forward, 0x10),
		DC_PLAIN(NavTrackMarker, m_up, 0x20),
		DC_PLAIN(NavTrackMarker, m_type, 0x30),
		DC_PLAIN(NavTrackMarker, m_unknown34, 0x34),
		DC_POINTER(NavTrackMarker, m_pWaypoint, 0x38),
		DC_PLAIN(NavTrackMarker, m_nodeUid, 0x3C),
		DC_PLAIN(NavTrackMarker, m_distance, 0x40),
		DC_POINTER(NavTrackMarker, m_pLinkedMarker, 0x44),
		DC_PLAIN(NavTrackMarker, m_unknown48, 0x48),
		DC_PLAIN(NavTrackMarker, m_driftSide, 0x4C),
		DC_PLAIN(NavTrackMarker, m_name, 0x50),
	};
	DC_LAYOUT(NavTrackMarker, 0x60);

	DC_MEMBERS(NavTrafficRoute)
	{
		DC_PLAIN(NavTrafficRoute, m_nodeCount, 0x0),
		DC_POINTER(NavTrafficRoute, m_pNodes, 0x4),
		DC_PLAIN(NavTrafficRoute, m_unknown8, 0x8),
	};
	DC_LAYOUT(NavTrafficRoute, 0x10);

	DC_MEMBERS(NavTrafficSpawn)
	{
		DC_PLAIN(NavTrafficSpawn, m_unknown0, 0x0),
		DC_POINTER(NavTrafficSpawn, m_pData30, 0x30),
		DC_PLAIN(NavTrafficSpawn, m_unknown34, 0x34),
	};
	DC_LAYOUT(NavTrafficSpawn, 0x40);

	DC_MEMBERS(NavBlockerMesh)
	{
		DC_PLAIN(NavBlockerMesh, m_unknown0, 0x0),
		DC_POINTER(NavBlockerMesh, m_pData4, 0x4),
		DC_PLAIN(NavBlockerMesh, m_unknown8, 0x8),
	};
	DC_LAYOUT(NavBlockerMesh, 0x10);

	DC_MEMBERS(NavSpatialGroup)
	{
		DC_PLAIN(NavSpatialGroup, m_itemCount, 0x0),
		DC_POINTER_ARRAY(NavSpatialGroup, m_pItems, 0x4, m_itemCount),
		DC_POINTER(NavSpatialGroup, m_pFirstTracker, 0x8),
		DC_PLAIN(NavSpatialGroup, m_visitPass, 0xC),
	};
	DC_LAYOUT(NavSpatialGroup, 0x10);

	DC_MEMBERS(NavStart)
	{
		DC_PLAIN(NavStart, m_kind, 0x0),
		DC_PLAIN(NavStart, m_rows, 0x4),
		DC_PLAIN(NavStart, m_spacing, 0x14),
		DC_PLAIN(NavStart, m_grid28, 0x28),
		DC_PLAIN(NavStart, m_rowShift, 0x2C),
		DC_POINTER(NavStart, m_pMarker, 0x30),
		DC_PLAIN(NavStart, m_startDistance, 0x34),
		DC_PLAIN(NavStart, m_unknown38, 0x38),
	};
	DC_LAYOUT(NavStart, 0x40);

	DC_MEMBERS(Navigation)
	{
		DC_PLAIN(Navigation, m_unknown0, 0x0),
		DC_PLAIN(Navigation, m_version, 0x4),
		DC_PLAIN(Navigation, m_fixedUp, 0x8),
		DC_PLAIN(Navigation, m_unknownC, 0xC),
		DC_PLAIN(Navigation, m_triCount, 0x14),
		DC_PLAIN(Navigation, m_waypointCount, 0x18),
		DC_PLAIN(Navigation, m_lineCount, 0x1C),
		DC_PLAIN(Navigation, m_markerCount, 0x20),
		DC_PLAIN(Navigation, m_trafficRouteCount, 0x24),
		DC_PLAIN(Navigation, m_trafficSpawnCount, 0x28),
		DC_PLAIN(Navigation, m_blockerMeshCount, 0x2C),
		DC_PLAIN(Navigation, m_count30, 0x30),
		DC_PLAIN(Navigation, m_spatialGroupCount, 0x34),
		DC_PLAIN(Navigation, m_numGridGroups, 0x38),
		DC_PLAIN(Navigation, m_unknown3C, 0x3C),
		DC_POINTER(Navigation, m_pData40, 0x40),
		DC_POINTER(Navigation, m_pData44, 0x44),
		DC_ARRAY(Navigation, m_pTris, 0x48, NavTri, m_triCount),
		DC_ARRAY(Navigation, m_pWaypoints, 0x4C, NavWaypoint, m_waypointCount),
		DC_ARRAY(Navigation, m_pRacingLines, 0x50, NavRacingLine, m_lineCount),
		DC_ARRAY(Navigation, m_pMarkers, 0x54, NavTrackMarker, m_markerCount),
		DC_ARRAY(Navigation, m_pTrafficRoutes, 0x58, NavTrafficRoute, m_trafficRouteCount),
		DC_ARRAY(Navigation, m_pTrafficSpawns, 0x5C, NavTrafficSpawn, m_trafficSpawnCount),
		DC_ARRAY(Navigation, m_pBlockerMeshes, 0x60, NavBlockerMesh, m_blockerMeshCount),
		DC_POINTER(Navigation, m_pData64, 0x64),
		DC_ARRAY(Navigation, m_pSpatialGroups, 0x68, NavSpatialGroup, m_spatialGroupCount),
		DC_ARRAY(Navigation, m_pGridGroups, 0x6C, NavStart, m_numGridGroups),
		DC_PLAIN(Navigation, m_trackLength, 0x70),
		DC_PLAIN(Navigation, m_depthBelow, 0x74),
		DC_PLAIN(Navigation, m_unknown78, 0x78),
		DC_POINTER(Navigation, m_p3DRacingLines, 0x88),
		DC_PLAIN(Navigation, m_heightAbove, 0x8C),
	};
	DC_LAYOUT(Navigation, 0x90);

	const DataConvert::SetupPointerTable* const kAllLayouts[] =
	{
		&kNavRacingLineRef, &kNavWaypointLink, &kNavWaypoint, &kNavTri, &kNavRacingLineSeg, &kNavRacingLine,
		&kNavTrackMarker, &kNavTrafficRoute, &kNavTrafficSpawn, &kNavBlockerMesh, &kNavSpatialGroup, &kNavStart, &kNavigation,
	};
}

const DataConvert::SetupPointerTable* DataConvert::GetNavigationLayout()
{
	return &kNavigation;
}

const DataConvert::SetupPointerTable* const* DataConvert::GetNavigationLayouts(unsigned int* count)
{
	*count = sizeof(kAllLayouts) / sizeof(kAllLayouts[0]);
	return kAllLayouts;
}
