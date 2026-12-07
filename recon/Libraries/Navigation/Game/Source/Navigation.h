#pragma once
#include "Libraries/Race/Source/RacingGame/NavTrackMarker.h"
#include "Libraries/Race/Source/RacingGame/NavRacingLineRef.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"

class NavRacingLineTracker;
namespace Siff { namespace NavData { class NavSpatialGroup; }}
namespace Siff { namespace NavData { class NavWaypoint; }}
namespace SlSimdMath { class SlVector4; }

namespace Siff {
namespace NavData {
class NavWaypointLink
{
public:
    void FixupPointers();
    SlSimdMath::SlVector4 *GetPositionOnSurface(float, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*) const;
    SlSimdMath::SlVector4 GetPointOnCrossSection(float) const;
    SlSimdMath::SlVector4 GetCrossSectionUp(float) const;
    Siff::NavData::NavRacingLineRef *FindRacingLineRef(const Siff::NavData::NavRacingLine*) const;
    // FixupPointers();  // 0x004DF080
    // GetPositionOnSurface(float, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*) const;  // 0x004DF120
    // FindRacingLineRef(const Siff::NavData::NavRacingLine*) const;  // 0x004DF590
    // GetPointOnCrossSection(float) const;  // 0x004DF5C0
    // GetCrossSectionUp(float) const;  // 0x004DF720

    SlSimdMath::SlVector4 m_direction; // +0x0
    SlSimdMath::SlVector4 m_crossSectionEnd; // +0x10
    SlSimdMath::SlVector4 m_crossSectionStart; // +0x20
    SlSimdMath::SlVector4 m_farCrossSectionStart; // +0x30
    SlSimdMath::SlVector4 m_farCrossSectionEnd; // +0x40
    SlSimdMath::SlVector4 m_forward; // +0x50
    float m_planeDistance; // +0x60
    char m_unknown64[0xC];
    float m_minCrossSection; // +0x70
    float m_maxCrossSection; // +0x74
    Siff::NavData::NavWaypoint * m_pFrom; // +0x78
    Siff::NavData::NavWaypoint * m_pTo; // +0x7C
    float m_length; // +0x80
    float m_width; // +0x84
    unsigned int m_numCrossSectionPoints; // +0x88
    SlSimdMath::SlVector4 * m_pCrossSectionPoints; // +0x8C
    NavRacingLineTracker * m_pFirstTracker; // +0x90
    Siff::NavData::NavRacingLineRef * m_pLines; // +0x94
    unsigned int m_numLines; // +0x98
    Siff::NavData::NavSpatialGroup * m_pSpatialGroup; // +0x9C
};
}
}

#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace Siff {
namespace NavData {
class NavRacingLineSeg
{
public:
    float GetRacingLineAcross(float*) const;
    // GetRacingLineAcross(float*) const;  // 0x004DF860

    SlSimdMath::SlVector4 m_position; // +0x0
    SlSimdMath::SlVector4 m_safePosition; // +0x10
    float m_across; // +0x20
    float m_safeAcross; // +0x24
    Siff::NavData::NavWaypointLink * m_pLink; // +0x28
    float m_length; // +0x2C
    float m_trackDist; // +0x30
    Siff::NavData::TurnType m_turnType; // +0x34
};
}
}

namespace Siff { namespace NavData { class NavBlockerMesh; }}
namespace Siff { namespace NavData { class NavBuild3DRacingLine; }}
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace Siff { namespace NavData { class NavSpatialGroup; }}
namespace Siff { namespace NavData { class NavStart; }}
namespace Siff { namespace NavData { class NavTrafficRoute; }}
namespace Siff { namespace NavData { class NavTrafficSpawn; }}
namespace Siff { namespace NavData { class NavTri; }}

namespace Siff {
namespace NavData {
class Navigation
{
public:
    void FixupPointers();
    void CalcTurnTypes();
    Siff::NavData::NavTrackMarker *FindTrackMarkerLinkedTo(Siff::NavData::NavTrackMarker*, Siff::NavData::NavTrackMarker::eType, unsigned int) const;  // 0x004E08D0
    Siff::NavData::NavWaypoint *GetWaypoint(int);
    static Siff::NavData::Navigation *s_pNavigation;  // 0x00E9A9D8
    static void ClearNearestWaypointSearchRequestCount();  // in line only (console build name)
    static int ms_iNearestWaypointSearchRequests;  // 0x00E9A9F8
    static int ms_iNearestWaypointSearchRequestRecentPeak;  // 0x00E9AA00
    // FixupPointers();  // 0x004DFF70
    static void SetNavigation(Siff::NavData::Navigation*);  // 0x004E0270
    static void Update();  // 0x004E02C0
    static void OnUpdate();  // 0x004E0370
    // GetWaypoint(int);  // 0x004E03C0
    int EnableRacingLinesUsingMarker(const char*, unsigned int);  // 0x004E03E0
    int DisableRacingLinesUsingMarker(const char*, unsigned int);  // 0x004E05B0
    Siff::NavData::NavTrackMarker * FindGridPosition(unsigned int);  // 0x004E0780
    Siff::NavData::NavTrackMarker * FindTrackMarker(Siff::NavData::NavTrackMarker::eType) const;  // 0x004E0820
    Siff::NavData::NavTrackMarker * FindNextTrackMarker(void*, unsigned int) const;  // 0x004E0860
    unsigned int CountTrackMarkersOfType(Siff::NavData::NavTrackMarker::eType) const;  // 0x004E0920
    int GetRacingLineIndex(Siff::NavData::NavRacingLine*) const;  // 0x004E0950
    float GetTrackDistTo(float, float) const;  // 0x004E0970
    float GetTrackDistToMetres(float, float, float) const;  // 0x004E0A10
    float AddTrackDist(float, float) const;  // 0x004E0AA0
    // CalcTurnTypes();  // 0x004E0B20
    void EnableAllRacingLines();  // 0x004E1730

    char m_unknown0[0x4];
    unsigned int m_version; // +0x4
    unsigned int m_fixedUp; // +0x8
    char m_unknownC[0x8];
    unsigned int m_triCount; // +0x14
    unsigned int m_waypointCount; // +0x18
    unsigned int m_lineCount; // +0x1C
    unsigned int m_markerCount; // +0x20
    unsigned int m_trafficRouteCount; // +0x24
    unsigned int m_trafficSpawnCount; // +0x28
    unsigned int m_blockerMeshCount; // +0x2C
    unsigned int m_count30; // +0x30
    unsigned int m_spatialGroupCount; // +0x34
    unsigned int m_numGridGroups; // +0x38
    char m_unknown3C[0x4];
    void * m_pData40; // +0x40
    void * m_pData44; // +0x44
    Siff::NavData::NavTri * m_pTris; // +0x48
    Siff::NavData::NavWaypoint * m_pWaypoints; // +0x4C
    Siff::NavData::NavRacingLine * m_pRacingLines; // +0x50
    Siff::NavData::NavTrackMarker * m_pMarkers; // +0x54
    Siff::NavData::NavTrafficRoute * m_pTrafficRoutes; // +0x58
    Siff::NavData::NavTrafficSpawn * m_pTrafficSpawns; // +0x5C
    Siff::NavData::NavBlockerMesh * m_pBlockerMeshes; // +0x60
    void * m_pData64; // +0x64
    Siff::NavData::NavSpatialGroup * m_pSpatialGroups; // +0x68
    Siff::NavData::NavStart * m_pGridGroups; // +0x6C
    float m_trackLength; // +0x70
    float m_depthBelow; // +0x74
    char m_unknown78[0x10];
    Siff::NavData::NavBuild3DRacingLine * m_p3DRacingLines; // +0x88
    float m_heightAbove; // +0x8C
};
}
}

void NavRandom_Seed(unsigned int seed);  // 0x004DED30
void NavRandom_Refill();                 // 0x004DEBC0

extern unsigned int g_NavRandom_State[624];                                 // 0x00E99940

namespace Siff { namespace NavData { class NavBuild3DRacingLineSeg; }}

namespace Siff {
namespace NavData {
class NavBuild3DRacingLine
{
public:
    void CalcForces();
    void ApplyForcesAndConstraints();
    // CalcForces();  // 0x004E0E20
    // ApplyForcesAndConstraints();  // 0x004E1670

    char m_unknown0[0x4];
    int m_segmentCount; // +0x4
    char m_unknown8[0x4];
    int m_iterationsLeft; // +0xC
    Siff::NavData::NavBuild3DRacingLineSeg * m_pSegments; // +0x10
    char m_unknown14[0x4]; // up to the class size 0x18
};
}
}

namespace Siff {
namespace NavData {
class NavBuild3DRacingLineSeg
{
public:
    void Shift(float);
    // Shift(float);  // 0x004E0D60

    SlSimdMath::SlVector4 m_position; // +0x0
    float m_across; // +0x10
    Siff::NavData::NavWaypointLink * m_pLink; // +0x14
    SlSimdMath::SlVector4 m_force; // +0x20
};
}
}

namespace Siff {
namespace NavData {
class NavRacingLine
{
public:
    // The line flags (m_flags; the include / exclude masks of FindRacingLineParams and NavRacingLineTracker):
    // Guessed: every name, from the uses (the drive mode picks the vehicle bits; the track markers set and clear
    // Disabled / Blocked). Bits 0..2 (the tracker\'s default mask 7) have no known user.
    enum eLineFlag
    {
        eLineFlag_Plane = 0x8,
        eLineFlag_Car = 0x10,
        eLineFlag_Boat = 0x20,
        eLineFlag_Disabled = 0x80,
        eLineFlag_Blocked = 0x200
    };

    void GetPositionOnSurface(int, float, float, float, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*) const;
    void GetPointOnCrossSection(int, float, float, float, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*) const;
    Siff::NavData::NavRacingLineSeg *GetSegment(unsigned int) const;
    int GetNext(int) const;  // 0x004DF960
    // GetSegment(unsigned int) const;  // 0x004DF980
    void GetPosition(int, float, float, SlSimdMath::SlVector4*) const;  // 0x004DF9A0
    // GetPositionOnSurface(int, float, float, float, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*) const;  // 0x004DFA60
    // GetPointOnCrossSection(int, float, float, float, SlSimdMath::SlVector4*, SlSimdMath::SlVector4*) const;  // 0x004DFCB0
    int GetNearestSeg(SlSimdMath::SlVector4&);  // 0x004DFEC0

    unsigned int m_count; // +0x0
    Siff::NavData::NavRacingLineSeg * m_pSegments; // +0x4
    unsigned int m_looped; // +0x8
    unsigned int m_flags; // +0xC
    float m_length; // +0x10
    char m_unknown14[0xC]; // up to the class size 0x20
};
}
}

namespace Siff {
namespace NavData {
class NavTri
{
public:
    void FixupPointers();
    // FixupPointers();  // 0x004DEEE0

    SlSimdMath::SlVector4 m_normal; // +0x0
    SlSimdMath::SlVector4 * m_pCorners[3]; // +0x10
    void * m_pLinks[3]; // +0x1C
    SlSimdMath::SlVector4 * m_pEdgeNormals[3]; // +0x28
    char m_unknown34[0x4];
    SlSimdMath::SlVector4 * m_pPlanePoint; // +0x38
};
}
}

namespace Siff { namespace NavData { class NavWaypointLink; }}

namespace Siff {
namespace NavData {
class NavWaypoint
{
public:
    void FixupPointers();
    Siff::NavData::NavTrackMarker *FindTrackMarker(Siff::NavData::NavTrackMarker::eType) const;
    // FixupPointers();  // 0x004DEF60
    // FindTrackMarker(int) const;  // 0x004DF040

    SlSimdMath::SlVector4 m_position; // +0x0
    SlSimdMath::SlVector4 m_up; // +0x10
    SlSimdMath::SlVector4 m_side; // +0x20
    char m_unknown30[0x40];
    float m_trackDist; // +0x70
    unsigned int m_flags; // +0x74
    unsigned int m_incomingCount; // +0x78
    unsigned int m_linkCount; // +0x7C
    Siff::NavData::NavWaypointLink ** m_ppIncoming; // +0x80
    Siff::NavData::NavWaypointLink * m_pLinks; // +0x84
    float m_scale; // +0x88
    Siff::NavData::NavTrackMarker ** m_pTrackMarkers; // +0x8C
    unsigned int m_trackMarkerCount; // +0x90
    float m_heightAbove; // +0x94
    float m_heightBelow; // +0x98
    unsigned int m_lineFlags; // +0x9C
    Siff::NavData::NavWaypoint * m_pMergeWaypoint; // +0xA0
};
}
}
