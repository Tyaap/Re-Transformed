#pragma once
#include "SimulationCoordinateQuadVisitor.h"

namespace Water13Visitors
{
class WaterPropertiesQuadVisitor : public Water13Visitors::SimulationCoordinateQuadVisitor
{
public:
	virtual bool Visit() override; // 0x004656F0

	bool VisitFull();  // 0x00465720
	bool VisitQuick();  // 0x00465C90
};
}
