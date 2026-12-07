#pragma once
#include "NavObjectInstance.h"
#include "NavObjectRoute.h"

class NavObjectSearchSlice;
class NavRacingLineTracker;

class NavObjectCluster
{
public:
    // m_searchMask / m_extraSearchMask: bit (1 << eNavObjectType) leaves the trackers of that type out of the
    // search; kSearch_SkipLevel4 / kSearch_SkipLevel1 leave out the trackers with that bit in their NavObjectInfo
    // level (m_flags & 0xF). Guessed: the names.
    enum
    {
        kSearch_SkipLevel4 = 0x10000,
        kSearch_SkipLevel1 = 0x20000
    };

    void DropLowerPriorityObject(NavRacingLineTracker*);
    void AddInstance(NavRacingLineTracker*);
    void ProjectForwards();
    void PlotRoute(float*);
    NavObjectInstance *SortInstances(NavObjectInstance*);
    NavObjectSearchSlice *AddSlice();
    NavObjectSearchSlice *InsertSlice(NavObjectSearchSlice*);
    void Clear();
    ~NavObjectCluster() { Clear(); }
    void SetSearchFlags(unsigned int flags) { m_searchMask |= flags; }  // inline, named by hand (two separate RMWs in BehaviourAIPlaneTrack::OnEnter 0x008346B0)
    void ClearSearchFlags(unsigned int flags) { m_searchMask &= ~flags; }  // inline, named by hand
    NavObjectCluster();  // 0x004E73B0
    // Clear();  // 0x004E7420
    void OnUpdate(NavRacingLineTracker*, float, float*);  // 0x004E7440
    // DropLowerPriorityObject(NavRacingLineTracker*);  // 0x004E74E0
    // AddInstance(NavRacingLineTracker*);  // 0x004E75D0
    // ProjectForwards();  // 0x004E7760
    // SortInstances(NavObjectInstance*);  // 0x004E7970
    // AddSlice();  // 0x004E7B90
    // InsertSlice(NavObjectSearchSlice*);  // 0x004E7C20
    // PlotRoute(float*);  // 0x004E7CE0

    NavObjectInstance * m_pInstances; // +0x0
    NavRacingLineTracker * m_pTracker; // +0x4
    NavObjectSearchSlice * m_pFirstSlice; // +0x8
    NavObjectSearchSlice * m_pLastSlice; // +0xC
    float m_lookAheadTime; // +0x10
    float m_minLookAhead; // +0x14
    float m_maxLookAhead; // +0x18
    NavObjectRoute m_route; // +0x1C
    unsigned int m_updateTick; // +0x30
    unsigned int m_searchMask; // +0x34
    unsigned int m_extraSearchMask; // +0x38
    int m_useExtraSearchMask; // +0x3C
    unsigned int m_typeMasks[16]; // +0x40
    int m_searchMode; // +0x80
};
