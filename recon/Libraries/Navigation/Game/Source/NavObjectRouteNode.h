#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

namespace SlSimdMath { class SlVector4; }

class NavObjectRouteNode
{
public:
    // What a route point is: on the racing line, or a point of an object passed. Guessed: the enumerator names.
    enum eRouteNodeType
    {
        eRouteNodeType_None = 0,
        eRouteNodeType_Line = 1,
        eRouteNodeType_ObjectCentre = 2,
        eRouteNodeType_ObjectLeft = 3,
        eRouteNodeType_ObjectRight = 4,
        eRouteNodeType_ObjectAbove = 5,
        eRouteNodeType_ObjectBelow = 6
    };
    NavObjectRouteNode();
    void Clear();
    static void Init();
    static NavObjectRouteNode *Allocate();
    static int ms_bInitalised;  // 0x00E9AA54
    static int ms_iAllocated;  // 0x00E9AA48
    static int ms_iAllocatedMax;  // 0x00E9AA4C
    static NavObjectRouteNode *ms_pFree;  // 0x00E9AA50
    static NavObjectRouteNode ms_aRouteNodes[0x400];  // 0x00EE0450
    // Init() static;  // 0x004E8710
    // Allocate() static;  // 0x004E8750

    SlSimdMath::SlVector4 m_position; // +0x0
    SlSimdMath::SlVector4 m_across; // +0x10
    float m_trackDist; // +0x20
    NavObjectRouteNode::eRouteNodeType m_type; // +0x24
    NavObjectRouteNode * m_pNext; // +0x28
    NavObjectRouteNode * m_pNextFree; // +0x2C
};
