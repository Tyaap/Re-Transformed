# Re-Transformed

Unofficial C++ source code of *Transformed* for PC (Steam).
All code was rebuilt using the bytes of the original executable file.
Includes Visual Studio projects and the scripts to set up the compiler and build.

For setup and build instructions, see [BUILDING.md](BUILDING.md).
This repository contains no game files or assets.
To run the built executable you will need your own copy of *Transformed* for PC (Steam).

| Path | What |
|---|---|
| `recon\` | The source: `ATG\SumoEngine`, `ATG\SumoLibraries` (the engine libraries), `Libraries\` (the game libraries), `Game\` (the game, its MSBuild project in `Game\Build`), `ExternalLibraries\` (CRI, zlib project) |
| `setup.bat`, `tools\setup.ps1`, `tools\vc10_msbuild\` | Downloads and unpacks the toolchain and the public SDKs into `toolchains\` |
| `build.bat` | Builds the game with MSBuild 4.0 |
| `SART.slnx`, `vs\` | Visual Studio solution: builds through `build.bat`, runs the game under the debugger, and shows every library as a project |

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
