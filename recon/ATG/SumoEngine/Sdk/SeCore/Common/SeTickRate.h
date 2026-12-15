#pragma once
// Not from the original game: the uncapped frame rate work (docs/UncappedFrameRate_Status.md; the first plans are
// docs/UncappedFrameRatePlanC_240Hz.docx and the documents beside it).
//
// The game was written for a fixed 60 Hz update. Plan C runs the fast group (physics, vehicles,
// control, collision, weapons, camera) at a fixed multiple of it and converts its per-tick constants
// with the helpers below. Every helper takes n, the length of one step in 60 Hz ticks
// (n = 60 / rate for a fast tick, 0.25 at 240 Hz). At n == 1 (a step of the 60 Hz update itself) each
// helper returns its input unchanged, without any arithmetic, so that code keeps the original's numbers.
#include <math.h>

unsigned int SeClockManager_UseView(unsigned int fast);  // SeClockManager.h
float SeClockManager_BaseFrameTime();

namespace SeTickRate
{
	// The rate the game was tuned for (the slow group's), the fast group's rate unless SART_SIMRATE names another, and
	// the lowest and highest rates SART_SIMRATE takes (a whole multiple of the base rate, so the 60 Hz update falls on a
	// tick; the base rate itself, one tick to the update, is the original's physics through the same path, the feel
	// test's reference: tests\feel_compare.ps1).
	const unsigned int kBaseRate = 60;
	const unsigned int kDefaultRate = 240;
	const unsigned int kMinRate = kBaseRate;
	const unsigned int kMaxRate = 480;

	// Set by the loop (SeApp::RunTickGroupFrame), for the render path. g_renderOnlyFrame: no 60 Hz update ran
	// since the last frame (fast ticks may have).
	// g_renderDt: the real time since the last frame rendered, in seconds. g_alpha: how far the
	// frame is between the last tick and the next, 0 to 1 (for interpolation).
	extern unsigned int g_renderOnlyFrame;
	extern float g_renderDt;
	extern float g_alpha;

	// Set while the loop runs updates apart from frames (SeApp::RunTickGroupFrame; 0 in the closing pass, an update and
	// its frame): several updates may run between two frames, and the render thread, parked at the last frame's
	// handshake, runs nothing queued after it until the next frame is built, so an update's hand-over to the render
	// thread must not wait for the last one to be taken (WaterManager::OnPostUpdate).
	extern unsigned int g_tickLoop;

	// The 60 Hz steps the scheduler owes the update about to run, which the clock then takes exactly
	// (SeClockManager::OnSynchronisedUpdateClock, called just before that update); 0 (while the app closes) lets the
	// clock measure its own frame time as the original did (averaged over 10 frames).
	extern unsigned int g_clockSteps;

	// Render thread: how far (seconds) the frame being drawn is behind the newest tick, set by a render task queued
	// with the frame's blended matrices (SeWindowManager_InterpolateRenderFrame). Effects
	// built from world-space points at tick positions (vapour trails) pull their newest point back by it, so they
	// stay on the blended car.
	extern float g_renderBehind;
	// the tick groups: how far the display frame is past the last 60 Hz tick, in seconds (the fast ticks after it
	// moved the cars on; world space particles are drawn that much further along), and g_simTick when it ended
	extern float g_renderAhead;
	// Render thread: how far (seconds) the frame being drawn is behind the newest physics step (the fast tick with
	// the tick groups, else the end of the last update): what steps every physics step (the water's waves) is drawn
	// moved back by it. Set with g_renderBehind.
	extern float g_renderStepBehind;
	// Render thread: the frame being drawn lies g_renderAlpha of the way through fast tick g_renderTick (g_simTick's
	// count; set with g_renderBehind). Its time is g_renderTick - 1 + g_renderAlpha fast ticks.
	extern unsigned int g_renderTick;
	extern float g_renderAlpha;
	// Main thread, for the frame being built (set by SeWindowManager_InterpolateRenderFrame before the render traversal):
	// how far (seconds) the frame's time is past the last 60 Hz tick, negative when behind it.
	// The HUD moves the markers it placed at the tick by it (SumoToolFrame_Track).
	extern float g_frameOffset;
	// Main thread, for the frame being built (set with g_frameOffset): its fast tick and alpha (g_renderTick and
	// g_renderAlpha as the render thread will have them)
	extern unsigned int g_frameTick;
	extern float g_frameAlpha;
	// counts the frames built (SeWindow.cpp, as it sets g_frameOffset)
	extern unsigned int g_frameSerial;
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
	// self test: HUD markers moving at the tick (position) drawn in two frames running, and those of them drawn
	// where they were in the frame before (SumoToolFrame_Apply): with a frame rate under the physics rate, none
	extern unsigned int g_statHudCompared;
	extern unsigned int g_statHudStill;
	// self test: markers placed through the camera as the display frame draws it (RacerMarkers_FrameUpdate), and for the
	// name tags drawn in three frames running, how many and the sum of the changes of their screen velocity between the
	// frames (screen units a second, over the times the frames show): [0] the frames with no 60 Hz tick since the frame
	// before, [1] those with one (a tag placed at the tick kinks there: its jitter)
	extern unsigned int g_statHudExact;
	extern unsigned int g_statHudJerkSamples[2];
	extern float g_statHudJerk[2];
	// self test: the menu test script's steps made so far (SART_MENUKEYS), for captures at a press ("5p")
	extern unsigned int g_testMenuPresses;
	// self test: water views drawn (render thread), and those drawn moved back to the frame's time
	extern unsigned int g_statWaterViews;
	extern unsigned int g_statWaterShifted;
	// self test: the water simulations the level has (WaterManager), so a track with no water is not judged for it
	extern unsigned int g_statWaterBodies;
	extern unsigned int g_slowTickSim;
	// the tick groups: the 60 Hz updates ended (counted after each), and 1 while one runs (from the end of its
	// physics steps to the end of its post update)
	extern unsigned int g_slowUpdates;
	extern unsigned int g_inSlowUpdate;
	// g_slowUpdates as the display frames after the running update will see it: the update that ends a 60 Hz tick is
	// counted once it ends (g_inSlowUpdate), an update at an earlier fast tick of the 60 Hz tick is not (its frames
	// see g_slowUpdates as it is)
	inline unsigned int UpdateEndStamp()
	{
		return g_slowUpdates + (g_inSlowUpdate != 0 ? 1u : 0u);
	}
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
	// self test: skid mark points laid, those a full delta (a frame's changes) wrote over, the boat water trails'
	// emits and the cross-sections they left
	extern unsigned int g_statSkidPoints;
	extern unsigned int g_statSkidOverwritten;
	extern unsigned int g_statTrailEmits;
	extern unsigned int g_statTrailRows;
	// self test: machine-gun sweeps over live tracers, and the tracer flight time they covered (microseconds)
	extern unsigned int g_statGunSweeps;
	extern unsigned int g_statGunSweptUs;
	// self test: machine-gun tracers launched, and the 60 Hz ticks the test held a machine gun's fire (SART_MACHINEGUN)
	extern unsigned int g_statGunShots;
	extern unsigned int g_statGunHeld;
	// self test: water quads filled with a moving fill level drawn at the frame's time
	extern unsigned int g_statFillFrames;
	// self test: window light-set blends drawn at the frame's time
	extern unsigned int g_statLightSetFrames;
	// self test: screen splashes (water, lava) and screen portals drawn at the frame's time
	extern unsigned int g_statScreenFrames;
	// self test: vehicle lights and tank tracks drawn at the frame's time
	extern unsigned int g_statVehicleFrames;
	// self test: lens flare occlusion tests, those whose query answer was read, and those still waiting for it
	extern unsigned int g_statFlareTests;
	extern unsigned int g_statFlareRead;
	extern unsigned int g_statFlarePending;
	// self test: mini map tracks drawn with the camera at the frame's time
	extern unsigned int g_statMapFrames;
	// self test: window cameras drawn blended over a whole 60 Hz tick (moved only by the 60 Hz update: the intro)
	extern unsigned int g_statCamSpans;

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
	// tick group passes that built no frame, by the reason: the render thread busy, or the frame cap (or the build
	// would hold up the next tick); and the build estimate (microseconds)
	extern unsigned int g_statHeldSlot;
	extern unsigned int g_statHeldCap;
	extern unsigned int g_statBuildEstimateUs;
	// set by the race code (RaceHandler, GameState_PlayGame): 0 no race, 1 a race set up (intro and countdown), 2 racing,
	// 3 after the race
	extern unsigned int g_statRace;

	// The fast group's rate: settings.xml's <physicsrate> times 60 (PcGameSettings; kDefaultRate unless set), or
	// SART_SIMRATE's (a whole multiple of 60 from kMinRate to kMaxRate, so the slow group runs on every (rate / 60)th
	// tick). Final at the loop's first pass (SeApp::RunTickGroupFrame).
	extern unsigned int g_rate;

	// fast ticks per 60 Hz tick (4 at 240 Hz)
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

	// The most a frame's time is taken from the newest tick's, in seconds (about two 60 Hz ticks): a frame shown
	// after a stall is not moved further.
	const float kMaxFrameOffset = 0.034f;

	// a frame's offset from the newest tick, in seconds, held within kMaxFrameOffset either way
	inline float ClampFrameOffset(float offset)
	{
		return offset < -kMaxFrameOffset ? -kMaxFrameOffset : (offset > kMaxFrameOffset ? kMaxFrameOffset : offset);
	}

	// Render thread: how far (seconds) the frame being drawn is past the state an update left at fast tick dataTick
	// (g_simTick as that update ran; negative when the frame is behind it, as it is behind the newest tick). For data
	// handed to the render thread stamped with its tick, whether it is updated at every fast tick or held to the 60 Hz
	// tick (where it is g_renderAhead - g_renderBehind). Not clamped (ClampFrameOffset).
	inline float FrameOffsetSince(unsigned int dataTick)
	{
		if (g_tickLoop == 0)
		{
			return 0.0f;
		}
		return (static_cast<float>(static_cast<int>(g_renderTick - dataTick)) - 1.0f + g_renderAlpha) / static_cast<float>(g_rate);
	}

	// Main thread, for the frame being built: FrameOffsetSince
	inline float FrameOffsetSinceOnMain(unsigned int dataTick)
	{
		if (g_tickLoop == 0)
		{
			return 0.0f;
		}
		return (static_cast<float>(static_cast<int>(g_frameTick - dataTick)) - 1.0f + g_frameAlpha) / static_cast<float>(g_rate);
	}

	// the length of a fast tick in seconds
	inline float Dt()
	{
		return 1.0f / static_cast<float>(g_rate);
	}

	// T1 (amount per tick): an amount added each 60 Hz tick, for a tick n long.
	inline float PerTick(float perBaseTick, float n)
	{
		return n == 1.0f ? perBaseTick : perBaseTick * n;
	}

	// T2 (fraction per tick, "x += (target - x) * r"): the fraction r of a 60 Hz tick, for a tick n
	// long, so that n of them compose to r: 1 - (1 - r)^n. r outside [0, 1] is returned scaled
	// (a blend that overshoots has no compounding form).
	inline float Fraction(float r, float n)
	{
		if (n == 1.0f)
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
		if (n == 1.0f || r >= 1.0f)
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
		if (n == 1.0f)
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
		if (n == 1.0f || baseTicks == 0)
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

	// The groups: the input group, the interactive systems the players' input drives (the physics, the racers and
	// their services, the race, the menus' logic, the pause), runs at every fast tick, its per-tick constants converted
	// (the helpers above). The drawing group, the systems whose state affects the displayed image and that need no
	// input to run (the HUD, the 2D scenes' animations and faders, the markers placed over the world, the particles),
	// runs at each display frame by the time it shows (g_hudPerFrame). What neither takes is held to the 60 Hz tick,
	// its reason given where it is held.
	//
	// The whole update at the fast rate: the tick loop (SeApp::RunTickGroupFrame) runs the update at every fast tick.
	// A manager made to run at the fast rate (SeApp_SetManagerFast) has its pre-update, update and post-update at every
	// fast tick, in the managers' order, with the clock's fast view (SeClockManager.h): one fast tick's frame time, its
	// per-tick constants converted as the input group's (the helpers above). Any other manager is held to the 60 Hz
	// tick, with the clock's base view: its pre-update at the tick's first fast tick, the rest at its last, as before.
	// Inside a fast manager, a part that cannot be converted runs at the 60 Hz tick's last fast tick (IsBaseTick; its
	// first, IsFirstStepOfTick, for what the original did before the steps) in the base view (SeClockBaseScope).
	// g_fastTick is the fast tick's place in its 60 Hz tick while the update runs. The synchronised update follows
	// the 60 Hz update's frame for every manager. At rate 60 every tick is both first and last: the original update.
	// SART_UPDATE60=1 (a test switch) holds every manager to the 60 Hz tick (g_update60).
	extern unsigned int g_update60;

	// The parts of a fast manager's update (the race's): each runs at every fast tick, with the fast tick's dt and the
	// clock's fast view, once converted; a part held to the 60 Hz tick (kPart_Held: not converted, its reason where it
	// is held; or one SART_HOLDMASK's bit holds, a hex mask of the parts, a test switch for bisecting) runs at the
	// 60 Hz tick's last fast tick (first for a pre-update part) with the tick's dt and the base view. At rate 60, and
	// while SART_UPDATE60=1, every part runs as held: the original update.
	enum UpdatePart
	{
		kPart_Racer,           // the racers' update (Racer::Update)
		kPart_RacerBehaviour,  // the racers' behaviours: the player's controls, the AI's (Racer::m_stateMachine)
		kPart_RacerServices,   // the racers' services that run at every fast tick (ServiceBase::UpdatesEveryTick)
		kPart_World,           // the world's cameras, weapons, effects and mini map (World::Update)
		kPart_Race,            // the race's state machine, director, navigation, game types (RaceHandler::Update)
		kPartCount,
		kPart_Held = 31
	};
	extern unsigned int g_partHoldMask;

	inline bool PartFast(unsigned int part)
	{
		return g_update60 == 0 && TicksPerBaseTick() > 1 && part < kPartCount && ((g_partHoldMask >> part) & 1u) == 0;
	}

	// the length in 60 Hz ticks of the steps a part runs at: a fast tick's when the part is fast, else 1 (for its counts
	// of updates: Ticks)
	inline float PartN(unsigned int part)
	{
		return PartFast(part) ? N() : 1.0f;
	}

	// A part at this fast tick (made where it would run, and kept in scope while it does): whether it runs now
	// (m_runs), and its dt (m_dt: fastDt converted; the 60 Hz tick's held). A held part has the base view while in
	// scope.
	class TickPart
	{
	public:
		TickPart(unsigned int part, float fastDt, bool preUpdate = false) : m_runs(1), m_dt(fastDt), m_switched(0), m_prev(0)
		{
			if (PartFast(part))
			{
				return;
			}
			if (!(preUpdate ? IsFirstStepOfTick() : IsBaseTick()))
			{
				m_runs = 0;
				return;
			}
			m_prev = SeClockManager_UseView(0);
			m_switched = 1;
			m_dt = SeClockManager_BaseFrameTime();
		}
		~TickPart()
		{
			if (m_switched != 0)
			{
				SeClockManager_UseView(m_prev);
			}
		}
		unsigned int m_runs;
		float m_dt;
	private:
		TickPart(const TickPart&);
		TickPart& operator=(const TickPart&);
		unsigned int m_switched;
		unsigned int m_prev;
	};

	// The drawing group: what only shows the game (the HUD, the 2D scenes' animations and faders, the markers the HUD
	// places over the world) updates once a display frame, after the frame's blend (SeApp::RunTickGroupFrame calls the
	// SeApp_AddFrameUpdate functions), by the time that frame shows. 1 while the tick loop runs unless SART_HUDFRAME=0:
	// then they update with the 60 Hz tick as the original did (a test's reference).
	extern unsigned int g_hudPerFrame;
	// 1 while the drawing group's functions run (things read then are taken as the frame draws them: a racer's position)
	extern unsigned int g_inFrameUpdate;
	// self test: frames that updated the HUD, and the HUD updates they ran
	extern unsigned int g_statHudFrames;
	extern unsigned int g_statHudUpdates;

	// The racer services of the input group (Racer_StepServices: what they hold moves the vehicle or is read by its
	// step) advance at each physics step while physics runs at a fast rate; their 60 Hz update then only does what the
	// display and the sounds take. Self test, by service (kStepService_*): the steps that advanced a racer's service,
	// and the 60 Hz updates that advanced it themselves (physics stopped, or rate 60).
	enum
	{
		kStepService_Boost,
		kStepService_Slowdown,
		kStepService_WeaponEffects,
		kStepService_DriftBoost,
		kStepService_Stunt,
		kStepService_AirShield,
		kStepService_Targeting,
		kStepService_Other,
		kStepServiceCount
	};
	extern unsigned int g_statServiceSteps[kStepServiceCount];
	extern unsigned int g_statServiceTicks[kStepServiceCount];

	// A test switch (SART_STEPMASK, hex; unset: all): the kStepService_* kinds that advance at the physics steps (bit
	// kStepServiceCount: the timed statuses); a kind left out advances in the 60 Hz update as at rate 60
	extern unsigned int g_stepServiceMask;
	inline bool StepServiceOn(unsigned int kind)
	{
		return ((g_stepServiceMask >> kind) & 1u) != 0;
	}

	// Counters for the self-test log's "# stuntin" line (SART_STUNTTEST, RaceHandler_StuntTest): the test key's presses
	// (0 long, 1 a flick shorter than a tick), the stunts started from them, their times from the press (ms, summed;
	// the longest) and the stunts started with no new press; the keys found for the car, boat and plane schemes (-1 none)
	extern unsigned int g_statStuntPresses[2];
	extern unsigned int g_statStuntStarts[2];
	extern double g_statStuntLatency[2];
	extern float g_statStuntLatencyMax[2];
	extern unsigned int g_statStuntExtra;
	extern int g_statStuntKeys[3];
	// Counters for the self-test log's "# pause" line (SART_PAUSETEST, GamePause.cpp): the pause key's presses, the
	// pauses started (those at a fast tick that is not a 60 Hz tick's last), the pauses ended, the press-to-pause
	// times (ms, summed; the longest) and starts while already paused
	extern unsigned int g_statPausePresses;
	extern unsigned int g_statPauseStarts;
	extern unsigned int g_statPauseFastStarts;
	extern unsigned int g_statPauseEnds;
	extern double g_statPauseLatency;
	extern float g_statPauseLatencyMax;
	extern unsigned int g_statPauseDouble;
	// Counters for the self-test log's "# nodes" line: the scene nodes' updates at fast ticks that are not a 60 Hz
	// tick's last (the input group's, SeSceneGraphWindowCache_v2.cpp), and the held nodes' at the 60 Hz ticks
	extern unsigned int g_statFastTickNodes;
	extern unsigned int g_statHeldNodes;
	// Counters for the self-test log's "# aistunt" line: the AI racers' stunts, by direction (left, right, forward,
	// back): the requests (a new direction handed to the stunt service), the stunts started, then those failed and
	// landed
	extern unsigned int g_statAIStunts[10];

	// A clock that the 60 Hz ticks move on by their steps (seconds, frames: whatever the owner counts, none when
	// paused), read at each display frame's time: its steps up to the newest tick, and the frame's offset from that tick
	// at the newest step's rate. Frame() is how far it moved since the last frame; it never goes back.
	struct FrameClock
	{
		double m_atTick;
		double m_shown;
		float m_step;

		void Reset()
		{
			m_atTick = 0.0;
			m_shown = 0.0;
			m_step = 0.0f;
		}
		void Tick(float step)
		{
			m_atTick += step;
			m_step = step;
		}
		float Frame()
		{
			const double target = m_atTick + static_cast<double>(ClampFrameOffset(g_frameOffset)) * static_cast<double>(kBaseRate) * m_step;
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
// windows' cameras as the frame draws them: SeWindowManager_FrameCamera) and before its draw; lower orders first.
// The same function added again is kept once.
void SeApp_AddFrameUpdate(void (*fn)(), int order);

// Not in the original: the whole update at the fast rate (SeTickRate::g_update60). Every manager runs its pre-update,
// update and post-update at every fast tick, gating the parts that keep to the 60 Hz tick inside itself, as deep as
// they go (SeTickRate::IsBaseTick or IsFirstStepOfTick, with SeClockBaseScope for the 60 Hz tick's clock); one held
// whole to the 60 Hz tick (fast 0) or let go again (fast 1); SART_UPDATE60=1 holds them all.
class SeManagerBase;
void SeApp_SetManagerFast(const SeManagerBase* manager, unsigned int fast);
// whether the manager runs at every fast tick
unsigned int SeApp_ManagerFast(const SeManagerBase* manager);
