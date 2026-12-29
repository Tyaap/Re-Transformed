#pragma once
// The bits of a collision material's first word (SlCollisionPoint / SlCollisionRayCastResult::m_material[0], CarWheel::m_surface).
// Guessed: the names (after what the game does on a contact with the bit).
enum CollisionMaterial
{
	CollisionMaterial_Ground = 1,  // wheels, skid marks and landings
	CollisionMaterial_HoverNormal = 2,  // the plane hover follows its normal
	CollisionMaterial_Wall = 4,  // stops cars and boats
	CollisionMaterial_PlaneWall = 8,  // stops planes
	CollisionMaterial_HoverFast = 0x10,
	CollisionMaterial_Respot = 0x20,  // a hazard: the racer is put back
	CollisionMaterial_NoEffects = 0x200,  // no sparks or impact sound
	CollisionMaterial_SlowLight = 0x400,
	CollisionMaterial_SlowMedium = 0x800,
	CollisionMaterial_SlowHeavy = 0x1000,
	CollisionMaterial_BumpyLight = 0x2000,
	CollisionMaterial_BumpyMedium = 0x4000,
	CollisionMaterial_BumpyHeavy = 0x8000,
	CollisionMaterial_PlaneAvoid = 0x10000,  // steered round, not hit
	CollisionMaterial_BoatOnly = 0x80000,
	CollisionMaterial_AllStarWall = 0x200000,
	CollisionMaterial_AllStar = 0x400000,
	CollisionMaterial_Walls = 0xC,
	CollisionMaterial_Slow = 0x1C00,
	CollisionMaterial_PassThrough = 0x90020,  // what the camera and the weapons go through
	CollisionMaterial_AllStarOnly = 0x600000
};
