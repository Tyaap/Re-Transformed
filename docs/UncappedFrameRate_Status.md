# Uncapped frame rate: status and how to test

Plans: `UncappedFrameRatePlanC_240Hz.docx` (the one being implemented), with Plan A (`..._PlanA_Interpolation.docx`)
as its first stage and Plan B (`UncappedFrameRatePlan.docx`) for the per-tick conversion rules.

## Terms

- Tick: one run of the whole update, with one physics step. 240 a second by default, any multiple of 60 up to 480.
- 60 Hz tick: the original's update, which its constants are tuned for; `rate / 60` ticks. Code that needs a slower tick
  (60 Hz) holds itself to it, with its reason in a comment (`SeTickRate::IsBaseTick`).
- Input group: what the players' input drives, at every tick. Draw group: what only shows the game, at every frame.
- The older sections below say "fast group" and "slow group" for what ran at the tick and at the 60 Hz tick then.

## Turning it on

The simulation runs at 240 Hz by default and frames are rendered on their own timeline, blended between ticks, as
many as vsync allows. `<physicsrate>` in `<settings>` of `Documents\SART\settings.xml` sets the physics rate:

```xml
<settings>
    ...
    <physicsrate>4</physicsrate>  <!-- physics ticks to each of the original's 60 Hz updates, 1 to 8: 4 (the
                                       default) 240 Hz; 1 the original's physics through the same path -->
</settings>
```

Three keys in `<screenmode>` set the display:

```xml
<screenmode>
    ...
    <refresh>0</refresh>   <!-- full screen refresh rate: 0 (the default) the desktop's; 60 the original's -->
    <maxfps>0</maxfps>     <!-- frames a second at most: 0 (the default) no limit beyond vsync -->
    <vsync>1</vsync>       <!-- 1 (the default) waits for the display; the original kept it in <options>, still read -->
</screenmode>
```

`<width>` and `<height>` left out (or 0) are the desktop's current size in full screen and 1920x1080 in a window; the
original's default was 1280x720 (`PcGameSettings_ApplyToEngine`).

Environment variables override the file for debugging and automated runs:
`SART_SIMRATE` (the physics rate in Hz, over `<physicsrate>`: any whole multiple of 60 up to 480; 60 to 300 tested; 60 is the
original's physics through the same path, the feel test's reference), `SART_FRAMECAP`
(the frame limit), `SART_VSYNC`; `SART_SETTINGS` names another settings file to read instead.

## Done

| Step | Where |
|---|---|
| Tick-rate helpers (T1-T4 rules, identity at 60 Hz) | `SeCore/Common/SeTickRate.h` |
| Real-time tick scheduler (absolute timeline, catch-up limit, alpha) | `SeCore/Common/SeFrameScheduler.h` |
| Loop split; uncapped loop: update when a tick is due, else render only | `SeCore/Common/SeApp.cpp` (`RunTickGroupFrame`) |
| Particles on render-only frames: no wait on the update, buffers swapped without signalling | `SeParticle/Common/SeParticleManager.cpp` |
| Tone-map eye adaptation at the original speed at any frame rate, also where the track blends two light sets (its own time each frame, not the hidden nodes' from loading) | `SePostFx/Common/SeToneMappingRefNode.cpp`, `Track_LightSetInfo.cpp` (`Blend_ToneMapper`) |
| Present limiter and full screen refresh configurable; `<framerate>` settings | `SlDisplay_Platform.cpp`, `PcGameSettings.cpp` |
| Interpolation maths (shape/rotation split, nlerp, teleport snap over 10 m or 90 degrees) and the moved-node table | `SeCore/Common/SeInterpolation.h` |
| Entities re-sent blended on every display frame (poses animated at the frame's time) | `SeRender/Common/SeEntity.cpp` |
| Camera blended per window on every display frame (view, fov, near, far) | `SeRender/Common/SeWindow.cpp` |
| Particle systems blended with their emitters (exhausts no longer run a tick ahead of the car) | `SeParticle/Common/SeParticleSystem.cpp` |
| Clock steps from the scheduler; the blend spans catch-up steps; deadline-based frame limiter | `SeApp.cpp`, `SeClockManager.cpp`, `SlDisplay_Platform.cpp` |
| Explicit snaps: a snap applies to the node's next recorded position (respot, vehicle morph, Billy Hatchet ball respot, game camera cuts; and things put elsewhere by less than the 10 m that snaps by itself: the flight line's markers, each taking the next one's place 7.5 m on, a boat's ripples, the collision sparks and the impact burst starting again at another point) | `SeInterpolation.h`, `SeWindow.cpp` (`SeWindowManager_SnapTree`, `_SnapCameraNode`), `Racer.cpp`, `RacerTransformService.cpp`, `GameCamera.cpp`, `Race_GameTypeBillyHatchet.cpp`, `NovicePilotsAid.cpp`, `GameEffectBoat.cpp`, `GameEffectSurfaceCollision.cpp`, `GameEffectImpactCollision.cpp` |
| Spinning parts (wheels, propellers at speed): a turn over 90 degrees a tick keeps the newest tick's rotation while the position still blends, so the part stays on the car (the nearer tick's rotation flickers with the frame type) | `SeInterpolation.h` (`BlendWorld`, holdSpin) |
| Camera cut on the same camera node (over 10 m or 90 degrees): view and lens both snap | `SeWindow.cpp` |
| Vapour trail and slipstream heads pinned to the drawn car (the head placed along the trail by how far the frame is behind the tick) | `SeTickRate::FrameOffsetSince`, `GameEffectVapourTrail.cpp`, `GameEffectSlipstream.cpp` |
| World space particles (boost flames, smoke) drawn at the frame's time: each one pulled back by its velocity times how far the frame is behind the tick; one born after that time goes to the blended nozzle. Without this the flames ran a tick ahead of the car and were brighter on tick frames | `SeParticleSystem.cpp` (`SetRenderVertexData`, `m_renderOffset`) |
| Particles stepped on every display frame (tick groups): the 60 Hz tick only notes which systems the graph updated; each frame runs the particle update for the time since the last frame (the node's local step times the share of a 60 Hz tick), spawning from world space emitters blended to the frame's time and along their path since the last frame, then the spawns and render preparation, and after the frame is built the synchronised update with the render thread's handshake. The pull-back / push-on above is off in this mode. Burst flicker 2.0% → 0.3% (A/B), 151.6 → 159.1 fps. | `SeParticleManager.cpp` (`SeParticleManager_Frame`, `_FrameEnd`), `SeParticleEmitter.cpp`, `SeWindow.cpp`, `SeApp.cpp` |
| Boat wakes drawn at the frame's time: the water time the trails fade and spread by moves on only at each 60 Hz tick, and the newest cross-section is laid at the boat's tick position, so the wake's head jumped once a tick against the blended boat (the flicker behind boats). Each frame's ribbon build and shader now use the water time plus how far the frame is past it, and the newest cross-section is carried along the trail's last stretch by the same amount for that build only. Moving only the time made it worse (the head's age saw-toothed 0-12 ms each tick). Burst flicker with boats on the water: 0.0% (two bursts). Trails that went missing for a few to ~150 frames were a bug of this source, in master too, not the original's: `WaterTrail::OnUpdateBoatTrail` blended between the hull's corners the wrong way round, so trails started new cross-sections too often and the shared 64 segments ran out | `WaterTrail.cpp` (`WaterTrail_FrameOffset`, `WaterTrail_BuildMesh`, `WaterTrailSegment_BuildMesh`, `WaterTrail_Render`) |
| Name tags and nav arrows drawn at the frame's time: the HUD places them once a 60 Hz tick from the tick's camera and racers, so they juddered against the blended cars (most in turns). (Replaced 2026-12-30: "The HUD and menus without the 60 Hz tick".) Each marker the HUD code tracks was drawn moved along its screen velocity over the last tick by how far the frame is from the tick; a jump of over 0.1 screen between two ticks moves nothing; the tick's positions go back after the HUD is drawn. The minimap stays at 60 Hz: its view follows the player at the tick, so the icons would leave the map. Checked in a manual race (up to 7 markers, moved on every frame). | `ST_EmSumoToolNode.cpp` (`SumoToolFrame_Track`, `_Apply`, `_Restore`), `ST_FramePositions.h`, `HUDObject_NameTag.cpp`, `SeWindow.cpp` |
| HUD and menu animations and screen fades at the frame's time: the 60 Hz update moves each animating SumoTool object's key frame on by whole frames (the playback needs them), so the bars, timers, rings and slide-ins stepped. (Replaced 2026-12-30: the animations step at the display frames.) Before the HUD is drawn each animating object is shown at its frame moved on by the frame's offset from the tick (held at the ends of its range; one-frame ranges left to the ticks), and the faders at their time; after it is drawn the tick's state goes back. Checked in a manual race. | `ST_EmSumoToolNode.cpp` (`SumoToolAnim_Apply`, `_Restore`, `SumoToolFader_Apply`) |
| Reticles, lock-on and incoming markers and the news ticker at the frame's time: the HUD places them once a tick from the tick's camera. (Replaced 2026-12-30: placed at each display frame.) They are tracked like the name tags; the tracking now also takes the rotation and scale (`SumoToolFrame_Track(hash, parts)`: the lock-on ring and the incoming arrows turn and grow, their icons turn back; a turn over 0.5 rad or a scale step over 0.25 between ticks is a jump). Tracked: the lock-on ring and its icon, the incoming markers and icons, the small air reticle, the homing reticle, the central ticker. The self-test log's `# hud` line counts the markers moved, turned and scaled and the animations shown each second; the harness fails a `-Hud` race with no marker moved. Checked by the harness (`-Hud`: 10940 moves in a minute); the turn and scale paths wait for a race with a lock-on (manual check list) | `ST_EmSumoToolNode.cpp`, `ST_FramePositions.h`, `HUDObject_WarningIndicator.cpp`, `HUDObject_HomingReticule.cpp`, `HUDOverlayText.cpp`, `HUDInstance.cpp`, `SeApp.cpp`, `run_game_tests.ps1` |
| Water waves at the frame's time: (Removed 2026-12-30: all show the newest tick, "The small blends removed" below.) the surface waves' phases, the tidal wave's front and the circular splashes' rings step on every physics step and were drawn at the newest step's state. The render thread now also gets how far the frame is behind the newest physics step (`g_renderStepBehind`, with the frame's other offsets); each water view's command takes it (clamped to 0..0.034 s) to the water thread, and the splashes draw their state moved back by their rate (the phase speeds, the front's velocity, the ring's rate, which their update tasks now send). The physics' own wave heights are unchanged. The self-test log's `# water` line counts the views drawn and moved; the harness fails a race whose water was never moved. Checked by the harness (8312 of 8318 views in a minute, flicker 0.0%). | `Water13SurfaceWaves.cpp`, `Water13TidalWave.cpp`, `Water13CircularSplash.cpp`, `WaterSceneThread.cpp`, `SeWindow.cpp`, `SeTickRate.h`, `run_game_tests.ps1` |
| Entity colour fades at the frame's time (computed, not blended): (Removed 2026-12-30: the fades step at every tick, "The small blends removed" below.) `SetColourMul` / `SetColourAdd` are render tasks sent once a 60 Hz update. A fade made in the update under a `SeInstanceEntityNode::ColourMotion` (its target and rate per channel) is kept, and each display frame of the tick after it sends the colour moved on toward the target by the frame's time past the tick, so it is where the fade would be then (no lag, never past the target); a fade the next update does not carry on is sent once more as the update left it. The fades tagged are the only ramps: boost speed lines (`SlMoveTowards` toward the boost amount at the boost rate), Ring Race rings (blend 2 a second) and the Pursuit Badnik (fade in 1 a second, shield pulse). Every other change is a step (ghost and knockout 0.5 alpha, drift zone colours, immune blink) and is drawn as the original does. The self-test log's `# fades` line counts the frame sends; the harness shows them (12 in a minute on Samba: sends happen only while a fade moves). | `SeEntity.cpp/.h` (`SeEntity_TrackColour`, `InterpolateColours`, `ColourMotion`), `GameEffectBoost.cpp/.h`, `Race_GameType_RingRace.cpp`, `Race_GameType_PursuitVehicle.cpp`, `SeWindow.cpp`, `SeApp.cpp`, `SeTickRate.h`, `run_game_tests.ps1` |
| Particle references blended to the frame's time: a reference node (a particle system drawn at another place, e.g. a car's or boat's effects) sent its tick's world matrix, so it stepped at 60 Hz while the systems and cars were blended. Moved references are now kept in their own `SeInterpolation::Set` (recorded in `OnUpdatedWorldMatrix`, forgotten on removal, deletion and destruction, snapped with the tree) and each display frame sends their blended matrix through the same render task. The self-test `# fades` line's third number counts the sends; the harness shows them (about 207000 in a minute's race). A boat capture that failed at 0.5 % flicker was the known foam brightness (same place with the blend off, 0.1 %; two reruns with it on 0.0 %). | `SeParticleReference.cpp/.h`, `SeWindow.cpp`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Race visibility fades at the frame's time (computed, not blended): (Removed 2026-12-30: the fades step at every tick, "The small blends removed" below.) `EntityVisibilityManager` fades scenery in and out by distance along the track with a linear timer the 60 Hz update steps; the render thread drew the last update's alpha at `PreRender`, so the fades moved in 60 Hz steps. The update now also keeps each slot's fade rate per buffer (+1/fade-in time, -1/fade-out time, 0 when shown, hidden, skipped or coloured by the game type), and the render side draws the update's alpha moved on by rate x the frame's time past the update (`g_renderAhead - g_renderBehind`, clamped to two updates), then clamped to 0..1: exactly where the timer would be. The `# fades` line's fourth number counts those draws; the harness shows them (3485 in a minute's race). | `EntityVisibilityManager.cpp/.h`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Track shader racer positions at the physics rate (not extrapolated): (Replaced 2026-12-30: each display frame sends the points the cars are drawn at, `Track::FramePositions`, "The small blends removed" below.) the track shader's `gRacerPosRadius0-9` constants were written once a 60 Hz update by a render task reading the cars' live physics positions. Uncapped, `Track::PostCarUpdate` instead hooks `g_SeWindowManager_GameFrame` (a new engine hook called at the end of each display frame's interpolation), and every display frame sends the cars' positions at the frame's time with the frame's task: the newest physics position (`Racer::GetPhysPosition`) moved back along the car's velocity by the (1 - alpha) of a step the frame is drawn behind it. Sending the newest position as it was left the glow under the car a step ahead of the drawn car at a 60 Hz rate, moving only on tick frames (a campaign burst showed 16.7 % flicker over the road; 0.0 % after). Only Starlight Carnival has a `trackshader` material (a traced sweep of all 20 race tracks). The `# fades` line's fifth number counts the frames; the harness shows them (8583 in a minute on Starlight Carnival; four of five runs 0.0 to 0.1 % flicker, one 3.7 % run not repeated in four more). | `Track.cpp/.h`, `SeWindow.cpp/.h`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Skid marks: a point is laid at every tick after its step, so the marks reach the wheels (`Racer::Update`, `VehicleModel::UpdateSkidMarks`); the provisional points once drawn between the 60 Hz points are gone. | `Racer.cpp`, `VehicleModel.cpp`, `CarSkidMarks.cpp` |
| Water fill at the frame's time (computed, not blended): (Removed 2026-12-30, with `SART_TESTFILL`: "The small blends removed" below.) a water body's level steps every physics step toward its fill or drain target (`Water13SimulationProperties::TimeStep`, from the physics pre-integrate) and is sent to the renderable as the fill top; the frame, drawn behind the newest step, showed the newest step's level. The fill task now also carries the level's speed (+fill rate, -drain rate, 0 at the target; the task grows from 48 to 64 bytes), kept beside the renderable in a small table (the renderable's layout is the resource's), and the water thread draws the fill top moved back by speed x the view's time behind the newest step (`g_WaterSceneTask_StepBehind`, as the waves). Levels move only when a track trigger fills or drains the water, so the opt-in test `SART_TESTFILL=<seconds>` swings every water body's target down and back up in turn. The `# fades` line's seventh number counts the quads drawn with a moving fill (539856 in a minute on Samba with `SART_TESTFILL=3`, 0 without). Checked and left as is: the shield's per-view facing (its angle and target are reset to 0 every update and its scale is a constant a vehicle, so each view's matrix is fixed and rides the entity's interpolated matrix at draw time) | `Water13SimulationProperties.cpp`, `Water13FillTask.h`, `Water13Renderable.cpp`, `Water13Renderable_PlatformCommon.cpp`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Boat shadows drawn at the frame's time: the quad is laid on the water under the boat once a 60 Hz tick, so its height and place stepped. The render thread measures how far the quad's middle moved between the last two updates and draws it moved by that times how far the frame is from the tick (`g_renderAhead - g_renderBehind`, clamped to 0.034 s); nothing after a gap (shown again, or the water not found) or a move over 3 units. Not changed: the whole shadow is hidden for a tick when the water is not found under all four corners, as in the original. | `BoatShadow.cpp` (`OnUpdate`, `BoatShadowRenderable::Render`) |
| Water, lava and afterburner flow at the frame's time: the material clock (`SeMaterialManager`) the water shaders scroll by moved on only at each 60 Hz tick. Every display frame the render thread gets it at the frame's time, offset from the tick at the clock's rate, as the windows' clocks are (queued after the tick's own, so it wins). Wave heights and the tidal wave still move at 60 Hz. | `SeMaterial.cpp` (`SeMaterialManager_InterpolateRenderFrame`), `SeWindow.cpp` |
| Tone mapping's luminance read back without a GPU drain: an occlusion query counts the pixels a small pass keeps (sqrt(luminance / 10) of 65536), so the render thread no longer waits each frame for the GPU (it did, 2-6 ms a frame, in the original too) | `SlSceneTonalBloomColourGradingTask.cpp` (`SlToneMapping_Measure`) |
| Level particle systems back (the NiGHTS portals, waterfalls, pollen and sky were missing, capped too): the level files (`.cpu.spc`) hold their nodes in place at the original class size, and `RttiSlRegisterHandler` refuses a node whose class size is not the file's. The frame-rate work had grown `SeInstanceParticleSystemNode` by 0x20 bytes (render offset, frame step tick and time), so every level particle system was refused and its emitters never joined the graph; code-made systems (drift, boost) were unaffected. The added state now lives beside the node (`SeParticleSystem_FrameState`, a locked table freed on delete) and the node is back to 0x1B0. Guards: `recon/DataLayouts` (compiled with the game) checks the layout of every class read from outside, so such a change stops the build, and the handler prints `class size mismatch` (the harness's "class sizes" check fails on it). Seen: the Dream Valley portal swirl at 4150 m and 4250 m (`-Race "2,0" -Capture "4150m,4250m"`) | `SeParticleSystem.h/.cpp`, `SeParticleManager.cpp`, `SeRTTI.cpp`, `run_game_tests.ps1` |
| Light-set blends at the frame's time (computed, not blended): (Removed 2026-12-30: the blend steps at every tick, "The small blends removed" below.) inside a light-set transition the window's blend is linear in the racer's track distance, set once a 60 Hz update. The update now also keeps the blend's speed (track distance moved since the last update over the transition's length; none across a jump of over 8 m, a new pair or skipped updates; kept in `TrackTransitionPairInfo`, a map value), and `PreDisplay` draws the blend moved on by speed x the frame's offset (clamped). Only Shinobi (first at 311 m), House of the Dead (217 m), Billy Hatcher (1694 m), Burning Rangers (2668 m) and NiGHTS (9323 m) have transitions. The `# fades` line's eighth number counts the blends (570 in a minute on Shinobi, `-Race "1,2" -Hud`). Also: `-Capture "17s"` captures at seconds since the game started (before the race) | `Track_LightSetInfo.cpp`, `LightSetClasses.h`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Screen splashes and the teleport portal drawn at the frame's time (computed, not blended): (Since 2026-12-30 only the splashes; the portal shows the newest tick, "The small blends removed" below.) the water and lava screen splashes and the screen portal set their shader values once a 60 Hz update. The splashes are in the draw group: each display frame moves them on by the time since the last (`ScreenSplash_FrameUpdate`, `ScreenSplashSgNode::Step`), the water by amounts a second (`ScreenSplashWaterStep.h`: alpha in 18, out 1.2, tint 3.6, the original's 0.3, 0.02 and 0.06 an update), each phase ending where it ends inside the frame, the lava's ramps a function of its clock (`ScreenSplash_LavaValues`); nothing is blended. The portal's rotation is worked out at the frame's time from the definition's speed, and its alpha (the teleport fade, linear: 2 a second, `Racer::DelayedTeleportSettings`) moves on at its rate, kept beside the node (`ScreenPortal_SetAlphaRate`). The render-side state lives on the code-made render tasks (allocated at their size now), so the nodes keep the original's sizes. The screen fade's alpha never changes (left as is). The `# fades` line's ninth number counts the frames (1488 over the first NiGHTS teleport; the capture shows the swirl fading in smoothly). Seen, with and without: after the teleport cut the swirl is not drawn in its fade-in half (to compare with the original) | `GameEffectScreenSplash.h/.cpp`, `ScreenSplashWaterStep.h`, `GameEffectScreenPortal.h/.cpp`, `GameEffectsManager.h/.cpp`, `Racer.cpp`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Brake / reverse lights and tank tracks drawn at the frame's time (computed, not blended): `VehicleModel` sets the light's level (8 a second in and out; the flash 0.01 a tick) and the tracks' scroll (3 x the first wheel's forward speed) once a 60 Hz update. Each render task now carries the speed after the update's step, and the render thread draws the level or scroll moved on by speed x the frame's offset (the level kept in 0..2). The tracks' texture repeats every 1 and at racing speed a tick moves it over 2 repeats, so the original shows the step wrapped to -0.5..0.5; that wrapped step is the speed drawn, so the tracks creep the way the 60 Hz original showed them (the true speed would alias differently at each frame rate, even running backwards). The tasks are plain bytes (the original's 36 copied from the member, then the speed): a constructed `VehicleMaterial` would release the material on destruction. Only Winter and Shadow have tank tracks. The `# fades` line's tenth number counts the frames (2382 in a minute on Seaside Hill with Winter as car 0). New test option: `-Car0 winter` (`SART_CAR0`) picks car 0's character | `VehicleModel.cpp`, `SartTestHooks.h`, `cStartGame.cpp`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Mini map drawn at the frame's time (computed, not blended): (Removed 2026-12-30: map and icons use the tick's view, "The small blends removed" below.) the mini map camera follows the player once a 60 Hz tick, and the map's scene task drew the track with the tick's view while the HUD placed the icons from it, so the whole map stepped at 60 Hz. Each tick now sends the camera's eye, target and up (with the tick's length) to the scene task by a render task; the task keeps their speeds (none across a move of over 5 m, a respot) and draws the track with the look-at rebuilt at the frame's offset. The HUD places the icons at each display frame through the same view. The map noise (`m_drawNoise`, which would draw the gameplay RNG on the render thread) is never switched on, so left as is. The `# fades` line's eleventh number counts the map frames (8012 in a minute on Samba with `-Hud`; the minimap crops show map and icons moving together). | `MiniMapInstance.cpp`, `SceneTask.h`, `InstanceNode.h`, `HUDObject_MiniMap.cpp`, `ST_EmSumoToolNode.cpp`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Mine bounce step per physics step: after a bounce, a mine steps one 60 Hz frame of travel along its new direction, but mines update every physics step, so at 240 Hz each bounce threw it three extra steps' worth. It now steps one physics step's travel (`SeTickRate::PerTick`, the original at 60 Hz). The rest of the early audit's fixed 60 Hz sites need no change: the RC missile's acceleration (`m_acceleration` × 1/60 × dt) is linear in the step and so the same each second at any rate; the rocket launcher's lead scales the target's speed and the rocket's by the same 1/60, which leaves the aim unchanged; the prop and fan blade spin (`AnimationProcNode`) moves by speed × dt; the game camera's fixed 1/60 step is only taken while physics is stopped in a replay, from the 60 Hz World update; the rolling road's 1/60 is its offline performance table; and the flick window counts 60 Hz input ticks | `WeaponObject_Mine.cpp` |
| Cameras moved only by the 60 Hz update blend over the whole tick: (Removed 2026-12-30: every camera moves at every tick, "The small blends removed" below.) with physics stopped (the track intro before the race), the camera manager moves the camera in the 60 Hz World update, but the window recorded its camera after every tick, so the display blended the move over the first tick and then held it for the other three (Golden Axe's intro: 70 % stutter, the scene changing only on tick frames). A tick that leaves a window's camera as it was now keeps the blend; when the 60 Hz update then moves a camera that the ticks since the last 60 Hz tick left still, the blend spans those ticks (`m_span`), so the camera moves on through the whole tick. A race camera, moved every step, is unchanged (the harness's count from the race start stays 0). Golden Axe's intro: 0.0 % stutter. The `# fades` line's twelfth number counts the frames | `SeWindow.cpp`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `run_game_tests.ps1` |
| Vapour trail head fade one tick long on every frame | The pinned head sat on the drawn car to the millimetre, but its fade (from nothing at the head to point 1) ended at point 1, fixed in the world: about 0.95 m behind the car on tick frames and up to 1.9 m on render-only frames (the head moved on by the ticks after the 60 Hz tick). The trail behind each car was dimmer on render-only frames (0.3-1.0 % flicker in Golden Axe's plane section; hiding the trails gave 0.0 %). The fade now ends one tick's travel behind the drawn head, at a point of the first segment (head moved on) or the second (moved back), as the original drew it at every tick; the head keeps the newest point's fade and age. (Since made one path: the head and the fade's end are both taken along the tick's points, `VapourTrail_PinHead`.) Golden Axe `-Capture "43s,45s,47s"`: 0.1 / 0.0 / 0.0 %. |
| Flicker analysis on alternating frames | With one render-only frame to each tick frame (a 120 Hz display of 60 Hz ticks, sim240_144 at capture speed) the frame type is the frame's parity, and fine texture strobing at two frames' period (road markings) split the same way: Seaside sim240_144 failed at 0.2 % on scattered 2-3 level road blocks. A burst whose frame types alternate throughout is judged at 4 levels instead of 2 (noted in the summary); the trail flicker above still shows 0.6-0.7 % in the old bursts. |
| Frame timing per frame (CPU and GPU) and cost per manager, for Plan C phase 1 | `SlFrameProfile.cpp`, `SeApp.cpp` (`SE_APP_PROFILED_CALL`), `SART_FRAMETIME_LOG` |
| Unit tests | `tests\run_tests.bat` |
| Front end at the frame's time (audit of the menus): the menus' moves are SumoTool animations (highlighters, panels, the button bar, the island camera's navigation) and fades, drawn at the frame's time already, and the islands are blended entities. Three things the code moved once a 60 Hz tick: the mouse cursor, placed where the update read the mouse (now a `SumoToolFrame` draw hook places it from the mouse at each frame, `SlMouse_Platform_CursorNow`, its transforms remade, and puts the tick's place back after the draw), and the World Tour grid's slide between events and the unlock pop-up's focus slide (`GRID_CONTROLLER_GROUP`: now tracked like the HUD markers while sliding, and let go with the new `SumoToolFrame_Stop` on the tick it lands, so it is not drawn carried past its target). The rest of the front end's frame-time uses are timers for one-off steps (idle announcer, attract movie, star count, the friends flash's 0.6 s blink). Checked by `-Menu -Cursor` captures in default, uncapped144 and uncapped30: the cursor, the highlighter and the icons change on render-only frames, stutter 0.0-0.2 %; the grid slides wait for a manual check (World Tour event select) | `cFrontEndManager.cpp`, `SlMouse_Platform.cpp`, `SlMouse.h`, `ST_EmSumoToolNode.cpp`, `ST_FramePositions.h`, `cWorldTourSelectEvent.cpp`, `cUnlockPopupHelper.cpp`, `cMainMenuScene.cpp`, `cTitleScreen.cpp`, `SartTestHooks.h`, `run_game_tests.ps1` |
| Track select's island slides (single race, Grand Prix, Time Attack: `c3dManager`'s navigator): (Replaced 2026-12-30: the ordinary blend, told to take any distance while the slide plays, "The small blends removed" below.) the islands sit under two locators that follow joints of the `se_animator_frontend_navigator` animator, and move further in a tick than a blend takes (10 units), so they stepped at 60 Hz. While the slide plays, `c3dManager::FollowNavigation` has `SeInstanceEntityNode::FollowJointAtFrameTime` sample the animator at each frame's time (`SeAnimationSample`) and move every entity, particle system and particle reference under the locators by the joint's change since the tick (`SendJointFollowers`, after every blend). The slide's end waits one update before the stream's reset (so the frames, a tick behind, reach the last pose), the followers send the tick's matrices back before it, and the arrived island's reparent keeps its blend history (`SeTickRate::g_keepHistory`, its pose track still renewed), so the end has no flicker, jump or frozen frame. Checked by `-Menu -MenuKeys "L3 A R3 A W A W \| R L"` captures in default, uncapped144 and uncapped240: the slide changes evenly on tick and render-only frames, 0 frozen, stutter 0.0-0.3 % at 144 and 240 | `SeEntity.cpp`, `SeEntity.h`, `SeParticleSystem.cpp`, `SeParticleReference.cpp`, `SeWindow.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `c3dManager.cpp`, `c3dManager.h` |
| Menu test driver: `-Menu` now drives the menus from a key script (`SART_MENUKEYS`, `-MenuKeys`) in `cFrontEndManager::OnUpdate`, pressing the next key once the scenes have been still (every scene updating, its transitions done) for 1.5 s, and logs each press with the scenes shown (`SART_MENULOG`, the report's `menu press` lines) | `cFrontEndManager.cpp`, `cMainMenuScene.cpp`, `SartTestHooks.h`, `run_game_tests.ps1` |
| Character select's cloud transition lost its sky for one tick (uncapped only): the transition's blue gradient (a Gouraud object fading in over key frames 14 to 30) was drawn by the frame-time shift at 30.x on the tick it reached frame 30. `CKeyFrameEntry::GetKeyFrameFromIndex` finds the key segment by the whole frame (30 picks 14 to 30) but interpolates by the time, so 30.15 read 1.009 of the way along and the corner alpha wrapped from 257 to 1: the sky vanished and the character select scene showed through. Whole frames (the ticks) never go past a segment's end. A time past a key in its frame now moves on to the segment it is in (both key frame kinds). The shift also keeps the tick's visibility (shown or hidden is a key frame's step, taken at the tick). `analyse_frames.ps1` now flags odd frames (a tick's frame far from both the tick before and the tick after, over 3 levels and 1.2 times those two apart), which the flicker test by frame type missed. FROZEN now needs the motion around a repeated frame to predict a change of over a level (a near-still menu and a slow loading backdrop at 500 fps repeat frames). Checked by `-Menu -MenuKeys "L3 A R3 A W A W A W A W \| A B" -Capture "34.3s"` in uncapped144 (5 of 5 runs clean, against 4 of 4 with the odd frames before) and default. The loading screen's fruit machine intro (`-Capture "36.5s"`) fades in on render-only frames too; its bigger tick-frame changes follow loading stalls | `KeyFrameEntry.cpp`, `ST_EmSumoToolNode.cpp`, `analyse_frames.ps1`, `run_game_tests.ps1` |
| Menu sweep. The controller options' header slid in on ticks only: the frame-time shift kept 512 animating objects and stopped there, and that screen has more (the header came after them). The slots now grow as needed. Test additions: `-Capture "Np"` captures at the menu script's Nth step (`SeTickRate::g_testMenuPresses`); a script press made while a pop-up is shown goes to the pop-up (it reads its pad itself in `PopUpManager::HandleInput`; `SartTestHooks::PopupPress`, the log marks it `popup`); `-Steam` sets `SteamAppId` so the game starts Steam from the install folder (no `steam_appid.txt` there). The stutter map leaves out each block's largest tick frame: a state switched at one tick (a highlight or button bar gone at a press, a bar shown at a race's end) is a step, not motion kept to the ticks (real stutter kept: the controller header 5.4 %, the old slide bugs 16 to 35 %). Checked with press captures in uncapped144: main menu, title screen, Career (World Tour chapters, Grand Prix, Time Attack, Single Race), Custom Game (local: the needs-more-players pop-up), Match Making with Steam (mode cards, lobby, the searching and leave pop-ups, leaving), Options (Controller, Audio, Credits, Set Default Options pop-up); the controller options entry in default too; then World Tour's event select, Time Attack's track select (locked without a profile), Grand Prix's difficulty select, and online Custom Game's mode and track select. Steps at presses and loading stalls only | `ST_EmSumoToolNode.cpp`, `ErrorHandlingManager.cpp`, `cFrontEndManager.cpp`, `SartTestHooks.h`, `SeApp.cpp`, `SeTickRate.h`, `SeClockManager.cpp`, `analyse_frames.ps1`, `run_game_tests.ps1` |
| Test runs and the save. A test run never writes or deletes the Steam cloud save (`SaveGame_SaveData`, `SaveGame_DeleteData`). `-Save` (with Steam on) copies the signed-in account's `ast_save.bin` to `build\tests\save` for each run and the game loads and saves that copy (`SART_SAVEFILE`): the screens a profile opens can be tested. Checked: the full save loads (World Tour shows its stars), the cloud file is unchanged. Online Custom Game checked deeper (difficulty, lobby, character select, leaving); Single Race through character select (straight to the race without a profile) | `SystemSaveGame_Platform.cpp`, `cTitleScreen.cpp`, `SartTestHooks.h`, `run_game_tests.ps1` |
| A second player in test runs. A `-MenuKeys` press with a leading 2 to 4 comes from that pad after the master's (`"2S"`: player 2 presses Start and joins the party); in a test run the party menu polls all four pads, as there are no gamepads behind them. Checked: Local Custom Game with two players (mode, track, difficulty, the lobby with both); with `-Save`, the character's mod choice slides and zooms per frame | `cFrontEndManager.cpp`, `cPartyMenu.cpp`, `SartTestHooks.h` |
| Split screen races in test runs. `-Save` loads the save copy with Steam off too (the title screen lets a guest load it), so a race with the player's profile pushes nothing; a race started from the menu presses skips the track intro; every idle human car goes to the AI at once (those with no device too), so each player races with the field. `-Hud -Players 2` to `4` (`SART_AUTOHUD`) goes straight to a split screen single race, cars 0 to N-1 on pads 0 to N-1. Checked: four player Custom Game on Samba Studios from the save, each view with its HUD and its car racing; the cloud save unchanged | `cTitleScreen.cpp`, `GameStateShowPreGameSequence.cpp`, `BehaviourHuman.cpp`, `run_game_tests.ps1` |
| SumoTool animations at their end. (Replaced 2026-12-30: the animations step at the display frames, so none ends early.) An object leaves the active list at the update its animation ends, at its last key frame, so a frame drawn behind that tick showed the end early: the licence's rise and its pages' slides ended with a step of about three frames' travel (90 px against 30). The objects whose animation ends are listed at the update (`EmSumoToolNode::OnUpdate`), and a frame behind that tick shows each moved back from its end by the frame's offset, no further back than the tick before (deleted objects are taken off the list). Checked: the licence (with `-Save`) slides on at an even step to its end; menu tour and race pass | `ST_EmSumoToolNode.cpp`, `ST_FramePositions.h`, `ObjectEntry.cpp` |

## What to expect at this stage

(Written for Plan A, when the simulation ran at 60 Hz; the physics now runs at 240 Hz, see the tick groups.) With `uncapped` on, entity nodes that moved (cars, items, animated scenery)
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

`capped` ran at 54-55 fps here, with the game at 55/60 speed. With vsync off, the original limiter waits a period
after each present ends, in `Sleep(1)` steps of the 15.6 ms system timer. Every mode now uses the deadline limiter
with a 1 ms timer, so `capped` holds 60.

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

Ticks are paced (burst mode, which made a tick wait for the next frame to start, has since been removed).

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

Always on (Plan A's loop has since been removed); the rate is 240 Hz, `SART_SIMRATE` overrides it (any whole
multiple of 60 up to 480). The physics step (the fast group) runs at the rate; everything else (the slow group: game logic,
AI, animation, audio, HUD) still ticks at 60 Hz, once every rate/60 ticks, through the original managers.

- The fast group is the physics step and the listeners around it (`OnPreIntegrate`/`OnPostIntegrate`):
  `SlPhysicsManagerClass::BeginTicks/Tick/EndTicks`, driven by `SeApp::RunTickGroupFrame` (since 2026-12-30 `SePhysicsManager::OnPreUpdate`, a
  step a tick). After a tick that
  no 60 Hz tick follows, the moved nodes' world matrices and the camera are recorded for blending
  (`SeWindowManager_RecordTick`; since 2026-12-30 after every tick), so a display frame blends between the last two ticks.
- At rate 60 every tick is a 60 Hz tick. It runs the same code as any other rate, with a multiplier of 1 (it once had
  paths of its own, the original's code: gone, see One path for every rate below). Two runs of the original are not bit-exact with each other (they depend on thread timing), so a hash comparison of runs cannot prove it;
  `# order` in the self test log lists the manager order for review, and `# simhash` hashes the bodies.
- The fast group's per-step constants are converted (phases 7-8, below), so 120/240 Hz keeps the 60 Hz feel.
- Frames: one is built right after each 60 Hz tick (the particle hand-shake needs it before the next slow
  pre-update). Between them, a frame is built only when the render thread is free and the frame would be
  drawn before the next 60 Hz tick's frame is due (`SeApp_TickGroupBuildAt`: smoothed render and build time
  estimates). With a frame cap the main thread builds on the cap's schedule and the render thread presents
  at once (the original's present limiter is gone). `# fast` in the self test log counts the frames held back each
  second and why (slot busy, cap, reserve).
- Skinned meshes (drivers, animals, animated parts) are drawn at a blend of the last two ticks' poses, one tick behind, like
  the world matrices (`SeEntity_SendPoses`; the animations were evaluated again at each display frame until 2026-12-30, see
  "The small blends removed"). The rotation is blended as a quaternion, scale and position straight (element-wise blending shrank spinning
  wheels midway, a flicker). A third buffer keeps the pose the render
  thread is drawing; freed buffers wait 8 frames.
  A joint that moves over 2 units out of step with its last move, or that turns over 90 degrees in one pose, out of step with its last turn over 10 degrees, shows the new
  pose at once: an animation looping back to a start that looks the same (the star pickup's medal spins half a
  turn, then restarts) blended through edge-on and off its path for a frame. Fast spinning wheels turn in step
  and still blend.
- The windows' shader clock (scrolling skies, water, cloud textures) moves every display frame, and world
  space particles are drawn as far along as the ticks moved the cars past the 60 Hz tick
  (`g_renderAhead`); before, both stepped at 60 Hz.
- Not in the original: `ResourceHandlerGeneric` retries a resource entry that another thread is still adding
  (up to 50 ms). The paced loop exposed that race at load as an occasional null store crash.

| AI race, 640x360, cap 144 | 60 Hz (`uncapped144`) | 240 Hz (`sim240_144`) |
|---|---|---|
| ticks within 1 ms of due | 100 % | 99.9-100 % |
| frame rate | 125-138 fps | 110-144 fps (render-bound scenes: 7-8 ms a frame on the render thread) |
| stutter / flicker in the captures | 0 % / 0 % | 0 % / 0 % |

## Plan C physics per step (phases 7-8, done)

Every per-step constant that the physics step and its listeners use was converted to the step length. Since 2026-12-30
they go by the time alone ("No update's length left in the formulas" below).

- SlPhysics: body damping, creep, contact and ball-socket penetration correction; car in-air damping and stabiliser,
  wheel lock, weight transfer, clutch, differential unlock steps, engine limiter, powerslide side damping, arcade and
  boat drift springs, track-up blend; plane damping; boat outboard clutch; the AI's boat brake flag (kept until the
  60 Hz tick's last step).
- The race library: stunt trims, plane-up blend, hover plane pitch and roll blends, slide-wall bounce, camera
  elevation, Overtake traffic follow and blocker sway, Pursuit turret, rocket turn, RC homing
  line offset and fall, homing chase acceleration, 1st-place attack avoid and fly-away speeds.
- Kept as they are, on purpose: limits that kill a velocity in one step (tyre stability, the differential's aid torque,
  the outboard clamp, slide-wall depth push: the target is still reached each step); rates that are already per second
  (dt-based MoveTowards, timers, the boat drift turn rate); the powerslide's maintained speed (reset each step); impact
  impulses (a collision is stopped in one step at any rate: the boat jump limit, camera shake; not the cars' side shove and
  the weapon hits' kick, which are forces: "No update's length left in the formulas" below); the warm start and
  solver iterations.
- Run once a 60 Hz tick, a tick long, instead of per step: the audio (the doppler divides one step's distance by the
  clock's 60 Hz frame time), the network service and net replay (the network clock counts 60 Hz ticks).
- The racers' collision hit (cleared each step) is latched over the 60 Hz tick: its 60 Hz readers (drift loss, shunt
  animations, impact effects, audio, scoring, respots) see the tick's strongest hit, as a 60 Hz step would have left it.
- The camera's 60 Hz-tuned blends go by the call's own time, so they hold at any step: the chase Euler yaw/pitch follow and steering lean,
  the FOV ease back, the collision eye blend, the target slide, the boat camera's smoothed up, the respot freeze (20
  60 Hz steps, was 83 ms at 240 Hz), the impact shake's noise clock and smoothing (was 4 times fast), and the landing
  shake's noise (its 200-a-step loop moves once per 60 Hz step of the shake and holds between). Off by default and
  kept: the world-up lag's apply blend (a rotated vector, no per-axis power). The springs are semi-implicit Euler,
  stable to 30 fps at the default stiffnesses.
- The vehicle's moving parts (wheels rolled, steered and set on their rays, props, rudders, wing flaps, thrusters)
  follow every physics step (`Racer::OnPostIntegrate`), so the display blend moves them smoothly; their blends use
  the step's share (`VehicleModel_Blend`). The skid marks and the plane near miss stayed at 60 Hz then; both run
  at every tick now. While physics is stopped, all stay in `Racer::Update`.
- The camera, weapons, traffic and game-type objects stay per step: the display records moved nodes and the camera on
  every tick, so anything moved at 60 Hz would step against 240 Hz cars.

## The draw group and the racer services per step (done, 2026-12-15)

The slow group is split further: drawing that only follows the game goes to each display frame (the draw group),
and racer services whose state the physics moves go to every physics step (the input group). What is left at 60 Hz
reads systems that tick at 60 Hz (the line tracker, the AI, animation, particles, audio, network).

- The HUD updates at each display frame (the draw group). `World::Update` queues `World_FrameUpdate` (`SeApp_AddFrameUpdate`), which runs the HUD
  manager once for the time since the last frame (`FrameClock`). The racer markers (name tags, nav arrows, mini map
  icons) are placed from the frame's camera and the cars' drawn positions (`RacerMarkers_FrameUpdate`,
  `RacerMarkers_DrawnPosition`). The `# hudframe` log line counts the frames; the harness checks every frame updated the
  HUD (`HUD per frame`) and that no moving marker is held from the frame before (`HUD every frame`). Cost, whole
  race, Vulkan, 4 players, A/B twice: 96.4 fps per frame against 94.1 on the tick (within the run-to-run spread).
- (2026-12-30: this and "Stunt input per step" below are gone. A tick is one physics step and one update, so the
  services, the timed statuses and the vehicles' moving parts run in the update again, in the original's order. The
  stunt buttons are read just before the services (`BehaviourHuman::UpdateStuntInput`), from the pad state the tick
  has, so a stunt still starts in the tick that reads them. The `# svcsteps` line and `services at steps` check went too.)
- Racer services per physics step: `ServiceBase::StepService` (empty by default), run by `ServiceList::StepServices`
  over the update list from the start of `Racer::OnPostIntegrate` (after the step, so a service sees the step's own
  collision hit) while physics runs (`Racer_StepServices`); the status timers step with them.
  The vehicle setups (`UpdateVehicleSetups`) stayed at the 60 Hz update then; since 2026-12-30 they are set at every tick
  (see What still needs 60 Hz). Feel test after the services (`tests\feel_compare.ps1`, races
  0,0 / 1,2 / 3,1, 150 s, 2 runs each, 240 Hz against 60 Hz): lap time +0.62 %, race distance -0.83 %, speed
  -1.05 % (per run lap time -3.7 to +3.4 %), as before the services (+0.41 to +0.74 %, -0.38 to -0.60 %, -1.0 %). A service a step has advanced
  skips its 60 Hz update (`m_stepped`); with physics stopped the 60 Hz update
  runs it as before. Converted: boost (its sounds stay at the 60 Hz update: the changes the steps made are kept and
  played there), slowdown, drift boost, the weapon effects (all of them through `WeaponEffect_Base`; the ice cannon's
  strength cooldown with them), stunts (a stunt starts at the first step after the stick asks for it, as the offline
  perform message is delivered at once, and lands or fails at the step the car touches down), the collision sphere (a
  game type hears of two cars touching at the step they come within the radius; only some game types make one) and the
  transform button's gate timer. The air shield, targeting system and air targeting step too (overlay registration is
  idempotent), but no racer creates them (they are only in the service factory), so they never run. All
  are dt-based timers, edge tests or idempotent setters: no per-step constant needed converting. The `# svcsteps` log
  line counts each kind's step and 60 Hz runs; the harness checks (`services at steps`) that racing above 60 Hz none
  runs at the 60 Hz update and boost, slowdown and drift boost run at every step of every car, and at 60 Hz none steps.
- Kept at 60 Hz, with the reason: hand of god (wrong way, off line and out of bounds respots read the 60 Hz line
  tracker; respots are handled in `Racer::Update`), scoring (line tracker, crash monitor), reactions and the driver's
  head tracking (animation), racer effects (particle emission, the blur blend), all-star power (line tracker, music,
  network), the network and net replay services (the network clock), the novice pilot prompts (menus), the mods HUD
  (one-off messages), the warning indicator (its arrows are already drawn at the frame's time by the HUD tracking, and
  weapon positions have no frame-time value), and the lives hearts, ghost and carried object (3D nodes the transform
  blending already draws at the frame's time; moving them per frame would fight it). Spectre, the nav marker and the
  weapon icon already run per step in their post-integrate. Machine gun tracers test the tracer particles, which move
  once a tick, so per step would repeat the same test. Input stays at the 60 Hz tick, but for the stunt buttons
  (below).
- Stunt input per step: a human car's stunt buttons are read again at each step (`BehaviourHuman::StepStuntInput`,
  a side read of the virtual pad that leaves its edge state alone), so a stunt starts at the first step after the
  press instead of the next 60 Hz tick, and a flick shorter than a tick is not missed. The 60 Hz read does not put its
  older value back over a step's (`Racer::m_stuntStepRead`). Tilt and touch controls stay at the tick.
- Test switches: `SART_STEPMASK`, which sent single kinds back to the 60 Hz update and found the drift grip difference
  above, is gone. `SART_STUNTTEST` (harness `-StuntTest`): car 0's stunt key is pressed through the keyboard hook whenever a stunt could
  start (in the air, stick released, no stunt running), at a random point within the next 60 Hz tick, alternating
  45 ms holds and 10 ms flicks, and the time from press to stunt start is measured (`# stuntin` line). The harness
  (`stunt input at steps`) wants above 60 Hz at least 80 % of presses starting a stunt, a mean of at most 6.5 ms and
  no stunt without a press; measured at 240 Hz: every press started one, about 2 ms on average for both kinds.
  `SART_AUDIOLOG=<file>` logs every Wwise event posted (time, event, game object, playing id, thread): 60 Hz and
  240 Hz runs, 1 and 4 players, post the same sounds (stunts, boosts and the rest) in about the same numbers, all
  from the game thread.

## The whole update above 60 Hz (done, 2026-12-15)

The managers that ticked at 60 Hz now update at every tick, and each part that cannot be converted holds itself
back (`SeTickRate.h`). The section above describes the earlier split; much of what it kept at 60 Hz has moved since.

- Converted code runs at every tick with the tick's dt, also on the clock: `Racer::Update`, the player's
  controls and the AI, the racers' services, the world (cameras, weapons, effects, the mini map, the track's fades) and
  the race (`RaceHandler::Update`: play time, game types, state machine, director, navigation, cameras, tickers;
  `GameManager`'s race pre/post updates, users and messages). A held part (`SeTickRate::IsBaseTick`, with
  its reason in a comment where it is held) runs at the 60 Hz tick's last tick.
- Converting: every constant that assumed one update per 60 Hz tick is written as an amount, a speed or a rate a second
  (`SeTickRate.h`: `FractionPerSecond`, `FractionOfShare`, `FractionOfRate`, `Kept`, `DampedPush`), and waits as a time (`TicksIn`).
- Input is read at every tick. `-Menu -KeyTaps`
  (`SART_KEYTAPS`) taps the arrow keys at the keyboard's read, 15 to 110 ms held, and fails unless the menus take
  every tap (before: 10 of 57; now all, at 240 Hz, 144 Hz frames and 60 Hz).
- The `# aistunt` log line counts AI stunts.
- Collision hits: each reader sees the step's own hit.
- HUD racer markers (name tags, nav arrows): the marker service updates at every tick, and each update marked
  it for the frames after the next 60 Hz tick (`g_slowUpdates + 1`), so the frames between the ticks skipped it
  and drew the markers where the last 60 Hz tick placed them (3 of 4 frames at 240 Hz: jitter against the cars). The
  mark is now the tick (`g_simTick`), compared with the frame's (`g_frameTick`). The
  `-Hud` test caught it once its "HUD every frame" check compared no markers above 60 Hz: now 22813 moving
  markers compared at 240 Hz, none held.
- Things drawn at the frame's time from their update: they measured the frame's offset from the 60 Hz tick
  (`g_renderAhead - g_renderBehind`), right only for data the 60 Hz update
  makes. Now each update stamps what it hands the render thread with its tick (`g_simTick`), and the render side
  takes `SeTickRate::FrameOffsetSince(tick)`, from the frame's tick and
  alpha (`g_renderTick`, `g_renderAlpha`, sent with `g_renderBehind`). The same at rate 60, and right whether the
  data comes at every tick or at the 60 Hz tick (the visibility fades, the mini map and the light-set blends no
  longer do this, see "The small blends removed"): the visibility fades, the boat shadow (its move between two
  updates over the ticks between them), the screen portal, the slipstream and vapour trail heads, the
  mini map (its view taken at every update, its speeds over the ticks between them, not once a 60 Hz tick), the
  track light-set blends (the speed over the ticks since the last update, up to a 60 Hz tick apart, not only from
  the update just before the 60 Hz tick) and the tank tracks. The vehicle lights are not moved on: their level
  goes by rates a second at every tick, the flash's too (0.6, the original's 0.01 an update).
  - The name tags' velocity change between frames (`-Hud`, Seaside Hill) is 0.055 above 60 Hz against 0.029
    at rate 60, the same with every part held to the 60 Hz tick (a test switch since removed, 0.061): it follows the tick
    rate, not a converted system, and is about 0.4 pixels a frame at 1080p.
- Messages (`MessageManager`): every sender asks for delivery at the next update (delay 1), which is a deferral and
  not a time, so per tick they simply arrive sooner.
- Still held, with the reason: see What still needs 60 Hz.
- Samples once laid a 60 Hz tick apart, now laid at every tick:
  - Skid marks (`CarSkidMarks.cpp`): a point at every tick, laid with the racer's part. A segment holds
    `CarSkidMarks_PointsPerTick()` times the original's 64 points (and a delta that many times its 2), so a segment
    covers the same stretch of road; the decay keeps the fraction it has not yet applied (`m_decayCarry`), so marks
    fade at the original's speed. No tips are drawn for physics steps any more (the tip is the newest point).
  - The boat water trail (`WaterTrail.cpp`, `GameEffectBoat.cpp`): an emit at every tick. Cross-sections are
    still started by distance and turn (lengths, the same at any rate); the foam fade's slope may start one only
    once a 60 Hz tick's emits have passed since the last, as the original's one emit a tick, so the trail does not
    split into four times the sections. Each emit carries the time the physics steps have moved the water on since
    it was last handed to the render thread (`m_timeAhead`) and is stamped at its own tick.
  - The water manager (`WaterManager`): updates at every tick. Its time (moved on by the physics steps,
    `OnPreIntergrate`), its trail updates and its task hand-over (`WaterManager_HandOverBlock`) reach the render
    thread at every tick, so the water's time moves on with the boat's. The trails are drawn from the newest
    tick: `WaterTrail_FrameOffset` is minus the frame's distance behind it (from `g_renderAlpha`), the same as
    before at rate 60. An emit's `m_timeAhead` is now at most one tick (its own step, when its task comes before
    the manager's update).
  - The vapour trails and the slipstream (`GameEffectVapourTrail.cpp`, `GameEffectSlipstream.cpp`): a point at every
    tick, in rings that hold the original's 18 and 19 60 Hz ticks of trail (`VapourTrail_Points`,
    `Slipstream_Points`; room for rate 480), so a trail keeps its length and follows the wing at every tick. Each
    frame the head is taken from the points where the car is drawn, and fades in over one 60 Hz tick's travel, the
    original's first segment; the points inside the fade are left out.
  - The acceleration history (`Racer::UpdateAccelerationHistory`): a sample at every tick, 30 a 60 Hz tick
    (up to rate 480) so the window stays half a second.
  - Machine-gun tracer sweeps (`WeaponObject_MachineGun::OnWorldUpdate`): at every tick each tracer is swept
    back over the time its particles moved since the last sweep (`SeParticleSystem_SteppedTime`: the frame steps'
    time in the buffers the game reads), as the particles move at display frames, not ticks.
  - The self test's `# marks` line counts skid mark points (and those a full delta wrote over), trail emits and
    the sections they left, and the gun's sweeps with the tracer flight time they covered.
  - The machine gun is a weapon the game never hands out (the AI has no case for it). `-MachineGun`
    (`SART_MACHINEGUN`) gives it to the first car while it flies and holds its fire. That showed its tracers never
    spawned with the particles stepped at display frames: the frame step's update cleared the count the gun asked
    for at its tick (`SpawnFixedNumParticles`), and an empty container is only given its update task by the
    update. `SeParticleManager_Frame` now keeps a count asked outright across the update, gives the container its
    task and clears the counts after the step's end. With them, on Afterburner (0,2), 90 s: 461 / 459 / 367
    tracers and 9567 / 6992 / 2685 sweeps (uncapped / uncapped144 / sim60_144), the swept flight time 1.04 / 1.04 /
    1.07 times the time fire was held. The fire timer resets without carrying the time past it, so it fires every
    whole number of ticks past the interval: 8.7 tracers a second at rate 60 (the original), 10.0 at 240 Hz.
- Found on the way: the screen fade node queued its value for a fade task the render thread had not made yet
  (crash in `ScreenFadeRenderTask::SetFadeValue` when the race part went per tick). The task is now read on the
  render thread (`ASNInstanceScreenFadeNode::FeedFadeValue`).
- Tests (`-StuntTest`, uncapped / uncapped144 / sim60_144): all pass, with every stunt press starting a stunt in
  about 2 ms at 240 Hz. 4 players with `-Hud`, uncapped: tick pacing is 98.0 % (below the 99 % bar), but the earlier
  build gives 98.9 % and holding the race part gives 97.8 %, so that run is GPU-bound (84 fps, about 9.4 ms of GPU a
  frame). The race part costs about 0.45 ms per 60 Hz update with 4 players.
- Feel test (`tests\feel_compare.ps1`, races 0,0 / 1,2 / 3,1, 150 s, 2 runs each, 240 Hz against 60 Hz): lap time
  +0.97 %, distance +0.00 %, speed -0.85 % (per run lap time -1.4 to +3.3 %), within the earlier spread.

## The input group and the draw group (2026-12-15)

The groups are named by what drives them. The input group is the interactive systems that the players' input
drives. It runs at every tick, with its per-tick constants converted. It was called the physics group; it now
also holds the menus' logic and the pause. The draw group is the systems whose state affects the displayed image
and that need no input to run. It runs at each display frame by the time that frame shows (`SeApp_AddFrameUpdate`).

- Menus in the input group:
  - The front end (`cFrontEndManager`: the scenes' state machines, the 3D manager, the menu pads) and the pop-ups
    (`PopUpManager`). Their timers go by the clock's frame time, so they hold at any rate.
  - The debug front end (`FrontEndManager`). Its swipes move at a speed a second, damped by the time.
  - The soft reset (`SoftResetManager`), which polls its listeners and the DLC state.
  - The second screen (`SecondaryScreenManager`). It needs a viewport pad, so it is never active on PC.
  - Counts of updates are times:
    - the menu script's still gap (`cFrontEndManager_MenuPress`);
    - the island audio's wait and fade step (`c3dManager::UpdateIslandAudio`);
    - the character select's settle frames (`cCharacterSelectMulti`).
- The pause handler (`PauseHandler::Update`) runs at every tick, outside network games. `-PauseTest`
  (`SART_PAUSETEST`) taps Escape (pause) and Space (resume, the menu pad's Start) in turn every 2.5 s, at a random
  phase within a 60 Hz tick. The `# pause` log line counts presses, pauses, resumes and the press-to-pause time.
  Results, 45 s on race 0,0 with `-Hud`, 13 or 14 taps:
  - uncapped: 2.7 ms mean;
  - uncapped144: 3.7 ms mean;
  - rate 60: 11.7 ms mean.
  Every pause and resume was taken, and none started while already paused. The game speed and HUD-per-frame checks
  are shown, not judged, under `-PauseTest`, as the race sits paused half the time.
- Also at every tick:
  - timed messages (`SeMessageManager`): each is delivered at the tick it falls due in;
  - the weapon pods (`WeaponPodManager`): their timers go by the clock's frame time.
- The 2D scenes' animations and faders (SumoTool) are in the draw group. The node's update hands each tick's
  frames and seconds to two `FrameClock`s. `EmSumoToolNode_FrameUpdate` (`SeApp_AddFrameUpdate`, after the HUD's)
  steps the animations and faders at each display frame by the time that frame shows.
- The menus' own slide of an object, the World Tour event grid's (between events, and to an unlocked event), is in
  the draw group too (2026-12-24): `SumoToolFrame_StartSlide` / `Slide` / `EndSlide` (ST_FramePositions.h) place it
  by the slide's time at each display frame, on the curve of the original's 60 Hz steps. Before, the menu moved it at
  each tick while the shift to the frame's time still read it once a 60 Hz tick, so at 240 Hz it jumped back by up to
  5 px (640 wide) at each 60 Hz tick. The stutter map does not see such a jump: measure an object's place.
- The menus' camera zoom (`PlayNavigationZoomAnimation`) goes over 10 m in a tick, which the camera's blend took for
  a cut: `SeWindowManager_CameraMoves` marks the tick's change as a move. Backwards it starts at the animation's end;
  the original's first tick showed the wide shot.
- Menu sweep in `sim60_144` (what moves only at ticks stands out): World Tour, Grand Prix, Time Attack, Single Race,
  local Custom Game, options, licence and stickers, loading, race end, reward, World Tour options. Nothing else is
  tick-only but the credits, a movie.
- The XP bar and the fruit machine's third reel, whose key frame the menu sets at each tick, show the newest tick's
  (2026-12-30; they were held between the last two ticks' places before). That reel's path (a near miss) never runs, as
  in the original: its chance is compared with a value a percentage never has.
- Swept since, with the scripted presses going on after a race: the fruit machine, reward screen, stickers, the star
  count and unlock back in the World Tour, Grand Prix results, standings and podium, and the pause menu: none tick-only.
  Not run: matchmaking and online lobbies (Steam). The friends button opens Steam's own overlay.

### The HUD and menus without the 60 Hz tick (2026-12-30)

The HUD's and the 2D scenes' clocks were moved on at the 60 Hz tick, and a frame took its time from that tick: the
last step carried on. What the HUD placed at a tick was then moved to the frame's time (tracked markers, held key frames,
animations shown ahead or behind). Now nothing in them refers to the 60 Hz tick, and nothing is moved after it is placed:

- `SeTickRate::FrameClock` is moved on at every tick by the tick's step. A frame reads it up to its own time, `g_frameAlpha`
  of the way through the newest tick. A frame draws only what its tick updated (`InFrame`), so a paused world stands still.
- `World_FrameUpdate` places, once a frame, the racer markers, the weapon warnings (`WarningIndicatorService::PlaceMarkers`),
  the plane's crosshair, the HUD, then the reticules (`SeInstanceViewportOverlayNode::PlaceReticules`), in the
  original's order. They read the camera nodes as the original does: `SeWindowManager_UseFrameCameras` puts the
  frame's cameras in the nodes around that work, and the tick's back after it.
- `SeInstanceEntityNode::DrawnPoint` gives a point that moves with a node where the frame draws it, from the matrix the
  frame sends the renderer (`SeInterpolation::Set::WorldAt`), its turn included: an aim point 500 m ahead of a plane
  follows its nose. A racer's node is no entity itself, so `VehicleModel::SetTransform` gives it to `TrackDrawn`, blended
  the same way. It replaces the move back along the racer's velocity. The `# hudframe` line counts the points placed so
  and those left where the tick had them; the harness fails a `-Hud` race with none placed.
- Gone: `g_frameOffset`, `UpdateEndStamp`, the tracked markers (`SumoToolFrame_Track`, `TrackHeld`), the animations' shift
  and ended list (`SumoToolAnim_*`), the faders' shift. The bars the HUD holds at a key frame show the newest tick's value.

### The old 60 Hz paths removed (2026-12-30)

- The HUD's and the 2D scenes' update at the 60 Hz tick (`SART_HUDFRAME=0`, `g_hudPerFrame`, the harness's `hudtick` and
  `vulkanhudtick` modes). They step only at the display frames, so they stand still while the application closes.
- Holding whole parts of the race to the 60 Hz tick (`SART_HOLDMASK`, `UpdatePart`, `PartFast`, `PartN`). `TickPart` became
  `HeldPart`, only for what needs a slower tick (now gone too: see The gates without a reason removed).
- What only those paths used: the skid marks' provisional points (`UpdateWheelTip`) and the collision hits kept for readers
  at the 60 Hz tick (`RacerCollisionListener_RestoreTickHits`; the audio's went later). The skid marks' decay has
  one form for every rate.
- Kept: `SART_SIMRATE=60` (the general path with a multiplier of 1, the feel test's reference), the parts that need a
  slower tick, and the closing pass (`SeApp::RunSimulationTick`), the application's shutdown.

### The gates without a reason removed (2026-12-30)

Every part still held to the 60 Hz tick was looked at again; most of the reasons did not hold, and these parts now run at every
tick:

- The vehicle setups (`Racer::UpdateVehicleSetups`). The reason given, that cars drift faster when they are set more often,
  came from a feel test of 2026-12-15 and does not hold any more: with them at every tick, races 0,0 and 1,2 (150 s, 2 runs
  each, 240 Hz against 60 Hz) differ by +0.1 % in distance (-1.4 to +2.2 % a run) and -0.7 % in lap time (-2.3 to +1.8 %).
- The sounds but the engine's and the surface's: the sounds' nodes, the audio manager and its parts, the doppler, the traffic
  and the wake of the audio thread. Wwise takes what it is sent in its own frames whenever it comes. What moved by a fixed
  amount an update (the engines' mute, the occlusion, the distance mix, the doppler's eases) goes by the time.
- The loading steps and the pause of a network game (`GameManager::OnUpdate`): they wait on files and times and send nothing.
- The physics manager's update: the original's one, a step a tick.

With them went what only they needed: the clock's and the input's second views, the kept collision hits, the split physics
update and `HeldPart`. What is left is under What still needs 60 Hz.

### The small blends removed (2026-12-30)

Everything steps at every tick (240 a second), so small changes need no blend of their own between two ticks. Removed:

- The entity colour fades (`ColourMotion`), the visibility fades' and light-set blends' offset past the tick, and the
  mini map's view at the frame's time. They show the newest tick's value. The mini map's view goes to the render thread
  as one task, so its track and icons use the same tick.
- Blends over several ticks (`m_span`), for things that only the 60 Hz tick moved. Nothing regular is left that does.
- The islands' joint followers (`FollowJointAtFrameTime`). The islands move up to 43 units a tick, over the blend's limit
  of 10, so `SeInterpolation::AllMoves` lifts the limit while the slide plays.
- The pose sampler (`SeAnimationSample`), which evaluated each animation again at every display frame, from when they ran at
  60 Hz. The blend of two ticks' poses gave the same within 1 mm in 98 to 99 % of the poses (four tracks). Where an
  animation jumps (a loop back to its start, a cut), a joint that moves over 2 units out of step with its last move now shows
  the new pose at once (`SeEntity_JointJumped`); large scenery that goes that far at every tick still blends.
- The surface waves' and splash rings' step back to the frame's time (a few millimetres of height, 6 cm of radius a tick at
  most), the teleport portal's turn and fade, and the blend of a light's colour and brightness (its place still blends).
- The boat shadow's move spread over several ticks.
- The tidal wave's front and the water's fill level moved back to the frame's time, and what carried that to the water
  thread. Both show the newest tick, as the waves do.
- The menus' bar and reel held between two ticks (`SumoToolFrame_HoldBetween`).
- The racers' positions for the track shader worked out from the velocity. Each frame sends the points it draws the cars at
  (`SeInstanceEntityNode::DrawnPoint`).

Fixed on the way: what floats on the water (pickups, boost pads, crates) moves after the window manager's update, and on the
60 Hz tick nothing recorded it again, so one tick in four reached the frames late, as a double step. Every tick now records after
its post updates (`SeWindowManager_RecordTick`).

Kept: the blends of the cars, cameras, poses, light positions, particles, trails, boat shadows and tank tracks.
The self-test log's `# fades` line is now `# frames` (references, racers, screen, vehicle); the numbers the rows above
give for `# fades` are from before.

### The scene nodes (2026-12-15)

The window manager runs at every tick, and its node pass (`Cache::UpdateNodes`, SeSceneGraphWindowCache_v2.cpp)
updates every node, in the graph's order. No node class is held to the 60 Hz tick (the sounds' nodes, the traffic's engine
sounds and a timeline action's roll speed were until 2026-12-30; only cost spoke for it, as Wwise takes what it is sent in its
own frames).

The 2D scenes' node (`EmSumoToolNode`) hands each tick's frames to clocks that the display frames read.

Before, a list of class names in the node pass said which classes ran at every tick; the rest were held from
outside. The list is gone, and so are two more of the kind: the services' `UpdatesEveryTick` flag and the world holding
the audio manager.

Each pass first waits for the animation jobs the last one queued (`SlAnimManager::EndSync`), freeing their
scratch memory, which the original freed once a display frame. `SART_NODEPROFILE=<file>` writes each class's updates
and time.

### Easings at a rate a second (2026-12-30)

Easings that only show the game take a rate a second and a time, `SeTickRate::FractionPerSecond` (1 - e^(-rate dt)), with
no 60 Hz tick in them: the tone mapping's adaptation (at the definition's own speed, which goes about 2.5 % slower than the
original's steps did at 3), the motion blur's strength (6.32 up, 0.603 down), the boat drift spray (3.08) and the vehicle's
turning wheels (5.22), wing flaps, rudders and thrusters. The constants are -60 ln(1 - share) for the original's share an
update, so they go as fast as it did; the vehicle data's speeds are converted as they are read (`RatePerSecond`,
`GameDatabase.cpp`). The vapour trail's spiral turns 24 and grows 1.2 a second, over the time between its points.

### Motion blur by the frame's time, and four steps an update (2026-12-30)

The motion blur mixes in the last frame, itself blurred. The original kept a fixed share of it at each frame (75 % at full
strength), so its trail got shorter the higher the frame rate: a mean age of 100 ms at 30 frames a second, 50 at 60, 13 at
240. The share and the distance of its three samples now follow the frame's time (`SlComposite_Get`): the mean age is 50 ms
at every rate, and at 60 frames a second the numbers are the original's. The history has 16 bits a colour, since at
a high frame rate the steps to the new picture are too small for 8, and is read with linear filtering, since the samples lie
less than a pixel apart. The blur's first frame after a pause in it uses no history. `SART_DITHER=0` still gives the original's pass.

`motionblur` has levels 0 to 4 (0 off, the default). A level multiplies the trail's mean age: 17 ms at 1, 33 at 2, 50 at 3 (the
original's), 75 at 4. A settings file from before with `1` now gets a third of the original's length.

A scan for other steps by the frame or update found none by the frame, and four by the update, which ran four times too fast at
240 Hz: the pilot aid's stick steps and flight path size (`NovicePilotsAid`), the point the pursuit end and versus intro cameras
aim from, and the DeRez line's velocity (metres a 60 Hz update) and turning.

### No update's length left in the formulas (2026-12-30)

Further scans, repeated until two in a row found nothing, looked for blends, moves, forces, turns and random draws with no
time in them. What they found, and the four above, is now by the time alone: eases take 1 - e^(-rate dt) (`RateOfShare` gives
the rate of an original's share an update), moves are speeds, and a one-off kick is a change of speed.

- A force lasts one tick, so a force asked for once was a quarter as strong at 240 Hz. A weapon hit's kick
  (`WeaponEffect_Base::ApplyPhysicsForce`) is now a sixtieth of a second of the setup's acceleration at any rate. A car's
  shove off another (`RacerCollisionResponseVehicleVehicle`) is the same, and in a longer contact the next shove
  follows a sixtieth of a second later. The kick is off unless a weapon's setup turns it on, and no hit seen in four test races
  had it on; forced on, the commonest rocket hit threw a car up at 5.7 to 6.1 m/s at 60 Hz and 5.2 to 5.4 at 240.
- Weapons: the UFO's acceleration, braking, turns and climb away (checked: 62, 72 and 89 m/s after 0.1, 0.25 and 0.5 s at
  both rates), the RC missile's target point and levelling, the rocket's respot offset, and the arena rocket's homing
  flight (60 metres a second; it was a metre an update).
- Physics: the drift's stick rate, the camera's acceleration offset, and the boat and plane avoid and hover eases.
- Shown only: the driving animation, the boat's wheel, the racer markers, the Billy Hatcher ball's camera, the jumbo map and
  the plane's air dust.

Then every conversion made before that by a tick's share of a 60 Hz tick (about 110 places) got the same form. The helpers that took
a tick's length in 60 Hz ticks (`N`, `NForDt`, `PerTick`, `Fraction`, `FractionToTarget`, `Factor`, `Ticks`) are gone. At
60 updates a second the formulas give the original's numbers but for rounding. What changed at 240 Hz:

- The trackside camera's shake was smoothed by its share (0.6) at every tick, so it was sharper above 60 Hz. The smoothing
  now goes by the time. (The chase camera's shakes have no smoothing.)
- The car and boat drift springs, their push scaled by the tick and then damped, settled at 4 to 12 % too fast a turn at
  240 Hz (the most as a drift ends). `DampedPush` goes to the speed the original's push and damping settle at.
- Two parts held to 60 Hz run at every tick: the tilt steering's history (10 s of samples, by their times) and the camera
  elevation's (the same stretch of time, a sample a tick).
- Skid marks' fade is 255 a second, with no least step.

A last scan, for counts written as `x = x - 1`, moves made through a local variable and waits of a few updates, found these:

- Too fast at 240 Hz, by four times: the fall of the Pursuit tank's mines, and the moving targets of Target Smash and Item
  Collect.
- The weapon camera's shake took the move of one update as the target's speed, so it was weaker above 60 Hz. It now takes the
  move over 1/60 s.
- Two waits counted updates: the fade at a race's end (4) and the plane near miss (2). They are 4/60 and 2/60 s.
- The rolling road that measures a car's setup steps by 1/60 s whatever the tick, but its differential, traction control and
  weight transfer took the tick's length. They are now given the step's.
- The boat drift added the angle between a direction and itself, divided by the step, to its turn. The angle is only what
  rounding leaves of a unit vector's length (0.0002 on average, at most 0.001), so the boat turned 0.7 degrees a second
  more at 60 Hz (at most 3.4) and 2.7 more at 240 (at most 13.4). It is now taken over 1/60 s at any rate.

- A homing missile in the air pitched and rolled by the original's whole turn an update at every tick, while its levelling
  went by the time. Once level it is the same, as each update levels it whole, but in its first second it steered and
  leaned up to four times too much. The turns are now scaled as the levelling is (`GetAirTurnPart`).
- A boat's fans and a plane's propellers turned in the synchronised update, 60 times a second, so they stepped against the
  other moving parts. They now turn with those at every tick (`VehicleModel::UpdateProcNodes`).
- Two eases took a tenth of the way at every tick: the track preview camera's (a command line option) and the turn of a
  mine that faces a racer (never on in the game).
- A rocket with nothing under it (arena races, or a setup with gravity) moved by its fall speed at every tick, so it fell
  four times as far in the same time at 240 Hz. The fall speed is the original's drop an update, now 60 a second.
- An AI racer that over-steers in a drift stays off the throttle until its drift angle falls by more than 0.05 radians in an
  update. At 240 Hz the angle had to fall four times as fast, so the AI held off longer. The limit is now 3 radians a second.
- The UFO's height and the turn of a minimap that follows the track eased by their rate times the tick, 7 % and 1 % slower at
  240 Hz than at 60. They now go by the time (`RatePerSecond`).

Rereading all the changes against the code before them found one regression, in the shove between two cars: with several
contact points in a tick only the first shoved, where in the original each does. The shoves of one tick now all count.

### The engine's and the surface's sounds at every tick (2026-12-30)

`VehicleAudioBase::Update` has no gate left. The reason given for it, the blow-off, gear and exhaust sounds started by the
change since the last update, never had an effect: the game's data names no such sound for any vehicle (all 36 are
"(unknown)"). So the engine's simulation (`iSEngAuSim`) keeps only what is heard, the revs and whether they rise, and
drops those events, the turbo's load, the exhaust's bangs and the start and stop sequences:

- The engine's position is the exact solution of the equation the original stepped.
- A gear change's phases last as long as they did in the original's 16 ms updates (six 60ths of a second up and seven down, with most
  vehicles' times).
- The drift's wobble and the wake's fade go by the time, and the splash's depth is averaged over 0.083 s.
- The stops of the tyres' sounds are sent once as the car leaves the ground, not at every update in the air.
- The landing in a flip (`status_Flippy`) sounds once. In the original each update within its 0.05 s sounded it, three on
  top of each other at 60 a second, so it is quieter now.

On the same input over ten minutes, the revs are within 0.1 % on average of the original's at 60 to 480 Hz, with as many
gear changes taking as long. In races 0,0 and 0,1, all cars sounded as players', the tyre, boat and landing events come as often
as before.

### The traction control by the time (2026-12-30)

`CarDriveDifferential::GetMaxEngineTorqueForTCS` gives the torque that takes a wheel to its aid speed at a rate of 160 a
second, in place of all the way by the end of the 60 Hz tick. The original goes the whole way in its step, which has no
form by the time, so the rate was picked on race starts (0,0, the 8 or 9 cars that start with a boost, two seeds): metres from the first to the
eighth second, 362 in the original (+-5), 364 at 240 Hz, 367 at 120 and 363 at 300. At 60 Hz it is 357: a start there
is some 6 m behind the original's. At 80 a second the cars were 6 % behind, at 120 6 %.

### Springs, falls and the slow tyre by the time (2026-12-30)

- Springs: `SeTickRate::StepSpring` gives the original's spring, two lines at each of 60 updates a second, over any time
  (the lines are a matrix, raised to the updates in it): the same places as the original's at any tick rate, where the
  same lines at a tick's time are less damped and swing slower or faster. Used by the plane's drift tilt, the boat's extra
  roll, the boost's camera pull, `SlCameraSpring` (acceleration, landing, impacts, tilt roll) and the camera's lag, which
  is stepped about the place it settles at behind its moving target (it hung closer the shorter the ticks).
- Falls: `SeTickRate::MoveSpeed`, as far as the original's updates went, which each moved at the speed they ended with:
  the homing missile, the mines, the rockets and the dropped chao.
- The tyre's slip under 5 m/s (`CarWheel::CalcSlipRatio`) closes on its target at up to 55 a second: 92 % of the way in
  the original's update, 65 % in four ticks of a quarter of it. By the time now.
- Also: the camera's rise and fall over a jump, the scrape along a wall, the mines' homing turn, the menu reel's drag.

What is left stepped is the rigid body itself (`SlBody`, the suspension, the contacts): the shorter the steps the nearer
to the exact motion, with no form by the time.

Seeded races, 240 against 60 Hz: 342 to 356 m from the first to the eighth second against 343 to 360 (race 0,0, three
seeds), and 1.4 % less distance after 60 s (four pairs from +0 to -3.5 %; 1.8 and 2.5 % less in the two batches before).
Blowfish fired by the first car seemed to live longer at 240 Hz: with a car ahead to hit, 1 of 16 lived over 8 s against
1 of 43 at 60 Hz; the rest were fired from first place.

### Steps with no time in them (2026-12-30)

- The turn in the air by the stick (`CarInAir::ApplyAfterTouch`, on for the cars) added its whole rate to the spin at
  every step, four times as often at 240 Hz as at 60, against a stabiliser that already went by the time. It adds the
  step's part now, as large against the whole as the stabiliser's part of its share. Measured in a race with
  the stick held (about 20 flights each), the turn after 0.25 s is 0.029 rad at 240 Hz against 0.032 at 60 (0.086 before).
- The DeRez mines went up to 3 m an update towards their places: 180 m/s now, at any rate.
- The weapon camera's follow (0.9 kept an update), the Billy Hatcher camera's two eases and the egg's growth, and the
  spin of an animated part go by the time. The weapon camera's blend also shortens its up at every step, by the forward's
  length squared: by the time as well, or the camera sits lower in a turn the shorter the ticks.

- The conga line's dancers: the follow already went by the time, but the lift and the dance were added whole at every
  tick to the place the next tick starts from, so the lift settled at 2.75 m at 240 Hz against the original's 0.83 m.
  They are scaled as the follow is (0.83 m at any rate, computed). No offline event uses the mode.

DeRez, Billy Hatcher, the conga line and the weapon camera were built but not seen running.

### What still needs 60 Hz

Only the network, held with `SeTickRate::IsBaseTick` (untested: the harness has no network game):

- `RaceNetworkManager::OnPostUpdate` sends messages once an update, to peers that may run the original.
- The network and net replay services' packets carry a clock that counts 60 Hz ticks.

The conga line's ground probe still takes one bot an update: shared-out work, not motion, and not held.

The last other gates went on 2026-12-30:

- The clock (`SeClockManager::OnSynchronisedUpdateClock`) steps at every tick, by the tick, and the synchronised update
  follows every tick. The 60 Hz frame time beside the tick's, `g_slowUpdates`, `g_fastTick`, `g_clockSteps` and
  `g_renderOnlyFrame` are gone; ticks are counted by `g_simTick`.
- The AI's look round the track takes the racers in turn a sixtieth of a second apart, counted in ticks
  (`BehaviourAIBase::IsSearchTurn`): the same turns and the same work as before.
- Name tags: each tests whether its racer is hidden when it comes on screen, then as often as the original did (its own
  timer). The original cast one ray an update, in turns. A ray costs about 0.02 ms, so not all of them each frame.
- The boat water trail leaves a row each time its fade has moved by 0.05, with no time or slope in it. The original tested
  the slope at each update, so a steep fade left a row an update. On the same logged trail the original's rule leaves 3416
  rows at 60 Hz and this one 3369, and 3495 on a 240 Hz race's (the original's rule: 6106).
- The landing shake is a curve in the time since the landing (`LandShake_At`), through the values the original's noise
  jumped to 60 times a second: the same at 60 Hz, moving at every tick above it. Each landing starts the noise at its
  beginning, where the original went on from the last landing's.
- Particle systems the scene graph leaves alone are no longer ended at all: what they were asked for waits for their
  next step.
- The test hooks and the self-test log count ticks, and the harness compares them with the tick rate.

Found on the way, too fast above 60 fps because the clock's step was added once a display frame: the game timer's
flash, the versus score's bar and the pulse of the Knockout mini map's back marker. They go by the time now.

Cleaned up after it (2026-12-30): the racer services' own physics step (above) with the extra read of the pads it
needed; the lights' own copy of the blending table (`SeLight.cpp` uses `SeInterpolation::Set` as the entities do, and
the display frames alone send a moved light); the scene caches cleaned in one place
(`SeWindowManager_CleanCaches`); log fields that were always 0.

### Where the tick rate is decided (2026-12-15)

Every manager runs at every tick. What keeps to the 60 Hz tick (only the network since 2026-12-30) gates itself
inside: `SeTickRate::IsBaseTick`. Before, the tick loop kept a list of fast managers and held all others whole. That list and the
switches that held managers whole (`SART_UPDATE60`, `SART_NODES60`) are gone.

The rate passes down: tick loop, manager, its parts or nodes, then the time `dt` in the formulas.
The gate that moved from the loop into a manager and is left:

- network (`RaceNetworkManager::OnPostUpdate`): its whole post-update. Not tested: the harness has no network game.

Material time, window time and the particle nodes left the 60 Hz tick after that (2026-12-15):

- materials (`SeMaterialManager`): the time steps at every tick, kept in doubles; each display frame shows a time
  between the last two ticks (`SeMaterialManager_InterpolateRenderFrame`), no longer one carried on from a 60 Hz tick;
- windows (`SeWindowNode::OnUpdate`): the time, the aspect and the camera matrices at every tick, so the aiming,
  which reads the matrices, has the tick's own. Only the render thread's camera and its record, which the display
  frames blend from, were still made once a 60 Hz tick (at every tick since);
- particles: the nodes stamp their systems with the tick. The systems the scene graph left alone were still ended
  once a 60 Hz tick (not ended at all since 2026-12-30);
- `SeClockManager_EvenFrameTime` was a tick's even share of the 60 Hz frame time (gone 2026-12-30: the clock's own
  step is the tick's).

Measured over 34 to 39 s at 180, 240 and 300 Hz: both times equal to the clock's, no uneven and no backward step.

Review of the changes since 1cde013 (2026-12-15), fixed:

- The slipstream and vapour trails hand their points to the render thread in the task. The original's two buffers in
  turn relied on one update a frame: with one at every tick the third could write into the buffer being drawn.
- A pose is blended over the time between its last two updates, not always a 60 Hz tick.
- The clock (`SeClockManager::OnSynchronisedUpdateClock`) gave the 60 Hz tick after a pause began or ended no time, so
  the pause menu's opening stood still for a tick (1-3 frames). The tick keeps its time.
- A boost service's reset drops the step changes not yet sounded.

One path for every rate (2026-12-16): the branches that ran the original's code at rate 60 are gone, so rate 60 is the
same code with a multiplier of 1. The racers' services step
with the physics at rate 60 too (they ran in the update after it); the clock's tick share is made at
every rate; the constants' `n == 1` cases use the converted form. Known differences from the original at rate 60: the
pause menu opens without the tick of no time the original held, and the services' order within a tick.

The slipstream trail (`SeInstanceNodeSlipstream`) lays a point at every tick. The other managers that moved (trails, trigger phantoms, dynamic objects,
the viewport overlay, drift zone markers, the memory card and the empty ones) go by the clock's time and needed no gate.

## Plan C rate ladder (phase 10, removed)

`SART_SIMRATE=auto` (240 Hz stepping down a rate per race after tick-cap drops) is gone with the ticks apart from
frames: the ticks no longer wait for frames, so a slow GPU no longer drops ticks. `SART_SIMRATE` takes any whole
multiple of 60 up to 480 (the `sim*` test modes: 60, 120, 180, 300; the others run the default 240).

## Ticks apart from frames (option 1, done)

The loop (`SeApp::RunTickGroupFrame`) runs every tick when it falls due, whatever the render thread is doing: the 240
Hz physics step (input read at the 60 Hz tick's pre-update), and the 60 Hz update on every 4th tick. A frame is built
from the newest tick whenever the render thread is free and the frame cap allows, unless the build would hold up the
next tick (it then follows that tick; not when the render thread has already waited a 60 Hz tick). Updates with no
frame of their own are simply not shown. The 60 Hz update's synchronised update follows its frame as in the original,
or, when no frame came, runs before the next 60 Hz tick begins. Gone: slow first (steps run ahead of the 60 Hz tick
while its frame waited), catch-up bundling, the render-time estimates and reserve, the rate ladder.

- The limbo empties an array once a frame that followed a synchronised update (a frame may follow several updates).
- The self-test counts updates, steps and game time per update (a frame may show several updates).
- Water handed its task buffer to the render thread at each update's end and waited for the last one to be taken.
  The render thread, parked at the last frame's handshake, runs nothing queued after it until the next frame, so a
  second update without a frame waited for ever (a hang at start-up). Each update now copies its tasks into a block of
  their own and queues it as a render task (`WaterManager_HandOverBlock`), with no wait; the block is freed after it
  runs. (A first fix handed the buffer over just before the next frame, but the trail and splash tasks point into
  their owners' memory, which a second update could free first.) The closing pass, outside the loop
  (`SeTickRate::g_tickLoop` 0), hands over and waits as the original.

Measured (Samba, 1280x720, seed 1234):

| Run | fps | updates/s | ticks within 1 ms | late on average |
|---|---|---|---|---|
| 4-player split screen, modellevel 2, before | 39.3-39.9 | 39.8 (fail) | 0 % | 17-20 ms |
| 4-player split screen, modellevel 2, after | 37.6-40.3 | 60.0 | 99.0 % | 0.09 ms |
| single player, default mode, before | 100.6-101.8 | 60.0 | | |
| single player, default mode, after | 103.7 | 60.0 | 99.4 % | 0.09 ms |

The 4-player race still fails the frame rate and render-only frame checks: it is GPU-bound at about 40 fps (22 ms of
GPU a frame), so every frame follows an update. The default, uncapped, uncapped144, respot144 and menu (default,
uncapped144) runs pass everything.

### Review of the option 1 loop and the earlier frame rate work (2026-12-13)

60 Hz-only code removed: the branches that kept a 60 Hz tick rate bit-identical to the original (the rev limiter's
cut, the camera elevation blend, the rocket turns, the vehicle part blends, the parts kept in the 60 Hz update, the
collision hits' tick merge). A rate of 60 runs the general path: the original's physics but for rounding (the
helpers still hand back their input at n == 1). The rate starts at 240 before the loop's first pass, not 60.

Four reviews (core loop, render path, HUD and game code, tests) of the whole branch; fixed:

- Water: the per-frame hand-over let a second update free a trail's or splash's data before the render thread ran
  its task, and the write buffer grew without bound while no frame came. Each update now hands over a copied block
  (above). The block also runs the rest of the original's flush (`WaterManager_FlushScene`: the water's scene task
  added to each window, its pass): leaving it out drew no water at all, which every counter missed; the harness now
  fails a race that draws no water (`water drawn`) and puts a frame of each burst on a spot check sheet.
- Poses: a pose recorded at an update could be overwritten by the next update before the render thread read it (a
  torn pose). A track whose pose is unchanged sends its newest pose to a display slot of its own.
- Loop: the closing pass dropped a pending synchronised update; the pass before the first update busy-waited; a pass
  with no frame opened a frame profile record of its own (the profile now has a line a frame, the pass's times
  added to the next frame's); the pacing statistic judged a dropped backlog's ticks. Ticks that fall due while a
  pass runs its ticks (a long 60 Hz update) now run before the frame, up to a 60 Hz tick's worth of rounds: the
  frame no longer shows a time held at a tick already due (6.7 ms behind in a capture at 30 fps).
- Split screen tone mapping: each view's luminance queries reset the others', so every view fell back to the
  original's stalling read-back. Each task now has queries of its own.
- HUD markers drawn at the frame's time are read at every update, so two updates with no frame between them keep
  the last tick's change; the marker table holds 256 (four views).
- `SART_SIMRATE` takes any whole multiple of 60 up to 480 (60 to 300 tested).
- Tests: tick pacing judges every tick (render-bound seconds shown); `-Steam` needs `-Save`; captures counted as
  the game reads them; `-SpotChecks` (2 by default) adds bursts at random times (`-SpotSeed` repeats them) and
  `spotcheck.png` shows a random frame of each burst. The `water drawn` check is judged only on a track with
  water (the game logs its water simulations); the campaign keeps each case's spot check sheet.

Results on this build (1280x720; `uncapped*` and `respot144` still ran at 60 Hz then):

- Single race, 45 s: default, uncapped, uncapped144, respot144, sim180, sim300 and sim240 pass. 300 Hz tick
  pacing is 99.2 % (98.8 % before the late-tick fix), 180 Hz 99.7 %.
- Menu (default, uncapped144): pass.
- 4-player split screen, modellevel 2, sim240: 50 fps, 60.0 updates/s; GPU-bound, so the frame rate check and the
  tick pacing over all ticks (97.9 %; 100 % outside the 56 render-bound seconds) fail, as before.
- Campaign `-Cases pp,wt -PerMode 1` (every party play and World Tour mode once), default and sim240: no hang,
  crash or missed race, 60.0 updates/s throughout; 12 of 15 cases pass. The 3 failing are burst flicker of the
  classes below (Starlight Carnival's road pattern 6-17 %, fine texture near the camera 0.1-0.8 % on Shinobi and
  Skies of Arcadia), each looked at.

## Split hand-over (done, 2026-12-14)

The main thread no longer waits for the render thread when it hands a frame over. The original's `SlRenderer::Sync`
queued the frame's sync task, then waited for the render thread to finish the frame before. Inside the loop
(`SlRenderer_SetSplitHandOver`) it now queues the task, lets the render thread on and returns. The wait and the work
that followed it (the "frame end": the particles' synchronised update through `SeApp_TickGroupFrameEnd`, and the
update's synchronised update when no tick ran since) move to `SeApp::TryTickGroupFrameEnd`. That runs once the render
thread has finished the frame before (`SlRenderer_FrameSlotFree`) and only when it fits before the next tick. Any other
`Sync` or `FlushQueue` completes a pending hand-over first. The ticks run between a frame's build and its end, so the
loop needs no late-tick rule, render-time estimates or alignment locks. A build waits for the next tick only when it
would not fit before it, unless the render thread has had nothing to draw for a 60 Hz tick.

- The limbo moves on once a frame that followed a synchronised update, at the frame's end (`SeApp_AdvanceLimbo`, also
  tried in `ExecuteTick`), never with a frame end still to run. While the particle workers run, a particle emitter or
  affector taken from the graph waits in the particle manager's deleting list for the frame end
  (`AddDeletingNode`). A file deleted then put its emitters back on that list at every retry, so the front end's
  `fe3d` file never left the limbo, and the loading screen (`kStep_WaitLimbo`) never finished.
- Measured (Vulkan, 1366x768, seed 12345, the bench's 700 m to t2): four-player split screen at modellevel 2 85 fps
  (60 with the committed loop, 78 with the loop before the split), single player 148 fps (117, 141).
- `tests\scheduler_sweep.ps1` (`SART_LOAD`) spins the render thread, the build, the update or the ticks by a set time
  and judges each point's frame rate against what its measured costs allow (no 60 fps locks) and its ticks' lateness.
  Render 0/4/8/10 ms by build 0/2 ms: all 8 points within 93-100 % of their bound. At render 8 and 10 with build 2, 14
  and 22 % of ticks are over 1 ms late: a build (3.6 ms) and a tick (1 ms) together take longer than a 240 Hz tick
  period, so one thread cannot avoid it. The sweep marks those points "limit". The cost is input latency (up to 9 ms),
  not smoothness: every tick due runs before a build, and the frame is blended to its build's time. A separate
  simulation thread would remove it; not done.

## Plan C fixes found in testing

- **Test races lost the car at transforms** (any rate; seen at Samba Studios' water gates). A test run's race is all
  AI, and for an all-AI race the original skips the camera blend in `RacerTransformService::SwitchOverPhysics` (it
  leaves the camera to the manual camera), so the chase camera stayed on the car body left behind while the boat
  sailed on. Test races (`SartTestHooks::AutoRace`) now blend the camera as a player's race does; races with a human
  driver were never affected. The self-test `# feel` line ends with the first car's camera (`cam:` drive mode,
  camera type, previous type, blend left, armed, state, camera to car m, camera moved m).
- **Cars stood still above 60 Hz** (every car, AI included, from the tick groups commit on). The race sets a car's
  integration substeps to `stepLength / (1/60)` (`Racer.cpp`, as in the original), which is 0 for a 1/120 or 1/240
  step, so `SlPhysicsManager::DoTimeStep` never integrated the cars (no controls, no gravity, speed 0). At least one
  substep now (1 at 60 Hz, unchanged). `run_game_tests.ps1` now checks that the cars race (`cars racing`, from the
  `# feel` lines), so a stall fails every racing mode.
- **Crash on a freed scene node** (uncapped and Plan A, 45-58 s into a race: a virtual call through a node whose memory
  was reused). The limbo (`SeApp::m_limbo`, which frees released nodes a few passes later) advanced on every
  `ExecuteTick` pass, render-only frames included, so a node could be freed before the window manager's next update
  cleaned its scene graph cache line. It now advances once per manager update, as it did capped.
- **Quicker starts at 240 Hz** (unboosted cars about 20 % faster 1 s after the start, lap times about 1.6 % longer
  over a long race). Two per-step "deadbeat" limits were left for a tick:
  - traction control (`CarDriveDifferential::GetMaxEngineTorqueForTCS`): the torque that brings the wheel to its
    aid speed in one step. At 60 Hz the wheel spins up, the control cuts the throttle hard, and they oscillate;
    recomputed every 1/240 s it held the wheel smoothly at the limit, so more grip. Dividing by a whole 60 Hz step
    over-corrected (a lag: starts about 30 % slower). It then used the time left in the current 60 Hz tick, and since
    2026-12-30 goes to the limit at 160 a second (see The traction control by the time).
  - the tyre force stability limit (`CarWheel::CalcForceStability`): the force that stops the slip in one step, 4
    times higher at 240 Hz; now the 60 Hz step's force (a small effect).
  Speeds 1 s and 1.5 s after the start now match 60 Hz within the run-to-run spread (unboosted 8.1 / 8.1, boosted
  19.6 / 20.3 at 1 s), at 120 Hz as well.
- **Catching up**: the tick-group loop now runs up to 4 60 Hz ticks in a long frame (their ticks with them),
  as capped mode runs several steps, instead of slowing the game down below 60 fps. The `# fast` line's 10th field
  counts the extra 60 Hz ticks.

Feel comparison after these fixes (`tests\feel_compare.ps1`, races 0,0 / 1,2 / 3,1, 150 s, 2 runs each, 240 Hz
against 60 Hz): lap time +0.74 % (was +1.60 %), race distance -0.60 % (was -0.96 %), speed -1.06 %. Per run the
lap time differs by -1.1 to +3.3 %; two 60 Hz runs of the same race differ by up to 1.5 %, so the remaining
difference is within about one standard error. Race 0,0 was slower at 240 Hz in both runs (+3.3 %, +1.5 %) and is
the one to look at if a difference shows in play.

With slow first (below) the same comparison gives lap time +0.41 %, race distance -0.38 %, speed -0.99 % (per run
lap time +0.26 to +1.80 %), within the 0.5 % aim for the lap time.

- **Test events with a human car**: party play and World Tour events put a pad-0 human car in the race, which the
  auto race does not drive, so it stopped after the start (and non-race events had no car racing). The auto race
  now turns on the game's own takeover (`GameManager::m_takeover`, a kiosk feature): an idle human car is handed
  to the AI after 5 seconds.
- **Fitting frames between ticks** (tick groups): a render-only frame, or the
  60 Hz tick's frame when it is not yet required, is built only if its smoothed cost (build, and the synchronised
  update for a 60 Hz frame) ends no more than 0.8 ms past the next tick's due time; otherwise it waits for that
  tick. On light-GPU tracks frame builds had been pushing ticks 1-2 ms late (92-96 % on time; now 99.7-100 %). Cost:
  fewer frames in the 60 Hz mode on render-heavy tracks (classic_c at 640x360, cap 144: 108-123 fps against
  137-139 without it), since a frame waits for a tick instead of delaying it.
- **Trail heads ahead of the tick**: with the tick groups the frame can be past the 60 Hz tick the trails were
  built at (`g_renderAhead`); the vapour trail and slipstream heads then moved on along their first segment (no longer:
  the trails are laid at every tick, so a frame is never past them).
  The vapour head keeps the newest point's fade (blending it toward the next point's made the head brighter the
  further it was pulled back: flicker with the frame type).

## Plan C GPU isolation (phase 5)

- Frames are built only when the render thread is free (paced ticks, above); the tone map's readback no longer
  drains the GPU.
- The render command ring never filled in testing: `# fast` fields 5-6 count the game thread's waits on a full
  ring (`SlRenderer::TaskQueueAlloc`) and `run_game_tests.ps1` checks them (`render ring waits`, 0 in every run).
- **Slow first** (rates above 60): the 60 Hz tick (pre-update, its last step, the
  update) runs at the first tick of the 60 Hz period, and the next tick's other steps run after it, ahead of its
  pre-update. The 60 Hz tick's frame, which the next pre-update must follow (the particle handshake), may then wait
  for the render thread for three ticks while they run on time, instead of holding them up at once. The
  physics still sees each update's controls for one 60 Hz tick's steps; the pad is read one tick before the
  update instead of four (12.5 ms less input latency at 240 Hz). At 60 Hz nothing changes. `# fast` fields 13-15:
  60 Hz ticks held for the last tick's frame, the time waited, the longest synchronised update.
- Limit: when building and drawing a 60 Hz tick's frame takes longer than a 60 Hz tick (here: render 13-15 ms plus
  build 2 ms in the heaviest scenes at 1280x720), the frames fall behind and the next 60 Hz tick waits for one; the
  ticks due meanwhile run late, then back to back (game speed kept). Skipping such a frame would need the particle
  handshake reworked: the synchronised update ticks the particles once per rendered 60 Hz frame and waits for the
  render thread to finish reading them (`SeParticleManager::OnSynchronisedUpdate`, `g_SeParticleManager_RenderingDone`).

| AI race 1,2 at 1280x720, 240 Hz | ticks within 1 ms |
|---|---|
| seconds where a frame took over 16.7 ms to render | 54 % (slow first off), 71-100 % (on); varies with the GPU's other load |
| other seconds | 99.5-99.9 % |

## Plan C campaign (done)

`tests\run_campaign.ps1` on build dfc503d ran 70 cases, each in `sim240_144` and `uncapped144`, with 25 s of
racing and a frame burst at 8 s:

- 40 Grand Prix races: all 20 tracks and their mirrors.
- 10 Party Play events: Single Race, Boost Race, Battle Race, Capture the Chao and Battle Arena.
- 20 World Tour events: Single Race, Boost Race, Boost Challenge, Ring Race, Drift Challenge, Overtake, Pursuit,
  Versus, Battle Race and Hot Lap.

 No case hung or crashed, every race was reached and every case quit cleanly.

The first pass judged 29 of 70 cases as passing. Two harness changes followed, and 4 reruns (pp 126, wt 11,
gp 4,0, gp 6,2) all pass. After re-judging the saved logs and bursts, about **51 of 70** pass. The rest:

- **Cars racing (12 cases, harness).** The auto race hands the idle human car to the AI through the game's takeover.
  In the arenas (Capture the Chao, Battle Arena) the AI parks it, as the original does. In Versus the game type
  keeps it, and the extra cars are parked off the grid. The campaign now shows this check for those modes
  (`-CarsCheck show`) instead of judging it.
- **Tick pacing (19 cases, harness).** Every late second coincided with a render-bound second: a frame took over
  16.7 ms on the render thread or GPU (shinobi mirrored ran at 36 fps for a second, with 28 ms frames), or
  rendering averaged three quarters of a tick. The 60 Hz group then waits for its frame. This is the hitch plan C's
  target leaves out. The check now leaves those seconds out and also reports the share over all ticks. Two
  case-modes stay under 99%: afterburner mirrored uncapped144 (98.9%) and monkeyball mirrored sim240_144 (97.9%,
  with a 283 ms render-bound stall during its burst).
- **Burst flicker (17 cases).** Flicker is 0.2–1.0% in most of these and 1.6–2.8% at most. It comes from:
  - Trail and wake heads, and particle bursts (NiGHTS, Sky Sanctuary, afterburner rings, monkeyball boat wakes).
  - The goldenaxe explosion flash: 1–5 levels dimmer on render-only frames. Its cause is not found yet; a
    candidate is particles born after the drawn time sitting on the emitter on tick frames.
  - The strobing of fine, fast texture near the camera: wt 32 BoostRace skiesofarcadia (2.8%) and panzerdragoon's
    cobbles. Its signs mix block to block, and stutter there is 0.0%.

  The analyser now counts a block only when a neighbour flickers with the same sign. This cut the failing
  case-modes from 36 to 23, and the negative tests still fail (noblend144 94–99% stutter, noparticleblend144
  0.9–1.1% flicker).
- **Burst stutter (2 cases).** gp 0,2 afterburner 2.6% and gp 8,1 goldenaxe mirrored 2.4% (uncapped144), against a
  2% limit.

The final campaign (`-NoMirror`, 50 cases, both modes, after the review fixes and the HUD draw fix) passed 33 of 50,
against 26 before. No case hung or crashed. The Versus ELIMINATED screen (wt 13, 27-45 % stutter before) passes.
Each failing burst was looked at:

- Flicker of 0.1-1.3 % in the classes above (trail heads, particle bursts, fine texture near the camera).
- Starlight Carnival (gp 1,1 and wt 16, uncapped144: 8.6 % and 14.9 % flicker over the road). The road's mean
  brightness moves smoothly, and the change from frame to frame follows the frame's length with no tick pattern.
  The lit tiles of the road pattern move under the camera, and the blocks' signs mix. This is a false positive of
  the analyser.
- Casino Park (gp 4,2: 3.8 % and 7.5 % stutter, 2.6 % in campaign 2). The camera passes just over a rail, which
  sweeps across the bottom of the screen in a few frames. This is continuous motion of geometry near the camera.

## Samba Studios profile (simrate 240, maxfps 0, S class)

Two minutes of racing in a window at each size (racing frames, ms; fps per second):

| | 640x360 | 1024x576 | 1366x768 |
|---|---|---|---|
| fps avg (min-max) | 87 (35-229) | 102 (54-194) | 76 (29-172) |
| main avg / p99 | 3.7 / 21.8 | 3.2 / 8.6 | 3.9 / 21.7 |
| update avg / p99 | 0.7 / 2.4 | 0.7 / 2.7 | 0.9 / 3.2 |
| render thread CPU avg / p99 | 7.6 / 27.0 | 6.5 / 16.1 | 8.8 / 27.6 |
| GPU avg / p99 | 5.8 / 24.7 | 5.2 / 12.9 | 7.9 / 26.8 |

The render thread's CPU work (D3D9 submission) sets the frame rate, and it follows what is on screen, not the
pixel count. The slow seconds (20-40 ms frames) fall at the same places on the lap at every size, and the 1024x576
run, where the player led most of the race with few cars in view, had almost none. In the slow seconds the GPU time
matches the render thread's time, so the GPU waits on submission. The simulation keeps real time throughout (60
steps and 1.0 s of sim time every second); `updates at 60 Hz` fails only because it counts frames, and those
seconds draw fewer than 60. Test races are S class (difficulty 3) since this profile; earlier results were B.

## Render thread submission cost

Benchmark: Samba Studios at 1366x768 with seed 12345 (`SART_SEED`). The first car runs from 700 m, the straight
before the first transform ring, to its second transform, the ring at the end of the first water section
(`SART_BENCH="700,t2"`; race distance and transform count come from `RaceHandler`). The self-test quits as soon as
the window has passed. `tests\render_bench.ps1 -Runs 3 -Label <name> [-Probe]` averages the `bench=1` frames of
each run into `build\tests\bench\<name>.txt`. `-Probe` adds a run 0 with `SART_RENDER_PROBE` (D3D9 call
counts, redundant calls, time per call, SetRenderState callers and stack samples of the render thread), which
`tests\render_probe.py` names from the map file. The probe file is written when the game closes.

| | render thread CPU ms | GPU ms | fps |
|---|---|---|---|
| original code (window 700-1250 m) | 12.90 | 9.17 | 221 |
| morph targets into scratch memory (700-1250 m) | 8.60 | 8.01 | 286 |
| morph scratch (700 m to t2) | 8.89 | 8.23 | 290 |
| + skinning on 3 worker threads (700 m to t2) | 6.96 | 7.10 | 297 |

- Morph targets were applied to the locked dynamic vertex buffer, which is write-combined memory, and the skin
  pass read them back from it. They now go into cached scratch memory and are skinned or copied from there.
- Plan C blends bone poses on every drawn frame, so every skinned mesh changes every frame. A cache of skinned
  results was tried and reused under 1% of meshes, so it was removed.
- Skinned batches are split into 512-vertex chunks across `SART_SKINTHREADS` worker threads (default 3, 0 = off)
  and the render thread. The scalar remainder stays on the render thread, as in the original.
  `SART_SKINCHECK=1` redoes each mesh on one thread and logs `# skincheck <checked> <differed>`. The last run was
  10524 checked, 0 differed.
- About 15k `SetRenderState` calls a frame remain. All of them change a value: states toggle from draw to draw
  across the low, mid and high frequency blocks. The redundant `SetIndices`, `SetVertexDeclaration` and shader
  constant calls are cheap next to the driver's time.

## Ambient occlusion

- With motion blur off the occlusion was left unblurred, its 3x3 noise showing as a checkerboard: the original
  gives the SSAO blur the motion blur setting. The blur now goes with the ambient occlusion setting.
- `ambientocclusion` in `<graphics>` (`SART_AMBIENTOCCLUSION`): 0 off; 1 the original (half size, 3x3 box blur,
  upscaled bilinearly; the original's launcher writes 0 or 1); 2 makes the occlusion at full size and blurs the 3x3 the noise repeats over, each
  texel weighed by how near its linear depth is to the centre's, so it does not bleed across edges (runtime
  compiled vs_3_0/ps_3_0; the box blur if they cannot be made). On the render benchmark quality 1 costs about
  0.5 ms of GPU time a frame over 1 (6.74 to 7.22 ms, 308 to 302 fps).
- `ambientocclusion` 3, the default (`SlSceneSSAOTask::s_quality` 2), is ground truth ambient occlusion (Jimenez et al. 2016): 3 slices
  a pixel, 3 depths each way, over 2.5 world units (at most 12% of the screen's height), turned from pixel to pixel over
  4x4 and blurred by depth over 5x5. It falls back to the original's occlusion if its program can't be made.
- `SART_MOTIONBLUR` overrides `motionblur`. `SART_SSAODUMP=<folder>` saves the occlusion of every 600th frame
  (four times) raw, with the box blur and with the depth-aware blur, all from the same frame.

## Detail settings

All the graphics settings are in `<graphics>`. The original's `<setup>` and `<options>` are still read, any of the settings
in either, and `<graphics>` wins (`PcGameSettings::ReadXml`).

The original reads `waterlevel` and `texturelevel` but uses neither; here they work, and `texturefilter` is new. Each is
overridden by `SART_WATERLEVEL`, `SART_TEXTURELEVEL` and `SART_TEXTUREFILTER`.

- `waterlevel` 2 the original's water grid; 1 and 0 take one and two levels off its finest level near
  the camera (`Water13Renderable_Platform::s_maxLodDrop`); 3 (the default) adds one, with four times the vertex and index buffers, and a
  view too large for them goes without it. In the first Samba Studios water section the vertices a
  water batch fills fall from about 2800 to 670 at 0.
- `texturelevel` 2 (the default) every mip level; 1 and 0 leave out the largest one and two levels of mip-mapped 2D
  textures from files (half and quarter size, `g_SlTexture_Platform_skipMips`), down to no less than 32 texels on the
  shorter side. Lookup tables (under 32 on a side, such as the 256x1 colour grading) and cube and volume textures
  are left whole. At 0 the start line's floor is visibly softer; on the benchmark the frame time is within noise.
- `texturefilter` 4 (the default) at least 16x; 0 the original's: each material's own filtering; steps 1 to 4 give at
  least 2x, 4x, 8x and 16x anisotropic filtering to those same textures wherever their sampler filters linearly (limited
  to what the device can do). Within noise on the benchmark at 4x and 16x.
- `modellevel`: in the original 0 loads the split screen track files (`_ss`) even for one player and 1
  and 2 are the same (the full track; the lone local player's car from `localcharacters\`, every other car, and every
  car in split screen, from `characters\`). Here 2 loads the full track in split screen too and every
  car's `localcharacters\` model (`GameDataLoader::ms_bestModels`); 1 is the original's choice. Samba Studios at
  1280x720, uncapped: the single race 111.3 fps at 1 and 100.9 at 2 (9.5 and 10.5 ms, GPU 6.6 and 7.3 ms, three runs
  each); four player split screen 51.9 and 43.6 fps (19.6 and 23.6 ms, GPU 17.2 and 20.9 ms, two runs each). At the
  240 Hz simulation (default mode): the single race 101.2 and 95.6 fps (GPU 6.8 and 7.3 ms); four player split screen
  (`-Hud -Players 4`) 47.3 and 39.6 fps (GPU 18.2 and 22.2 ms), the update 2.2 and 2.6 ms a frame: the GPU limits it.
  3 (the default) loads the same and draws every model in its most detailed version at any distance
  (`SlModel::CmdSelectLod`), so nothing changes shape or vanishes for being small. It costs no more than runs differ:
  Samba Studios, whole races, Vulkan at 1366x768, GPU 5.5 ms against 5.4 at 2 with one camera and 8.4 against 8.5 in four player split screen.
- `tests\setup_compare.ps1` has variants for each (water1, water0, texture1, texture0, aniso4, aniso16). Its
  `-Capture` (and `run_game_tests.ps1`'s) takes items ending in `m`, a capture when the first car's race distance
  along the navigation lines reaches that many metres, the same place on the track every run (`1260m`: the coin at
  the right-hand bend of Samba Studios' first water section).

## Shadows, water reflections and banding

Not in the original. The smooth filter, the reflections and the dithering are programs compiled at run time; the test
log's `# shaders` line says which were made, and one that can't be made leaves the original's picture.

- `shadowquality` (`SART_SHADOWQUALITY`, `SlScenePSSMTask::s_quality`), each step with the ones before it:
  - 1: the soft shadow filter weighs every shadow texel around the point (5x5, or 7x7 when it is wider)
    instead of a few points turned at random, so there is no grain (`SlScenePSSMMaskTask.cpp`).
    Each texel is compared with the depth the surface has there, from its slope in the depth buffer. With one depth for all
    of them a lit surface at a slant to the light shaded itself, more in a split with larger texels: a circular seam at each
    split's edge, plain on the carrier's deck.
  - 2 (the default): casters are left out only under two texels of a split. The original leaves out those under 3 and 7 units in
    its second and third splits.
- `shadowblur` (`SART_SHADOWBLUR`, `SlScenePSSMMaskTask::s_blur`): 1 to 4 (2 the default) blur a shadow's edge by 0.06, 0.12,
  0.24 or 0.48 units to each side, the same in every split, so there is no step in the softness where two meet. Never by less
  than 1.6 texels, which hides the texels: far away that is what decides, and a higher `shadowlevel` makes it sharper. 0
  doesn't blur at all. (The original blurs by a number of texels for each split, from the track, so the shadows get softer on
  the ground with each split.)
- The last split holds the whole world at every `shadowlevel`, so shadows have no end. The original's does at 0 and 1; from 2 on a
  fourth, in the grid's empty cell, follows the track's three (which reach mostly 320 units). It is one sphere around the
  track's casters (`SlScenePSSMTask::EstimateWorldSphere`), drawn each frame so that what moves far away is where it is. The menus'
  scenes have no such sphere: there the fourth goes on from the third to twice its distance. Materials that read the shadows
  themselves are compiled for three splits, so they get the first, third and fourth.
  Ground and walls reach past the sphere round the casters, and can lie in the shadow of what is in it (a wall of Samba's dark
  studio shone in the sun). So that split is drawn in the whole box of its map, which goes on away from the sun, and not only
  in the sphere (`SlScenePSSMMaskTask::SetWorldBox`). Levels 0 and 1 keep the original's sphere.
  The three that follow the camera reach sqrt(2) times as far with each `shadowlevel` past 2 (1.41, 2, 2.83 and 4 times the
  track's distances at 3 to 6), and each level is sqrt(2) times as sharp as the one before
  (`OnUpdateShadowParams`, SeShadow.cpp). One that
  would be as large as the world is left out with those after it, and the world's takes its place
  (`SlScenePSSMTask::UpdateSplits`): the same shadows, no less sharp, with one or two maps fewer to draw.
- `<raytracing>` in `<graphics>` (`SlRayTracedLighting`; all off by default, 64-bit and Vulkan only). `enabled` 0, the default, turns them all off, whatever they are set to; each level's own default is its highest. Each setting there takes the place of the ones
  beside it in `<graphics>` once the device is known to trace rays (`PcGameSettings_ApplyRayTracing`); else those stay.
  `shadows` (`SART_RAYTRACEDSHADOWS`): the mask of the sun's shadows is traced, one ray a pixel (Vulkan ray query, so AMD, NVIDIA and Intel alike), instead of read from the shadow maps.
  Every shadow caster of the scene is in it (`SlRayTracedLighting.cpp`), wherever it is; skinned and morphed meshes are refitted
  each frame, those of models that stand still out of the camera's view less often the farther away they are (after 0.5 ms for each unit past 20).
  One in view needs it each frame: what is drawn would be behind its own older pose and darken itself. As in the shadow maps only triangles facing the light cast. Textures with holes
  (leaves, fences) are looked up where a ray meets them: the shadow pass's programs tell which texture, coordinates and
  threshold. The edges are soft: the rays give how far away what casts is, and the shadow is blurred on its surface by
  that distance times the sun's size, then smoothed over 4x4 pixels (only in the 8x8 tiles that have light and shadow near enough); no denoiser is needed, as there is no random ray. Cards that a vertex
  program turns to whoever looks (leaves, rings of balls) are kept as three cards across one another, for every kind of ray. Not yet:
  the few plants a vertex program moves with the wind cast their still shape. Known, and the same with the shadow maps and the
  original's filter: the sails of the ships in Samba Studios go dark in patches as they sway, because their lighting doesn't
  follow the cloth's tilt but the shadow they cast on themselves does.
  Water reads the shadow maps in its own programs. With rays it is drawn once more before its own draw, for how far away it is (`WaterReflections::DrawShadows`),
  a ray to the sun is traced from each pixel, each of 4x4 to another point of it, and smoothed over those 4x4. The water's program is changed for one that takes its shadow from there
  (`TakeShadow`: the last choice between the splits, by c190.w, is replaced), and so is that of the boats' trails, which lie on it (`BeginTrail`). On an RTX 3050 at 1280x720 that is 0.1 to 0.8 ms.
  Glass, holograms and particles still read the shadow maps, so those are still drawn, as `shadowlevel` 2 and `shadowquality` 2 would:
  with the maps all lit the water changed a lot (up to a third of the picture in Shinobi's cave), glass and particles not visibly.
  At 3 lamps and spotlights cast shadows too (`BeginLamps`, `DrawLamps`; they cast none in the original). The game draws their light as ever, but to a texture of its own, which is added
  to the scene times the share of their light that nothing keeps away: the lamps that reach each 8x8 tile are sorted out first (up to 175 are in view), then two rays a pixel go to
  them, more often to those that give more light, each to another point of a lamp 0.3 units wide, smoothed over 4x4 pixels. What is within 0.6 units of a lamp is taken for what holds it and
  casts nothing. Reflected and bounced light have those shadows too. On an RTX 3050 at 1280x720 it takes up to 3.4 ms (Curien Mansion) where lamps light much of the picture, else 0.2.
  Pickups, All-Star coins and boost pads and gates only looked as if they shone: with lamp shadows or `globalillumination` on each has a point light
  (`SeLight_AddGlow`: red, gold, magenta), a child of its glow or model, so that it goes out when that is hidden. Without, they have none, as in the original.
  `ambientocclusion` (`SART_RAYTRACEDOCCLUSION`, `SlRayTracedLighting::DrawOcclusion`), with or without the shadows: one, two or four short
  rays a pixel, spread over the hemisphere by the 4x4 pattern of the blur that follows depth. A ray's length is drawn so that as many
  reach a distance as its falloff would count (none beyond 4 units), so the first thing it meets ends it. These rays go through what
  is drawn, not what casts: walls that never see the sun aren't casters, and some models cast by a simpler one. Meshes whose vertex
  program waves them (flags, plants) keep no light away, as they would darken themselves where they are drawn behind the still shape.
  `reflections` (`SART_RAYTRACEDREFLECTIONS`, `SlRayTracedLighting::DrawReflections`): the water's reflected rays (see `reflections` below)
  are drawn to a texture, and one of each 2x2 pixels is traced through what is drawn. What it meets has the scene's own colour
  where the picture shows it; else it is lit as the game lights it: the colour texture and colours of its material (found by the names of
  the program's parameters), the sun with a ray for its shadow, the light from all around, the track's three volumes of
  bounced light, and the lamps whose light comes within 200 units of the camera. The result is softened at that size (`kStep_ReflectionsShown`: 32 points over
  as much of the picture as the screen's reflections take; shown as single texels it was a checkerboard) and drawn over the water, at most 0.4 of its colour; where a ray meets nothing the cube map stays. Transparent things and particles
  are only reflected where they cover something the picture shows. On the integrated Radeon 680M at 1280x720 it takes 0.1 to 1.4 ms of GPU time.
  At 2 everything else that shines reflects too (`DrawShine`). The materials add a picture from a cube map, the same wherever they are, times
  how much they shine. Their programs are changed as they are registered (`SlRayTracedShine.cpp`) to write down the reflected direction, that
  strength and the cube map's colour to a fourth target. Once the scene is lit, a ray for each such pixel finds what is there; the cube map's
  part is taken out, and what the ray met takes the place of up to 0.4 of the surface's own light, as far as the material shines. Added to it instead,
  bright surroundings hid the cars' paint. Where a ray meets nothing it is the sky where the picture shows it, else the light from that direction.
  Metal roads at night get darker, as most of their brightness was the cube map's.
  `globalillumination` (`SART_RAYTRACEDGI`, `SlRayTracedLighting::DrawBounced`) takes the place of the track's three volumes of bounced
  light (`SlGIDeferredShadingTask`). The light around is kept in probes, as in DDGI: on three grids about the camera of 32x16x32, 12, 48
  and 192 units apart. 64 rays a probe find the light that comes to it, lit as for the reflections, and how far it can see, so that light doesn't
  come through walls. The probes are traced again every 0.9, 1.6 and 4 seconds, the nearest
  grid's the most often, and every 0.5 for the first 1.5 (at most 1500 a frame), one with nothing near it every 15 or so, and always with the same rays; what is shown goes
  over to what was traced with a time constant of 0.3 seconds. The probes only see what stays where it is: cars, items and lamps that change
  would make the light around them waver. The fine grid hands over to the coarse one from 90 to 170 units away; nearer, the difference
  between them shows as a shift of the light in passing. The second hands over to the third from 340 to 680 units, where
  the track's volumes took over before: those are half to twice as bright, each track's its own way. They are only used beyond 1370 to 2740 units. The sky's light is found from them too.
  The track's ambient light, the same everywhere, stays: it is next to nothing on most tracks, but all there is in Samba's tunnel, where the
  exposure is already at the track's limit. (Its lamps are small strips that light a few units each: without the ambient light 70 to 90 % of the picture there is black, also with their bounced light.)
  The game's bounced light task has its strengths only where a track has baked volumes, else they are not even initialised (the main menu's islands
  were black in one start in five, 2027-01-01): there they are 1, the volumes' own defaults.
  At 1 the light is worked out for one of each 2x2 pixels, and for the others where none of those around them is of the same surface.
  What each entity of the scene gives the rays is kept (`Kept`): it is gone through again when it moves, for a second after anything about it changed,
  and else every 0.15 seconds or so. That takes the processor about 1.5 ms a view instead of 8 on Samba Studios.
  The first time after a driver or program change the driver takes some seconds to compile the rays' programs; until then the scene is lit the other way.
  DXVK binds its resources the ordinary way while rays are traced (`dxvk.enableDescriptorHeap` and `dxvk.enableDescriptorBuffer` off, `SlDxvk.cpp`): with
  either its image views have no Vulkan handle, and every texture the rays looked up was black on NVIDIA.
  `"# raytracing"` in the self-test log has the counts and the GPU's time for each part. `SART_VIEWS="1.5,4,..."` stops the game
  at those moments of the track's intro and captures each picture without and with ray tracing (`SART_STILLFRAMES`: that many, a tick apart).
  `SART_PATH="100,400,..."` stops it before the race instead and moves the camera along the racing line at 83 units a second, the top
  speed of a plane; `SART_PATHFRAMES` pictures (40) are captured from each of those distances on, first without ray tracing, then with it
  (`SART_PATHRAYS=1`: only with it; `SART_PATHSTEP=0.02`: that many units a frame while it captures, to see what flickers).
- At every `shadowquality`, two faults of the original are fixed:
  - The blend between two splits started part way to the sides of the picture, a circular seam (Graveyard Gig). The part
    of a split drawn unblended is now a sphere about the split's own centre, from where the blend is measured
    (`SlScenePSSMMaskTask_InnerRadius`).
  - The light's view started a fixed distance from a split's centre (285 units on Temple Trouble), which cut off casters
    nearer the light: the shadow on the lower left lane there was missing in the distance and grew in. It now starts at
    the top of the track's casters (`SlScenePSSMTask::m_reach`), the biases kept the same in world units. No measurable cost.
- `reflections` (`SART_REFLECTIONS`, `WaterReflections.cpp`): the water is drawn again over itself, and a ray
  reflected by its ripples is followed over the screen (32 steps, then 5 halvings). Where it finds nothing the original's
  cube map stays. The ripples are read 3 mip levels smoother than the water's, or fast water turns the picture to specks,
  and a ray that only went behind an edge goes on past it (ended there, it left holes in plants, piers and ships). What is found is kept soft, to suit the painted look of the
  original's water: 12 points along the ray averaged, the colours a little greyer, at most 0.4 of the water's
  colour, fading with the ray's length over the screen. The `seawatersimple` water has no reflections.
  Everything else that shines reflects too, since 2027-01-02 (`SlScreenShine.cpp`): the materials write down what their reflection needs, as for
  the traced `reflections` 2 (`SlRayTracedShine.cpp`), and once the scene is lit that way is followed over the screen, as the water's. What is found is
  softened over 5x5 pixels and shown as the traced is: at most 0.4 of the surface's own light, and the cube map's part taken out. Where nothing is found, near the
  screen's edges and where the ray comes back to the eye, the cube map stays. So metal roads at night get darker here too. Cars show less of it than with rays:
  most of what the back of one reflects is behind the camera. It works on Direct3D 9 and in 32-bit. Direct3D 9 itself refuses programs in which one
  instruction reads two different constants (DXVK doesn't), and then nothing was drawn: the changed programs keep to one, and a program that is refused is made unchanged.
  Cost at 1920x1080 on a GeForce RTX 3050 laptop, switched on and off within one run on Starlight Carnival: 0.5 ms of GPU time a frame, 1.6 ms where the metal road fills the picture.
- The final picture is dithered by less than one step of its 8 bits, and the bloom's textures have 16 bits a colour
  instead of 8. There is no setting; `SART_DITHER=0` is the original's, for comparisons.
- `D3DCompile` can turn a `break` inside a `[loop]` into `break_ne -c.w, -c.w`, which never breaks. The programs avoid
  `break`.

Cost on the benchmark (`setup_compare.ps1`, the single race at 1366x768 on Vulkan, integrated AMD graphics, mean of two
runs, GPU time a frame against 6.30 ms with the original's settings and the dithering): everything on 1.35 ms more (147 fps
down to 125; with the old `shadowquality` 3, gone since, which took 0.7 ms of it). `shadowquality` 1 and 2, `ambientocclusion` 3, `waterlevel` 3, `reflections` and the dithering
are each within the 0.4 ms that runs of one configuration differ by.

The defaults are `shadowlevel` 3 (2048² cascades) and `motionblur` 0. On the same benchmark (the race at 1366x768, mean of
two 45 s runs, alternated, the other settings at their defaults), `shadowlevel` 3 takes 8.5 ms of GPU time a frame against
7.5 ms at level 2 (127 fps down to 112); 4 took 12.8 ms (76 fps).

The shadows without an end and the same blur in every split (2027-01-02, the whole race at 1366x768 on Vulkan, GeForce RTX 3050
laptop, two runs each, alternated, `shadowlevel` and `shadowquality` 2): 5.42 ms of GPU time a frame against 4.72 ms before
(206 fps down to 180).

`tests\setup_compare.ps1` has a variant for each (shadowquality1 and 2, occlusion3, water3, reflections, dither0) and
`allfidelity` for all of them together.

## Two players side by side, and the HUD on narrow screens

Not in the original. `splitscreendirection` in `<settings>` (`SART_SPLITSCREENDIRECTION`, `CameraManager::ms_splitScreen`; 0 the default) set to 1
gives two players a view each of the screen's full height, side by side (`CameraManager::CreateViewports`), instead of one above
the other. With one, three or four players, or with a second screen, it does nothing.

- The two-player HUD scene is laid out for a wide, low view. These views are as wide as one of four players' and twice as tall, so
  they show the four players' scene (`HUDManager::Create`), with its sizes of name tags and texts (`SiffScreenFit::SideBySide`).
- `HUDInstance.cpp`, `PlaceParts`: the parts of the scene's upper edge (position, lap, item, timers, health) go to the top of the
  view and those of its lower edge (minimap, versus gauge, weapon warning) to the bottom (`CObjectEntry::m_anchor`,
  `SiffScreenFit::Place`). The rest stays around the middle: messages, results, and what follows the 3D view, which is placed by
  the whole view. Pictures that cover a view (fades, flashes) still cover all of it.
- The same places serve every screen narrower than 16:9 (16:10, 4:3), for any number of players: the HUD is as wide as the screen
  and its parts are at the screen's edges, no longer at those of a 16:9 area in the middle. The menus stay in that area.
- The camera's vertical angle is the one of any view, so each of the two views shows less to the sides.
- Showing less makes it cheaper: 5.47 ms of GPU time a frame against 6.71 ms one above the other (177 fps and 145; the whole race
  at 1366x768 on Vulkan, GeForce RTX 3050 laptop, two runs each).

## HDR output

Since 2027-01-02, not in the original: `<hdr>` in `<screenmode>` (`enabled`, `peak`, `white`, `hudwhite`; `SART_HDROUTPUT`,
`SART_HDRPEAK`, `SART_HDRWHITE`, `SART_HDRHUDWHITE`), on as shipped. It is HDR10, or scRGB where the screen has only that;
`SART_HDROUTPUT` 2 asks for HDR10 alone and 3 for scRGB alone. It needs the Vulkan renderer and a screen whose HDR is on in
Windows; without them, or when the format is refused, the game draws as without the setting. Files: `SlHdr.h/.cpp`, the curves in
`SlHdrCurve.h` (unit tested), the scene's part in `SlSceneTonalBloomColourGradingTask.cpp`.

- The game draws to a 16 bit floating point picture in place of the back buffer: gamma 2.2, 1 the HUD's white. `SlHdr::Present`
  makes HDR10 or scRGB from it before the present. Screenshots show it with everything above white cut off.
- The scene's last step writes two pictures: the ordinary one, which the anti-aliasing finds its edges in, and the HDR one, which
  it blends. The film curve is the original's up to half of white; from there on a straight line goes on, eased into the screen's
  peak. The colour grading works on the ordinary colour and the gain is put on after it.
- What the HUD adds over the scene stops at its own white, or at the scene where that is brighter (`SlHdr::KeepScene`).
- Floating point targets have no sRGB curve of their own: `SlAntiAliasing` leaves the conversion out when either side is one
  (`IsFloat`), also when HDR is chosen and the screen has none.
- Windows' HDR switched on or off, or the window moved to another screen, is seen within a second (`SlHdr::HasChanged`).

Tests: `SART_HDRTEST=1` runs it all on an ordinary screen, `2` draws each second frame's scene as without HDR, to compare the two.
Looked at this way: races, menus, intro, two and four players, motion blur, each anti-aliasing mode, render scales 60, 80 and 150,
FSR, the teleport, the water splash, resizing, 32-bit. Never seen on an HDR screen yet.
Its cost is within what runs of one configuration differ by (5.06 and 5.51 ms of GPU time a frame, 5.45 and 5.39 without).

## Starting up

`skipintro` in `<settings>` (not in the original) set to 1 starts without the logo and attract movies and without the
five second minimum on the loading screen, as test runs do (`SART_SKIPINTRO`); 0, the default, plays them
(`cStartup::ms_skipIntro`). Checked through `SART_SETTINGS`: at 1 the main menu is up 4.6 s after the start; at 0 the
game is still in the startup movies.

At 0 a press of Start or Accept, or a click, skips one part of the intro, at any moment (`cStartup::LookForPress`): the three
logos (one movie), the licence screen, which stays until the game has loaded, and the attract movie. So three presses lead to
the title screen. The original takes a press only in the attract movie, after five seconds of it.
`SART_INTROPRESS=<seconds>,<seconds>,...` makes the presses in a test run.

## Review of the branch against master (fixes)

A critical review of `master...uncapped-framerate` found these, now fixed:

- HUD (SumoTool) frame slots kept a pointer to an object past a scene unload; a slot now checks its object is still
  the one its hash names before writing (`ST_EmSumoToolNode.cpp`).
- Track shader racer glow (Starlight Carnival): guard for a car without a physics body (`Track::FramePositions`).
- Lights: a stationary light's data (colour, range: pulsing lights) now blends too; a second send in one tick keeps
  the previous tick as the blend's start; a light snapped with its window (respots, cuts) is not blended across the
  cut (`SeLight_SnapInterpolationKey`, called from `SeWindowManager_SnapTree`).
- The windows' shown-time table replaces its least recently set entry when full (it kept the first eight).
- Full screen refresh: the rate asked for is used only when the adapter offers it at that size, else the fastest
  offered up to the desktop's, else the driver's default (`SlDisplay_Platform_FullScreenRefresh`).
- Slow first (rates over 60): steps run ahead of a 60 Hz tick but owed by none are carried to the next tick (at
  most four ticks' worth) instead of being lost; the next tick's steps are not opened when the clock stands
  (paused, a stepped frame of 0) or in single-step mode, where they ran twice.
- Tyre marks under 60 fps: the tip is not added when the open delta's two vertices are both taken (it wrote over
  the second accepted point).
- Water fill speeds: a renderable's entry is freed when it is unregistered (the 64-entry table filled across races).
- The self-test log's `feel` line is built only when the log is written, with null checks on the physics body;
  `SART_RESPOT` checks the body too.
- Particle collision: the 1/120 s minimum look-ahead (the original's, never met by its 60 Hz steps) applies only to
  a stopped clock, so short frame steps bounce at their own move.
- A particle emitter with no step just before (a system starting, or left alone a while) starts its path at its
  place, rather than a whole tick's path over one short frame step.
- The original present limiter (and the precise limiter that replaced it) are gone: the main thread builds frames on
  the cap's schedule. A minimized window is held to 60 frames a second. An unknown `SART_SIMRATE` keeps 240 Hz.
  A frame cap under 60 was held at 60 (`maxfps`, `SART_FRAMECAP`) until 2026-12-23; any cap is now kept, and a frame
  may then follow several 60 Hz updates, as on a slow graphics card.
- HUD (SumoTool) drawing at the frame's time reached only the HUD node's own scenes. The views' HUD lists
  (`HUD::DisplayListNode`: the race HUD, the result and ELIMINATED overlays), the front end's render lists
  (`SumoToolRenderNode`) and the Versus overlay now draw between `SumoToolFrame_BeginDraw` and `EndDraw` too
  (since 2026-12-30 for the mouse cursor alone). The Versus ELIMINATED screen's character art swiped in a step a tick (30 % of the
  screen stuttering in the campaign); it is now smooth.
- HUD values the game sets as a held key frame each tick (`SetObjectKeyframeByHash`: the Versus bar's markers, the
  lap bar's fill, the battle / timer bar) stepped a tick at a time. `SumoToolFrame_TrackHeld` marked them (removed 2026-12-30: the HUD updates at each frame); the draw
  moved a held frame on by its last tick's change times the frame's offset (not a jump over 8 frames, nor a new or
  stale one).
- Tests: `run_campaign.ps1` shows (does not judge) the cars check in the World Tour challenges, where the AI driving
  the player's car fails the challenge; `run_game_tests.ps1` expects 54-61.8 fps for a cap of 60 or less, and judges
  tick pacing over all ticks when every second reads as render-bound (the 60 fps floor waits out each tick).

Left as they are (low): an entity shown again after a long gap blends from its old place for one tick; screen splash
spawn rates ignore time scaling as in the original; the car lights' level and the tank tracks' scroll are set by a
render task at every tick (frames between keep the light's last level; the scroll is moved on to the frame's time).

## Next

- Find the per-tick input behind the residual explosion flicker and the monkeyball water distortion.
- White deck markings near the camera on Race "0,2" vanish for one display frame now and then, cut off along a
  straight edge, as if one deck triangle were drawn over them (seen at 180 Hz; not new with the 60 Hz gates' move: a
  build from before 0d4de10 does it too). The cause is not confirmed, nor whether the original does it.
- The jets' afterburner flames at the start of Race "0,2" strobe between white and pink from one display frame to the
  next (`-Hud -Capture "9.5,9.93,10.4" -Seconds 32`: 0.2-4.3 % flicker, at rate 60 as well as 240). Particles, not the
  material time (holding it changed nothing). The colour repeats 60 times a second, probably the flames' spawn rate:
  at 60 frames a second every frame sees the same point of the cycle, at 120 it alternates. A fix would fade a
  particle in over its first 60 Hz tick and out over its last.
  - Golden Axe's start (`-Race "3,1" -Capture "5,6,7,8,9,10,11,12"`, uncapped144) shows 0.5-2.8 % flicker in
    about half the runs, on the liquid just ahead of a nearby boat's bow: a soft glow that brightens with the time
    since the tick (render-only or not) and drops at the tick. Hiding all particles clears it; hiding the bow spray
    (`EmDefVParticleSystem_Spray02`) clears it too. Not the cause: motion blur (off in the tests), the spray's
    simulation (its count, alpha, size and mean position change smoothly each frame), its drawn matrix (blended
    each frame), its spawn accumulator (`EmitterEnable` only sets `m_bOn`). Left to check: the soft particle
    depth fade against the water surface, and the draw order of the overlapping spray, exhaust and foam.
- Track select, default mode (about 380 fps): after an island has slid in, its rock steps with the tick at rest (in
  the captures' tick frames the rock changes about 2.5 times as much as in the render-only ones; the buildings blend
  evenly). An island that has not slid does not, and it is the same without the kept blend history. Not seen at 144 or 240.

## Tests

`tests\run_tests.bat` builds `tests\uncapped` with Visual Studio 2026's compiler and runs it (exit code 0 when all pass).

`tests\run_game_tests.ps1 -Modes "uncapped,uncapped144,uncapped240,respot144" -Capture "4,8,12"` runs the
game into an AI race in each mode and checks the log and captured frame bursts (`tests\analyse_frames.ps1`:
stutter, frozen frames, jumps, lag, pacing, flicker). `respot144` respots the player twice (`SART_RESPOT`) and
checks the snaps (one clean cut, no slide, no frozen frame except the cut held until the next tick). The `uncapped*`
modes and `respot144` run the default 240 Hz under their frame caps; `sim60_144`, `sim120`, `sim180` and `sim300`
run other rates, and `default` runs the shipped defaults. `sim60_144` (one tick to the update: the original's
physics) is the feel test's reference (`tests\feel_compare.ps1` against `uncapped144`). `physicsrate120` sets the rate
from a settings file of its own (`<physicsrate>2</physicsrate>`); every run's report gives the logged rate,
judged where the mode sets one. The 60 Hz comparison modes and switches (`capped`,
`burst*`, `planA*`, `noblend144`, `noparticleblend144`, `sim240nopose` and every `SART_NO...` switch) were removed with
the original loop once the work was complete; the negative tests' saved bursts can still be re-analysed when
`analyse_frames.ps1` changes.

`-Hud` (`SART_AUTOHUD=1`) makes the single race's car 0 a human car with no input, which the game's idle takeover
hands to the AI: the race then has the player's HUD and chase camera, so HUD changes can be checked in the captures.
With the chase camera the foam behind the player's boat is large on screen. Since the boat wake fix, Samba's water
section (`-Capture "1260m,1400m"`) shows 0.3 % flicker in the jets' spray flecks, which differ in every frame; the
crops show no tick / render-only pattern in the jets or the foam.

`-Menu` (`SART_AUTOMENU=1`) goes from the title screen to the main menu instead of a race (no Steam pop-up, save
warning or profile) and presses the keys of a script once the menus have been still for 1.5 s: `-MenuKeys` (`SART_MENUKEYS`;
U D L R A B X Y S LS RS LT RT, W to wait, a count after a key repeats it, the part after `|` loops; the default
`"| R3 L3"` steps the main menu's highlight along and back). Each press is in the report (`menu press`, the time and
the scenes shown). Capture with seconds since the start (`-Race 0 -Menu -Capture "9s,12s"`);
`-MenuKeys "L3 A R3 A W A W | R L"` reaches single race track select and slides the islands both ways every 1.5 s
from about 24.9 s (`-Capture "25.0s,28.0s" -CaptureFrames 150`). `-Cursor` (`SART_TESTCURSOR=1`) moves the mouse cursor round a circle,
three seconds a turn by the wall clock, in place of the real mouse.

Test runs have the downloaded characters and tracks without asking Steam (`SART_DLC=1`, only in a self-test run of up to
600 s), so the random AI field differs from runs before 2026-12-24; `-NoDlc` leaves them out, as the benchmarks do.

The game's random numbers start from `-Seed` (`SART_SEED`, default 12345, or the caller's `SART_SEED`), so every
run has the same AI field; `-Seed 0` picks a new one and the report gives it. `tests\render_bench.ps1` (four-player
split screen at modellevel 2 by default, `-Players 0` for an all-AI race) and `tests\scheduler_sweep.ps1` run through
the harness.

`tests\run_campaign.ps1` starts a race on every Grand Prix track (and its mirror), and events of each Party Play
and World Tour mode (`SART_AUTOEVENT`, from the event list `SART_EVENTLIST` writes), in each mode given
(`-Modes "default,uncapped144"` by default), with frame captures; the summary is `build\tests\campaign\report.txt`.
