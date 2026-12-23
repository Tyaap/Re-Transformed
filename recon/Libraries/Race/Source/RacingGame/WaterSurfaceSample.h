#pragma once
// What a water test hands back about the surface hit: a trail point there, and the water it lies on. A boat's buoyancy
// corners each keep one (WaterSurfacePropertiesBase::m_pSample), allocated 16-aligned by VehicleModel's boat set-up
// (CreatePhysics), which clears the water, and freed by its teardown. BoatPhysics::UpdateWaterPropertiesForLowLod keeps
// the pointer when it copies the properties.
#include "Libraries/Water/Common/Water13Quad.h"

class Water13Simulation;

struct __declspec(align(16)) WaterSurfaceSample
{
	Water13GridCell m_point; // +0x00
	Water13Simulation* m_pSimulation; // +0x50
};
