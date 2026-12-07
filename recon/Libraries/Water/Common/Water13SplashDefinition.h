#pragma once

namespace Water13TidalWave { class Definition; }
// Hand-written: what a wave generator node asks the water to do. A definition is embedded in its
// node (WaveGenInstanceNode, TidalWaveGenInstanceNode, +0x160) and the node's attributes edit it;
// a splash reads it once when it is made. Both constructors clear every member.
//
// The tidal wave's names are its attributes'. The circular splash's names come from the attribute
// "InitialAmplitude" and how its constructor uses the rest; those are guessed.
namespace Water13CircularSplash
{
	class Definition
	{
	public:
		Definition()
			: m_amplitude(0.0f), m_phase(0.0f), m_length(0.0f), m_speed(0.0f), m_width(0.0f), m_range(0.0f), m_damping(0.0f)
		{
		}

		float m_amplitude;  // +0x00
		float m_phase;      // +0x04
		float m_length;     // +0x08
		float m_speed;      // +0x0C
		float m_width;      // +0x10
		float m_range;      // +0x14 zero: no splash
		float m_damping;    // +0x18
	};
}

namespace Water13TidalWave
{
	class Definition
	{
	public:
		Definition()
			: m_amplitude(0.0f), m_leadingWidth(0.0f), m_trailingWidth(0.0f), m_leadingPow(0.0f), m_trailingPow(0.0f),
			m_speed(0.0f), m_attackTime(0.0f), m_sustainTime(0.0f), m_decayTime(0.0f), m_direction(0.0f)
		{
		}

		float m_amplitude;      // +0x00
		float m_leadingWidth;   // +0x04
		float m_trailingWidth;  // +0x08
		float m_leadingPow;     // +0x0C
		float m_trailingPow;    // +0x10
		float m_speed;          // +0x14
		float m_attackTime;     // +0x18
		float m_sustainTime;    // +0x1C
		float m_decayTime;      // +0x20
		float m_direction;      // +0x24 degrees
	};
}
