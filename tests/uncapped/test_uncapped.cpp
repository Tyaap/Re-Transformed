// Not from the original game: unit tests for the uncapped frame rate work (docs/UncappedFrameRate*.docx).
// Built and run by tests\run_tests.bat with the same Visual C++ 2010 compiler as the game.
#include "SeCore/Common/SeTickRate.h"
#include "SeCore/Common/SeFrameScheduler.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

unsigned int SeTickRate::g_rate = SeTickRate::kBaseRate;
unsigned int SeTickRate::g_fastTick = 0;
unsigned int SeTickRate::g_uncapped = 0;
unsigned int SeTickRate::g_renderOnlyFrame = 0;
float SeTickRate::g_renderDt = 1.0f / 60.0f;
float SeTickRate::g_alpha = 0.0f;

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

	void TestIdentityAtBaseRate()
	{
		// at n == 1 every helper must hand its input back bit for bit (the 60 Hz build is the original)
		const float values[] = { 0.0f, -0.0f, 1.0f, 0.1f, 0.999999f, 1.5f, -0.3f, 1e-30f, 3.0e38f, 0.123456789f };
		for (unsigned int i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
		{
			const float v = values[i];
			CHECK(SameBits(SeTickRate::PerTick(v, 1.0f), v));
			CHECK(SameBits(SeTickRate::Fraction(v, 1.0f), v));
			CHECK(SameBits(SeTickRate::Factor(v, 1.0f), v));
		}
		for (unsigned int t = 0; t < 1000; ++t)
		{
			CHECK(SeTickRate::Ticks(t, 1.0f) == t);
		}
	}

	void TestRateAccessors()
	{
		SeTickRate::g_rate = 60;
		CHECK(SeTickRate::TicksPerBaseTick() == 1);
		CHECK(SeTickRate::N() == 1.0f);
		SeTickRate::g_rate = 120;
		CHECK(SeTickRate::TicksPerBaseTick() == 2);
		CHECK(SeTickRate::N() == 0.5f);
		SeTickRate::g_rate = 240;
		CHECK(SeTickRate::TicksPerBaseTick() == 4);
		CHECK(SeTickRate::N() == 0.25f);
		CHECK(Near(SeTickRate::Dt(), 1.0 / 240.0, 1e-9));
		SeTickRate::g_rate = 60;
	}

	void TestCompounding()
	{
		// k ticks of length 1/k must do what one 60 Hz tick did
		const float ns[] = { 0.5f, 0.25f };
		const unsigned int counts[] = { 2, 4 };
		const float rs[] = { 0.01f, 0.1f, 0.3f, 0.5f, 0.9f, 0.99f };
		for (unsigned int j = 0; j < 2; ++j)
		{
			for (unsigned int i = 0; i < sizeof(rs) / sizeof(rs[0]); ++i)
			{
				const float r = rs[i];
				// blend towards a target: x += (target - x) * r
				const float p = SeTickRate::Fraction(r, ns[j]);
				double x = 0.0;
				for (unsigned int k = 0; k < counts[j]; ++k)
				{
					x += (1.0 - x) * p;
				}
				CHECK(Near(x, r, 1e-5));
				// a factor: v *= k
				const float f = SeTickRate::Factor(1.0f - r, ns[j]);
				double v = 1.0;
				for (unsigned int k = 0; k < counts[j]; ++k)
				{
					v *= f;
				}
				CHECK(Near(v, 1.0 - r, 1e-5));
				// an amount per tick
				double sum = 0.0;
				for (unsigned int k = 0; k < counts[j]; ++k)
				{
					sum += SeTickRate::PerTick(r, ns[j]);
				}
				CHECK(Near(sum, r, 1e-6));
			}
		}
	}

	void TestEdgeCases()
	{
		// a blend at or past the ends has no compounding form: scaled
		CHECK(SeTickRate::Fraction(0.0f, 0.25f) == 0.0f);
		CHECK(SeTickRate::Fraction(1.0f, 0.25f) == 0.25f);
		CHECK(SeTickRate::Fraction(1.5f, 0.5f) == 0.75f);
		// a non-positive factor is kept
		CHECK(SeTickRate::Factor(0.0f, 0.25f) == 0.0f);
		CHECK(SeTickRate::Factor(-0.5f, 0.25f) == -0.5f);
		// counts
		CHECK(SeTickRate::Ticks(0, 0.25f) == 0);
		CHECK(SeTickRate::Ticks(1, 0.25f) == 4);
		CHECK(SeTickRate::Ticks(30, 0.25f) == 120);
		CHECK(SeTickRate::Ticks(7, 0.5f) == 14);
		CHECK(SeTickRate::Ticks(1, 4.0f) == 1);  // never rounded down to nothing
	}

	void TestBaseTickService()
	{
		SeTickRate::g_rate = 240;
		unsigned int baseTicks = 0;
		for (SeTickRate::g_fastTick = 0; SeTickRate::g_fastTick < 400; ++SeTickRate::g_fastTick)
		{
			if (SeTickRate::IsBaseTick())
			{
				++baseTicks;
				CHECK(SeTickRate::g_fastTick % 4 == 3);
			}
		}
		CHECK(baseTicks == 100);
		SeTickRate::g_rate = 60;
		for (SeTickRate::g_fastTick = 0; SeTickRate::g_fastTick < 10; ++SeTickRate::g_fastTick)
		{
			CHECK(SeTickRate::IsBaseTick() != 0);
		}
		SeTickRate::g_fastTick = 0;
	}

	// the tone mapping adaptation (SeToneMappingRefNode.cpp): renders at any rate compose to the
	// fraction one 60 Hz tick moved, so the eye adapts at the original speed
	float AdaptFrameTime(float tick, float speed, float renderDt)
	{
		const float fraction = SeTickRate::Fraction(tick * speed, renderDt / tick);
		return fraction / speed;
	}

	void TestToneMapAdaptation()
	{
		const float tick = 1.0f / 60.0f;
		const float speeds[] = { 0.5f, 1.0f, 3.0f, 10.0f };
		const double displays[] = { 60.0, 144.0, 240.0, 500.0 };
		for (unsigned int i = 0; i < sizeof(speeds) / sizeof(speeds[0]); ++i)
		{
			// at 60 fps exactly the original
			CHECK(SameBits(AdaptFrameTime(tick, speeds[i], tick) * speeds[i], tick * speeds[i]) ||
				Near(AdaptFrameTime(tick, speeds[i], tick) * speeds[i], tick * speeds[i], 1e-7));
			for (unsigned int j = 0; j < sizeof(displays) / sizeof(displays[0]); ++j)
			{
				// one second of renders against one second of 60 Hz ticks: the remaining distance
				const float renderDt = static_cast<float>(1.0 / displays[j]);
				double remaining = 1.0;
				const unsigned int renders = static_cast<unsigned int>(displays[j] + 0.5);
				for (unsigned int k = 0; k < renders; ++k)
				{
					remaining *= 1.0 - AdaptFrameTime(tick, speeds[i], renderDt) * speeds[i];
				}
				double original = 1.0;
				for (unsigned int k = 0; k < 60; ++k)
				{
					original *= 1.0 - tick * speeds[i];
				}
				CHECK(Near(remaining, original, 1e-4));
			}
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
			const unsigned int due = scheduler.BeginFrame(counter);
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
				CHECK(r.m_emptyFrames > 0);  // render-only frames happen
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
		CHECK(scheduler.BeginFrame(Seconds(0.0)) == 1);
		CHECK(scheduler.BeginFrame(Seconds(1.0)) == 4);
		// right after the restart nothing is owed, one period later one tick
		CHECK(scheduler.BeginFrame(Seconds(1.0 + 0.5 / 60.0)) == 0);
		CHECK(scheduler.BeginFrame(Seconds(1.0 + 1.0 / 60.0)) == 1);
		CHECK(Near(scheduler.Alpha(Seconds(1.0 + 1.5 / 60.0)), 0.5, 1e-4));
	}

	void TestSchedulerExactSpacing()
	{
		// tick k falls due exactly at k / rate: no rounding drift over an hour
		SeFrameScheduler scheduler;
		scheduler.Configure(kFrequency, 60, 4);
		scheduler.BeginFrame(0);
		for (unsigned int k = 1; k <= 60 * 3600; ++k)
		{
			const __int64 deadline = (static_cast<__int64>(k) * kFrequency) / 60;
			CHECK(scheduler.NextDeadline() == deadline);
			if (scheduler.BeginFrame(deadline - 1) != 0)
			{
				CHECK(false);
				break;
			}
			if (scheduler.BeginFrame(deadline) != 1)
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
		scheduler.BeginFrame(0);
		CHECK(scheduler.Alpha(0) == 0.0f);
		CHECK(Near(scheduler.Alpha(Seconds(0.25 / 60.0)), 0.25, 1e-4));
		CHECK(scheduler.Alpha(Seconds(2.0 / 60.0)) == 1.0f);  // not yet consumed: held at 1
		CHECK(scheduler.BeginFrame(Seconds(1.0 / 60.0)) == 1);
		CHECK(Near(scheduler.Alpha(Seconds(1.0 / 60.0)), 0.0, 1e-4));
	}
}

int main()
{
	TestIdentityAtBaseRate();
	TestRateAccessors();
	TestCompounding();
	TestEdgeCases();
	TestBaseTickService();
	TestToneMapAdaptation();
	TestSchedulerRates();
	TestSchedulerSlowDisplay();
	TestSchedulerHighRate();
	TestSchedulerJitter();
	TestSchedulerStall();
	TestSchedulerExactSpacing();
	TestSchedulerAlpha();
	printf("%d checks, %d failed\n", g_checks, g_failures);
	return g_failures != 0 ? 1 : 0;
}
