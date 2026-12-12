# Uncapped frame rate: status and how to test

Plans: `UncappedFrameRatePlanC_240Hz.docx` (the one being implemented), with Plan A (`..._PlanA_Interpolation.docx`)
as its first stage and Plan B (`UncappedFrameRatePlan.docx`) for the per-tick conversion rules.

## Turning it on

Everything is off by default: the build plays like the original (60 fps cap, 60 Hz full screen).
Add a section to `Documents\SART\settings.xml`, inside `<config>`, in the same form as the other sections:

```xml
<framerate>
    <uncapped>1</uncapped>   <!-- 1: render every display frame, the 60 Hz update on its own timeline -->
    <cap>0</cap>             <!-- frames a second at most (0: no cap beyond vsync; values under 30 become 30) -->
    <refresh>0</refresh>     <!-- full screen refresh rate (0: the desktop's) -->
</framerate>
```

## Done

| Step | Where |
|---|---|
| Tick-rate helpers (T1-T4 rules, identity at 60 Hz) | `SeCore/Common/SeTickRate.h` |
| Real-time tick scheduler (absolute timeline, catch-up limit, alpha) | `SeCore/Common/SeFrameScheduler.h` |
| Loop split; uncapped loop: update when a tick is due, else render only | `SeCore/Common/SeApp.cpp` (`RunUncappedFrame`) |
| Particles on render-only frames: no wait on the update, buffers swapped without signalling | `SeParticle/Common/SeParticleManager.cpp` |
| Tone-map eye adaptation at the original speed at any frame rate | `SePostFx/Common/SeToneMappingRefNode.cpp` |
| Present limiter and full screen refresh configurable; `<framerate>` settings | `SlDisplay_Platform.cpp`, `PcGameSettings.cpp` |
| Interpolation maths (shape/rotation split, nlerp, teleport snap over 10 m or 90 degrees) and the moved-node table | `SeCore/Common/SeInterpolation.h` |
| Entities re-sent blended on every display frame (pose stays the tick's) | `SeRender/Common/SeEntity.cpp` |
| Camera blended per window on every display frame (view, fov, near, far) | `SeRender/Common/SeWindow.cpp` |
| Particle systems blended with their emitters (exhausts no longer run a tick ahead of the car) | `SeParticle/Common/SeParticleSystem.cpp` |
| Clock steps from the scheduler; the blend spans catch-up steps; deadline-based frame limiter | `SeApp.cpp`, `SeClockManager.cpp`, `SlDisplay_Platform.cpp` |
| Explicit snaps: a snap applies to the node's next recorded position (respot, vehicle morph, Billy Hatchet ball respot, game camera cuts) | `SeInterpolation.h`, `SeWindow.cpp` (`SeWindowManager_SnapTree`, `_SnapCameraNode`), `Racer.cpp`, `RacerTransformService.cpp`, `GameCamera.cpp`, `Race_GameTypeBillyHatchet.cpp` |
| Spinning parts (wheels, propellers at speed): a turn over 90 degrees a tick keeps the newest tick's rotation while the position still blends, so the part stays on the car (the nearer tick's rotation flickers with the frame type) | `SeInterpolation.h` (`BlendWorld`, holdSpin) |
| Camera cut on the same camera node (over 10 m or 90 degrees): view and lens both snap | `SeWindow.cpp` |
| Vapour trail and slipstream heads pinned to the drawn car (the newest point pulled back by how far the frame is behind the tick) | `SeTickRate::g_renderBehind`, `GameEffectVapourTrail.cpp`, `GameEffectSlipstream.cpp` |
| World space particles (boost flames, smoke) drawn at the frame's time: each one pulled back by its velocity times how far the frame is behind the tick; one born after that time goes to the blended nozzle. Without this the flames ran a tick ahead of the car and were brighter on tick frames | `SeParticleSystem.cpp` (`SetRenderVertexData`, `m_renderOffset`) |
| Tone mapping's luminance read back without a GPU drain: an occlusion query counts the pixels a small pass keeps (sqrt(luminance / 10) of 65536), so the render thread no longer waits each frame for the GPU (it did, 2-6 ms a frame, in the original too) | `SlSceneTonalBloomColourGradingTask.cpp` (`SlToneMapping_Measure`) |
| Frame timing per frame (CPU and GPU) and cost per manager, for Plan C phase 1 | `SlFrameProfile.cpp`, `SeApp.cpp` (`SE_APP_PROFILED_CALL`), `SART_FRAMETIME_LOG` |
| Unit tests | `tests\run_tests.bat` |

## What to expect at this stage

The simulation still runs at 60 Hz. With `uncapped` on, entity nodes that moved (cars, items, animated scenery)
and the camera are drawn between the last two ticks, so motion should look smooth at high refresh rates.
The picture is up to one tick (16.7 ms, 8 ms on average) behind the newest tick. Things to check:

- No hang on load, in menus, at race start, pausing, or quitting (the particle hand-shake is the risk).
- Cars and the camera move smoothly at 120/144/240 Hz; nothing jitters against the car it is attached to.
- Respots, transforms (car/boat/plane) and camera cuts: a one-tick slide is a missed snap.
- Still at 60 Hz, by design or for now: skinned animation relative to its car (bones are in model space, so
  drivers ride the blended car and only their animation steps), wheel and propeller rotation once it passes
  90 degrees a tick (as the original shows it), lights, decals, lens flares, HUD. The Wwise listener stays on
  the tick's camera, as the emitters stay at tick positions (plan rule A3): moving only the listener would
  shift sounds by up to a tick.
- Weapon placements in `WeaponObject_Blast/Mine/Rocket` run every tick (motion, not teleports): no snap.
- Particles, HUD, minimap and menus draw on every frame, without flicker.
- Eye adaptation takes as long as it did capped; game speed and lap times are unchanged.

## Plan C phase 1: what the frame costs

Measured in the AI race (`run_game_tests.ps1`, 640x360 window unless said; ms):

| | No cap before the luminance fix | No cap after |
|---|---|---|
| Frame rate | 116-168 fps (85 fps at 1080p) | 210 fps (105-119 fps at 1080p) |
| Render thread a frame | 5.5-7.4 (14 at 1080p), 2.4 (6 at 1080p) of it waiting for the GPU | 3.7 (8 at 1080p), no wait |
| GPU a frame | not separable | 2.6 (6.7 at 1080p) |
| Game thread: update a tick / frame build | 1.7-2.0 / 0.17 | the same |

Cost a 60 Hz tick by manager: SeWindowManager update 0.89 (scene and animation), SePhysicsManager pre 0.47,
GameManager update 0.39 (racers, vehicles, game logic), particles and trails 0.2, input 0.03; about 2.0 in all.
Under contention (the render thread busy on the same cores) a tick has taken up to 4.

Budget for 240 Hz (4F + S in 16.7 ms within two thirds of the game thread, 11.1 ms): taking the fast group
F as physics, GameManager and input (0.9, an upper bound) and S the rest (1.1), 4F + S = 4.7 ms; even the
whole tick four times is 8 ms. **Go for 240 Hz** on this machine; the render thread, not the simulation, is
what limits the frame rate now.

`capped` still runs at 54-55 fps, as before these changes (the original limiter's whole-millisecond sleeps).

**The two threads already overlap; no pipelining step is needed.** The original handshake runs a frame behind:
the render thread, having drawn frame N, waits inside N's sync command until the game thread's next `Sync`
(end of frame N+1's build) lets it go. So frame N is drawn while the game thread runs N's synchronised update,
N+1's update and N+1's build, and `Sync` waits only for the frame before. In the race (no cap, 640x360) the
render thread is idle 0.01 ms a frame, and the game thread waits for it 2.1 ms on tick frames and 4.4 on
render-only frames. A frame takes 5.1 ms with a tick and 4.9 without, so ticks barely show in the pacing. An
attempt to queue the handshake without waiting deadlocked: the render thread stays parked in the previous
handshake until the game thread's next one, so nothing must be queued between them. Moving the render thread
further ahead would need a second frame in flight, and since the render thread is the limit that gains nothing.

Input stays per tick: `SeInputManager::OnPreUpdate` reads the pads at the start of every tick. Reading per
display frame would add nothing while ticks run in a burst, and would starve ticks below 60 fps. It matters
once ticks are paced in real time (next).

Some render-thread reads of game memory are not buffered; the original has the same races. Recorded for later:
the minimap noise draws from the gameplay RNG on the render thread (`MiniMapInstance.cpp`, `RandGame`), the vapour
trail and entity visibility callbacks read the live camera, and light-set blending shares a `std::map` with the
game thread without a lock on the game side (`Track_LightSetInfo.cpp`).

## Plan C paced ticks (done)

Uncapped mode now paces ticks by default (`SART_PACED=0` goes back to burst mode, for comparison).

- Each tick starts when it falls due on the absolute timeline. The game thread waits for the render thread only
  until then, with a high-resolution waitable timer that wakes 0.5 ms early and spins the rest
  (`SlCore/Common/SlPreciseWait.h`; it falls back to an ordinary timer with a 1.5 ms margin). The frame limiter
  uses the same wait in place of `Sleep(1)`.
- Every frame is built once the render thread has taken the last one (`SlRenderer_WaitFrameSlot`, signalled
  from the render thread's sync task), and its blend is measured then. That way every frame's blend is sampled
  the same time before it is shown. A hybrid that built at once unless a tick was near juddered: the sample was
  shown one or two draws later by turns (16-20 jumps in 48 frames, pacing spread 8-17 ms).
- Input: DirectInput keyboard and pads and XInput are read with `GetDeviceState`/`XInputGetState` at the start of
  every tick (`SeInputManager::OnPreUpdate`), so a paced tick sees the input of its own moment; no message pump
  is involved.

| AI race, 640x360 | paced | burst |
|---|---|---|
| ticks within 1 ms of due | 100 % (0.04 ms late on average, 0.9 at most) | 6-14 % (3.7-4.6 ms late on average, up to 14.5) |
| pacing spread in the captures | 0.8-3.4 ms | 1.4-12.5 ms |
| frame rate | the same within this machine's run-to-run noise (106-229 fps for one build) | |

A respot shows the snapped pose until the next tick in both modes (the original showed it for a whole tick), so
the respot check allows one repeated frame right after the cut.

## Plan C tick groups (done)

On by default in uncapped mode (`SART_TICKGROUPS=0` turns them off); the rate is `SART_SIMRATE` (60, 120 or 240,
default 60). The physics step (the fast group) runs at the rate; everything else (the slow group: game logic,
AI, animation, audio, HUD) still ticks at 60 Hz, once every rate/60 fast ticks, through the original managers.

- The fast group is the physics step and the listeners around it (`OnPreIntegrate`/`OnPostIntegrate`):
  `SlPhysicsManagerClass::BeginTicks/Tick/EndTicks`, driven by `SeApp::RunTickGroupFrame`. After a fast tick that
  no slow tick follows, the moved nodes' world matrices and the camera are recorded for blending
  (`SeWindowManager_RecordFastTick`), so a display frame blends between the last two fast ticks.
- At rate 60 the fast and slow ticks coincide and the order of every call is the original's: the build is the
  original game by construction (Plan C goal C2). Two runs of the original are not bit-exact with each other (they depend on thread timing), so a hash comparison of runs cannot prove it;
  `# order` in the self test log lists the manager order for review, and `# simhash` hashes the bodies.
- The conversion of the fast group's per-tick constants to 240 Hz (Plan B rules, n = 0.25) is the next step
  (phases 7-8): until it is done, 120/240 Hz changes the feel (damping and springs act per step).
- Frames: one is built right after each slow tick (the particle hand-shake needs it before the next slow
  pre-update). Between them, a frame is built only when the render thread is free and the frame would be
  drawn before the next slow tick's frame is due (`SeApp_TickGroupBuildAt`: smoothed render and build time
  estimates). With a frame cap the main thread builds on the cap's schedule and the render thread does not
  sleep for it (`g_SlDisplay_MainThreadCap`). `# fast` in the self test log counts the frames held back each
  second and why (slot busy, cap, reserve).
- Skinned meshes (drivers, animals, animated parts) blend their pose between the last two 60 Hz poses: the
  rotation as a quaternion, scale and position straight (element-wise blending shrank spinning wheels midway,
  a flicker). A third buffer keeps the pose the render thread is drawing; freed buffers wait 8 frames.
  `SART_NOPOSEBLEND=1` turns it off.
- The windows' shader clock (scrolling skies, water, cloud textures) moves every display frame, and world
  space particles are drawn as far along as the fast ticks moved the cars past the 60 Hz tick
  (`g_renderAhead`); before, both stepped at 60 Hz.
- Not in the original: `ResourceHandlerGeneric` retries a resource entry that another thread is still adding
  (up to 50 ms). The paced loop exposed that race at load as an occasional null store crash.

| AI race, 640x360, cap 144 | 60 Hz (`uncapped144`) | 240 Hz (`sim240_144`) |
|---|---|---|
| ticks within 1 ms of due | 100 % | 99.9-100 % |
| frame rate | 125-138 fps | 110-144 fps (render-bound scenes: 7-8 ms a frame on the render thread) |
| stutter / flicker in the captures | 0 % / 0 % | 0 % / 0 % |

## Next

Plan C: the campaign (every track, several modes; `tests\run_campaign.ps1`), GPU isolation (phase 5), the 240 Hz
conversion (phases 7-8), the feel comparison and the rate setting (phases 9-10).

## Tests

`tests\run_tests.bat` builds `tests\uncapped` with the VC10 toolchain and runs it (exit code 0 when all pass).

`tests\run_game_tests.ps1 -Modes "capped,uncapped,uncapped144,uncapped240,respot144" -Capture "4,8,12"` runs the
game into an AI race in each mode and checks the log and captured frame bursts (`tests\analyse_frames.ps1`:
stutter, frozen frames, jumps, lag, pacing, flicker). `respot144` respots the player twice (`SART_RESPOT`) and
checks the snaps (one clean cut, no slide, no frozen frame except the cut held until the next tick). `burst`, `burst144`, `burst240` and `respotburst144` are the same in burst mode. `noblend144` and `noparticleblend144` are negative
tests of the analysis itself (they must show stutter and flicker): run them only when `analyse_frames.ps1`
changes, or re-analyse their saved bursts. `sim240`, `sim240_144`, `sim120` and `sim240nopose` run the tick groups
at 240/120 Hz.

`tests\run_campaign.ps1` starts a race on every Grand Prix track (and its mirror), and events of each Party Play
and World Tour mode (`SART_AUTOEVENT`, from the event list `SART_EVENTLIST` writes), in each mode given
(`-Modes "sim240_144,uncapped144"`), with frame captures; the summary is `build\tests\campaign\report.txt`.
