#pragma once
// Hand-written. A vehicle's three Wwise parameter-control definitions (VehicleAudioBase::m_definitions):
// named by g_VehicleAudio_DefinitionKinds {"_Engine", "_SurfaceContact", "_Driver"}.
// RacerAudio::PopulateAudioNodes gives Engine the engine events (0-14) and SurfaceContact the surface
// events (16-25).
// Known: the values and the definitions' names. Assumed: the enumerator names (those names).
enum VehicleAudioDefNodes
{
	VehicleAudioDefNodes_Engine = 0,
	VehicleAudioDefNodes_SurfaceContact = 1,
	VehicleAudioDefNodes_Driver = 2,
};
