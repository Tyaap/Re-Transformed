#pragma once
#include "SlMaths/Common/SlVector4.h"

class Water13Simulation;
struct WaterSurfacePropertiesBase;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }
namespace Water13Visitors { class QuadVisitorBase; }

namespace Water13Visitors
{
class SimulationVisitor
{
public:
	virtual ~SimulationVisitor() {} // 0x00454A00

	bool VisitSimulation(Water13Simulation* simulation);  // 0x00464EC0

	SimulationVisitor(const SlSimdMath::SlVector4& point, const SlSimdMath::SlSimdFloat& depth, WaterSurfacePropertiesBase* properties,
		Water13Visitors::QuadVisitorBase* quad, unsigned int mask);  // 0x00464E10

	SlSimdMath::SlVector4 m_boundsMin; // +0x10
	SlSimdMath::SlVector4 m_boundsMax; // +0x20
	SlSimdMath::SlVector4 m_point; // +0x30
	Water13Visitors::QuadVisitorBase* m_pQuadVisitor; // +0x40
	unsigned int m_mask; // +0x44
};
}
