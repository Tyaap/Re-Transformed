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
