#pragma once
// Hand-written (docs/Overrides.csv: include). What a water wave plays and drives in one of its states
// (WaterSplashAudioManager keeps one per state, filled in its constructor); the names follow the sound
// bank's strings the ids are made from. Not verified against the running game.

#include "SlAudio_Wwise/Common/SlAudio_Wwise.h"

struct WaveSoundParams
{
	// inline: the manager's constructor builds its two.
	WaveSoundParams() : m_playWave(0), m_rtpcUnset(0), m_rtpcHeight(0), m_rtpcVolume(0), m_playSplash(0)
	{
		m_playSplash = SlAudio_Wwise::GetIDFromString("Play_MonkeySplash");
		m_playWave = SlAudio_Wwise::GetIDFromString("Play_TidalWave");
		m_rtpcHeight = SlAudio_Wwise::GetIDFromString("WaveHeight");
		m_rtpcVolume = SlAudio_Wwise::GetIDFromString("WaveVolume");
		m_rtpcScale = 100.0f;
	}

	unsigned int m_playWave;            // +0x00 "Play_TidalWave"
	unsigned int m_rtpcUnset;           // +0x04 never given an id
	unsigned int m_rtpcHeight;          // +0x08 "WaveHeight"
	unsigned int m_rtpcVolume;          // +0x0C "WaveVolume"
	unsigned int m_playSplash;          // +0x10 "Play_MonkeySplash"
	float m_rtpcScale;                  // +0x14
};
