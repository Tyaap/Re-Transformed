#pragma once
// Which impact speed threshold a vehicle's audio asks for (VehicleAudioCar / Boat / Plane::GetCollisionThreshold): the
// tweaks' soft and hard collision speeds; VehicleAudioBase::UpdateCollisions compares the impact speed with Soft, then
// with Hard). Guessed: the names.
enum CollisionThresholds
{
	CollisionThresholds_Soft = 0,
	CollisionThresholds_Hard = 1,
};
