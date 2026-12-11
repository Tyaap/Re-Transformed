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
| Unit tests | `tests\run_tests.bat` |

## What to expect at this stage

The simulation still runs at 60 Hz. With `uncapped` on, entity nodes that moved (cars, items, animated scenery)
and the camera are drawn between the last two ticks, so motion should look smooth at high refresh rates.
The picture is up to one tick (16.7 ms, 8 ms on average) behind the newest tick. Things to check:

- No hang on load, in menus, at race start, pausing, or quitting (the particle hand-shake is the risk).
- Cars and the camera move smoothly at 120/144/240 Hz; nothing jitters against the car it is attached to.
- Respots, transforms (car/boat/plane) and camera cuts: a one-tick slide is a missed snap (only moves over
  10 m or 90 degrees snap automatically so far).
- Still at 60 Hz, as expected for now: particles, lights, decals, lens flares, vapour trails, skinned
  drivers relative to their car, wheels at speed may look odd (spinning parts are not handled yet), HUD.
- Particles, HUD, minimap and menus draw on every frame, without flicker.
- Eye adaptation takes as long as it did capped; game speed and lap times are unchanged.

## Next

Plan A phases 4-6: explicit snaps (respot, morph, weapon teleports, camera cuts), spinning parts and skinning;
the vapour trail head and the Wwise listener on the blended camera. Then the remaining Plan C steps.

## Tests

`tests\run_tests.bat` builds `tests\uncapped` with the VC10 toolchain and runs it (exit code 0 when all pass).
