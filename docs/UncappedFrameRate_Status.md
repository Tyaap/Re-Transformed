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
| Unit tests | `tests\run_tests.bat` |

## What to expect at this stage

The simulation still runs at 60 Hz and nothing is interpolated yet, so with `uncapped` on the game should
play exactly as before but each 60 Hz state is shown for several display frames (no smoother yet). The
point of this stage is to prove render-only frames are safe. Things to check:

- No hang on load, in menus, at race start, pausing, or quitting (the particle hand-shake is the risk).
- Particles (smoke, sparks, boost) draw on every frame, without flicker or garbage.
- HUD, minimap and menus draw on every frame, without flicker.
- Eye adaptation (tunnels, bright skies) takes as long as it did capped.
- Game speed is unchanged: a lap time with `uncapped` 1 matches 0 for the same driving.

## Next

Plan A phases 2-6: interpolation of the world matrices (re-send on render-only frames), the camera,
snaps, spinning parts and skinning. Then the remaining Plan C steps.

## Tests

`tests\run_tests.bat` builds `tests\uncapped` with the VC10 toolchain and runs it (exit code 0 when all pass).
