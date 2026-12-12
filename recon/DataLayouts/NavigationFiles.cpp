// NavigationFiles.cpp: the navigation data (.navpc): one block, used where it was loaded; its pointers are offsets from the block's
// start until Siff::NavData::Navigation::FixupPointers adds the block's address.
// Changing one of these sizes or member offsets breaks reading that data.

#include <stddef.h>

#include "Libraries/Navigation/Game/Source/Navigation.h"
#include "Libraries/Race/Source/RacingGame/NavRacingLineRef.h"
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "SlMaths/Common/SlVector4.h"

// Libraries/Navigation/Game/Source/Navigation.h
static_assert(sizeof(Siff::NavData::NavRacingLine) == 0x20, "layout of Siff::NavData::NavRacingLine");
static_assert(offsetof(Siff::NavData::NavRacingLine, m_count) == 0x0, "layout of Siff::NavData::NavRacingLine");
static_assert(offsetof(Siff::NavData::NavRacingLine, m_pSegments) == 0x4, "layout of Siff::NavData::NavRacingLine");
static_assert(offsetof(Siff::NavData::NavRacingLine, m_looped) == 0x8, "layout of Siff::NavData::NavRacingLine");
static_assert(offsetof(Siff::NavData::NavRacingLine, m_flags) == 0xC, "layout of Siff::NavData::NavRacingLine");
static_assert(offsetof(Siff::NavData::NavRacingLine, m_length) == 0x10, "layout of Siff::NavData::NavRacingLine");
static_assert(offsetof(Siff::NavData::NavRacingLine, m_unknown14) == 0x14, "layout of Siff::NavData::NavRacingLine");
static_assert(sizeof(Siff::NavData::NavRacingLineSeg) == 0x40, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_position) == 0x0, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_safePosition) == 0x10, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_across) == 0x20, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_safeAcross) == 0x24, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_pLink) == 0x28, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_length) == 0x2C, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_trackDist) == 0x30, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(offsetof(Siff::NavData::NavRacingLineSeg, m_turnType) == 0x34, "layout of Siff::NavData::NavRacingLineSeg");
static_assert(sizeof(Siff::NavData::NavTri) == 0x40, "layout of Siff::NavData::NavTri");
static_assert(offsetof(Siff::NavData::NavTri, m_normal) == 0x0, "layout of Siff::NavData::NavTri");
static_assert(offsetof(Siff::NavData::NavTri, m_pCorners) == 0x10, "layout of Siff::NavData::NavTri");
static_assert(offsetof(Siff::NavData::NavTri, m_pLinks) == 0x1C, "layout of Siff::NavData::NavTri");
static_assert(offsetof(Siff::NavData::NavTri, m_pEdgeNormals) == 0x28, "layout of Siff::NavData::NavTri");
static_assert(offsetof(Siff::NavData::NavTri, m_unknown34) == 0x34, "layout of Siff::NavData::NavTri");
static_assert(offsetof(Siff::NavData::NavTri, m_pPlanePoint) == 0x38, "layout of Siff::NavData::NavTri");
static_assert(sizeof(Siff::NavData::NavWaypoint) == 0xB0, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_position) == 0x0, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_up) == 0x10, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_side) == 0x20, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_unknown30) == 0x30, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_trackDist) == 0x70, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_flags) == 0x74, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_incomingCount) == 0x78, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_linkCount) == 0x7C, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_ppIncoming) == 0x80, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_pLinks) == 0x84, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_scale) == 0x88, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_pTrackMarkers) == 0x8C, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_trackMarkerCount) == 0x90, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_heightAbove) == 0x94, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_heightBelow) == 0x98, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_lineFlags) == 0x9C, "layout of Siff::NavData::NavWaypoint");
static_assert(offsetof(Siff::NavData::NavWaypoint, m_pMergeWaypoint) == 0xA0, "layout of Siff::NavData::NavWaypoint");
static_assert(sizeof(Siff::NavData::NavWaypointLink) == 0xA0, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_direction) == 0x0, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_crossSectionEnd) == 0x10, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_crossSectionStart) == 0x20, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_farCrossSectionStart) == 0x30, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_farCrossSectionEnd) == 0x40, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_forward) == 0x50, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_planeDistance) == 0x60, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_unknown64) == 0x64, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_minCrossSection) == 0x70, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_maxCrossSection) == 0x74, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_pFrom) == 0x78, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_pTo) == 0x7C, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_length) == 0x80, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_width) == 0x84, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_numCrossSectionPoints) == 0x88, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_pCrossSectionPoints) == 0x8C, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_pFirstTracker) == 0x90, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_pLines) == 0x94, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_numLines) == 0x98, "layout of Siff::NavData::NavWaypointLink");
static_assert(offsetof(Siff::NavData::NavWaypointLink, m_pSpatialGroup) == 0x9C, "layout of Siff::NavData::NavWaypointLink");
static_assert(sizeof(Siff::NavData::Navigation) == 0x90, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_unknown0) == 0x0, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_version) == 0x4, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_fixedUp) == 0x8, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_unknownC) == 0xC, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_triCount) == 0x14, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_waypointCount) == 0x18, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_lineCount) == 0x1C, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_markerCount) == 0x20, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_trafficRouteCount) == 0x24, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_trafficSpawnCount) == 0x28, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_blockerMeshCount) == 0x2C, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_count30) == 0x30, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_spatialGroupCount) == 0x34, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_numGridGroups) == 0x38, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_unknown3C) == 0x3C, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pData40) == 0x40, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pData44) == 0x44, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pTris) == 0x48, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pWaypoints) == 0x4C, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pRacingLines) == 0x50, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pMarkers) == 0x54, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pTrafficRoutes) == 0x58, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pTrafficSpawns) == 0x5C, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pBlockerMeshes) == 0x60, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pData64) == 0x64, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pSpatialGroups) == 0x68, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_pGridGroups) == 0x6C, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_trackLength) == 0x70, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_depthBelow) == 0x74, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_unknown78) == 0x78, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_p3DRacingLines) == 0x88, "layout of Siff::NavData::Navigation");
static_assert(offsetof(Siff::NavData::Navigation, m_heightAbove) == 0x8C, "layout of Siff::NavData::Navigation");

// Libraries/Race/Source/RacingGame/NavRacingLineRef.h
static_assert(sizeof(Siff::NavData::NavRacingLineRef) == 0x10, "layout of Siff::NavData::NavRacingLineRef");
static_assert(offsetof(Siff::NavData::NavRacingLineRef, m_pLine) == 0x0, "layout of Siff::NavData::NavRacingLineRef");
static_assert(offsetof(Siff::NavData::NavRacingLineRef, m_segment) == 0x4, "layout of Siff::NavData::NavRacingLineRef");
static_assert(offsetof(Siff::NavData::NavRacingLineRef, m_data) == 0x8, "layout of Siff::NavData::NavRacingLineRef");

// Libraries/Race/Source/RacingGame/NavTrackMarker.h
static_assert(sizeof(Siff::NavData::NavTrackMarker) == 0x60, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_position) == 0x0, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_forward) == 0x10, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_up) == 0x20, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_type) == 0x30, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_unknown34) == 0x34, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_pWaypoint) == 0x38, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_nodeUid) == 0x3C, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_distance) == 0x40, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_pLinkedMarker) == 0x44, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_unknown48) == 0x48, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_flags) == 0x4C, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_pad4D) == 0x4D, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_driftSide) == 0x4C, "layout of Siff::NavData::NavTrackMarker");
static_assert(offsetof(Siff::NavData::NavTrackMarker, m_name) == 0x50, "layout of Siff::NavData::NavTrackMarker");

// SlMaths/Common/SlVector4.h
static_assert(sizeof(SlSimdMath::SlVector4) == 0x10, "layout of SlSimdMath::SlVector4");
static_assert(offsetof(SlSimdMath::SlVector4, m) == 0x0, "layout of SlSimdMath::SlVector4");
