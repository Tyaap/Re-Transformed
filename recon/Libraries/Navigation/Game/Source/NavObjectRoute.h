#pragma once
#include "NavObjectRouteNode.h"

namespace SlSimdMath { class SlVector4; }

class NavObjectRoute
{
public:
    SlSimdMath::SlVector4 &GetSteeringTargetUsingMeters(SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &, float, SlSimdMath::SlVector4 *, unsigned int *) const;
    NavObjectRoute() : m_pFirst(0), m_pLast(0), m_length(0.0f), m_complete(0), m_numNodes(0) {}
    void Clear();
    void Append(NavObjectRouteNode::eRouteNodeType, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float);
    void Add(NavObjectRouteNode::eRouteNodeType, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float);
    void GetSteeringTarget(SlSimdMath::SlVector4 &, const SlSimdMath::SlVector4 &, float, SlSimdMath::SlVector4 *) const;
    // Clear();
    // Append(int, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float);
    // Add(int, const SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float);
    // GetSteeringTarget(SlSimdMath::SlVector4&, const SlSimdMath::SlVector4&, float, SlSimdMath::SlVector4*);
    // GetSteeringTargetUsingMeters;

    NavObjectRouteNode * m_pFirst; // +0x0
    NavObjectRouteNode * m_pLast; // +0x4
    float m_length; // +0x8
    int m_complete; // +0xC
    int m_numNodes; // +0x10
};
