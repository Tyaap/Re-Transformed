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
| Engine (`ATG\SumoEngine`) | 13 | 149 | 197 | 3,156 | 50,393 |
| Engine libraries (`ATG\SumoLibraries`) | 19 | 271 | 409 | 3,390 | 103,141 |
| Game libraries (`Libraries\`) | 13 | 697 | 1,126 | 12,268 | 323,372 |
| Game (`Game\`) | 1 | 138 | 4 | 34 | 1,980 |
| External libraries (`ExternalLibraries\`) | 3 | 81 | 28 | 950 | 32,876 |
| Tools (`Tools\`) | 0 | 1 | 5 | 20 | 238 |
| **Total** | **49** | **1,337** | **1,769** | **19,818** | **512,000** |

## Enhancements over the original

- **Uncapped frame rate.** No more 60 fps lock: cars, cameras, effects, the HUD and menus all move smoothly at any frame rate and refresh rate.
- **More responsive controls.** The game reads input and updates 240 times a second instead of 60, and races play as before.
- **Much faster.** In the benchmark race, four-player split screen went from 60 to 85 fps and single player from 117 to 148 fps.
- **Vulkan renderer.** Built in through [DXVK](https://github.com/doitsujin/dxvk) and tuned for this game: 114 fps against 98 on Direct3D 9 with integrated AMD graphics.
- **64-bit version.** No 4 GB memory limit, with the same saved games and settings as the 32-bit version.
- **Better shadows.** Smooth instead of grainy, sharper, and reaching twice as far in single player.
- **Water reflections.** Water reflects the scenery and racers around it, not just a fixed picture of the sky.
- **Cleaner picture.** [SMAA](https://github.com/iryoku/smaa) anti-aliasing, choose render scale from 33% up to 200%, 16× texture filtering, more accurate ambient occlusion and no colour banding.
- **AMD FSR 4 and 3.1, NVIDIA DLSS and Intel XeSS upscaling.** Off by default. Requires the 64-bit version with the Vulkan renderer enabled.
- **More detail.** Finer water, and the full track and detailed cars in split screen.
- **Any screen shape.** The HUD, menus and movies fit 4:3, 16:10, ultrawide and other screens without being cut off or stretched, in split screen too.
- **Original bugs fixed.** Stunt inputs getting stuck, lens flares missing the sun, detail settings that did nothing, and more.
- **Skip the intro.** Go straight to the game, without the logos and attract movies.

Needs Windows 10 or 11.

## Settings

The game reads `Documents\SART\settings.xml`, the same file as the original game.
[docs/settings.xml](docs/settings.xml) is an example with every setting at its default.
Any setting that is left out keeps its default.
Settings marked **new** are not in the original game, and **changed** means the setting works differently from the original.

### `<settings>`

| Setting | Values | Default |
|---|---|---|
| `language` | `0` English<br>`1` French<br>`2` German<br>`3` Italian<br>`4` Spanish | the system's language |
| `skipintro` | **New.**<br>`0` plays the logo and attract movies<br>`1` starts without them | 0 |
| `physicsrate` | **New.** Game ticks for each of the original's 60 Hz updates, 1 to 8. Each tick runs the whole update: physics, controls, the AI and the race<br>`1` 60 Hz (the original's)<br>`4` 240 Hz<br>`8` 480 Hz | 4 |

### `<device>`

| Setting | Values | Default |
|---|---|---|
| `guid` | The display adapter's GUID | the default adapter |

### `<screenmode>`

| Setting | Values | Default |
|---|---|---|
| `width`, `height` | The resolution. A desktop-sized window (`fullscreen` 2) ignores these<br>`0` **changed:** the desktop's current resolution in full screen, 1920×1080 in a window (the original's default was 1280×720) | 0 |
| `bpp` | Colour depth | 32 |
| `refresh` | **Changed.** The full-screen refresh rate in Hz (the original always ran at 60)<br>`0` the desktop's rate | 0 |
| `fullscreen` | `0` windowed<br>`1` exclusive full screen<br>`2` desktop-sized window | 1 |
| `maxfps` | **New.** Limit the frames per second, for example 120fps<br>`0` no limit except vsync | 0 |
| `vsync` | `0` off<br>`1` on<br>The original read this from `<options>`, which still works, but `<screenmode>` wins | 1 |
| `vulkan` | **New.** The renderer<br>`0` Direct3D 9 (the original's)<br>`1` Vulkan through DXVK, which is built into the game. If Vulkan can't be used, the game falls back to Direct3D 9 | 1 |
| `lowlatency` | **New.** Shortens the delay between the controls and the picture: each frame waits to be built until the graphics card is nearly done with the one before, instead of queueing for it with older controls. It helps most when the graphics card is what limits the frame rate. For the Vulkan renderer only<br>`0` off<br>`1` on, by the graphics driver's own method: AMD Anti-Lag 2 or NVIDIA Reflex (64-bit version only). Other cards and older drivers use the game's method. `d3d9.log` in `Documents\SART` says which<br>`2` on, by the game's method on any card | 0 |
| `resizablebar` | **New.** Whether the buffers the game rewrites every frame use Resizable BAR. For the Vulkan renderer only. Untested on discrete cards, so try both there<br>`0` no: they stay in system memory, as in DXVK's own profile for this game<br>`1` yes, where the PC has it turned on. Also much faster on integrated graphics<br>Builds up to 199 had these two values the other way round | 1 |

### `<graphics>`

**New.** The original keeps these in `<setup>` and `<options>`. Both still work, but `<graphics>` wins.

| Setting | Values | Default |
|---|---|---|
| `waterlevel` | **Changed.** Water mesh detail. The original ignored this setting<br>`0` two levels coarser<br>`1` one level coarser<br>`2` full (the original's)<br>`3` one level finer | 3 |
| `texturelevel` | **Changed.** Texture size. The original ignored this setting<br>`0` quarter<br>`1` half<br>`2` full (the original's) | 2 |
| `modellevel` | `0` the split screen track models everywhere<br>`1` the original's choice of models<br>`2` **changed:** also the full track in split screen and every car's detailed model | 2 |
| `shadowlevel` | Shadow map size, for each of the 3 cascades (4 with `shadowquality` 3). **Changed:** 3 by default<br>`0` low (the original's)<br>`1` medium (the original's)<br>`2` high (the original's), 1024²<br>`3` **new:** 2048²<br>`4` **new:** 4096²<br>`5` **new:** 8192²<br>`6` **new:** 16384²<br>Any level is reduced to what the graphics card and its memory can hold (8192² on a card whose largest texture is 16384) | 3 |
| `shadowquality` | **New.**<br>`0` the original's<br>`1` smooths soft shadows without grain<br>`2` also keeps the shadows of small things, which the original drops away from the camera<br>`3` also adds a fourth cascade, which makes shadows reach twice as far (one player, from `shadowlevel` 2) | 3 |
| `texturefilter` | **New.** Anisotropic filtering<br>`0` as each material asks (the original's)<br>`1` at least 2×<br>`2` at least 4×<br>`3` at least 8×<br>`4` at least 16× | 4 |
| `ambientocclusion` | `0` off<br>`1` on (the original's)<br>`2` **new:** full size and blurred by depth<br>`3` **new:** also more accurate, with a wider reach (GTAO) | 3 |
| `reflections` | **New.** Scenery and racers reflected in the water. Only what is on the screen can be reflected, and a few simple ponds have no reflections<br>`0` off (the original's)<br>`1` on | 1 |
| `antialias` | Anti-aliasing, roughly in order of quality. For supersampling, set `renderscale` above 100. Ignored while `upscaler` is on<br>`0` off<br>`1` FXAA (the original's)<br>`2` **new:** a sharper FXAA<br>`3` **new:** CMAA<br>`4` **new:** SMAA that also finds edges from the scene's depth and normals | 4 |
| `upscaler` | **New.** Builds a full-size picture from several smaller frames (see `renderscale`) and smooths edges itself, so it turns `antialias` off. Needs the 64-bit version and `vulkan` 1<br>`0` off<br>`1` AMD FSR, for any brand of graphics card: FSR 4 on the AMD cards that AMD supports it on (Radeon RX 6000, 7000 and 9000 and some Ryzen AI processors, with driver 26.10.1 or newer) and FSR 3.1 on all others; `d3d9.log` in `Documents\SART` says which. Needs `amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll` next to the executable<br>`2` NVIDIA DLSS, for GeForce RTX only. It comes from the NVIDIA driver: at each start the game asks the driver to look for a newer one, which counts from the next start, and choices made in the NVIDIA app are kept. If the driver has none, put an `nvngx_dlss.dll` next to the executable<br>`3` Intel XeSS, for any brand of graphics card, but slower on cards that aren't Intel's. Needs `libxess.dll` next to the executable<br>When the one chosen can't be used the game runs as with 0, and `d3d9.log` says why | 0 |
| `renderscale` | **New.** The size the scene is drawn at, in percent of the screen's width and height, from 33 to 200. The HUD and menus stay at full size<br>`33` Ultra Performance<br>`50` Performance<br>`59` Balanced (`58` for DLSS)<br>`67` Quality<br>`100` full size<br>`200` four times the pixels<br>The names are FSR's and DLSS's; XeSS gives the same sizes other names. Below 100 is faster. With `upscaler` 0 the smaller picture is stretched, which is fastest but blurry. Above 100 is supersampling, the cleanest picture and by far the heaviest. It is reduced to what the graphics card's memory can hold, and counts as 100 while `upscaler` is on | 100 |
| `motionblur` | **Changed:** off by default; the original's default was on<br>`0` off<br>`1` on | 0 |
| `screensplash` | Water splashes on the screen<br>`0` off<br>`1` on | 1 |
