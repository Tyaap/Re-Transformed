# Re-Transformed

Unofficial C++ source code of *Transformed* for PC (Steam).
All code was rebuilt using the bytes of the original executable file.
Includes the Visual Studio solution (Visual Studio 2026) and the scripts to set up the SDKs and build.

For setup and build instructions, see [BUILDING.md](BUILDING.md).
This repository contains no game files or assets.
To run the built executable you will need your own copy of *Transformed* for PC (Steam).

| Path | What |
|---|---|
| `recon\` | The source: `ATG\SumoEngine`, `ATG\SumoLibraries` (the engine libraries), `Libraries\` (the game libraries), `Game\` (the game, its MSBuild project in `Game\Build`), `ExternalLibraries\` (CRI, zlib project) |
| `setup.bat`, `tools\setup.ps1` | Downloads and unpacks the public SDKs into `toolchains\` |
| `build.bat` | Builds the game from the command line with Visual Studio 2026's MSBuild |
| `SART.slnx`, `recon\Sart.Cpp.props` | Visual Studio solution: the game and each library as a project, with their shared compiler settings |

## Source statistics

| Area | MSBuild projects | Source files | Headers | Functions | Code lines |
|---|--:|--:|--:|--:|--:|
| Engine (`ATG\SumoEngine`) | 13 | 149 | 197 | 3,156 | 50,400 |
| Engine libraries (`ATG\SumoLibraries`) | 19 | 271 | 409 | 3,390 | 103,166 |
| Game libraries (`Libraries\`) | 13 | 697 | 1,126 | 12,267 | 323,368 |
| Game (`Game\`) | 1 | 138 | 4 | 34 | 1,980 |
| External libraries (`ExternalLibraries\`) | 3 | 81 | 28 | 950 | 32,877 |
| Tools (`Tools\`) | 0 | 1 | 5 | 19 | 232 |
| **Total** | **49** | **1,337** | **1,769** | **19,816** | **512,023** |

## Enhancements over the original

- **Uncapped frame rate.** The original was locked to 60 fps. Frames are now drawn as fast as vsync or `maxfps` allows.
- **Faster physics.** Physics runs at 240 Hz by default (the `physicsrate` setting, 60 to 480 Hz). The rest of the game still updates at the original 60 Hz, so races play as before. A rate of 1 gives the original physics. Physics and input run on their own fixed timeline, apart from the frames, so handling stays consistent and controls stay responsive at any frame rate.
- **Smooth motion at any frame rate.** The scene is updated for every frame the GPU draws, not only on game ticks, so motion stays smooth at any frame rate. That covers cars, cameras, animations, particles, water, trails, the HUD, menus and screen effects.
- **Any refresh rate.** Full screen uses the desktop's refresh rate instead of a fixed 60 Hz. `maxfps` sets an optional frame limit, and `vsync` now sits in `<screenmode>`.
- **Sharper shadows.** Shadow levels 3 to 6 sit above the original's highest level, doubling the shadow map at each step up to the most the graphics card can hold. The original stacked the shadow cascades in one column; they now sit in a grid, so each one can be up to half the card's largest texture.
- **Better ambient occlusion.** A new full-size mode is blurred by depth. Ambient occlusion is also blurred when motion blur is off; the original showed a checkerboard pattern then.
- **Detail settings that work.** The original read `waterlevel` and `texturelevel` but ignored them. They now set water mesh and texture detail.
- **New detail settings.** `texturefilter` adds anisotropic filtering up to 16×. `modellevel` 2 uses every car's detailed model, and the full track in split screen.
- **Faster rendering.** Skinning runs on worker threads.
- **Skip the intro.** `skipintro` starts the game without the logo and attract movies.
- **Sharp on scaled desktops.** The game is DPI aware, so Windows no longer stretches it when the desktop is scaled. A window has the size the settings ask for in real pixels, and the desktop-sized window renders at the screen's real resolution.
- **Vulkan renderer.** `vulkan` runs the game's Direct3D 9 on Vulkan through [DXVK](https://github.com/doitsujin/dxvk), which is built into the game. The game's rendering code is unchanged. If Vulkan can't be used, the game falls back to Direct3D 9. DXVK's log goes to `Documents\SART\ASN_App_PcDx9_Final_d3d9.log`.
- **Optimised Vulkan renderer.** Faster than Direct3D 9 in benchmarks: in the benchmark race on integrated AMD graphics, runs taken in turn averaged 114 fps on Vulkan against 98 on Direct3D 9, where DXVK's stock settings managed about 67 (against 93). Two changes: DXVK no longer stalls the render thread when the game discards its skinned vertex buffers (about 60 MB a frame, beyond the 30 MB DXVK allowed in flight in a 32-bit game), and those buffers use DXVK's usual write-combined memory instead of the cached memory of its profile for this game (`resizablebar` brings that back).
- **Current compiler and libraries.** The original was built with Visual Studio 2010 and the DirectX SDK (June 2010). It now builds with Visual Studio 2026 alone, with no wrapper projects. Direct3D 9, DirectInput, XInput 1.4, XAudio2 2.9 and the shader compiler come from the Windows SDK, and D3DX is replaced by the game's own DDS loader and image writers. zlib is updated from 1.2.7 to 1.3.1, which brings its security fixes. The built game needs Windows 10 or 11.
- **Automated tests.** Unit tests (`tests\run_tests.bat`) and game test runs (`tests\run_game_tests.ps1`). The game runs check frame pacing, flicker, game speed and the HUD in real races and menus. They never write your Steam save.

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
| `physicsrate` | **new.** Physics ticks for each of the game's 60 Hz updates, 1 to 8. 1 is the original physics (60 Hz) and 4 is 240 Hz | 4 |

### `<device>`

| Setting | Values | Default |
|---|---|---|
| `guid` | The display adapter's GUID | the default adapter |

### `<screenmode>`

| Setting | Values | Default |
|---|---|---|
| `width`, `height` | The resolution | the game's default |
| `bpp` | Colour depth | 32 |
| `refresh` | **changed.** The full-screen refresh rate in Hz. 0 uses the desktop's rate (the original always ran at 60) | 0 |
| `fullscreen` | 0 windowed, 1 exclusive full screen, 2 desktop-sized window | full screen |
| `maxfps` | **new.** The most frames a second. 0 means no limit except vsync, and values under 60 count as 60 | 0 |
| `vsync` | 0 off, 1 on. The original read this from `<options>`, which still works, but `<screenmode>` wins | 1 |
| `vulkan` | **new.** The renderer: 0 Direct3D 9 (the original's), 1 Vulkan through DXVK, which is built into the game. If Vulkan can't be used, the game falls back to Direct3D 9 | 0 |
| `resizablebar` | **new.** For the Vulkan renderer: 1 keeps the buffers the game rewrites every frame in cached memory, as DXVK's own profile for this game does for graphics cards with Resizable BAR. 0 uses DXVK's usual write-combined memory, which is much faster on integrated graphics. Untested on discrete cards, so try both there | 0 |

### `<setup>`

| Setting | Values | Default |
|---|---|---|
| `waterlevel` | **changed.** Water mesh detail: 2 full (the original's), 1 and 0 one and two levels coarser. The original ignored this setting | 2 |
| `texturelevel` | **changed.** Texture size: 2 full (the original's), 1 half, 0 quarter. The original ignored this setting | 2 |
| `modellevel` | 0 uses the split screen track models everywhere. 1 is the original's choice of models. **Changed:** 2 also uses the full track in split screen and every car's detailed model | 2 |
| `shadowlevel` | 0 low, 1 medium, 2 high (the original's levels). **New:** 3 to 6 are level 2 with a shadow map twice as large at each step. Shadows use 3 cascades, each 1024² at level 2, 2048² at 3, 4096² at 4 and 8192² at 5. Level 6 asks for 16384² but is reduced, like any level, to what the graphics card and its memory can hold (8192² on a card whose largest texture is 16384) | 2 |
| `texturefilter` | **new.** Anisotropic filtering: 0 as each material asks (the original's), 1 to 4 at least 2×, 4×, 8× and 16× | 0 |

### `<options>`

| Setting | Values | Default |
|---|---|---|
| `ambientocclusion` | 0 off, 1 on (the original's). **New:** 2 is full size and blurred by depth | 2 |
| `antialias` | FXAA: 0 off, 1 on | 1 |
| `motionblur` | 0 off, 1 on | 1 |
| `screensplash` | Water splashes on the screen: 0 off, 1 on | 1 |
