// Not from the original game: unit tests for the uncapped frame rate work (docs/UncappedFrameRate*.docx).
// Built and run by tests\run_tests.bat with the same compiler as the game (Visual Studio 2026, v145).
#include "Libraries/Race/Source/iSCarClasses/iSEngAuSim.cpp"
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeFrameScheduler.h"
#include "SeCore/Common/SeInterpolation.h"
#include "Libraries/SeSumoTool/SumoTool/Siff/SiffScreenFit.h"
#include "Libraries/Race/Source/ScreenSplashWaterStep.h"
#include "Libraries/Race/Source/PlayTimeCounter.h"
#include "SlRender/PcDx9/SlHdrCurve.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

unsigned int SeTickRate::g_rate = SeTickRate::kDefaultRate;
float SeTickRate::g_renderDt = 1.0f / 60.0f;
float SeTickRate::g_alpha = 0.0f;
unsigned int SeTickRate::g_simTick = 0;
unsigned int SeTickRate::g_tickLoop = 0;
unsigned int SeTickRate::g_frameTick = 0;
float SeTickRate::g_frameAlpha = 1.0f;
unsigned int SeTickRate::g_statBlendSends = 0;
unsigned int SeTickRate::g_statTrackedNodes = 0;
unsigned int SeTickRate::g_statRace = 0;

float g_testAspect = 16.0f / 9.0f;

float SeWindowManager_GetDefaultAspect()
{
	return g_testAspect;
}

namespace
{
	int g_failures = 0;
	int g_checks = 0;

	void Check(bool ok, const char* what, int line)
	{
		++g_checks;
		if (!ok)
		{
			++g_failures;
			printf("FAIL line %d: %s\n", line, what);
		}
	}

	#define CHECK(x) Check((x) ? true : false, #x, __LINE__)

	bool Near(double a, double b, double tolerance)
	{
		return fabs(a - b) <= tolerance;
	}

	bool SameBits(float a, float b)
	{
		return memcmp(&a, &b, sizeof(float)) == 0;
	}

	// ---------------------------------------------------------------- SeTickRate

	void TestRateAccessors()
	{
		CHECK(SeTickRate::kMinRate == 60 && SeTickRate::kDefaultRate == 240);
		SeTickRate::g_rate = 60;
		CHECK(SeTickRate::TicksPerBaseTick() == 1);
		SeTickRate::g_rate = 120;
		CHECK(SeTickRate::TicksPerBaseTick() == 2);
		SeTickRate::g_rate = 240;
		CHECK(SeTickRate::TicksPerBaseTick() == 4);
		CHECK(Near(SeTickRate::Dt(), 1.0 / 240.0, 1e-9));
		SeTickRate::g_rate = 300;
		CHECK(SeTickRate::TicksPerBaseTick() == 5);
		SeTickRate::g_rate = SeTickRate::kDefaultRate;
	}

	// the original's update, 60 a second, against the formulas by the time (FractionPerSecond and the rest)
	const float kUpdate = 1.0f / 60.0f;

	void TestAsOriginalAt60()
	{
		const float shares[] = { 0.0f, 0.01f, 0.1f, 0.3f, 0.5f, 0.9f, 0.99f };
		for (unsigned int i = 0; i < sizeof(shares) / sizeof(shares[0]); ++i)
		{
			const float share = shares[i];
			CHECK(Near(SeTickRate::FractionPerSecond(SeTickRate::RateOfShare(share), kUpdate), share, 1e-5));
			CHECK(Near(SeTickRate::Kept(SeTickRate::RateOfShare(share), kUpdate), 1.0 - share, 1e-5));
			CHECK(Near(SeTickRate::FractionPerSecond(SeTickRate::RatePerSecond(share * 60.0f), kUpdate), share, 1e-5));
			// "speed += push; speed -= speed * damping"
			CHECK(Near(SeTickRate::DampedPush(2.0f, 0.7f, share, kUpdate), (2.0 + 0.7) * (1.0 - share), 1e-4));
		}
	}

	void TestSameAtAnyRate()
	{
		// a second in steps of any length does what 60 of the original's updates did
		const unsigned int rates[] = { 60, 120, 240, 480 };
		const float shares[] = { 0.01f, 0.05f, 0.12f, 0.3f };
		for (unsigned int j = 0; j < sizeof(rates) / sizeof(rates[0]); ++j)
		{
			const float dt = 1.0f / static_cast<float>(rates[j]);
			for (unsigned int i = 0; i < sizeof(shares) / sizeof(shares[0]); ++i)
			{
				const float share = shares[i];
				double original = 0.0;
				double originalSpeed = 0.0;
				for (unsigned int k = 0; k < 20; ++k)
				{
					original += (1.0 - original) * share;
					originalSpeed = (originalSpeed + 0.5) * (1.0 - share);
				}
				double eased = 0.0;
				float speed = 0.0f;
				for (unsigned int k = 0; k < rates[j] / 3; ++k)
				{
					eased += (1.0 - eased) * SeTickRate::FractionPerSecond(SeTickRate::RateOfShare(share), dt);
					speed = SeTickRate::DampedPush(speed, 0.5f, share, dt);
				}
				CHECK(Near(eased, original, 1e-4));
				CHECK(Near(speed, originalSpeed, 1e-3));
			}
		}
	}

	void TestEdgeCases()
	{
		// a share of the whole way or more is at once in any step
		CHECK(SeTickRate::FractionPerSecond(SeTickRate::RateOfShare(1.0f), 1.0f / 480.0f) == 1.0f);
		CHECK(SeTickRate::FractionPerSecond(SeTickRate::RateOfShare(1.5f), 1.0f / 480.0f) == 1.0f);
		CHECK(SeTickRate::Kept(SeTickRate::RateOfShare(1.0f), 1.0f / 480.0f) == 0.0f);
		// no time, no change
		CHECK(SeTickRate::FractionPerSecond(5.0f, 0.0f) == 0.0f);
		CHECK(SeTickRate::Kept(5.0f, 0.0f) == 1.0f);
		// a push with no damping adds up; one wholly damped is gone
		CHECK(Near(SeTickRate::DampedPush(1.0f, 0.5f, 0.0f, kUpdate), 1.5, 1e-6));
		CHECK(SeTickRate::DampedPush(1.0f, 0.5f, 1.0f, kUpdate) == 0.0f);
		// waits
		SeTickRate::g_rate = 60;
		CHECK(SeTickRate::TicksIn(4.0f / 60.0f) == 4);
		CHECK(SeTickRate::TicksIn(0.5f) == 30);
		SeTickRate::g_rate = 240;
		CHECK(SeTickRate::TicksIn(4.0f / 60.0f) == 16);
		CHECK(SeTickRate::TicksIn(0.5f) == 120);
		CHECK(SeTickRate::TicksIn(0.0f) == 1);  // never rounded down to nothing
		SeTickRate::g_rate = SeTickRate::kDefaultRate;
	}

	void TestBaseTickService()
	{
		SeTickRate::g_tickLoop = 1;
		const unsigned int rates[] = { 60, 180, 240, 480 };
		for (unsigned int i = 0; i < sizeof(rates) / sizeof(rates[0]); ++i)
		{
			SeTickRate::g_rate = rates[i];
			unsigned int baseTicks = 0;
			for (SeTickRate::g_simTick = 1; SeTickRate::g_simTick <= 10 * rates[i]; ++SeTickRate::g_simTick)
			{
				baseTicks += SeTickRate::IsBaseTick();
			}
			CHECK(baseTicks == 600);
		}
		SeTickRate::g_rate = SeTickRate::kDefaultRate;
		SeTickRate::g_simTick = 1;
		SeTickRate::g_tickLoop = 0;
		CHECK(SeTickRate::IsBaseTick() != 0);  // outside the loop: always
		SeTickRate::g_simTick = 0;
	}

	// the tone mapping adaptation (SeToneMappingRefNode.cpp, FrameAdaptTime): the eye adapts as fast at any frame
	// rate, close to the original's speed
	void TestToneMapAdaptation()
	{
		const float speeds[] = { 0.5f, 1.0f, 3.0f, 10.0f };
		const double displays[] = { 30.0, 60.0, 144.0, 240.0, 500.0 };
		for (unsigned int i = 0; i < sizeof(speeds) / sizeof(speeds[0]); ++i)
		{
			CHECK(SeTickRate::FractionPerSecond(speeds[i], 0.0f) == 0.0f);
			// a long frame never passes the target
			CHECK(SeTickRate::FractionPerSecond(speeds[i], 100.0f) <= 1.0f);
			// the original: 60 updates a second, each 1/60 of the speed of the way
			const double original = pow(1.0 - speeds[i] / 60.0, 60.0);
			for (unsigned int j = 0; j < sizeof(displays) / sizeof(displays[0]); ++j)
			{
				// the distance left after a second of renders is the same at any frame rate, and close to the original's
				const float renderDt = static_cast<float>(1.0 / displays[j]);
				double remaining = 1.0;
				const unsigned int renders = static_cast<unsigned int>(displays[j] + 0.5);
				for (unsigned int k = 0; k < renders; ++k)
				{
					remaining *= 1.0 - SeTickRate::FractionPerSecond(speeds[i], renderDt);
				}
				CHECK(Near(remaining, exp(-static_cast<double>(speeds[i])), 1e-4));
				CHECK(Near(remaining, original, 5e-3));
			}
		}
	}

	// the easings whose rates are a second (the motion blur, the drift spray, the wheels' turn): over 1/60 s each goes the
	// share the original's update went
	void TestRatesPerSecond()
	{
		const float rates[] = { 6.3216f, 0.60302f, 3.0776f, 5.2207f };
		const float shares[] = { 0.1f, 0.01f, 0.05f, 5.0f / 60.0f };
		for (unsigned int i = 0; i < sizeof(rates) / sizeof(rates[0]); ++i)
		{
			CHECK(Near(SeTickRate::FractionPerSecond(rates[i], 1.0f / 60.0f), shares[i], 2e-6));
		}
		// the vehicle data's rates, converted as they are read
		const float data[] = { 0.0f, 1.0f, 5.0f, 10.0f, 30.0f };
		for (unsigned int i = 0; i < sizeof(data) / sizeof(data[0]); ++i)
		{
			CHECK(Near(SeTickRate::FractionPerSecond(SeTickRate::RatePerSecond(data[i]), 1.0f / 60.0f), data[i] / 60.0f, 1e-6));
		}
		CHECK(SeTickRate::FractionPerSecond(SeTickRate::RatePerSecond(60.0f), 1.0f / 240.0f) > 0.9999f);
	}

	// the draw group's clock: at any frame rate the frames add up to the time they show, never going back
	void TestFrameClock()
	{
		const unsigned int fps[] = { 30, 60, 144, 240, 1000 };
		for (unsigned int i = 0; i < sizeof(fps) / sizeof(fps[0]); ++i)
		{
			SeTickRate::FrameClock clock;
			SeTickRate::g_simTick = 101;  // (reset in the first tick that moves it on)
			clock.Reset();
			SeTickRate::g_simTick = 100;
			const float step = 1.0f / 240.0f;
			double shown = 0.0;
			for (unsigned int f = 1; f <= 2 * fps[i]; ++f)
			{
				// the ticks up to the frame's time, the last at it or past it
				const double ticks = 240.0 * f / fps[i];
				while (static_cast<double>(SeTickRate::g_simTick - 100) < ticks - 1e-6)
				{
					++SeTickRate::g_simTick;
					CHECK(clock.Runs());
					clock.Tick(step);
				}
				SeTickRate::g_frameTick = SeTickRate::g_simTick;
				SeTickRate::g_frameAlpha = static_cast<float>(ticks - static_cast<double>(SeTickRate::g_simTick - 101));
				CHECK(clock.InFrame());
				const float dt = clock.Frame();
				CHECK(Near(dt, 1.0f / fps[i], 1e-5));
				shown += dt;
				CHECK(clock.Frame() == 0.0f);
			}
			CHECK(Near(static_cast<float>(shown), 2.0f, 1e-4));
			// its owner did not update in this tick: the frames leave it; after two it starts again
			SeTickRate::g_frameTick = ++SeTickRate::g_simTick;
			CHECK(!clock.InFrame() && clock.Runs());
			++SeTickRate::g_simTick;
			CHECK(!clock.Runs());
		}
		SeTickRate::g_simTick = 0;
		SeTickRate::g_frameTick = 0;
		SeTickRate::g_frameAlpha = 1.0f;
	}

	// ---------------------------------------------------------------- ScreenSplashWaterStep

	// the original's update of a water splash, 60 a second (ScreenSplashSgNode::OnUpdate)
	void OriginalSplashUpdate(ScreenSplashWater& w, float animTime, const float* scrollAnUpdate, const float* tile)
	{
		switch (w.m_phase)
		{
		case ScreenSplashWater::kForcedIn:
		case ScreenSplashWater::kIn:
			w.m_tint = w.m_phase == ScreenSplashWater::kForcedIn ? 1.0f : 0.0f;
			if (w.m_alpha >= 1.0f)
			{
				w.m_alpha = 1.0f;
				w.m_phase = ScreenSplashWater::kHold;
			}
			else
			{
				w.m_alpha += 0.3f;
			}
			break;
		case ScreenSplashWater::kHold:
			w.m_tint -= 0.06f;
			w.m_clock += 1.0f / 60.0f;
			w.m_phase = animTime < w.m_clock ? ScreenSplashWater::kOut : ScreenSplashWater::kHold;
			break;
		case ScreenSplashWater::kOut:
			w.m_alpha -= 0.02f;
			w.m_tint -= 0.06f;
			if (w.m_alpha < 0.0f)
			{
				w.m_phase = ScreenSplashWater::kOff;
				w.m_alpha = 0.0f;
			}
			break;
		}
		w.m_tint = w.m_tint < 0.0f ? 0.0f : w.m_tint;
		const float speed = (animTime - w.m_clock) / animTime + 0.1f;
		for (int i = 0; i < 3; ++i)
		{
			w.m_scroll[i] -= speed * scrollAnUpdate[i];
			w.m_scroll[i] = w.m_scroll[i] < 0.0f ? 1.0f / tile[i] : w.m_scroll[i];
		}
	}

	void TestScreenSplash()
	{
		const float animTime = 2.0f;
		// (starts far from a wrap, so that the scrolls compare)
		const float scrollAnUpdate[3] = { 0.002f, 0.003f, 0.001f };
		const float scrollSpeed[3] = { 0.12f, 0.18f, 0.06f };
		const float tile[3] = { 0.5f, 0.75f, 1.25f };
		const unsigned int fps[] = { 30, 60, 144, 240, 500 };
		for (int forced = 0; forced < 2; ++forced)
		{
			const ScreenSplashWater start = { forced != 0 ? ScreenSplashWater::kForcedIn : ScreenSplashWater::kIn, 0.0f, 0.0f,
				{ 1.0f, 1.0f, 1.0f }, 0.0f };
			for (float seconds = 0.5f; seconds < 4.0f; seconds += 0.5f)
			{
				ScreenSplashWater original = start;
				for (unsigned int k = 0; k < static_cast<unsigned int>(seconds * 60.0f + 0.5f); ++k)
				{
					OriginalSplashUpdate(original, animTime, scrollAnUpdate, tile);
				}
				// one step of the whole time: what every frame rate must come to
				ScreenSplashWater whole = start;
				ScreenSplashWater_Step(whole, seconds, seconds, animTime, scrollSpeed, tile);
				CHECK(whole.m_phase == original.m_phase);
				CHECK(Near(whole.m_alpha, original.m_alpha, 0.07));
				CHECK(Near(whole.m_tint, original.m_tint, 1e-3));
				for (unsigned int j = 0; j < sizeof(fps) / sizeof(fps[0]); ++j)
				{
					ScreenSplashWater water = start;
					const unsigned int frames = static_cast<unsigned int>(seconds * static_cast<float>(fps[j]) + 0.5f);
					for (unsigned int k = 0; k < frames; ++k)
					{
						const float dt = seconds / static_cast<float>(frames);
						ScreenSplashWater_Step(water, dt, dt, animTime, scrollSpeed, tile);
						CHECK(water.m_alpha >= 0.0f && water.m_alpha <= 1.0f);
					}
					CHECK(water.m_phase == whole.m_phase);
					CHECK(Near(water.m_alpha, whole.m_alpha, 1e-3) && Near(water.m_tint, whole.m_tint, 1e-3));
					for (int i = 0; i < 3; ++i)
					{
						CHECK(Near(water.m_scroll[i], whole.m_scroll[i], 1e-3));
						CHECK(whole.m_phase == ScreenSplashWater::kOff || Near(water.m_scroll[i], original.m_scroll[i], 0.02));
					}
				}
			}
			// its own time standing: the fades go on, the hold does not end
			ScreenSplashWater held = start;
			for (unsigned int k = 0; k < 1440; ++k)
			{
				ScreenSplashWater_Step(held, 1.0f / 144.0f, 0.0f, animTime, scrollSpeed, tile);
			}
			CHECK(held.m_phase == ScreenSplashWater::kHold && held.m_alpha == 1.0f && held.m_tint == 0.0f);
		}
	}

	// ---------------------------------------------------------------- SeFrameScheduler

	const __int64 kFrequency = 10000000;  // a 10 MHz counter, as QueryPerformanceFrequency gives on Windows 10

	__int64 Seconds(double s)
	{
		return static_cast<__int64>(s * static_cast<double>(kFrequency) + 0.5);
	}

	// display frames every framePeriod seconds for duration seconds: the ticks run, the most in
	// one frame, the frames with none, and the alpha range
	struct RunResult
	{
		unsigned int m_ticks;
		unsigned int m_maxPerFrame;
		unsigned int m_emptyFrames;
		unsigned int m_frames;
		float m_minAlpha;
		float m_maxAlpha;
	};

	RunResult Run(SeFrameScheduler& scheduler, double framePeriod, double duration, double jitter)
	{
		RunResult result = { 0, 0, 0, 0, 1.0f, 0.0f };
		unsigned int seed = 12345;
		for (double t = 0.0; t < duration; t += framePeriod)
		{
			double now = t;
			if (jitter > 0.0)
			{
				seed = seed * 1103515245u + 12345u;
				now += jitter * (static_cast<double>((seed >> 8) & 0xFFFF) / 65535.0 - 0.5);
				if (now < 0.0)
				{
					now = 0.0;
				}
			}
			const __int64 counter = Seconds(now);
			const unsigned int due = scheduler.TakeDue(counter);
			result.m_ticks += due;
			result.m_maxPerFrame = due > result.m_maxPerFrame ? due : result.m_maxPerFrame;
			result.m_emptyFrames += due == 0 ? 1 : 0;
			++result.m_frames;
			const float alpha = scheduler.Alpha(counter);
			result.m_minAlpha = alpha < result.m_minAlpha ? alpha : result.m_minAlpha;
			result.m_maxAlpha = alpha > result.m_maxAlpha ? alpha : result.m_maxAlpha;
		}
		return result;
	}

	void TestSchedulerRates()
	{
		// 60 Hz ticks at several display rates: 600 ticks in 10 s (+1 for the first frame's tick)
		const double displays[] = { 60.0, 75.0, 120.0, 144.0, 165.0, 240.0, 360.0, 1000.0 };
		for (unsigned int i = 0; i < sizeof(displays) / sizeof(displays[0]); ++i)
		{
			SeFrameScheduler scheduler;
			scheduler.Configure(kFrequency, 60, 4);
			const RunResult r = Run(scheduler, 1.0 / displays[i], 10.0, 0.0);
			CHECK(r.m_ticks >= 599 && r.m_ticks <= 601);
			CHECK(r.m_maxPerFrame <= 2);  // never more than one tick owed at display >= 60 (bar rounding)
			CHECK(r.m_minAlpha >= 0.0f && r.m_maxAlpha <= 1.0f);
			if (displays[i] >= 120.0)
			{
				CHECK(r.m_maxPerFrame == 1);
				CHECK(r.m_emptyFrames > 0);  // passes with no tick due happen
			}
		}
	}

	void TestSchedulerSlowDisplay()
	{
		// 30 fps: two ticks a frame, still 600 in 10 s
		SeFrameScheduler scheduler;
		scheduler.Configure(kFrequency, 60, 4);
		const RunResult r = Run(scheduler, 1.0 / 30.0, 10.0, 0.0);
		CHECK(r.m_ticks >= 599 && r.m_ticks <= 601);
		CHECK(r.m_maxPerFrame == 2);
		CHECK(r.m_emptyFrames == 0);
	}

	void TestSchedulerHighRate()
	{
		// the 240 Hz target at a 144 Hz display: 2400 ticks in 10 s
		SeFrameScheduler scheduler;
		scheduler.Configure(kFrequency, 240, 16);
		const RunResult r = Run(scheduler, 1.0 / 144.0, 10.0, 0.0);
		CHECK(r.m_ticks >= 2399 && r.m_ticks <= 2401);
		CHECK(r.m_maxPerFrame == 2);
	}

	void TestSchedulerJitter()
	{
		// frame times jittering by +-3 ms around 144 Hz: no drift
		SeFrameScheduler scheduler;
		scheduler.Configure(kFrequency, 60, 4);
		const RunResult r = Run(scheduler, 1.0 / 144.0, 60.0, 0.003);
		CHECK(r.m_ticks >= 3598 && r.m_ticks <= 3602);
	}

	void TestSchedulerStall()
	{
		// a 1 s stall: at most maxCatchUp ticks owed, then the timeline restarts from now
		SeFrameScheduler scheduler;
		scheduler.Configure(kFrequency, 60, 4);
		CHECK(scheduler.TakeDue(Seconds(0.0)) == 1);
		CHECK(scheduler.TakeDue(Seconds(1.0)) == 4);
		// right after the restart nothing is owed, one period later one tick
		CHECK(scheduler.TakeDue(Seconds(1.0 + 0.5 / 60.0)) == 0);
		CHECK(scheduler.TakeDue(Seconds(1.0 + 1.0 / 60.0)) == 1);
		CHECK(Near(scheduler.Alpha(Seconds(1.0 + 1.5 / 60.0)), 0.5, 1e-4));
	}

	void TestSchedulerExactSpacing()
	{
		// tick k falls due exactly at k / rate: no rounding drift over an hour
		SeFrameScheduler scheduler;
		scheduler.Configure(kFrequency, 60, 4);
		scheduler.TakeDue(0);
		for (unsigned int k = 1; k <= 60 * 3600; ++k)
		{
			const __int64 deadline = (static_cast<__int64>(k) * kFrequency) / 60;
			CHECK(scheduler.NextDeadline() == deadline);
			if (scheduler.TakeDue(deadline - 1) != 0)
			{
				CHECK(false);
				break;
			}
			if (scheduler.TakeDue(deadline) != 1)
			{
				CHECK(false);
				break;
			}
		}
		// a counter far beyond 2^63 / frequency ticks would overflow a plain k * frequency
		SeFrameScheduler late;
		late.Configure(kFrequency, 240, 4);
		late.Restart(0x0000700000000000LL);
		CHECK(late.NextDeadline() == 0x0000700000000000LL + kFrequency / 240);
	}

	void TestSchedulerAlpha()
	{
		SeFrameScheduler scheduler;
		scheduler.Configure(kFrequency, 60, 4);
		scheduler.TakeDue(0);
		CHECK(scheduler.Alpha(0) == 0.0f);
		CHECK(Near(scheduler.Alpha(Seconds(0.25 / 60.0)), 0.25, 1e-4));
		CHECK(scheduler.Alpha(Seconds(2.0 / 60.0)) == 1.0f);  // not yet consumed: held at 1
		CHECK(scheduler.TakeDue(Seconds(1.0 / 60.0)) == 1);
		CHECK(Near(scheduler.Alpha(Seconds(1.0 / 60.0)), 0.0, 1e-4));
	}
}

// ---------------------------------------------------------------- interpolation (Plan A phase 2)
namespace
{
	// row-vector world matrix: rows scaled by s, rotated by angle about axis (x, y, z), then the position
	void MakeWorld(float* m, float angle, float ax, float ay, float az, float sx, float sy, float sz, float px, float py, float pz)
	{
		const float length = sqrtf(ax * ax + ay * ay + az * az);
		SeInterpolation::Quat q;
		const float h = 0.5f * angle;
		q.x = ax / length * sinf(h); q.y = ay / length * sinf(h); q.z = az / length * sinf(h); q.w = cosf(h);
		float r[9];
		SeInterpolation::RotationFromQuat(q, r);
		const float scale[3] = { sx, sy, sz };
		for (int i = 0; i < 3; ++i)
		{
			for (int j = 0; j < 3; ++j)
			{
				m[i * 4 + j] = r[i * 3 + j] * scale[i];
			}
			m[i * 4 + 3] = 0.0f;
		}
		m[12] = px; m[13] = py; m[14] = pz; m[15] = 1.0f;
	}

	bool NearMatrix(const float* a, const float* b, float tolerance)
	{
		for (int i = 0; i < 16; ++i)
		{
			if (!(fabsf(a[i] - b[i]) <= tolerance))
			{
				return false;
			}
		}
		return true;
	}

	bool SameMatrix(const float* a, const float* b)
	{
		return memcmp(a, b, 16 * sizeof(float)) == 0;
	}

	void TestQuatRoundTrip()
	{
		unsigned int seed = 12345;
		for (int i = 0; i < 2000; ++i)
		{
			float v[4];
			for (int k = 0; k < 4; ++k)
			{
				seed = seed * 1664525u + 1013904223u;
				v[k] = static_cast<float>(seed >> 8) / 16777216.0f * 2.0f - 1.0f;
			}
			float m[16];
			MakeWorld(m, v[0] * 3.14159f, v[1], v[2], v[3] + 0.01f, 1, 1, 1, 0, 0, 0);
			float r[9], back[9];
			CHECK(SeInterpolation::ExtractRotation(m, r));
			SeInterpolation::RotationFromQuat(SeInterpolation::QuatFromRotation(r), back);
			bool ok = true;
			for (int k = 0; k < 9; ++k)
			{
				ok = ok && Near(r[k], back[k], 1e-5);
			}
			CHECK(ok);
		}
	}

	void TestBlendEnds()
	{
		float a[16], b[16], out[16];
		MakeWorld(a, 0.3f, 0, 1, 0, 1, 1, 1, 1, 2, 3);
		MakeWorld(b, 0.5f, 0, 1, 0, 1, 1, 1, 2, 2, 3);
		CHECK(SeInterpolation::BlendWorld(a, b, 1.0f, out) == SeInterpolation::BlendResult_Curr);
		CHECK(SameMatrix(out, b));
		CHECK(SeInterpolation::BlendWorld(a, b, 1.5f, out) == SeInterpolation::BlendResult_Curr);
		CHECK(SameMatrix(out, b));
		CHECK(SeInterpolation::BlendWorld(a, b, 0.0f, out) == SeInterpolation::BlendResult_Blended);
		CHECK(NearMatrix(out, a, 1e-5f));
		CHECK(SeInterpolation::BlendWorld(b, b, 0.25f, out) == SeInterpolation::BlendResult_Curr);
		CHECK(SameMatrix(out, b));
	}

	void TestBlendMidpoints()
	{
		float a[16], b[16], expect[16], out[16];
		// rotation about y from 30 to 60 degrees, moving 2 m: halfway is 45 degrees and 1 m
		MakeWorld(a, 0.5235988f, 0, 1, 0, 1, 1, 1, 0, 0, 0);
		MakeWorld(b, 1.0471976f, 0, 1, 0, 1, 1, 1, 2, 0, 0);
		MakeWorld(expect, 0.7853982f, 0, 1, 0, 1, 1, 1, 1, 0, 0);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Blended);
		CHECK(NearMatrix(out, expect, 1e-5f));
		// a quarter of the way, on an oblique axis, with non-uniform scale growing
		MakeWorld(a, 0.2f, 1, 2, 3, 1.0f, 2.0f, 0.5f, 5, 6, 7);
		MakeWorld(b, 0.6f, 1, 2, 3, 2.0f, 2.0f, 1.0f, 5, 6, 8);
		MakeWorld(expect, 0.3f, 1, 2, 3, 1.25f, 2.0f, 0.625f, 5, 6, 7.25f);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.25f, out) == SeInterpolation::BlendResult_Blended);
		CHECK(NearMatrix(out, expect, 1e-3f));   // nlerp is not constant speed away from the middle
		MakeWorld(expect, 0.4f, 1, 2, 3, 1.5f, 2.0f, 0.75f, 5, 6, 7.5f);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Blended);
		CHECK(NearMatrix(out, expect, 1e-5f));
		// mirrored ends stay mirrored and rigid in between
		MakeWorld(a, 0.1f, 0, 0, 1, -1, 1, 1, 0, 0, 0);
		MakeWorld(b, 0.4f, 0, 0, 1, -1, 1, 1, 0, 0, 0);
		MakeWorld(expect, 0.25f, 0, 0, 1, -1, 1, 1, 0, 0, 0);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Blended);
		CHECK(NearMatrix(out, expect, 1e-5f));
		CHECK(SeInterpolation::Det3(out) < 0.0f);
		// a sheared end (non-uniform scale under a rotated parent) is reproduced at alpha 0
		float sheared[16];
		MakeWorld(sheared, 0.0f, 0, 1, 0, 1, 1, 1, 0, 0, 0);
		sheared[1] = 0.4f;   // x axis leans into y
		CHECK(SeInterpolation::BlendWorld(sheared, b, 0.0f, out) == SeInterpolation::BlendResult_Blended);
		CHECK(NearMatrix(out, sheared, 1e-5f));
	}

	void TestBlendSnaps()
	{
		float a[16], b[16], out[16];
		MakeWorld(a, 0.0f, 0, 1, 0, 1, 1, 1, 0, 0, 0);
		MakeWorld(b, 0.0f, 0, 1, 0, 1, 1, 1, 0, 0, 10.5f);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Snapped);
		CHECK(SameMatrix(out, b));
		// known to be a move: blended however far
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out, false, true) == SeInterpolation::BlendResult_Blended);
		CHECK(Near(out[14], 5.25f, 1e-5f));
		MakeWorld(b, 0.0f, 0, 1, 0, 1, 1, 1, 0, 0, 9.5f);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Blended);
		MakeWorld(b, 1.7f, 0, 1, 0, 1, 1, 1, 0, 0, 0);    // 97 degrees
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Snapped);
		MakeWorld(b, 1.5f, 0, 1, 0, 1, 1, 1, 0, 0, 0);    // 86 degrees
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Blended);
		// a spinning part (holdSpin): 160 degrees in a tick while it moves 2 m; the position blends, the rotation is
		// the newest tick's
		MakeWorld(a, 0.0f, 1, 0, 0, 1, 1, 1, 0, 0, 0);
		MakeWorld(b, 2.8f, 1, 0, 0, 1, 1, 1, 0, 0, 2.0f);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.25f, out, true) == SeInterpolation::BlendResult_Blended);
		CHECK(Near(out[14], 0.5f, 1e-5f) && Near(out[5], b[5], 1e-5f) && Near(out[6], b[6], 1e-5f));
		CHECK(SeInterpolation::BlendWorld(a, b, 0.75f, out, true) == SeInterpolation::BlendResult_Blended);
		CHECK(Near(out[14], 1.5f, 1e-5f) && Near(out[5], b[5], 1e-5f) && Near(out[6], b[6], 1e-5f));
		CHECK(SeInterpolation::BlendWorld(a, b, 0.25f, out) == SeInterpolation::BlendResult_Snapped);
		// still a teleport when it also moves far
		MakeWorld(b, 2.8f, 1, 0, 0, 1, 1, 1, 0, 0, 12.0f);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.25f, out, true) == SeInterpolation::BlendResult_Snapped);
		MakeWorld(a, 0.0f, 0, 1, 0, 1, 1, 1, 0, 0, 0);
		// scaled to nothing: a plain lerp
		MakeWorld(b, 0.2f, 0, 1, 0, 0, 0, 0, 1, 0, 0);
		CHECK(SeInterpolation::BlendWorld(a, b, 0.5f, out) == SeInterpolation::BlendResult_Blended);
		bool ok = true;
		for (int i = 0; i < 16; ++i)
		{
			ok = ok && Near(out[i], 0.5f * (a[i] + b[i]), 1e-6);
		}
		CHECK(ok);
	}

	struct Sent
	{
		int m_count;
		void* m_lastKey;
		float m_last[16];
	};

	void RecordSink(void* key, const float* world, void* context)
	{
		Sent* const sent = static_cast<Sent*>(context);
		++sent->m_count;
		sent->m_lastKey = key;
		memcpy(sent->m_last, world, sizeof(sent->m_last));
	}

	void TestSetLifecycle()
	{
		SeInterpolation::Set set;
		int node = 0;
		void* const key = &node;
		float a[16], b[16], c[16];
		MakeWorld(a, 0.0f, 0, 1, 0, 1, 1, 1, 0, 0, 0);
		MakeWorld(b, 0.0f, 0, 1, 0, 1, 1, 1, 1, 0, 0);
		MakeWorld(c, 0.0f, 0, 1, 0, 1, 1, 1, 2, 0, 0);
		Sent sent;
		memset(&sent, 0, sizeof(sent));

		// first sight: no history, nothing to blend
		set.Record(key, a, 1);
		set.Emit(1, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 0);
		// moved in tick 2: blended on every frame of the tick
		set.Record(key, b, 2);
		set.Emit(2, 0.25f, &RecordSink, &sent);
		CHECK(sent.m_count == 1 && sent.m_lastKey == key && Near(sent.m_last[12], 0.25f, 1e-6));
		// (WorldAt: the same world, asked for)
		float shown[16], newest[16];
		CHECK(set.WorldAt(key, 2, 0.25f, shown, newest) && SameMatrix(shown, sent.m_last) && SameMatrix(newest, b));
		CHECK(set.WorldAt(key, 3, 0.25f, shown, newest) && SameMatrix(shown, b));
		CHECK(!set.WorldAt(&set, 2, 0.25f, shown, newest));
		set.Emit(2, 0.75f, &RecordSink, &sent);
		CHECK(sent.m_count == 2 && Near(sent.m_last[12], 0.75f, 1e-6));
		// still in tick 3: its final matrix once, then nothing
		set.Emit(3, 0.1f, &RecordSink, &sent);
		CHECK(sent.m_count == 3 && SameMatrix(sent.m_last, b));
		set.Emit(3, 0.6f, &RecordSink, &sent);
		set.Emit(4, 0.6f, &RecordSink, &sent);
		CHECK(sent.m_count == 3);
		// several ticks without a frame between them, then a move: blended from the last tick's world
		set.Record(key, c, 7);
		set.Emit(7, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 4 && Near(sent.m_last[12], 1.5f, 1e-6));
		// a frame at the deadline itself (alpha 1) after a blended frame: the final matrix
		set.Emit(7, 1.0f, &RecordSink, &sent);
		CHECK(sent.m_count == 5 && SameMatrix(sent.m_last, c));
		set.Emit(7, 1.0f, &RecordSink, &sent);
		CHECK(sent.m_count == 5);
		// recorded twice in one tick: the blend starts at the previous tick's world, ends at the last write
		set.Record(key, a, 8);
		set.Record(key, b, 8);
		set.Emit(8, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 6 && Near(sent.m_last[12], 1.5f, 1e-6));
		// a snap requested after the tick's write: that tick still blends, the next write (the jump) does not
		set.Record(key, a, 9);
		set.Snap(key, 9);
		set.Emit(9, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 7 && Near(sent.m_last[12], 0.5f, 1e-6));   // b to a, blended
		set.Record(key, c, 10);
		set.Emit(10, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 8 && SameMatrix(sent.m_last, c));   // the jump drawn at once
		set.Emit(10, 0.7f, &RecordSink, &sent);
		CHECK(sent.m_count == 8);
		// a snap requested before the move in the same tick
		set.Record(key, c, 11);
		set.Snap(key, 12);
		set.Record(key, a, 12);
		set.Emit(12, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 8);
		// used up: the next move blends
		set.Record(key, c, 13);
		set.Emit(13, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 9);
		// removed while blended: never sent again
		set.Record(key, a, 14);
		set.Emit(14, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 10);
		set.Remove(key);
		CHECK(set.Count() == 0);
		set.Emit(15, 0.5f, &RecordSink, &sent);
		set.Emit(15, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 10);
		// back again: a new entry with no history
		set.Record(key, b, 16);
		set.Emit(16, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 10 && set.Count() == 1);
	}

	// worlds the caller did not send (Record's owed): the next frame sends each of them, once
	void TestSetOwed()
	{
		SeInterpolation::Set set;
		int node = 0;
		void* const key = &node;
		float a[16], b[16], c[16];
		MakeWorld(a, 0.0f, 0, 1, 0, 1, 1, 1, 0, 0, 0);
		MakeWorld(b, 0.0f, 0, 1, 0, 1, 1, 1, 1, 0, 0);
		MakeWorld(c, 0.0f, 0, 1, 0, 1, 1, 1, 2, 0, 0);
		Sent sent;
		memset(&sent, 0, sizeof(sent));
		// first sight: as it is, once
		set.Record(key, a, 1, 1);
		set.Emit(1, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 1 && SameMatrix(sent.m_last, a));
		set.Emit(1, 0.7f, &RecordSink, &sent);
		CHECK(sent.m_count == 1);
		// several ticks before a frame: only the last, blended from the one before it
		set.Record(key, b, 2, 1);
		set.Record(key, a, 3, 1);
		set.Record(key, c, 4, 1);
		set.Emit(4, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 2 && Near(sent.m_last[12], 1.0f, 1e-6));
		// then its final matrix once
		set.Emit(5, 0.5f, &RecordSink, &sent);
		set.Emit(5, 0.7f, &RecordSink, &sent);
		CHECK(sent.m_count == 3 && SameMatrix(sent.m_last, c));
		// moved, then still for longer than its blend before the frame: as it is
		set.Record(key, a, 6, 1);
		set.Emit(40, 0.5f, &RecordSink, &sent);
		set.Emit(40, 0.7f, &RecordSink, &sent);
		CHECK(sent.m_count == 4 && SameMatrix(sent.m_last, a));
		// the same world written again: sent once more, as the tick did
		set.Record(key, a, 41, 1);
		set.Emit(41, 0.5f, &RecordSink, &sent);
		set.Emit(41, 0.7f, &RecordSink, &sent);
		CHECK(sent.m_count == 5 && SameMatrix(sent.m_last, a));
		// a jump: the new world at once
		set.Snap(key, 42);
		set.Record(key, c, 42, 1);
		set.Emit(42, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 6 && SameMatrix(sent.m_last, c));
		// removed before the frame: never sent; its place taken by another node owes nothing of it
		set.Record(key, a, 43, 1);
		set.Remove(key);
		int other = 0;
		set.Record(&other, b, 43);
		set.Emit(43, 0.5f, &RecordSink, &sent);
		CHECK(sent.m_count == 6);
	}

	void TestSetMany()
	{
		SeInterpolation::Set set;
		const int count = 5000;
		static int nodes[count];
		float world[16];
		Sent sent;
		memset(&sent, 0, sizeof(sent));
		for (int round = 0; round < 3; ++round)
		{
			const unsigned int tick = 100 + round * 2;
			for (int i = 0; i < count; ++i)
			{
				MakeWorld(world, 0.0f, 0, 1, 0, 1, 1, 1, static_cast<float>(i % 7), 0, 0);
				set.Record(&nodes[i], world, tick);
			}
			for (int i = 0; i < count; ++i)
			{
				MakeWorld(world, 0.0f, 0, 1, 0, 1, 1, 1, static_cast<float>(i % 7) + 1.0f, 0, 0);
				set.Record(&nodes[i], world, tick + 1);
			}
			sent.m_count = 0;
			set.Emit(tick + 1, 0.5f, &RecordSink, &sent);
			CHECK(sent.m_count == count);
			CHECK(set.Count() == static_cast<unsigned int>(count));
			// every third node goes away
			for (int i = 0; i < count; i += 3)
			{
				set.Remove(&nodes[i]);
			}
			const int left = count - (count + 2) / 3;
			CHECK(set.Count() == static_cast<unsigned int>(left));
			sent.m_count = 0;
			set.Emit(tick + 2, 0.5f, &RecordSink, &sent);   // the finals of the ones left
			CHECK(sent.m_count == left);
			// the survivors are still found: a move blends from their stored world
			sent.m_count = 0;
			for (int i = 1; i < count; i += 3)
			{
				MakeWorld(world, 0.0f, 0, 1, 0, 1, 1, 1, static_cast<float>(i % 7) + 3.0f, 0, 0);
				set.Record(&nodes[i], world, tick + 3);
			}
			set.Emit(tick + 3, 0.5f, &RecordSink, &sent);
			CHECK(sent.m_count == (count + 1) / 3);
			CHECK(Near(sent.m_last[12], static_cast<float>((count - 1) % 7) + 2.0f, 1e-5));
			set.Clear();
			CHECK(set.Count() == 0);
		}
	}

	// The 2D screens' fit (SiffScreenFit.h): 16:9 and in the middle of the screen, or of a split screen view, on every shape
	// two views side by side: a quarter's scene as large as fits the view, in its middle, at its top or at its bottom
	void TestSideBySideFit(float aspect)
	{
		const float width = 0.4975f;
		SiffScreenFit::SideBySide() = true;
		const SiffScreenFit::Fit fit = SiffScreenFit::ForView(width, 1.0f);
		const SiffScreenFit::Axis x = fit.m_x;
		const float left = SiffScreenFit::ToScreen(0.0f, x);
		const float right = SiffScreenFit::ToScreen(x.m_size, x);
		CHECK(left >= -1e-5f && right <= width + 1e-5f && Near(left, width - right, 1e-5));
		for (int anchor = SiffScreenFit::kAnchor_Middle; anchor <= SiffScreenFit::kAnchor_Bottom; ++anchor)
		{
			SiffScreenFit::Axis y = fit.m_y;
			SiffScreenFit::Place(&y, static_cast<SiffScreenFit::Anchor>(anchor));
			const float top = SiffScreenFit::ToScreen(0.0f, y);
			const float bottom = SiffScreenFit::ToScreen(y.m_size, y);
			CHECK(top >= -1e-5f && bottom <= 1.0f + 1e-5f);
			CHECK(Near((right - left) * aspect / (bottom - top), width / SiffScreenFit::kQuarterHeight * SiffScreenFit::kDesignAspect, 0.005));
			CHECK(anchor != SiffScreenFit::kAnchor_Middle || Near(top, 1.0f - bottom, 1e-5));
			CHECK(anchor != SiffScreenFit::kAnchor_Top || Near(top, 0.0, 1e-5));
			CHECK(anchor != SiffScreenFit::kAnchor_Bottom || Near(bottom, 1.0, 1e-5));
			CHECK(Near(SiffScreenFit::ToScreen(SiffScreenFit::First(y), y), 0.0, 1e-5));
			CHECK(Near(SiffScreenFit::ToScreen(SiffScreenFit::Last(y), y), 1.0, 1e-5));
			for (float value = -0.5f; value <= 1.5f; value += 0.125f)
			{
				CHECK(Near(SiffScreenFit::FromScreen(SiffScreenFit::ToScreen(value, y), y), value, 1e-5));
			}
		}
		// the other views as without it
		const SiffScreenFit::Fit whole = SiffScreenFit::ForView(1.0f, 1.0f);
		SiffScreenFit::SideBySide() = false;
		const SiffScreenFit::Fit plain = SiffScreenFit::ForView(1.0f, 1.0f);
		CHECK(whole.m_x.m_share == plain.m_x.m_share && whole.m_y.m_share == plain.m_y.m_share && whole.m_y.m_shift == 0.0f);
	}

	void TestScreenFit()
	{
		const float aspects[] = { 5.0f / 4.0f, 4.0f / 3.0f, 1.6f, 1366.0f / 768.0f, 16.0f / 9.0f, 7.0f / 3.0f, 32.0f / 9.0f };
		const float views[][2] = { { 1.0f, 1.0f }, { 1.0f, 0.5f }, { 0.5f, 0.5f } };
		for (unsigned int a = 0; a < sizeof(aspects) / sizeof(aspects[0]); ++a)
		{
			g_testAspect = aspects[a];
			for (unsigned int v = 0; v < 3; ++v)
			{
				const SiffScreenFit::Fit fit = SiffScreenFit::ForView(views[v][0], views[v][1]);
				const SiffScreenFit::Axis axes[2] = { fit.m_x, fit.m_y };
				// the HUD's upper and lower parts reach the view's edges, in their size; on a wide screen nothing moves
				for (int anchor = SiffScreenFit::kAnchor_Middle; anchor <= SiffScreenFit::kAnchor_Bottom; ++anchor)
				{
					SiffScreenFit::Axis placed = fit.m_y;
					SiffScreenFit::Place(&placed, static_cast<SiffScreenFit::Anchor>(anchor));
					const float top = SiffScreenFit::ToScreen(0.0f, placed);
					const float bottom = SiffScreenFit::ToScreen(placed.m_size, placed);
					CHECK(Near(bottom - top, placed.m_size * placed.m_share, 1e-5));
					CHECK(anchor != SiffScreenFit::kAnchor_Middle || placed.m_shift == 0.0f);
					CHECK(anchor != SiffScreenFit::kAnchor_Top || Near(top, 0.0, 1e-5));
					CHECK(anchor != SiffScreenFit::kAnchor_Bottom || Near(bottom, placed.m_view, 1e-5));
					CHECK(placed.m_share != 1.0f || placed.m_shift == 0.0f);
				}
				float length[2];
				for (int axis = 0; axis < 2; ++axis)
				{
					const float size = axes[axis].m_size;
					CHECK(size == views[v][axis]);
					const float low = SiffScreenFit::ToScreen(0.0f, axes[axis]);
					const float high = SiffScreenFit::ToScreen(size, axes[axis]);
					CHECK(low >= -1e-6f && high <= size + 1e-6f);
					CHECK(Near(low, size - high, 1e-6));  // as much room on both sides
					CHECK(Near(SiffScreenFit::ToScreen(SiffScreenFit::First(axes[axis]), axes[axis]), 0.0, 1e-5));
					CHECK(Near(SiffScreenFit::ToScreen(SiffScreenFit::Last(axes[axis]), axes[axis]), size, 1e-5));
					for (float value = -0.5f; value <= 1.5f; value += 0.125f)
					{
						CHECK(Near(SiffScreenFit::FromScreen(SiffScreenFit::ToScreen(value, axes[axis]), axes[axis]), value, 1e-5));
					}
					length[axis] = (high - low) / size;
				}
				// the area's shape is 16:9 of the view's own parts, and it reaches the edges along one axis
				CHECK(Near(length[0] * aspects[a] / length[1], SiffScreenFit::kDesignAspect, 0.005));
				CHECK(length[0] == 1.0f || length[1] == 1.0f);
			}
			TestSideBySideFit(aspects[a]);
		}
		g_testAspect = 16.0f / 9.0f;
		CHECK(SiffScreenFit::Current().None());
		float x = 0.3f;
		float y = 0.7f;
		SiffScreenFit::PointFromScreen(&x, &y);
		CHECK(x == 0.3f && y == 0.7f);
		CHECK(SiffScreenFit::BesideFade(0.5f) == 1.0f && SiffScreenFit::BesideFade(-0.012f) == 1.0f);
		CHECK(SiffScreenFit::BesideFade(-0.036f) == 0.0f && SiffScreenFit::BesideFade(1.2f) == 0.0f);
		CHECK(SiffScreenFit::InsideShare(0.2f, 0.4f) == 1.0f && SiffScreenFit::InsideShare(-0.5f, 1.5f) == 1.0f);
		CHECK(SiffScreenFit::InsideShare(1.0f, 1.2f) == 0.0f && SiffScreenFit::InsideShare(-0.3f, 0.0f) == 0.0f);
		CHECK(Near(SiffScreenFit::InsideShare(0.9925f, 1.2f), 0.5, 1e-4));
	}

	// The HDR picture's brightness (SlHdrCurve.h): the film curve's own below the knee, then always rising, without a kink, to
	// the screen's peak; and the HDR10 signal there and back
	void TestHdrCurve()
	{
		const SlHdrCurve::Film film = { 0.22f, 0.3f, 0.03f, 0.002f, 0.06f, 0.01f / 0.3f, 0.8683f };
		const SlHdrCurve::Knee knee = SlHdrCurve::FindKnee(film);
		CHECK(Near(knee.m_value, SlHdrCurve::kKnee, 1e-4) && knee.m_slope > 0.1f);
		CHECK(Near(SlHdrCurve::Slope(film, 1.0f), (SlHdrCurve::Tone(film, 1.01f) - SlHdrCurve::Tone(film, 0.99f)) / 0.02f, 1e-3));
		const float peaks[] = { 1.0f, 2.0f, 1000.0f / 200.0f, 20.0f };
		for (int p = 0; p < 4; ++p)
		{
			float before = -1.0f;
			float slopeBefore = -1.0f;
			for (int i = 0; i <= 50000; ++i)
			{
				const float x = static_cast<float>(i) * 0.001f;
				const float value = SlHdrCurve::Ease(SlHdrCurve::Extended(film, knee, x), peaks[p]);
				CHECK(value >= before && value <= peaks[p]);
				if (x <= knee.m_from)
				{
					CHECK(Near(value, SlHdrCurve::Tone(film, x), 1e-4));
				}
				else if (x < 11.0f)
				{
					CHECK(SlHdrCurve::Extended(film, knee, x) >= SlHdrCurve::Tone(film, x) - 1e-5f);
				}
				if (i % 50 == 0)
				{
					const float slope = (SlHdrCurve::Ease(SlHdrCurve::Extended(film, knee, x + 0.05f), peaks[p]) - value) / 0.05f;
					// (the film curve bends this fast itself in its dark end)
					CHECK(x < 0.2f || fabsf(slope - slopeBefore) < 0.05f);
					slopeBefore = slope;
				}
				before = value;
			}
			CHECK(p == 3 || before > 0.97f * peaks[p]);
		}
		CHECK(Near(SlHdrCurve::ToPq(100.0f), 0.508078, 1e-4) && Near(SlHdrCurve::ToPq(1000.0f), 0.751827, 1e-4));
		CHECK(Near(SlHdrCurve::ToPq(10000.0f), 1.0, 1e-5) && SlHdrCurve::ToPq(0.0f) < 1e-5f);
		for (float nits = 0.1f; nits < 10000.0f; nits *= 1.3f)
		{
			CHECK(Near(SlHdrCurve::FromPq(SlHdrCurve::ToPq(nits)) / nits, 1.0, 2e-3));
		}
	}

	// a spring steps to the same place at any tick rate, the original's at 60 updates a second: swinging, crawling, critical
	void TestSprings()
	{
		const float springs[][2] = { { 100.0f, 4.0f }, { 30.0f, 25.0f }, { 100.0f, 20.0f }, { 400.0f, 0.0f }, { 0.0f, 5.0f } };
		for (unsigned int s = 0; s < sizeof(springs) / sizeof(springs[0]); ++s)
		{
			for (unsigned int rate = 60; rate <= 480; rate += 60)
			{
				float x = 2.0f, v = -3.0f;
				double ox = 2.0, ov = -3.0;
				for (unsigned int update = 0; update < 90; ++update)
				{
					ov += (-ox * springs[s][0] - ov * springs[s][1]) / 60.0;
					ox += ov / 60.0;
					for (unsigned int tick = 0; tick < rate / 60; ++tick)
					{
						SeTickRate::StepSpring(x, v, springs[s][0], springs[s][1], 1.0f / rate);
					}
					CHECK(fabs(x - ox) < 0.001 && fabs(v - ov) < 0.01);
				}
			}
		}
		// and a fall
		for (unsigned int rate = 60; rate <= 480; rate += 60)
		{
			float speed = 0.0f, way = 0.0f;
			for (unsigned int tick = 0; tick < rate; ++tick)
			{
				speed += 10.0f / rate;
				way += SeTickRate::MoveSpeed(speed, 10.0f, 1.0f / rate) / rate;
			}
			CHECK(fabs(way - 10.0f * 61.0f / 120.0f) < 0.001f);
		}
	}

	// the engine sound's revs on the same input at any tick rate: as many gear changes, of the same length, at the same revs
	void TestEngineRevs()
	{
		const unsigned int rate = SeTickRate::g_rate;
		double rpm60 = 0.0;
		int shifts60 = 0;
		for (unsigned int r = 60; r <= 480; r *= 2)
		{
			SeTickRate::g_rate = r;
			iSEngAuSim engine(0);
			double rpm = 0.0;
			int shifts = 0;
			unsigned int length = 0;
			for (unsigned int i = 1; i <= 120 * r; ++i)
			{
				const double t = static_cast<double>(i) / r;
				engine.Update(SeTickRate::Dt(), static_cast<float>(1.1 + 0.9 * sin(t * 0.35)), fmod(t, 7.0) < 5.2 ? 1.0f : 0.0f);
				rpm += engine.getRpm() / (120.0 * r);
				if (engine.m_iShiftState != 0)
				{
					shifts += length == 0 ? 1 : 0;
					++length;
				}
				else if (length != 0)
				{
					CHECK(length == r / 10 || length == r * 7 / 60);  // up, down
					length = 0;
				}
			}
			if (r == 60)
			{
				rpm60 = rpm;
				shifts60 = shifts;
			}
			CHECK(shifts > 20 && abs(shifts - shifts60) <= 2);
			CHECK(Near(rpm / rpm60, 1.0, 0.005));
		}
		SeTickRate::g_rate = rate;
	}

	// ---------------------------------------------------------------- PlayTimeCounter

	// an hour raced counts as an hour, whatever the total so far and the tick
	void TestPlayTime()
	{
		const unsigned int rates[] = { 60, 240, 480 };
		const float hours[] = { 0.0f, 20.0f, 40.0f, 150.0f };
		for (unsigned int r = 0; r < 3; ++r)
		{
			for (unsigned int h = 0; h < 4; ++h)
			{
				for (int part = 0; part < 2; ++part)  // a total of whole seconds, and an old save's
				{
					const float start = hours[h] * 3600.0f + (part != 0 ? 0.3f : 0.0f);
					float total = start;
					PlayTimeCounter counter;
					counter.Clear();
					bool small = true;
					for (unsigned int i = 0; i < 3600 * rates[r]; ++i)
					{
						counter.Add(total, 1.0f / rates[r]);
						small = small && counter.m_rest >= 0.0f && counter.m_rest < 1.0f;
					}
					CHECK(small);
					CHECK(Near(static_cast<double>(total) - start, 3600.0, 1.0));
				}
			}
		}
		float total = 10.0f;  // a long tick
		PlayTimeCounter counter;
		counter.Clear();
		counter.Add(total, 2.5f);
		CHECK(total == 12.0f && counter.m_rest == 0.5f);
	}
}

int main()
{
	TestAsOriginalAt60();
	TestRateAccessors();
	TestSameAtAnyRate();
	TestEdgeCases();
	TestBaseTickService();
	TestToneMapAdaptation();
	TestRatesPerSecond();
	TestFrameClock();
	TestScreenSplash();
	TestSchedulerRates();
	TestSchedulerSlowDisplay();
	TestSchedulerHighRate();
	TestSchedulerJitter();
	TestSchedulerStall();
	TestSchedulerExactSpacing();
	TestSchedulerAlpha();
	TestQuatRoundTrip();
	TestBlendEnds();
	TestBlendMidpoints();
	TestBlendSnaps();
	TestSetLifecycle();
	TestSetOwed();
	TestSetMany();
	TestScreenFit();
	TestHdrCurve();
	TestSprings();
	TestEngineRevs();
	TestPlayTime();
	printf("%d checks, %d failed\n", g_checks, g_failures);
	return g_failures != 0 ? 1 : 0;
}
