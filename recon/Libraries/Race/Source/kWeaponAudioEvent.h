#pragma once
// Hand-written. A weapon sound event: GameAudioManager::GetEventId plays event `weaponType * 20 + event` of the
// weapon definition (the All-Star weapons from their own block), whose events are the WeaponAudioInfo record
// columns read in this order (WeaponAudioInfo::Populate, g_AllStarWeaponAudioEvents). Names and values from those
// column names. Guessed: the type name (after kRumbleType).
enum kWeaponAudioEvent
{
	kPlay_Appear = 0,
	kStop_Appear = 1,
	kPlay_ActiveLoop = 2,
	kStop_ActiveLoop = 3,
	kPlay_FadeAway = 4,
	kStop_FadeAway = 5,
	kPlay_PerformAction = 6,
	kStop_PerformAction = 7,
	kPlay_Extra_1 = 8,
	kStop_Extra_1 = 9,
	kPlay_Extra_2 = 10,
	kStop_Extra_2 = 11,
	kPlay_Extra_3 = 12,
	kStop_Extra_3 = 13,
	kPlay_Extra_4 = 14,
	kStop_Extra_4 = 15,
	kPlay_WiiUWC_1 = 16,
	kStop_WiiUWC_1 = 17,
	kPlay_WiiUWC_2 = 18,
	kStop_WiiUWC_2 = 19,
};
