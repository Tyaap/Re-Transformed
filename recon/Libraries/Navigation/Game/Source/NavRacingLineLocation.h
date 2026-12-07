#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class CheckForBestParams;
class NavObjectCluster;
class NavObjectInstance;
namespace Siff { namespace NavData { class NavRacingLine; }}
namespace Siff { namespace NavData { class NavRacingLineRef; }}
namespace Siff { namespace NavData { class NavWaypointLink; }}
namespace SlSimdMath { class SlVector4; }

class NavRacingLineLocation
{
public:
    Siff::NavData::NavRacingLineRef *FindRacingLineRef(const Siff::NavData::NavRacingLine*) const;
    NavRacingLineLocation(const NavRacingLineLocation &other) { *this = other; }
    float EstimateTimeToLanding(const SlSimdMath::SlVector4 &velocity, const SlSimdMath::SlVector4 &gravity, float clearance) const;
    NavRacingLineLocation();  // 0x004E3990
    void Clear();  // 0x004E39D0
    void WorldToLocal(const SlSimdMath::SlVector4&);  // 0x004E3A10 [file-fp]
    NavRacingLineLocation * LocalToWorld();  // 0x004E3C00
    NavRacingLineLocation * LocalToWorldSurface();  // 0x004E3D50 [callgraph2]
    SlSimdMath::SlVector4 GetWorldPosInTrackSpace() const;  // 0x004E3E00 [file-fp]
    SlSimdMath::SlVector4 GetUpInTrackSpace() const;  // 0x004E3EE0
    float GetTrackDist() const;  // 0x004E3FA0 [callgraph2]
    float GetTrackDistInMetres() const;  // 0x004E4020
    NavRacingLineLocation * AdjustAcrossSeg(float*);  // 0x004E4050
    float GetTrackWidth() const;  // 0x004E41D0
    bool GetDistanceFromTrackEdges(float&, float&, unsigned int) const;  // 0x004E4240
    float GetDistanceToClosestTrackEdge(unsigned int) const;  // 0x004E4290
    void GetTrackDir(SlSimdMath::SlVector4*) const;  // 0x004E4310 [callgraph2]
    void GetTrackUp(SlSimdMath::SlVector4*) const;  // 0x004E4400
    void GetTrackSide(SlSimdMath::SlVector4*) const;  // 0x004E44F0 [callgraph3]
    // FindRacingLineRef(const Siff::NavData::NavRacingLine*) const;  // 0x004E4640
    void AddInstancesToCluster(NavObjectCluster*, float, unsigned int) const;  // 0x004E4680
    void GetMatrixOnSurface(SlSimdMath::SlMatrix4*, float, float) const;  // 0x004E47D0
    void GetMatrixOnSurface(SlSimdMath::SlMatrix4*) const;  // 0x004E4890
    SlSimdMath::SlVector4 GetPositionOnRacinglineSurface(float, SlSimdMath::SlVector4*) const;  // 0x004E48B0
    SlSimdMath::SlVector4 GetPointOnCrossSection(float, SlSimdMath::SlVector4*) const;  // 0x004E4930
    int UpdatePositionInternal(float, int, int, unsigned int);  // 0x004E49B0
    static int CheckForBest(const SlSimdMath::SlVector4&, Siff::NavData::NavRacingLine*, int, float&, int&, unsigned int, unsigned int);  // 0x004E4CE0
    static int CheckForBest(CheckForBestParams&);  // 0x004E4E60 [file-fp]
    float GetTrackSpeedMps(const SlSimdMath::SlVector4&) const;  // 0x004E5050
    float GetRacingLineOffset(unsigned int) const;  // 0x004E50A0
    void GetForwardRespotPosition(NavRacingLineLocation*) const;  // 0x004E5150
    void GetBackwardRespotPosition(NavRacingLineLocation*) const;  // 0x004E5250
    SlSimdMath::SlVector4 GetPointDownRacingLine(float, NavRacingLineLocation*, float*) const;  // 0x004E5350
    SlSimdMath::SlVector4 GetSmoothPointOnRacingLine(unsigned int, float) const;  // 0x004E55C0
    int GetWaypointIndex() const;  // 0x004E5690 [file-fp]
    void CalculateSides(NavObjectInstance*) const;  // 0x004E56D0
    // EstimateTimeToLanding(const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float) const;  // 0x004E5970
    float GetDistanceFromSurface() const;  // 0x004E5B90
    int IsOnTrack(float, float, float) const;  // 0x004E5C70
    int DoesRacingLineHaveRefToTargetRacingLine(const Siff::NavData::NavRacingLine*) const;  // 0x004E5D70
    float GetDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine*) const;  // 0x004E5DD0
    float FindDistanceOnTargetRacingLine(const Siff::NavData::NavRacingLine*, const Siff::NavData::NavRacingLine*, const Siff::NavData::NavWaypointLink*, float) const;  // 0x004E5EF0

    SlSimdMath::SlVector4 m_position; // +0x0
    SlSimdMath::SlVector4 m_edgeStart; // +0x10
    SlSimdMath::SlVector4 m_acrossDirection; // +0x20
    Siff::NavData::NavRacingLine * m_pLine; // +0x30
    int m_segment; // +0x34
    float m_across; // +0x38
    float m_along; // +0x3C
    Siff::NavData::NavWaypointLink * m_pLink; // +0x40
    unsigned int m_cachedHeight; // +0x44
    int m_useWaypointHeights; // +0x48

    static void ClearBigSearchRequestCount();  // in line only (console build name)
    static int ms_iBigSearchRequests;  // 0x00E9AA1C
    static int ms_iBigSearchRequestMax;  // 0x00E9AA20
    static int ms_iBigSearchRequestRecentPeak;  // 0x00E9AA24
};
