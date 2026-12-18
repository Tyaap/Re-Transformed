# Re-Transformed

Unofficial C++ source code of *Transformed* for PC (Steam).
All code was rebuilt using the bytes of the original executable file.
Includes the Visual Studio solution (Visual Studio 2026) and the scripts to set up the SDKs and build.

For setup and build instructions, see [BUILDING.md](BUILDING.md).
This repository contains no game files or assets.
To run the built executable you will need your own copy of *Transformed* for PC (Steam).

| Path | What |
|---|---|
| `recon\` | The source: `ATG\SumoEngine`, `ATG\SumoLibraries` (the engine libraries), `Libraries\` (the game libraries), `Game\` (the game, its MSBuild project in `Game\Build`), `ExternalLibraries\` (CRI, zlib project, SMAA) |
| `setup.bat`, `tools\setup.ps1` | Downloads and unpacks the public SDKs into `toolchains\` |
| `build.bat` | Builds the game from the command line with Visual Studio 2026's MSBuild |
| `SART.slnx`, `recon\Sart.Cpp.props` | Visual Studio solution: the game and each library as a project, with their shared compiler settings |

## Source statistics

| Area | MSBuild projects | Source files | Headers | Functions | Code lines |
|---|--:|--:|--:|--:|--:|
| Engine (`ATG\SumoEngine`) | 13 | 149 | 197 | 3,156 | 50,394 |
| Engine libraries (`ATG\SumoLibraries`) | 19 | 271 | 409 | 3,390 | 103,158 |
| Game libraries (`Libraries\`) | 13 | 697 | 1,126 | 12,268 | 323,364 |
| Game (`Game\`) | 1 | 138 | 4 | 34 | 1,980 |
| External libraries (`ExternalLibraries\`) | 3 | 81 | 28 | 950 | 32,876 |
| Tools (`Tools\`) | 0 | 1 | 5 | 19 | 232 |
| **Total** | **49** | **1,337** | **1,769** | **19,817** | **512,004** |

## Enhancements over the original

- **Uncapped frame rate.** No more 60 fps lock. Set an optional limit with `maxfps`.
- **Any refresh rate.** Full screen uses the desktop's refresh rate. `vsync` is now in `<screenmode>`.
- **Smooth motion.** Everything on screen moves smoothly at any frame rate, including cars, cameras, particles, water, boat wakes and shadows, the mini map, the HUD and menus.
- **Faster ticks.** The whole game updates 240 times a second by default (`physicsrate`, 60 to 480 Hz), including physics, controls, the AI, weapons, cameras and the race. Input is read at every tick, so handling and controls feel the same at any frame rate. Timings tuned for 60 Hz are converted, and the few parts that need 60 Hz still run at 60 Hz, so races play as before.
- **Pipelined frames.** The game prepares the next frame while the last one is drawn. In the benchmark race, four-player split screen went from 60 to 85 fps and single player from 117 to 148 fps.
- **Faster rendering.** Skinning runs on worker threads.
- **Vulkan renderer.** By default the game runs on Vulkan through the built-in [DXVK](https://github.com/doitsujin/dxvk), falling back to Direct3D 9 if needed. It's tuned for this game: in the benchmark race on integrated AMD graphics it averaged 114 fps, against 98 on Direct3D 9. `resizablebar` uses cached memory for the car meshes.
- **Better shadows.** Soft shadows are smooth instead of grainy, small things keep their shadows, and shadows reach twice as far in single player (`shadowquality`). Shadow levels 3 to 6 add larger shadow maps, up to the most the graphics card can hold.
- **Water reflections.** Most water reflects the scenery and racers around it, not just a fixed picture of the sky.
- **Better ambient occlusion.** Full size, more accurate and with a wider reach. `ambientocclusion` 2 is a simpler full-size mode.
- **No colour banding.** Skies and glows fade smoothly instead of in visible steps.
- **Better anti-aliasing.** [SMAA](https://github.com/iryoku/smaa) is the default instead of the original's FXAA. `antialias` also adds a sharper FXAA, CMAA and supersampling.
- **Detail settings that work.** `waterlevel` and `texturelevel` were ignored by the original and now work. By default the water's mesh is finer than the original's.
- **New detail settings.** `texturefilter` adds anisotropic filtering up to 16×. `modellevel` 2 uses every car's detailed model and the full track in split screen.
- **Any screen shape.** The HUD, menus and movies fit 4:3, 16:10, ultrawide and other screens without being cut off or stretched, in split screen too. Wider screens show more of the track at the sides, and narrower ones show more above and below.
- **Sharp on scaled desktops.** Windows no longer stretches the game. A window's size is now in real pixels, so it can look smaller than before.
- **Original bugs fixed.** The 60 fps cap running at about 55, stunt inputs getting stuck, lens flares changing with resolution and missing the sun, checkerboard ambient occlusion with motion blur off, and wrong shadows in the split-screen countdown.
- **Skip the intro.** `skipintro` skips the logo and attract movies.
- **Up-to-date build.** Builds with Visual Studio 2026 and the Windows SDK alone, without the old DirectX SDK. zlib is updated to 1.3.1. Needs Windows 10 or 11.
- **Automated tests.** Unit tests (`tests\run_tests.bat`) and game test runs (`tests\run_game_tests.ps1`) check frame pacing, flicker, game speed, the HUD and menu input in real races and menus. `tests\scheduler_sweep.ps1` tests the game loop under heavy load. Tests never touch your Steam save.

## Settings

The game reads `Documents\SART\settings.xml`, the same file as the original game.
[docs/settings.xml](docs/settings.xml) is an example with every setting at its default, except that it uses a desktop-sized window at 1920×1080.
Any setting that is left out keeps its default.
Settings marked **new** are not in the original game, and **changed** means the setting works differently from the original.

### `<settings>`

| Setting | Values | Default |
|---|---|---|
| `language` | 0 English, 1 French, 2 German, 3 Italian, 4 Spanish | the system's language |
| `skipintro` | **new.** 1 starts without the logo and attract movies | 0 |
| `physicsrate` | **new.** Game ticks for each of the original's 60 Hz updates, 1 to 8. 1 is the original's 60 Hz and 4 is 240 Hz. Each tick runs the whole update: physics, controls, the AI and the race | 4 |

### `<device>`

| Setting | Values | Default |
|---|---|---|
| `guid` | The display adapter's GUID | the default adapter |

### `<screenmode>`

| Setting | Values | Default |
|---|---|---|
| `width`, `height` | The resolution. **Changed:** 0, or left out, uses the desktop's current resolution in full screen and 1920×1080 in a window (the original's default was 1280×720). A desktop-sized window (`fullscreen` 2) ignores these | 0 |
| `bpp` | Colour depth | 32 |
| `refresh` | **changed.** The full-screen refresh rate in Hz. 0 uses the desktop's rate (the original always ran at 60) | 0 |
| `fullscreen` | 0 windowed, 1 exclusive full screen, 2 desktop-sized window | full screen |
| `maxfps` | **new.** The most frames a second. 0 means no limit except vsync, and values under 60 count as 60 | 0 |
| `vsync` | 0 off, 1 on. The original read this from `<options>`, which still works, but `<screenmode>` wins | 1 |
| `vulkan` | **new.** The renderer: 0 Direct3D 9 (the original's), 1 Vulkan through DXVK, which is built into the game. If Vulkan can't be used, the game falls back to Direct3D 9 | 1 |
| `resizablebar` | **new.** For the Vulkan renderer: 1 keeps the buffers the game rewrites every frame in cached memory, as DXVK's own profile for this game does for graphics cards with Resizable BAR. 0 uses DXVK's usual write-combined memory, which is much faster on integrated graphics. Untested on discrete cards, so try both there | 0 |

### `<graphics>`

**New.** The original keeps these in `<setup>` and `<options>`. Both still work, but `<graphics>` wins.

| Setting | Values | Default |
|---|---|---|
| `waterlevel` | **changed.** Water mesh detail: 2 full (the original's), 1 and 0 one and two levels coarser, 3 one level finer. The original ignored this setting | 3 |
| `texturelevel` | **changed.** Texture size: 2 full (the original's), 1 half, 0 quarter. The original ignored this setting | 2 |
| `modellevel` | 0 uses the split screen track models everywhere. 1 is the original's choice of models. **Changed:** 2 also uses the full track in split screen and every car's detailed model | 2 |
| `shadowlevel` | 0 low, 1 medium, 2 high (the original's levels). **New:** 3 to 6 are level 2 with a shadow map twice as large at each step. Shadows use 3 cascades (4 with `shadowquality` 3), each 1024² at level 2, 2048² at 3, 4096² at 4 and 8192² at 5. Level 6 asks for 16384² but is reduced, like any level, to what the graphics card and its memory can hold (8192² on a card whose largest texture is 16384). **Changed:** 3 by default | 3 |
| `shadowquality` | **new.** 0 is the original's. 1 smooths soft shadows without grain. 2 also keeps the shadows of small things, which the original drops away from the camera. 3 also adds a fourth cascade, which makes shadows reach twice as far (one player, from `shadowlevel` 2) | 3 |
| `texturefilter` | **new.** Anisotropic filtering: 0 as each material asks (the original's), 1 to 4 at least 2×, 4×, 8× and 16× | 4 |
| `ambientocclusion` | 0 off, 1 on (the original's). **New:** 2 is full size and blurred by depth, and 3 is also more accurate, with a wider reach (GTAO) | 3 |
| `reflections` | **new.** Scenery and racers reflected in the water: 0 off (the original's), 1 on. Only what is on the screen can be reflected, and a few simple ponds have no reflections | 1 |
| `antialias` | Anti-aliasing: 0 off, 1 FXAA (the original's). **New:** 2 to 5, roughly in order of quality. 2 is a sharper FXAA, 3 is CMAA, 4 is SMAA that also finds edges from the scene's depth and normals, and 5 is supersampling (the scene drawn at twice the width and height). Supersampling is by far the heaviest, and falls back to FXAA when the graphics card's memory can't hold it | 4 |
| `motionblur` | 0 off, 1 on. **Changed:** off by default; the original's default was on | 0 |
| `screensplash` | Water splashes on the screen: 0 off, 1 on | 1 |
