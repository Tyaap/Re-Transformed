#pragma once
// How far an assist state's value pulls a player's input towards it, per axis of RacerHoverSetup (the
// pitch and the steering; read and filled in by the code that handles it).
// Guessed: the names.

struct RacerInputBlendSetup
{
	RacerInputBlendSetup()
		: m_assistMin(0.1f), m_assistMax(0.3f), m_inputMin(0.05f), m_inputMax(0.15f), m_bandWidth(0.5f), m_holdTime(0.5f), m_bandBias(0.75f)
	{
	}

	float m_assistMin; // +0x00 the assist's size where the band starts to open
	float m_assistMax; // +0x04 and where it is fully open
	float m_inputMin; // +0x08 the same for the player's input
	float m_inputMax; // +0x0C
	float m_bandWidth; // +0x10 the width of the fully open band
	float m_holdTime; // +0x14 the longest the hold time counts up to
	float m_bandBias; // +0x18 the part of the band above the assist's value
};
