#pragma once
// Hand-written. The vehicle form a racer drives in (Racer::m_driveMode, SetDriveMode):
// the transform hashes TransformCar/TransformPlane/TransformBoat set 0, 1 and 2
// (RacerAllStarPower::SetCurrentDriveMode). Any is no particular form: Racer::SetAIControl
// replaces it with the racer's mode, Track::AddToEntityVisibility uses it for the entities every form
// sees ("EntityVisibility"), and the transform effects for the in-between state.
// Known: the values. Assumed: the enumerator names.
enum eDriveMode
{
	eDriveMode_Car = 0,
	eDriveMode_Plane = 1,
	eDriveMode_Boat = 2,
	eDriveMode_Any = 3,
};
