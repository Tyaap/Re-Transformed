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
| Engine (`ATG\SumoEngine`) | 13 | 149 | 199 | 3,361 | 55,197 |
| Engine libraries (`ATG\SumoLibraries`) | 19 | 284 | 432 | 3,819 | 114,796 |
| Game libraries (`Libraries\`) | 14 | 707 | 1,136 | 12,581 | 332,441 |
| Game (`Game\`) | 1 | 138 | 4 | 37 | 1,979 |
| External libraries (`ExternalLibraries\`) | 4 | 88 | 36 | 1,070 | 31,483 |
| Tools (`Tools\`) | 0 | 1 | 5 | 20 | 241 |
| **Total** | **51** | **1,367** | **1,812** | **20,888** | **536,137** |

## Enhancements over the original

- **Uncapped frame rate.** No more 60 fps lock: cars, cameras, effects, the HUD and menus all move smoothly at any frame rate and refresh rate.
- **More responsive controls.** Input is read 240 times a second instead of 60, with NVIDIA Reflex, AMD Anti-Lag 2 and a G-SYNC/FreeSync frame limit to cut delay.
- **Much faster.** In the benchmark race, four-player split screen went from 60 to 85 fps and single player from 117 to 148 fps.
- **Vulkan renderer.** Built in through [DXVK](https://github.com/doitsujin/dxvk) and tuned for this game: 114 fps against 98 on Direct3D 9 with integrated AMD graphics.
- **64-bit version.** No 4 GB memory limit, with the same saved games and settings as the 32-bit version.
- **Better shadows.** Smooth instead of grainy, sharper, and reaching over the whole track, with a setting for the blur.
- **Water reflections.** Water reflects the scenery and racers around it, not just a fixed picture of the sky.
- **Cleaner picture.** [SMAA](https://github.com/iryoku/smaa) anti-aliasing, choose render scale from 33% up to 200%, 16× texture filtering, more accurate ambient occlusion and no colour banding.
- **Ray traced lighting overhaul.** Global illumination, sun & track light shadows, water/track/vehicle reflections and ambient occlusion. Each has its own quality setting. Works on AMD and NVIDIA.
- **AMD FSR 4 and 3.1, NVIDIA DLSS and Intel XeSS upscaling.**
- **More detail.** Finer water, and the full track and detailed cars in split screen.
- **Any screen shape.** The HUD, menus and movies fit 4:3, 16:10, ultrawide and other screens without being cut off or stretched, in split screen too. Two players can have their views side by side.
- **More than 190 bugs fixed.** Crashes, memory corruption, stunt inputs getting stuck, lens flares missing the sun, detail settings that did nothing, and more.
- **Skip the intro.** Go straight to the game, without the logos and attract movies.

Needs Windows 10 or 11.

## Settings

The game reads `Documents\SART\settings.xml`, the same file as the original game.
[docs/settings.xml](docs/settings.xml) is an example with every setting at its default.
Any setting that is left out keeps its default.
Settings and values marked **new** are not in the original game.

### `<settings>`

| Setting | Values | Default |
|---|---|---|
| `language` | `0` English<br>`1` French<br>`2` German<br>`3` Italian<br>`4` Spanish | the system's language |
| `skipintro` | **New.**<br>`0` play the logo and attract movies. Each press of Start, Accept or a click skips one part: logos, licence screen, attract movie<br>`1` leave them out | 0 |
| `splitscreendirection` | **New.** The two views of a race for two players on one screen.<br>`0` one above the other<br>`1` side by side | 0 |
| `physicsrate` | **New.** How often physics, controls, AI and races update. Each step from 1 to 8 adds 60 Hz.<br>`1` 60 Hz<br>`4` 240 Hz<br>`8` 480 Hz | 4 |
| `lowlatency` | **New.** Shortens the delay between the controls and the picture. Each frame waits until the graphics card is nearly ready for it. Needs `vulkan` enabled.<br>When enabled it also keeps the frame rate just under the display's refresh rate (138fps at 144 Hz). This avoids vsync's delay. It needs `vsync` enabled and a variable refresh rate such as G-SYNC or FreeSync.<br>`0` off<br>`1` the game's own method<br>`2` the graphics driver's method: AMD Anti-Lag 2 or NVIDIA Reflex + Boost (64-bit version only). Uses the game's own method if the driver has neither. | 2 |
| `resizablebar` | **New.** Uses Resizable BAR for data that changes every frame. Needs `vulkan` enabled.<br>`0` off: the data stays in cached system memory<br>`1` on: the CPU writes the data straight to video memory | 1 |

### `<device>`

| Setting | Values | Default |
|---|---|---|
| `guid` | The display adapter's GUID. | the default adapter |

### `<screenmode>`

| Setting | Values | Default |
|---|---|---|
| `width`, `height` | The resolution. Used when `fullscreen` is 0 or 1.<br>`0,0` **new:** exclusive fullscreen mode will default to the desktop's current resolution. Windowed mode will default to 1920×1080. Has no effect on borderless fullscreen mode. | 0,0 |
| `bpp` | Colour depth. | 32 |
| `refresh` | The fullscreen refresh rate in Hz.<br>`0` **new:** the desktop's rate | 0 |
| `fullscreen` | `0` windowed<br>`1` exclusive fullscreen<br>`2` borderless fullscreen | 1 |
| `maxfps` | **New.** The highest frame rate allowed.<br>`0` no limit except vsync | 0 |
| `vsync` | `0` off<br>`1` on | 1 |
| `vulkan` | **New.** The renderer.<br>`0` Direct3D 9<br>`1` Vulkan (DXVK). Uses Direct3D 9 if Vulkan doesn't work. | 1 |

#### `<hdr>`

**New.** Goes inside `<screenmode>`. HDR output: on an HDR screen the sun, lamps, flames and glints are brighter than white, where they all stop at white otherwise. Needs `vulkan` enabled and HDR turned on in Windows. Without them the game looks as usual.

| Setting | Values | Default |
|---|---|---|
| `enabled` | `0` off<br>`1` on, when the screen and Windows have HDR on | 1 |
| `peak` | The screen's highest brightness in nits. `0` uses what the screen reports, or 1000 if it reports nothing. | 0 |
| `white` | The brightness of white in the races and scenery, in nits. Can be 80 to 1000. | 200 |
| `hudwhite` | The brightness of white in the HUD and menus, in nits. Can be 80 to 1000. | 200 |

### `<graphics>`

| Setting | Values | Default |
|---|---|---|
| `waterlevel` | Water mesh detail.<br>`0` **new:** two levels coarser<br>`1` **new:** one level coarser<br>`2` full<br>`3` **new:** one level finer | 3 |
| `texturelevel` | Texture size.<br>`0` **new:** quarter<br>`1` **new:** half<br>`2` full | 2 |
| `modellevel` | `0` split screen track models everywhere<br>`1` split screen track models only in split screen<br>`2` **new:** full track models and detailed cars everywhere<br>`3` **new:** also every model in full detail at any distance, so nothing changes shape or vanishes far away | 3 |
| `shadowlevel` | The size of the shadow maps. Each level past 2 is sharper, and its sharp maps reach further. The last map holds the whole track, so shadows have no end.<br>`0` low<br>`1` medium<br>`2` high (1024²)<br>`3` **new:** 2048²<br>`4` **new:** 4096²<br>`5` **new:** 8192²<br>`6` **new:** 16384² | 3 |
| `shadowquality` | **New.** Shadow filtering.<br>`0` basic<br>`1` smooth soft shadows without grain<br>`2` also keeps small shadows far from the camera | 2 |
| `shadowblur` | **New.** How soft the edges of shadows are.<br>`0` no blur<br>`1` sharp<br>`2` normal<br>`3` soft<br>`4` softer | 2 |
| `texturefilter` | **New.** Anisotropic filtering.<br>`0` each material's own setting<br>`1` at least 2×<br>`2` at least 4×<br>`3` at least 8×<br>`4` at least 16× | 4 |
| `ambientocclusion` | `0` off<br>`1` on<br>`2` **new:** full size with a blur that follows depth<br>`3` **new:** also more accurate and wider (GTAO) | 3 |
| `reflections` | **New.** Water, cars, metal roads and everything else that shines reflect the scenery and racers the picture shows. What is hidden or out of the picture isn't reflected: the original's fixed reflection pictures stay there.<br>`0` off<br>`1` on | 1 |
| `antialias` | Anti-aliasing. Higher numbers usually look better. Not used when `upscaler` is enabled.<br>`0` off<br>`1` FXAA<br>`2` **new:** a sharper FXAA<br>`3` **new:** CMAA<br>`4` **new:** SMAA. Also uses the scene's depth and normals to find edges. | 4 |
| `upscaler` | **New.** Draws the scene at a lower resolution and scales it up to full size. `renderscale` sets the lower resolution. `antialias` is not used when this is enabled. Needs the 64-bit version and `vulkan` enabled.<br>`0` off<br>`1` AMD FSR for any graphics card. Uses FSR 4 if the card and driver support it. Uses FSR 3.1 if not. Needs `amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll` next to the executable.<br>`2` NVIDIA DLSS for GeForce RTX cards. Needs `nvngx_dlss.dll` next to the executable.<br>`3` Intel XeSS for any graphics card. Needs `libxess.dll` next to the executable. | 0 |
| `renderscale` | **New.** The scene's resolution as a percentage of the screen's width and height. Can be 33 to 200. The HUD and menus stay at full size.<br>`33` Ultra Performance<br>`50` Performance<br>`59` Balanced (`58` for DLSS)<br>`67` Quality<br>`100` full size<br>`200` four times the pixels (supersampling) | 100 |
| `motionblur` | Motion blur at speed. It looks the same at any frame rate.<br>`0` off<br>`1` **new:** a third of the original length<br>`2` **new:** two thirds<br>`3` the original's<br>`4` **new:** 1.5 times as long | 0 |
| `screensplash` | Water splashes on the screen.<br>`0` off<br>`1` on | 1 |

#### `<raytracing>`

**New.** Goes inside `<graphics>`. Lighting traced as rays on the graphics card's ray tracing hardware. Needs the 64-bit version, `vulkan` enabled and a graphics card with ray tracing. Without them the other settings in `<graphics>` are used.

| Setting | Values | Default |
|---|---|---|
| `enabled` | Turns all ray tracing on or off, without changing the settings below.<br>`0` off<br>`1` on: each setting below that isn't 0 | 0 |
| `shadows` | The sun's shadows, exact at any distance. Replaces `shadowlevel`, `shadowquality` and `shadowblur`. Glass and particles keep the shadow maps, at 1024².<br>`0` off<br>`1` sharp edges<br>`2` edges that soften with the distance from what casts them<br>`3` also the shadows of lamps and spotlights, which cast none otherwise. Pickups and boost pads are lamps too | 3 |
| `ambientocclusion` | Ambient occlusion that no longer misses what is hidden or out of the picture. Replaces `ambientocclusion` in `<graphics>`, even when that is off.<br>`0` off<br>`1` one ray a pixel<br>`2` two rays<br>`3` four rays | 3 |
| `reflections` | Reflections of what is really there, hidden or out of the picture too. Replaces `reflections` in `<graphics>`, even when that is off.<br>`0` off<br>`1` on water. The rest is left to `reflections` in `<graphics>`<br>`2` also on cars, metal roads and everything else that shines, in place of their fixed reflection pictures | 2 |
| `globalillumination` | Light that bounces off the surfaces of the track, in their colours. Replaces the light stored with each track. Pickups and boost pads give light too.<br>`0` off<br>`1` worked out for a quarter of the pixels<br>`2` for every pixel | 2 |
