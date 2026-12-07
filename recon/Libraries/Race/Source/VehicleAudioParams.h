#pragma once
// Hand-written. A vehicle's Wwise RTPC (VehicleAudioBase::AddParamMap / SetParam). The vehicle audio record holds one RTPC name per parameter and vehicle, read from
// the "<Car|Plane|Boat>_<suffix>" columns in this order (GameDatabase vehicle audio loader).
// Known: the values and the column each comes from. Assumed: the names (the column suffixes).
enum VehicleAudioParams
{
	VehicleAudioParams_Rpm = 0,
	VehicleAudioParams_Velocity = 1,
	VehicleAudioParams_Throttle = 2,
	VehicleAudioParams_AirDive = 3,
	VehicleAudioParams_DriftAmount = 4,
	VehicleAudioParams_SkidAmount = 5,
	VehicleAudioParams_SurfaceContactVol = 6,
	VehicleAudioParams_X_RotationSpeed = 7,
	VehicleAudioParams_Y_RotationSpeed = 8,
	VehicleAudioParams_Z_RotationSpeed = 9,
	VehicleAudioParams_SuperChargerRPM = 10,
	VehicleAudioParams_TurboChargerRPM = 11,
	VehicleAudioParams_TransmissionPercent = 12,
	VehicleAudioParams_BOVStrength = 13,
};
