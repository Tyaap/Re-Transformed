#pragma once
// Hand-written. The game's speaker volume set (32 bytes, 7.1): SlAudio_Wwise passes all but the two
// extra ones on as Wwise's 5.1 AkSpeakerVolumes (SetListenerSpatialization,
// SlAudio_Wwise_SetAuxBusVolumes).
// Guessed: the field names (the order follows the AkSpeakerVolumes copy; the two extra ones as the side
// pair of a 7.1 layout); not verified against the running game.
class SpeakerVolumes
{
public:
	float m_frontLeft;      // +0x00
	float m_frontRight;     // +0x04
	float m_centre;         // +0x08
	float m_rearLeft;       // +0x0C
	float m_rearRight;      // +0x10
	float m_sideLeft;       // +0x14 (not passed to Wwise)
	float m_sideRight;      // +0x18 (not passed to Wwise)
	float m_lfe;            // +0x1C
};
