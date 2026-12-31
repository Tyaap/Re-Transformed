#pragma once
// The game's collision type bits. A shape, phantom or ray has its own type bit(s) in m_collisionType (SetCollisionType,
// SetAllShapesCollisionType) and the types it collides with in m_collisionFlags (SetCollisionFlags,
// WeaponObjectCollision::InitCollision); a ray cast takes the types it hits. Guessed: the names (after what sets the
// bit, World after the ground rays that all hit it; Unknown where nothing tells).
enum CollisionTypes
{
	CollisionTypes_World = 0x2,             // what every ground ray hits; Ball::OnAddResult ignores it
	CollisionTypes_Unknown4 = 0x4,          // no setter; nearly every ray that hits World tests it, the arena rocket's alone
	CollisionTypes_Racer = 0x10,            // a racer's car setup; the chain ball and the Billy Hatchet ball
	CollisionTypes_Boat = 0x20,             // no setter; every ray that hits a racer tests it
	CollisionTypes_Plane = 0x40,            // the same
	CollisionTypes_Weapon = 0x80,           // a weapon object's phantom (WeaponObjectCollision)
	CollisionTypes_Pickup = 0x100,          // a weapon pod's phantom
	CollisionTypes_Unknown200 = 0x200,      // no setter; the arena modes' ground rays and the versus camera, with World
	CollisionTypes_PursuitVehicle = 0x800,  // the pursuit vehicle's shapes
	CollisionTypes_Trigger = 0x1000,        // a trigger phantom
	CollisionTypes_VehicleRay = 0x2000,     // VehicleModel's ray group
	CollisionTypes_Arena = 0x4000,          // the arena and conga phantoms
	CollisionTypes_Magnet = 0x8000,         // a weapon pod magnet's phantom
	CollisionTypes_AvoidRay = 0x10000,      // the boat / plane avoid and near miss rays
	CollisionTypes_HoverRay = 0x20000,      // the plane hover ray
};
