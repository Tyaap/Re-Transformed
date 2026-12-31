#pragma once
#include "NavObjectRouteNode.h"

namespace SlSimdMath { class SlVector4; }

class NavObjectRoute
{
public:
	SlSimdMath::SlVector4& GetSteeringTargetUsingMeters(SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& position, float meters,
		SlSimdMath::SlVector4* direction, unsigned int* canBoost) const;
	NavObjectRoute() : m_pFirst(0), m_pLast(0), m_length(0.0f), m_complete(0), m_numNodes(0) {}
	void Clear();
	void Append(NavObjectRouteNode::eRouteNodeType type, const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& across, float trackDist);
	void Add(NavObjectRouteNode::eRouteNodeType type, const SlSimdMath::SlVector4& position, const SlSimdMath::SlVector4& across, float trackDist);
	void GetPointAtTrackDist(SlSimdMath::SlVector4& target, const SlSimdMath::SlVector4& position, float trackDist, SlSimdMath::SlVector4* direction) const;

	NavObjectRouteNode* m_pFirst; // +0x0
	NavObjectRouteNode* m_pLast; // +0x4
	float m_length; // +0x8
	int m_complete; // +0xC
	int m_numNodes; // +0x10
};
