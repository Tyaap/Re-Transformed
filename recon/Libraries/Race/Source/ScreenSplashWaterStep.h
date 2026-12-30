#pragma once
// Not from the original game: the water screen splash moved on by a time (GameEffectScreenSplash.cpp), at each display
// frame. The original moved it by fixed amounts at each 60 Hz update; these are those amounts a second, and each phase
// ends where it ends inside the step, so the splash is the same at any frame rate.

struct ScreenSplashWater
{
	// the values of ScreenSplashSgNode's phases (checked in GameEffectScreenSplash.cpp)
	enum
	{
		kOff = 0,
		kForcedIn = 1,
		kIn = 2,
		kHold = 3,
		kOut = 4
	};

	int m_phase;
	float m_alpha;
	float m_tint;
	float m_scroll[3];
	float m_clock;  // the time held; it goes by the node's own time, which can stand while the fades go on
};

const float kScreenSplash_AlphaIn = 18.0f;  // the original's 0.3 an update
const float kScreenSplash_AlphaOut = 1.2f;  // 0.02
const float kScreenSplash_TintOut = 3.6f;  // 0.06
const float kScreenSplash_ScrollScale = 60.0f;  // the definition's scroll speeds are an update's

inline float ScreenSplashWater_ScrollSpeed(float clock, float animTime)
{
	return (animTime > 0.0f ? (animTime - clock) / animTime : 0.0f) + 0.1f;
}

// seconds: the step; localSeconds: the node's own time in it; scrollSpeed: a second; tile: the layers' tile scales
inline void ScreenSplashWater_Step(ScreenSplashWater& water, float seconds, float localSeconds, float animTime, const float* scrollSpeed, const float* tile)
{
	const float clockRate = seconds > 0.0f ? localSeconds / seconds : 0.0f;
	float left = seconds;
	while (left > 0.0f && water.m_phase != ScreenSplashWater::kOff)
	{
		// the time to the phase's end
		float toEnd = left + 1.0f;
		switch (water.m_phase)
		{
		case ScreenSplashWater::kForcedIn:
		case ScreenSplashWater::kIn:
			water.m_tint = water.m_phase == ScreenSplashWater::kForcedIn ? 1.0f : 0.0f;
			toEnd = (1.0f - water.m_alpha) / kScreenSplash_AlphaIn;
			break;
		case ScreenSplashWater::kHold:
			if (animTime <= water.m_clock)
			{
				toEnd = 0.0f;
			}
			else if (clockRate > 0.0f)
			{
				toEnd = (animTime - water.m_clock) / clockRate;
			}
			break;
		case ScreenSplashWater::kOut:
			toEnd = water.m_alpha / kScreenSplash_AlphaOut;
			break;
		}
		toEnd = toEnd < 0.0f ? 0.0f : toEnd;
		const bool ends = toEnd <= left;
		const float step = ends ? toEnd : left;
		left -= step;

		// the scroll slows as the clock runs: the mean of the speeds at the step's two ends
		float speed = ScreenSplashWater_ScrollSpeed(water.m_clock, animTime);
		if (water.m_phase == ScreenSplashWater::kHold)
		{
			water.m_clock += step * clockRate;
			speed = 0.5f * (speed + ScreenSplashWater_ScrollSpeed(water.m_clock, animTime));
		}
		for (int i = 0; i < 3; ++i)
		{
			float scroll = water.m_scroll[i] - speed * scrollSpeed[i] * step;
			if (scroll < 0.0f)
			{
				// on by a tile, or there outright after a step of more than one
				const float period = 1.0f / tile[i];
				scroll += period;
				scroll = scroll < 0.0f ? period : scroll;
			}
			water.m_scroll[i] = scroll;
		}

		switch (water.m_phase)
		{
		case ScreenSplashWater::kForcedIn:
		case ScreenSplashWater::kIn:
			water.m_alpha = ends ? 1.0f : water.m_alpha + kScreenSplash_AlphaIn * step;
			break;
		case ScreenSplashWater::kOut:
			water.m_alpha = ends ? 0.0f : water.m_alpha - kScreenSplash_AlphaOut * step;
			// (the tint too)
		case ScreenSplashWater::kHold:
			water.m_tint -= kScreenSplash_TintOut * step;
			water.m_tint = water.m_tint < 0.0f ? 0.0f : water.m_tint;
			break;
		}
		if (ends)
		{
			water.m_phase = water.m_phase == ScreenSplashWater::kOut ? ScreenSplashWater::kOff :
				(water.m_phase == ScreenSplashWater::kHold ? ScreenSplashWater::kOut : ScreenSplashWater::kHold);
		}
	}
}
