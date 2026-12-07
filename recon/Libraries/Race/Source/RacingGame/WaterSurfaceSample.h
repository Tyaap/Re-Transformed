#pragma once
// Hand-written. The block a boat's buoyancy corner keeps for its water queries
// (WaterSurfacePropertiesBase::m_pSample): 0x60 bytes, allocated 16-aligned by
// VehicleModel's boat set-up (CreatePhysics), which clears the pointer, and freed by its
// teardown. BoatPhysics::UpdateWaterPropertiesForLowLod keeps the pointer when it copies the
// properties. Nothing else of it is known yet; the reader is the water query code.
struct WaterSurfaceSample
{
	unsigned char m_unknown0[0x50];
	unsigned int m_valid;              // +0x50 cleared after the allocation
	unsigned char m_unknown54[0xC];
};
