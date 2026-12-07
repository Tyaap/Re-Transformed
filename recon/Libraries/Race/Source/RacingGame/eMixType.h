#pragma once
// Hand-written. The distance-mixing group a sound belongs to (AudioDistanceBaseMixing::AddSound:
// one RTPC level per group, driven by the group's nearest sound). Names and values from
// g_AudioDistanceMixing_TypeNames.
enum eMixType
{
	kMix_VoiceVolume = 0,
	kMix_SetPeices = 1,
	kMix_Explosions = 2,
	kMix_WeaponFireExpire = 3,
	kMix_WeaponFlight = 4,
};
