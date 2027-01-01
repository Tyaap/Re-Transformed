#pragma once
// Not from the original game: the uncapped frame rate work (docs/UncappedFrameRate_Status.md; the first plans are
// docs/UncappedFrameRatePlanC_240Hz.docx and the documents beside it).
//
// A tick is one run of the game's whole update, with one physics step: g_rate a second (240 unless set), a whole
// multiple of 60. The original's update, its constants tuned for 60 a second, was one 60 Hz tick. Only the network needs a
// slower tick (60 Hz) still, and holds itself to it (IsBaseTick).
//
// The original's constants per 60 Hz tick are written as amounts, speeds and rates a second, used with the time dt of the
// step in seconds: an amount an update is 60 times that a second, and an ease that went a share of its way an update goes
// 1 - e^(-rate * dt) (FractionPerSecond, Kept, and FractionOfShare and FractionOfRate for what the game's data gives).
// The formulas hold no tick length, and at 60 steps a second give the original's numbers (but for rounding).
#include <math.h>

namespace SeTickRate
{
	// The rate the game was tuned for, the tick rate unless one is set, and the lowest and highest SART_SIMRATE takes (a
	// whole multiple of the base rate, so a 60 Hz tick ends on a tick; the base rate itself, one tick to the 60 Hz tick,
	// is the original's update through the same path, the feel test's reference: tests\feel_compare.ps1).
	const unsigned int kBaseRate = 60;
	const unsigned int kDefaultRate = 240;
	const unsigned int kMinRate = kBaseRate;
	const unsigned int kMaxRate = 480;

	// Set by the loop (SeApp::RunTickGroupFrame), for the render path.
	// g_renderDt: the real time since the last frame rendered, in seconds. g_alpha: how far the
	// frame is between the last tick and the next, 0 to 1 (for interpolation).
	extern float g_renderDt;
	extern float g_alpha;

	// Set while the loop runs updates apart from frames (SeApp::RunTickGroupFrame; 0 in the closing pass, an update and
	// its frame): several updates may run between two frames, and the render thread, parked at the last frame's
	// handshake, runs nothing queued after it until the next frame is built, so an update's hand-over to the render
	// thread must not wait for the last one to be taken (WaterManager::OnPostUpdate).
	extern unsigned int g_tickLoop;

	// Render thread: the frame being drawn lies g_renderAlpha of the way through tick g_renderTick (g_simTick's
	// count). Its time is g_renderTick - 1 + g_renderAlpha ticks. Set by a render task queued with the frame's blended
	// matrices (SeWindowManager_InterpolateRenderFrame).
	extern unsigned int g_renderTick;
	extern float g_renderAlpha;
	// Render thread: g_renderDt of the frame being drawn (set with g_renderTick). g_renderDt itself is the main
	// thread's, which changes it at every pass of the loop.
	extern float g_renderFrameDt;
	// Main thread, for the frame being built (set by SeWindowManager_InterpolateRenderFrame before the render traversal):
	// its tick and alpha (g_renderTick and g_renderAlpha as the render thread will have them)
	extern unsigned int g_frameTick;
	extern float g_frameAlpha;
	// counts the frames built (SeWindow.cpp, as it sets g_frameTick)
	extern unsigned int g_frameSerial;
	// self test: window camera records that started a new blend (and why: 1 new, 2 other camera, 4 skipped ticks,
	// 8 snapped this tick, 16 snap asked), and frames that cut the blend (over 10 m or 90 degrees)
	extern unsigned int g_statCamSnaps;
	extern unsigned int g_statCamSnapFlags;
	extern unsigned int g_statCamCuts;
	// self test: the HUD's and menus' animations stepped at the display frames, summed over the frames
	extern unsigned int g_statHudAnimated;
	// self test: name tags drawn in frames running that moved into the frame before, and those of them drawn where they
	// were in it (HUDObject_NameTag.cpp): with a frame rate under the tick rate, none
	extern unsigned int g_statHudCompared;
	extern unsigned int g_statHudStill;
	// self test: markers placed through the camera as the display frame draws it (RacerMarkers_FrameUpdate), and for the
	// name tags drawn in three frames running, how many and the sum of the changes of their screen velocity between the
	// frames (screen units a second, over the times the frames show)
	extern unsigned int g_statHudExact;
	extern unsigned int g_statHudJerkSamples;
	extern float g_statHudJerk;
	// self test: the menu test script's steps made so far (SART_MENUKEYS), for captures at a press ("5p")
	extern unsigned int g_testMenuPresses;
	// self test: SART_ISLANDS' picture of the title screen's islands. The title screen waits for it in full view, without its logo
	enum { kTestIslands_None, kTestIslands_Wanted, kTestIslands_Shown };
	extern unsigned int g_testIslands;
	// self test: water views drawn (render thread)
	extern unsigned int g_statWaterViews;
	// self test: the water simulations the level has (WaterManager), so a track with no water is not judged for it
	extern unsigned int g_statWaterBodies;
	// self test: particle references sent blended
	extern unsigned int g_statReferenceBlends;
	// self test: frames that sent the track shader's racer positions
	extern unsigned int g_statRacerFrames;
	// self test: skid mark points laid, those a full delta (a frame's changes) wrote over, the boat water trails'
	// emits and the cross-sections they left
	extern unsigned int g_statSkidPoints;
	extern unsigned int g_statSkidOverwritten;
	extern unsigned int g_statTrailEmits;
	extern unsigned int g_statTrailRows;
	// self test: machine-gun sweeps over live tracers, and the tracer flight time they covered (microseconds)
	extern unsigned int g_statGunSweeps;
	extern unsigned int g_statGunSweptUs;
	// self test: machine-gun tracers launched, and the ticks the test held a machine gun's fire (SART_MACHINEGUN)
	extern unsigned int g_statGunShots;
	extern unsigned int g_statGunHeld;
	// self test: tone mapper blends of the light sets, the seconds of eye adaptation they added up to (one a
	// second for each view inside a pair), and the lowest and highest adaptation rate a frame
	extern unsigned int g_statAdaptFrames;
	extern float g_statAdaptSeconds;
	extern float g_statAdaptMin;
	extern float g_statAdaptMax;
	// self test: screen splashes (water, lava) and screen portals drawn at the frame's time
	extern unsigned int g_statScreenFrames;
	// self test: tank tracks drawn at the frame's time
	extern unsigned int g_statVehicleFrames;
	// self test: lens flare occlusion tests, those whose query answer was read, and those still waiting for it
	extern unsigned int g_statFlareTests;
	extern unsigned int g_statFlareRead;
	extern unsigned int g_statFlarePending;

	// Above 0 while the game moves a subtree to a new parent where it already is (c3dManager's islands at the end
	// of a slide): the nodes it removes keep their blend history, so the display frames go on blending them.
	extern unsigned int g_keepHistory;

	// Counts the simulation ticks the uncapped loop has run (wraps). The interpolation tables compare it with the
	// tick a node last moved in.
	extern unsigned int g_simTick;

	// Counters for the self-test log (SeApp.cpp, SART_SELFTEST_*): world matrices and cameras re-sent blended,
	// counted up; the entities the interpolation table holds.
	extern unsigned int g_statBlendSends;
	extern unsigned int g_statTrackedNodes;
	// display frame poses blended between two ticks'
	extern unsigned int g_statPoseBlends;
	extern double g_statPoseSeconds;   // the time SeEntity_SendPoses took, added up
	// explicit snaps (SeWindowManager_SnapTree, SeWindowManager_SnapCameraNode): nodes found in the tables, window
	// cameras; and the respots the race code made (Racer::ResetAtTransform)
	extern unsigned int g_statSnapNodes;
	extern unsigned int g_statSnapCameras;
	extern unsigned int g_statRespots;
	// a line for the self-test log's "# feel" (the race code fills it once a second of racing; printed and cleared)
	extern char g_statFeel[1024];
	// passes of the tick loop that built no frame, by the reason: the render thread busy, or the frame cap (or the build
	// would hold up the next tick); and the build estimate (microseconds)
	extern unsigned int g_statHeldSlot;
	extern unsigned int g_statHeldCap;
	extern unsigned int g_statBuildEstimateUs;
	// set by the race code (RaceHandler, GameState_PlayGame): 0 no race, 1 a race set up (intro and countdown), 2 racing,
	// 3 after the race
	extern unsigned int g_statRace;

	// The tick rate: settings.xml's <physicsrate> times 60 (PcGameSettings; kDefaultRate unless set), or SART_SIMRATE's
	// (a whole multiple of 60 from kMinRate to kMaxRate). Final at the loop's first pass (SeApp::RunTickGroupFrame).
	extern unsigned int g_rate;

	// ticks in a sixtieth of a second (4 at 240 Hz)
	inline unsigned int TicksPerBaseTick()
	{
		return g_rate / kBaseRate;
	}

	// The most a frame's time is taken from the newest tick's, in seconds: a frame shown
	// after a stall is not moved further.
	const float kMaxFrameOffset = 0.034f;

	// Render thread: how far (seconds) the frame being drawn is past the state an update left at tick dataTick
	// (g_simTick as that update ran; negative when the frame is behind it, as it is behind the newest tick). For data
	// handed to the render thread stamped with its tick. Held within kMaxFrameOffset either way.
	inline float FrameOffsetSince(unsigned int dataTick)
	{
		if (g_tickLoop == 0)
		{
			return 0.0f;
		}
		const float offset = (static_cast<float>(static_cast<int>(g_renderTick - dataTick)) - 1.0f + g_renderAlpha) / static_cast<float>(g_rate);
		return offset < -kMaxFrameOffset ? -kMaxFrameOffset : (offset > kMaxFrameOffset ? kMaxFrameOffset : offset);
	}

	// the length of a tick in seconds
	inline float Dt()
	{
		return 1.0f / static_cast<float>(g_rate);
	}

	// The fraction of the way to its target a value goes in dt seconds, approaching it at the given rate a second:
	// 1 - e^(-rate * dt). The same after a second whatever the steps, with no tick in it.
	inline float FractionPerSecond(float rate, float dt)
	{
		return 1.0f - expf(-rate * dt);
	}

	// The rate a second (for FractionPerSecond) that goes as fast as the original's "x += (target - x) * share" did at 60
	// updates a second. One that reached the target in an update stays at once.
	inline float RateOfShare(float share)
	{
		return share < 1.0f ? -static_cast<float>(kBaseRate) * logf(1.0f - share) : 1.0e6f;
	}

	// The same for "x += (target - x) * rate * dt": for the rates the game's data gives.
	inline float RatePerSecond(float rate)
	{
		return RateOfShare(rate / static_cast<float>(kBaseRate));
	}

	// The fraction of the way to go in dt seconds, for the original's share an update, and for its rate * dt
	inline float FractionOfShare(float share, float dt)
	{
		return FractionPerSecond(RateOfShare(share), dt);
	}

	inline float FractionOfRate(float rate, float dt)
	{
		return FractionPerSecond(RatePerSecond(rate), dt);
	}

	// The part of a value left after dt seconds as it dies away at the rate a second: e^(-rate * dt). (For the original's
	// "x *= keep" an update the rate is RateOfShare(1 - keep).)
	inline float Kept(float rate, float dt)
	{
		return expf(-rate * dt);
	}

	// The original's damped push, "speed += push; speed -= speed * damping" at 60 updates a second, for dt seconds: the
	// speed goes to the one the push would settle at, at the damping's rate. With a steady push it is the same after a
	// second whatever the steps (the push scaled by dt and then damped would settle higher the shorter the steps).
	inline float DampedPush(float speed, float push, float damping, float dt)
	{
		if (damping <= 0.0f)
		{
			return speed + push * static_cast<float>(kBaseRate) * dt;
		}
		if (damping >= 1.0f)
		{
			return 0.0f;
		}
		const float settled = push * (1.0f - damping) / damping;
		return speed + (settled - speed) * FractionOfShare(damping, dt);
	}

	// The original's spring towards 0, "speed -= (offset * stiffness + speed * damping) / 60; offset += speed / 60" at 60
	// updates a second, for dt seconds: the same swing after a second whatever the steps (stepped by dt, a spring is
	// damped less the longer the steps). The two lines are a matrix, which is raised here to the updates in dt.
	inline void StepSpring(float& offset, float& speed, float stiffness, float damping, float dt)
	{
		const double kLeast = 1.0e-9;
		const double h = 1.0 / static_cast<double>(kBaseRate);
		const double updates = dt * static_cast<double>(kBaseRate);
		const double kept = 1.0 - h * damping > kLeast ? 1.0 - h * damping : kLeast;
		const double own = 1.0 - h * h * stiffness;
		const double half = (own + kept) * 0.5;
		const double square = half * half - kept;
		double same;
		double other;
		if (square < 0.0)  // it swings
		{
			const double root = sqrt(-square) + kLeast;
			const double size = pow(kept, 0.5 * updates);
			const double angle = atan2(root, half) * updates;
			same = size * cos(angle);
			other = size * sin(angle) / root;
		}
		else
		{
			const double root = sqrt(square) + 1.0e-6;
			const double slow = pow(half + root > kLeast ? half + root : kLeast, updates);
			const double fast = pow(half - root > kLeast ? half - root : kLeast, updates);
			same = (slow + fast) * 0.5;
			other = (slow - fast) * 0.5 / root;
		}
		const double x = offset;
		const double v = speed;
		offset = static_cast<float>(same * x + other * ((own - half) * x + h * kept * v));
		speed = static_cast<float>(same * v + other * ((kept - half) * v - h * stiffness * x));
	}

	// The speed to move at for dt seconds under a steady acceleration, from the speed at their end: as far as the original
	// went, whose 60 updates a second each moved at the speed they ended with.
	inline float MoveSpeed(float speed, float acceleration, float dt)
	{
		return speed + acceleration * 0.5f * (1.0f / static_cast<float>(kBaseRate) - dt);
	}

	// the ticks in a time in seconds, for waits and windows counted in ticks (the nearest whole number, at least one)
	inline int TicksIn(float seconds)
	{
		const int ticks = static_cast<int>(seconds * static_cast<float>(g_rate) + 0.5f);
		return ticks != 0 ? ticks : 1;
	}

	// The gate for what needs a slower tick (60 Hz), the network: true at 60 ticks a second (every one at rate 60, and
	// outside the tick loop)
	inline int IsBaseTick()
	{
		return g_tickLoop == 0 || g_simTick % TicksPerBaseTick() == 0;
	}

	// The groups: the input group, the interactive systems the players' input drives (the physics, the racers and
	// their services, the race, the menus' logic, the pause), runs at every tick, its constants converted (the helpers
	// above). The draw group, the systems whose state affects the displayed image and that need no input to run (the
	// HUD, the 2D scenes' animations and faders, the markers placed over the world, the particles), runs at each display
	// frame by the time it shows (SeApp_AddFrameUpdate). The network does neither (IsBaseTick).
	//
	// The tick loop (SeApp::RunTickGroupFrame) runs every manager's pre-update, update and post-update at every tick, in
	// the managers' order, after the clock has stepped by a tick (SeClockManager.h). The synchronised update follows the
	// tick's frame, or comes before the next tick when no frame followed.

	// The draw group: what only shows the game (the HUD, the 2D scenes' animations and faders, the markers the HUD
	// places over the world) updates once a display frame, after the frame's blend (SeApp::RunTickGroupFrame calls the
	// SeApp_AddFrameUpdate functions), by the time that frame shows.

	// 1 while the draw group's functions run (things read then are taken as the frame draws them: a racer's position)
	extern unsigned int g_inFrameUpdate;
	// self test: frames that updated the HUD; the points they placed on a racer or a weapon where the frame draws it:
	// [0] on a node the blend holds, [1] on one it does not (drawn where the tick left it)
	extern unsigned int g_statHudFrames;
	extern unsigned int g_statHudPoints[2];

	// Counters for the self-test log's "# stuntin" line (SART_STUNTTEST, RaceHandler_StuntTest): the test key's presses
	// (0 long, 1 a flick shorter than 1/60 s), the stunts started from them, their times from the press (ms, summed;
	// the longest) and the stunts started with no new press; the keys found for the car, boat and plane schemes (-1 none)
	extern unsigned int g_statStuntPresses[2];
	extern unsigned int g_statStuntStarts[2];
	extern double g_statStuntLatency[2];
	extern float g_statStuntLatencyMax[2];
	extern unsigned int g_statStuntExtra;
	extern int g_statStuntKeys[3];
	// A test run's still picture (SART_VIEWS, SeApp.cpp: SeSelfTest_StillViews): no ticks, only frames
	extern bool g_testStill;
	extern bool g_testCreep;  // but one tick a frame
	// A test run's camera (SART_PATH, SeApp.cpp: SeSelfTest_Path): so many metres along the track's racing line, negative: the
	// game's own; and the point that far along it, which the game gives (RaceHandler.cpp)
	extern float g_testPathAt;
	extern bool (*g_testPathPoint)(float metres, float point[3]);

	// Counters for the self-test log's "# pause" line (SART_PAUSETEST, GamePause.cpp): the pause key's presses, the
	// pauses started, the pauses ended, the press-to-pause
	// times (ms, summed; the longest) and starts while already paused
	extern unsigned int g_statPausePresses;
	extern unsigned int g_statPauseStarts;
	extern unsigned int g_statPauseEnds;
	extern double g_statPauseLatency;
	extern float g_statPauseLatencyMax;
	extern unsigned int g_statPauseDouble;
	// Counters for the self-test log's "# movie" line (MoviePlayer2Pc.cpp), over the whole run: the movies' frames shown,
	// the time from each to the next in the movie and in real time (ms)
	extern unsigned int g_statMovieFrames;
	extern unsigned int g_statMovieMs;
	extern unsigned int g_statMovieRealMs;
	// Counters for the self-test log's "# aistunt" line: the AI racers' stunts, by direction (left, right, forward,
	// back): the requests (a new direction handed to the stunt service), the stunts started, then those failed and
	// landed
	extern unsigned int g_statAIStunts[10];

	// A clock for the draw group: its owner's update moves it on at each tick by its step (seconds, frames: whatever the
	// owner counts, none when paused), and each display frame reads how far it moved since the last frame: up to the time
	// the frame shows, g_frameAlpha of the way through the newest tick.
	struct FrameClock
	{
		double m_atTick;
		double m_shown;
		float m_step;
		unsigned int m_tick;  // g_simTick at the last step

		void Reset()
		{
			m_atTick = 0.0;
			m_shown = 0.0;
			m_step = 0.0f;
			m_tick = g_simTick - 1;
		}
		// moved on in the newest tick or the one before (a clock that stood starts again: Reset)
		bool Runs() const
		{
			return g_simTick - m_tick <= 1;
		}
		void Tick(float step)
		{
			m_atTick += step;
			m_step = step;
			m_tick = g_simTick;
		}
		// moved on in the tick the frame shows (else its owner stands)
		bool InFrame() const
		{
			return m_tick == g_frameTick;
		}
		float Frame()
		{
			const double target = m_atTick - static_cast<double>(1.0f - g_frameAlpha) * m_step;
			const double moved = target - m_shown;
			if (moved <= 0.0)
			{
				return 0.0f;
			}
			m_shown = target;
			return static_cast<float>(moved);
		}
	};
}

// Not in the original: a function called for each display frame the tick loop builds, after the frame's blend (the
// windows' cameras as the frame draws them: SeWindowManager_UseFrameCameras) and before its draw; lower orders first.
// The same function added again is kept once.
void SeApp_AddFrameUpdate(void (*fn)(), int order);

