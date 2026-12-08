#pragma once
#include "SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlSimdFloat.h"
#include "Water13SimulationQuad.h"

class Water13Simulation;
struct WaterSurfacePropertiesBase;
namespace SlSimdMath { class SlVector4; }

namespace Water13Visitors
{
class QuadVisitorBase
{
public:
	virtual ~QuadVisitorBase() {} // 0x004549B0
	virtual bool Visit() = 0;

	SlSimdMath::SlVector4 m_point; // +0x10
	SlSimdMath::SlVector4 m_localPoint; // +0x20
	SlSimdMath::SlSimdFloat m_depth; // +0x30
	const Water13SimulationQuad* m_pQuad; // +0x40
	WaterSurfacePropertiesBase* m_pProperties; // +0x44
	Water13Simulation* m_pSimulation; // +0x48
};
}
