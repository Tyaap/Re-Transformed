#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "Water13Quad.h"
#include "QuadVisitorBase.h"

namespace Water13Visitors {
class SimulationCoordinateQuadVisitor : public Water13Visitors::QuadVisitorBase
{
public:
    virtual bool Visit() override; // 0x004651B0

    Water13GridCell m_cell; // +0x50
};
}
