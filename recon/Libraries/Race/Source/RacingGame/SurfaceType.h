#pragma once
// The surface types a wheel or ray finds under it (SlCarWheel::m_surfaceType, Racer::GetSurfaceType; the collision
// material's second word). Hand-written. Known: the values and the Wwise switch each one sounds as
// (VehicleAudioBase::GetAudioMaterialSwitch); the skid mark and tyre smoke tests agree (grass 1 / 2, snow 15,
// mud and dirt 3 / 10 / 11, the hard surfaces 5 / 6 / 8). Guessed: the type name and the enumerator names (after
// those switches; 0 has none and sounds as metal, 17 sounds as deep grass too). The fields stay unsigned int.
enum SurfaceType
{
	SurfaceType_Default = 0,
	SurfaceType_Grass = 1,
	SurfaceType_DeepGrass = 2,
	SurfaceType_Mud = 3,
	SurfaceType_Wood = 4,
	SurfaceType_Cobbles = 5,
	SurfaceType_Concrete = 6,
	SurfaceType_Seabed = 7,
	SurfaceType_Tarmac = 8,
	SurfaceType_Ice = 9,
	SurfaceType_Dirt = 10,
	SurfaceType_DirtGravel = 11,
	SurfaceType_MetalGrating = 12,
	SurfaceType_Metal = 13,
	SurfaceType_Rock = 14,
	SurfaceType_Snow = 15,
	SurfaceType_SpaceRoad = 16,
	SurfaceType_DeepGrass2 = 17,
	SurfaceType_Slate = 18,
	SurfaceType_Stairs = 19,
	SurfaceType_Glass = 20
};
