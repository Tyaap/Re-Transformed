#pragma once
// Not in the original game: the brightness of the HDR picture (SlHdr.h), as numbers. The programs (the last step of the scene in
// SlSceneTonalBloomColourGradingTask.cpp, the last one of the frame in SlHdr.cpp) do the same sums for each pixel; the unit
// tests check these. Brightness is light, 1 the original's white.
#include <math.h>

namespace SlHdrCurve
{
	// the original's film curve: ((x (A x + CB) + DE) / (x (A x + B) + DF) - E/F) / scale
	struct Film
	{
		float m_a, m_b, m_cb, m_de, m_df, m_ef, m_scale;
	};

	inline float Tone(const Film& film, float x)
	{
		return ((x * (film.m_a * x + film.m_cb) + film.m_de) / (x * (film.m_a * x + film.m_b) + film.m_df) - film.m_ef) / film.m_scale;
	}

	inline float Slope(const Film& film, float x)
	{
		const float over = x * (film.m_a * x + film.m_cb) + film.m_de;
		const float under = x * (film.m_a * x + film.m_b) + film.m_df;
		return ((2.0f * film.m_a * x + film.m_cb) * under - over * (2.0f * film.m_a * x + film.m_b)) / (under * under) / film.m_scale;
	}

	// The film curve is the original's up to here, and goes on as the straight line it is at this point: it has no kink, and
	// rises where the film curve flattens towards white.
	const float kKnee = 0.5f;

	struct Knee
	{
		float m_from;   // the scene's brightness there
		float m_value;  // the film curve's value
		float m_slope;
	};

	inline Knee FindKnee(const Film& film)
	{
		float low = 0.0f;
		float high = 64.0f;
		for (int i = 0; i < 32; ++i)
		{
			const float middle = (low + high) * 0.5f;
			(Tone(film, middle) < kKnee ? low : high) = middle;
		}
		Knee knee = { low, Tone(film, low), Slope(film, low) };
		knee.m_slope = knee.m_slope > 0.0f ? knee.m_slope : 0.0f;
		return knee;
	}

	inline float Extended(const Film& film, const Knee& knee, float x)
	{
		return x > knee.m_from ? knee.m_value + knee.m_slope * (x - knee.m_from) : Tone(film, x);
	}

	// where the brightness begins to ease towards the screen's peak (in the original's whites), which it never passes
	inline float EaseFrom(float peak)
	{
		return peak * 0.5f > kKnee ? peak * 0.5f : kKnee;
	}

	inline float Ease(float value, float peak)
	{
		const float from = EaseFrom(peak);
		const float room = peak > from ? peak - from : 1e-4f;
		return value > from ? from + room * (1.0f - expf(-(value - from) / room)) : value;
	}

	// nits to the HDR10 signal (SMPTE ST 2084), and back
	inline float ToPq(float nits)
	{
		const float y = powf(nits > 0.0f ? nits / 10000.0f : 0.0f, 0.1593017578125f);
		return powf((0.8359375f + 18.8515625f * y) / (1.0f + 18.6875f * y), 78.84375f);
	}

	inline float FromPq(float signal)
	{
		const float p = powf(signal, 1.0f / 78.84375f);
		const float over = p - 0.8359375f;
		return 10000.0f * powf((over > 0.0f ? over : 0.0f) / (18.8515625f - 18.6875f * p), 1.0f / 0.1593017578125f);
	}
}
