#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"

class Water13Simulation;
struct WaterSurfacePropertiesBase;
namespace SlSimdMath { class SlSimdFloat; }
namespace SlSimdMath { class SlVector4; }
namespace Water13Visitors { class QuadVisitorBase; }

namespace Water13Visitors {
class SimulationGroupVisitor
{
public:
    virtual ~SimulationGroupVisitor() {}
    SimulationGroupVisitor(const SlSimdMath::SlVector4*, const SlSimdMath::SlSimdFloat*, WaterSurfacePropertiesBase**, unsigned int, Water13Visitors::QuadVisitorBase&, unsigned int);  // 0x00464900
    bool VisitSimulation(::Water13Simulation*);  // 0x004649F0

    SlSimdMath::SlVector4 m_boundsMin; // +0x10
    SlSimdMath::SlVector4 m_boundsMax; // +0x20
    const SlSimdMath::SlVector4 * m_pPoints; // +0x30
    const SlSimdMath::SlSimdFloat * m_pDepths; // +0x34
    WaterSurfacePropertiesBase ** m_ppProperties; // +0x38
    Water13Visitors::QuadVisitorBase * m_pQuadVisitor; // +0x3C
    unsigned int m_remaining; // +0x40
    unsigned int m_scratchSize; // +0x44
    unsigned int m_mask; // +0x48
};
}
