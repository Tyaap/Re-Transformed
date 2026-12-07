#pragma once
#include "SimulationCoordinateQuadVisitor.h"

namespace Water13Visitors {
class WaterPropertiesQuadVisitor : public Water13Visitors::SimulationCoordinateQuadVisitor
{
public:
    virtual bool Visit() override; // 0x004656F0

    bool VisitFull();
    bool VisitQuick();

    // VisitFull();  // 0x00465720
    // VisitQuick();  // 0x00465C90
};
}
