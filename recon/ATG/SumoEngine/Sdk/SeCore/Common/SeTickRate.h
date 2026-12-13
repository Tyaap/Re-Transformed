#pragma once
// Not from the original game: the uncapped frame rate work (docs/UncappedFrameRatePlanC_240Hz.docx).
//
// The game was written for a fixed 60 Hz update. Plan C runs the fast group (physics, vehicles,
// control, collision, weapons, camera) at a higher fixed rate and converts its per-tick constants
// with the helpers below. Every helper takes n, the length of one tick in 60 Hz ticks
// (n = 60 / rate: 1 at 60 Hz, 0.5 at 120 Hz, 0.25 at 240 Hz). At n == 1 each helper returns its
// input unchanged, without any arithmetic, so a 60 Hz build stays bit-identical to the original.
#include <math.h>

namespace SeTickRate
{
	// The rate the game was tuned for, and the rates the ladder allows.
	const unsigned int kBaseRate = 60;
	const unsigned int kMaxRate = 240;

	// Uncapped: the update runs on its own real-time timeline (SeFrameScheduler) and every display
	// frame renders. 0, the default, is the original loop: one update and one render a frame, the
	// present limited to 60 a second. Set from settings.xml (<framerate><uncapped>).
	extern unsigned int g_uncapped;

	// Set by the loop when uncapped, for the render path. g_renderOnlyFrame: this frame renders
	// without a simulation tick before it (the update and the synchronised update did not run).
	// g_renderDt: the real time since the last frame rendered, in seconds. g_alpha: how far the
	// frame is between the last tick and the next, 0 to 1 (for interpolation).
	extern unsigned int g_renderOnlyFrame;
	extern float g_renderDt;
	extern float g_alpha;

	// Uncapped: the 60 Hz steps the scheduler owes the update about to run, which the clock then takes exactly
	// (SeClockManager::OnSynchronisedUpdateClock, called just before that update); 0, the original, lets the clock
	// measure its own frame time (averaged over 10 frames, so its steps need not match the ticks the scheduler
	// counted, and a 0- or 2-step update shows as a stall and a jump).
	extern unsigned int g_clockSteps;

	// Uncapped: the 60 Hz steps the last update advanced (1 to 4), which the blend from the state before it to the
	// state after it spans.
	extern unsigned int g_blendSpan;

	// Render thread: how far (seconds) the frame being drawn is behind the newest tick, set by a render task queued
	// with the frame's blended matrices (SeWindowManager_InterpolateRenderFrame); 0 when not uncapped. Effects
	// built from world-space points at tick positions (vapour trails) pull their newest point back by it, so they
	// stay on the blended car.
	extern float g_renderBehind;
	// the tick groups: how far the display frame is past the last 60 Hz tick, in seconds (the fast ticks after it
	// moved the cars on; world space particles are drawn that much further along), and g_simTick when it ended
	extern float g_renderAhead;
	// Render thread: how far (seconds) the frame being drawn is behind the newest physics step (the fast tick with
	// the tick groups, else the end of the last update): what steps every physics step (the water's waves) is drawn
	// moved back by it. Set with g_renderBehind; 0 when not uncapped.
	extern float g_renderStepBehind;
	// Main thread, for the frame being built (set by SeWindowManager_InterpolateRenderFrame before the render traversal):
	// how far (seconds) the frame's time is past the last 60 Hz tick, negative when behind it; 0 when not uncapped.
	// The HUD moves the markers it placed at the tick by it (SumoToolFrame_Track).
	extern float g_frameOffset;
	// self test: window camera records that started a new blend (and why: 1 new, 2 other camera, 4 skipped ticks,
	// 8 snapped this tick, 16 snap asked), and frames that cut the blend (over 10 m or 90 degrees)
	extern unsigned int g_statCamSnaps;
	extern unsigned int g_statCamSnapFlags;
	extern unsigned int g_statCamCuts;
	// self test: HUD markers drawn at the frame's time (SumoToolFrame_Track), summed over the frames: moved,
	// turned, scaled; and the animating HUD objects shown at the frame's time
	extern unsigned int g_statHudMoved;
	extern unsigned int g_statHudTurned;
	extern unsigned int g_statHudScaled;
	extern unsigned int g_statHudAnimated;
	// self test: water views drawn (render thread), and those drawn moved back to the frame's time
	extern unsigned int g_statWaterViews;
	extern unsigned int g_statWaterShifted;
	extern unsigned int g_slowTickSim;
	// the tick groups: the 60 Hz updates ended (counted after each), and 1 while one runs (from the end of its
	// physics steps to the end of its post update)
	extern unsigned int g_slowUpdates;
	extern unsigned int g_inSlowUpdate;
	// self test: entity colour fades sent again moved on to the frame's time
	extern unsigned int g_statColourBlends;
	// self test: particle references sent blended
	extern unsigned int g_statReferenceBlends;
	// self test: race visibility fades (EntityVisibilityManager) drawn at the frame's time
	extern unsigned int g_statVisibilityBlends;
	// self test: frames the track shader's racer positions were sent moved to the frame's time
	extern unsigned int g_statRacerFrames;
	// self test: skid mark tips drawn for physics steps
	extern unsigned int g_statSkidTips;
	// self test: water quads filled with a moving fill level drawn at the frame's time
	extern unsigned int g_statFillFrames;
	// self test: window light-set blends drawn at the frame's time
	extern unsigned int g_statLightSetFrames;
	// self test: screen splashes (water, lava) and screen portals drawn at the frame's time
	extern unsigned int g_statScreenFrames;
	// self test: vehicle lights and tank tracks drawn at the frame's time
	extern unsigned int g_statVehicleFrames;
	// self test: mini map tracks drawn with the camera at the frame's time
	extern unsigned int g_statMapFrames;
	// self test: window cameras drawn blended over a whole 60 Hz tick (moved only by the 60 Hz update: the intro)
	extern unsigned int g_statCamSpans;

	// The blend fraction for a frame alpha of the way from the last tick to the next, when the last update
	// advanced span steps: the frame shows the state one step behind now, so the time drawn moves on evenly
	// whether the last update took one step or caught up several ((span - 1 + alpha) / span).
	inline float BlendFraction(float alpha, unsigned int span)
	{
		if (span <= 1)
		{
			return alpha;
		}
		return (static_cast<float>(span - 1) + alpha) / static_cast<float>(span);
	}

	// Counts the simulation ticks the uncapped loop has run (wraps). The interpolation tables compare it with the
	// tick a node last moved in.
	extern unsigned int g_simTick;

	// Counters for the self-test log (SeApp.cpp, SART_SELFTEST_*): world matrices and cameras re-sent blended,
	// counted up; the entities the interpolation table holds.
	extern unsigned int g_statBlendSends;
	extern unsigned int g_statTrackedNodes;
	// display frame poses: evaluated at the frame's time (SeAnimationSample), and blended between two ticks' instead
	extern unsigned int g_statPoseSamples;
	extern unsigned int g_statPoseBlends;
	extern double g_statPoseSeconds;   // the time SeEntity_SendPoses took, added up
	// explicit snaps (SeWindowManager_SnapTree, SeWindowManager_SnapCameraNode): nodes found in the tables, window
	// cameras; and the respots the race code made (Racer::ResetAtTransform)
	extern unsigned int g_statSnapNodes;
	extern unsigned int g_statSnapCameras;
	extern unsigned int g_statRespots;
	// a line for the self-test log's "# feel" (the race code fills it once a second of racing; printed and cleared)
	extern char g_statFeel[1024];
	// the tick groups: fast ticks whose world matrices and cameras were recorded, those skipped (the scene graph's
	// caches dirty: the flags of the last one skipped)
	extern unsigned int g_statFastRecorded;
	extern unsigned int g_statFastSkipped;
	extern unsigned int g_statFastSkipFlags;
	// tick group passes that built no frame, by the reason: the render thread busy, the frame cap, the 60 Hz tick's
	// frame reserved; and the render and build estimates (microseconds)
	extern unsigned int g_statHeldSlot;
	extern unsigned int g_statHeldCap;
	extern unsigned int g_statHeldReserve;
	// 60 Hz ticks caught up: taken by a longer slow update because frames fell two ticks or more behind
	extern unsigned int g_statCatchUp;
	extern unsigned int g_statRenderEstimateUs;
	extern unsigned int g_statBuildEstimateUs;
	// set by the race code (RaceHandler, GameState_PlayGame): 0 no race, 1 a race set up (intro and countdown), 2 racing,
	// 3 after the race
	extern unsigned int g_statRace;

	// The fast group's rate: one of 60, 120 or 240 (a whole multiple of 60, so the slow group can
	// run on every (rate / 60)th tick). Stays 60 until the fast group is converted.
	extern unsigned int g_rate;

	// Uncapped: the tick groups (Plan C 3) are on. Each fast tick is one physics step on the g_rate timeline; the
	// slow group (the input and the rest of the update) runs around the steps of each 60 Hz tick, at the fast
	// ticks that begin and end it. SART_TICKGROUPS=0 keeps Plan A's loop (one update with all its steps).
	extern unsigned int g_tickGroups;

	// The rate ladder (Plan C section 10, not in the original). The rate is fixed while a race is loaded: g_rateWanted
	// is the rate to run once none is (g_raceLoaded, set by the race library's World); SART_SIMRATE=auto (g_rateAuto)
	// starts at 240 and, after kLadderDrops tick-cap drops (the backlog over the clock's clamp) while racing, steps the
	// next race down: 240, 120, 60. g_racingTick: g_simTick at the last racing 60 Hz tick (RaceHandler).
	extern unsigned int g_rateWanted;
	extern unsigned int g_rateAuto;
	extern unsigned int g_raceLoaded;
	extern unsigned int g_racingTick;
	extern unsigned int g_raceCapDrops;
	const unsigned int kLadderDrops = 3;

	// a test switch (SART_NOCONVERT, read at start): each bit makes a helper below the identity at every rate, to find
	// a conversion's effect: 1 PerTick, 2 Fraction, 4 FractionToTarget, 8 Factor, 16 Ticks
	extern unsigned int g_noConvert;

	inline unsigned int Rate()
	{
		return g_rate;
	}

	// fast ticks per 60 Hz tick: 1, 2 or 4
	inline unsigned int TicksPerBaseTick()
	{
		return g_rate / kBaseRate;
	}

	// the length of a fast tick in 60 Hz ticks
	inline float N()
	{
		return static_cast<float>(kBaseRate) / static_cast<float>(g_rate);
	}

	// The length of a step dt seconds long in 60 Hz ticks, for code that runs at a variable step (the camera): the n of
	// the conversions below, exactly 1 for a 60 Hz step so that the original numbers are kept there.
	inline float NForDt(float dt)
	{
		const float n = dt * static_cast<float>(kBaseRate);
		return fabsf(n - 1.0f) < 1.0e-4f ? 1.0f : n;
	}

	// the length of a fast tick in seconds
	inline float Dt()
	{
		return 1.0f / static_cast<float>(g_rate);
	}

	// T1 (amount per tick): an amount added each 60 Hz tick, for a tick n long.
	inline float PerTick(float perBaseTick, float n)
	{
		return n == 1.0f || (g_noConvert & 1u) != 0 ? perBaseTick : perBaseTick * n;
	}

	// T2 (fraction per tick, "x += (target - x) * r"): the fraction r of a 60 Hz tick, for a tick n
	// long, so that n of them compose to r: 1 - (1 - r)^n. r outside [0, 1] is returned scaled
	// (a blend that overshoots has no compounding form).
	inline float Fraction(float r, float n)
	{
		if (n == 1.0f || (g_noConvert & 2u) != 0)
		{
			return r;
		}
		if (r <= 0.0f || r >= 1.0f)
		{
			return r * n;
		}
		return 1.0f - powf(1.0f - r, n);
	}

	// T2 for a blend that stops at its target: as Fraction, but a whole blend (r >= 1, the target reached in the
	// 60 Hz tick) stays whole, reached in each tick.
	inline float FractionToTarget(float r, float n)
	{
		if (n == 1.0f || r >= 1.0f || (g_noConvert & 4u) != 0)
		{
			return r;
		}
		return Fraction(r, n);
	}

	// T3 (factor per tick, "v *= k"): the factor k of a 60 Hz tick, for a tick n long: k^n.
	// Negative factors (an alternating sign) are kept per 60 Hz tick: the caller must not use them
	// on a fast tick.
	inline float Factor(float k, float n)
	{
		if (n == 1.0f || (g_noConvert & 8u) != 0)
		{
			return k;
		}
		if (k <= 0.0f)
		{
			return k;
		}
		return powf(k, n);
	}

	// T4 (count down in ticks): a count of 60 Hz ticks as a count of ticks n long, rounded to the
	// nearest whole tick (at least one when the count was not zero).
	inline unsigned int Ticks(unsigned int baseTicks, float n)
	{
		if (n == 1.0f || baseTicks == 0 || (g_noConvert & 16u) != 0)
		{
			return baseTicks;
		}
		const unsigned int ticks = static_cast<unsigned int>(static_cast<float>(baseTicks) / n + 0.5f);
		return ticks != 0 ? ticks : 1;
	}

	// The 60 Hz service: true on the physics step that ends a 60 Hz tick (every one at 60 Hz). Code
	// kept at 60 Hz (the slow group, and the rules the plan leaves unconverted) runs only on these.
	// g_fastTick: the step's place in its 60 Hz tick, 0 for the first, TicksPerBaseTick() - 1 for the last (set by
	// SeApp's tick loops; at 60 Hz every step is both).
	extern unsigned int g_fastTick;

	inline int IsBaseTick()
	{
		return (g_fastTick % TicksPerBaseTick()) == TicksPerBaseTick() - 1;
	}

	// the physics step that begins a 60 Hz tick (every one at 60 Hz)
	inline int IsFirstStepOfTick()
	{
		return g_fastTick == 0;
	}
}
