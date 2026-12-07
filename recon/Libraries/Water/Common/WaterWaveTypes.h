#pragma once
// Hand-written: one editable wave of a surface waves definition (the attributes' names), and the
// per-wave constants computed from the four of them.
//
// Guessed: the names of the computed constants. Not verified against the running game.
struct Water13WaveSource
{
	float m_wavelength;         // +0x00
	float m_direction;          // +0x04 degrees
	float m_amplitude;          // +0x08
	float m_speed;              // +0x0C
	unsigned int m_steepness;   // +0x10 1, 2, 4 or 8
	int m_enabled;              // +0x14
};

struct Water13WaveSet
{
	float m_amplitude[4];           // +0x00
	float m_directionCos[4];        // +0x10
	float m_directionSin[4];        // +0x20
	float m_frequency[4];           // +0x30
	float m_phaseSpeed[4];          // +0x40
	unsigned int m_steepnessMasks[3];   // +0x50 the waves of steepness up to 2, 4 and above
};

namespace Water13SurfaceWaves
{
	class Definition : public Water13WaveSet
	{
	};
}
