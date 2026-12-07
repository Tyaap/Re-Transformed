// A controller holds two sine movements (side to side and up and down, presumably, by the way
// the weapons use it) and evaluates them with CalculateOffset(time). Each is a sine of the given period
// scaled by an amplitude that is re-drawn at random once per half period; it can be forced
// positive (abs flag in the setup) and ramped in over the first half second (flag in the setup).
// SinMovementSetup (0x24): m_enabled, m_initialDelay (start time), m_baseOffset (added to the
// sine), m_waveLength (period), m_abSin (absolute value), m_minAmplitude/m_maxAmplitude,
// m_randomiseInitialAmp (randomise the phase), m_fadeInAmplitude (ramp in over half a second).
// Identifiers that are not from the matched symbols are
// descriptive guesses: SinMovementData's member names, the setup offsets above,
// RandGame (the state of the gameplay random generator; its "float in a range" method, as in
// AnimationStateSelector.cpp for RandDraw), kTwoPi (read here as 2*pi), kRampTime (read as 0.5) and the
// locals. The generated controller header gives the members by offset only.
#include "SlMemory/Common/SlMemory.h"
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlSimd.h"
#include "Libraries/Race/Source/SuMTRand.h"
#include "Libraries/Race/Source/RacingGame/WeaponSinMovement.h"

#include <math.h>
#include <xmmintrin.h>
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlVector4.h"
#include "SlMaths/Common/SlMathsConstants.h"

// 0x00B69578, state of the gameplay random number generator (xorshift 13/17/5)

namespace Weapons
{
	namespace
	{
		const float kRampTime = 0.5f;
		const float kNotStarted = -1.0f;
	}

	void SinMovementController::SinMovementData::Initialise(const Weapons::SinMovementSetup& setup)
	{
		float phase = 0.0f;
		m_amplitude = 0.0f;
		m_pSetup = &setup;
		m_lastPeriodStart = kNotStarted;
		if (setup.m_randomiseInitialAmp != 0)
		{
			phase = RandGame.genrand_f32();
		}
		m_phaseOffset = phase;
	}

	float SinMovementController::SinMovementData::CalculateOffset(float time)
	{
		if (m_pSetup == 0 || m_pSetup->m_enabled == 0)
		{
			return 0.0f;
		}

		const float elapsed = (m_phaseOffset + time) - m_pSetup->m_initialDelay;
		if (!(elapsed >= 0.0f))
		{
			return 0.0f;
		}

		const float period = m_pSetup->m_waveLength;
		if (period * 0.5f < elapsed - m_lastPeriodStart || m_lastPeriodStart < 0.0f)
		{
			m_amplitude = RandGame.genrand_f32(m_pSetup->m_minAmplitude,
				m_pSetup->m_maxAmplitude);
			m_lastPeriodStart = elapsed;
		}

		float value = static_cast<float>(sin(elapsed * kTwoPi / period)) * m_amplitude;
		if (m_pSetup->m_abSin != 0)
		{
			value = fabsf(value);
		}

		float scale = 1.0f;
		if (m_pSetup->m_fadeInAmplitude != 0 && time > 0.0f && time < kRampTime)
		{
			scale = time + time;
		}
		return (m_pSetup->m_baseOffset + value) * scale;
	}

	SinMovementController::SinMovementController()
	{
		SinMovementData* const data = m_data;
		data[0].m_pSetup = 0;
		data[0].m_amplitude = 0.0f;
		data[0].m_lastPeriodStart = kNotStarted;
		data[0].m_phaseOffset = 0.0f;
		data[1].m_pSetup = 0;
		data[1].m_amplitude = 0.0f;
		data[1].m_lastPeriodStart = kNotStarted;
		data[1].m_phaseOffset = 0.0f;
		SlSimdMath::SlVec::Splat(0.0f).Store(m_offset);
		m_blend = 1.0f;
	}

	void SinMovementController::Initialise(const Weapons::SinMovementSetup& first, const Weapons::SinMovementSetup& second)
	{
		SinMovementData* const data = m_data;
		data[0].Initialise(first);
		data[1].Initialise(second);
		m_blend = 1.0f;
		SlSimdMath::SlVec::Splat(0.0f).Store(m_offset);
	}

	SinMovementSetup::SinMovementSetup()
	{
		m_initialDelay = 0.0f;
		m_baseOffset = 0.0f;
		m_enabled = 0;
		m_abSin = 0;
		m_waveLength = 1.0f;
		m_randomiseInitialAmp = 0;
		m_minAmplitude = 1.0f;
		m_fadeInAmplitude = 0;
		m_maxAmplitude = 1.0f;
	}

// CalculateSinMovementOffset: the two waves at a time, each times the blend, the first
// along the given up, the second along the normalised side (right x up, normalised the SSE way);
// w is 0. The offset is also kept.
	SlSimdMath::SlVector4 SinMovementController::CalculateSinMovementOffset(float time, const SlSimdMath::SlVector4& up, const SlSimdMath::SlVector4& right)
	{
		using namespace SlSimdMath;
		SinMovementData* const data = m_data;
		const float first = data[0].CalculateOffset(time);
		const float second = data[1].CalculateOffset(time);
		const float a = m_blend * first;
		const float b = m_blend * second;
		const SlVec u(up);
		SlVector4 offset = Normalise3(Cross3(SlVec(right), u)) * SlVec::Splat(b) + SlVec::Splat(a) * u;
		offset.W() = 0.0f;
		m_offset = offset;
		return offset;
	}
}
