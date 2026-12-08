#pragma once
// Which audio node plays a weapon sound (WeaponObject::PlaySound): the weapon's own Wwise node (m_pAudio, then added to
// the distance mixer) or its owner racer's (GameAudioManager::PlaySoundOnRacer). Guessed: the enumerator names.
enum AudioNodesType
{
	AudioNodesType_Weapon = 0,
	AudioNodesType_Racer = 1,
};
