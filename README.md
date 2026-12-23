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
- **More responsive controls.** Input is read 240 times a second instead of 60, with NVIDIA Reflex, AMD Anti-Lag 2 and a G-SYNC/FreeSync frame limit to cut delay.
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
Settings and values marked **new** are not in the original game.

### `<settings>`

| Setting | Values | Default |
|---|---|---|
| `language` | `0` English<br>`1` French<br>`2` German<br>`3` Italian<br>`4` Spanish | the system's language |
| `skipintro` | **New.**<br>`0` plays the logo and attract movies<br>`1` starts without them | 0 |
| `physicsrate` | **New.** The game's update rate in multiples of 60 Hz, 1 to 8. Covers physics, controls, the AI and the race<br>`1` 60 Hz<br>`4` 240 Hz<br>`8` 480 Hz | 4 |

### `<device>`

| Setting | Values | Default |
|---|---|---|
| `guid` | The display adapter's GUID | the default adapter |

### `<screenmode>`

| Setting | Values | Default |
|---|---|---|
| `width`, `height` | The resolution, for `fullscreen` 0 and 1<br>`0` **new:** the desktop's resolution in full screen, 1920×1080 in a window | 0 |
| `bpp` | Colour depth | 32 |
| `refresh` | The full-screen refresh rate in Hz<br>`0` **new:** the desktop's rate | 0 |
| `fullscreen` | `0` windowed<br>`1` exclusive full screen<br>`2` desktop-sized window | 1 |
| `maxfps` | **New.** Limit the frames per second, for example 120fps<br>`0` no limit except vsync | 0 |
| `vsync` | `0` off<br>`1` on | 1 |
| `vulkan` | **New.** The renderer<br>`0` Direct3D 9<br>`1` Vulkan (DXVK), or Direct3D 9 if Vulkan can't be used | 1 |
| `lowlatency` | **New.** Shortens the delay between the controls and the picture by holding each frame back until the graphics card is nearly ready for it. Needs `vulkan` enabled<br>`0` off<br>`1` the game's own method<br>`2` the graphics driver's method: AMD Anti-Lag 2 or NVIDIA Reflex + Boost (64-bit version only), or the game's own if the driver has neither<br>When enabled, with `vsync` enabled and a variable refresh rate (G-SYNC, FreeSync, Adaptive-Sync) in use, the game also stays just under the display's refresh rate (138fps at 144 Hz), which avoids vsync's delay. This part works without `vulkan` too | 2 |
| `resizablebar` | **New.** Whether the buffers the game rewrites every frame use Resizable BAR. Needs `vulkan` enabled<br>`0` off: they stay in cached system memory<br>`1` on: the CPU writes them straight to video memory | 1 |

### `<graphics>`

| Setting | Values | Default |
|---|---|---|
| `waterlevel` | Water mesh detail<br>`0` **new:** two levels coarser<br>`1` **new:** one level coarser<br>`2` full<br>`3` **new:** one level finer | 3 |
| `texturelevel` | Texture size<br>`0` **new:** quarter<br>`1` **new:** half<br>`2` full | 2 |
| `modellevel` | `0` the split screen track models everywhere<br>`1` the split screen track models in split screen only<br>`2` **new:** the full track in split screen too, and every car's detailed model | 2 |
| `shadowlevel` | Shadow map size, for each of the 3 cascades (4 with `shadowquality` 3)<br>`0` low<br>`1` medium<br>`2` high, 1024²<br>`3` **new:** 2048²<br>`4` **new:** 4096²<br>`5` **new:** 8192²<br>`6` **new:** 16384² | 3 |
| `shadowquality` | **New.** Shadow filtering<br>`0` basic<br>`1` smooths soft shadows without grain<br>`2` also keeps the shadows of small things far from the camera<br>`3` also makes shadows reach twice as far (one player, from `shadowlevel` 2) | 3 |
| `texturefilter` | **New.** Anisotropic filtering<br>`0` as each material asks<br>`1` at least 2×<br>`2` at least 4×<br>`3` at least 8×<br>`4` at least 16× | 4 |
| `ambientocclusion` | `0` off<br>`1` on<br>`2` **new:** full size and blurred by depth<br>`3` **new:** also more accurate, with a wider reach (GTAO) | 3 |
| `reflections` | **New.** Scenery and racers reflected in the water<br>`0` off<br>`1` on | 1 |
| `antialias` | Anti-aliasing, roughly in order of quality. Ignored while `upscaler` is on<br>`0` off<br>`1` FXAA<br>`2` **new:** a sharper FXAA<br>`3` **new:** CMAA<br>`4` **new:** SMAA that also finds edges from the scene's depth and normals | 4 |
| `upscaler` | **New.** Draws the scene at the lower resolution set by `renderscale`, then scales it up to full size. `antialias` is switched off while this is on. Only works in the 64-bit version with `vulkan` enabled<br>`0` off<br>`1` AMD FSR, for any graphics card: FSR 4 where the card and driver support it, otherwise FSR 3.1. Needs `amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll` next to the executable<br>`2` NVIDIA DLSS, for GeForce RTX cards. Needs `nvngx_dlss.dll` next to the executable<br>`3` Intel XeSS, for any graphics card. Needs `libxess.dll` next to the executable | 0 |
| `renderscale` | **New.** The size the scene is drawn at, in percent of the screen's width and height, from 33 to 200. The HUD and menus stay at full size<br>`33` Ultra Performance<br>`50` Performance<br>`59` Balanced (`58` for DLSS)<br>`67` Quality<br>`100` full size<br>`200` four times the pixels (supersampling) | 100 |
| `motionblur` | `0` off<br>`1` on | 0 |
| `screensplash` | Water splashes on the screen<br>`0` off<br>`1` on | 1 |
