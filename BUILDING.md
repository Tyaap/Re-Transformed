# Building Re-Transformed

## Minimum requirements

- 64-bit Windows 10 or 11 (includes Windows PowerShell 5.1 and the .NET Framework 4.x that the setup script uses).
- Visual Studio 2026 (any edition, including the free Community edition) with the **Desktop development with C++**
  workload: the game builds with its compiler (the v145 toolset).
- About 700 MB of free disk space for the SDKs.
- An internet connection for the first setup.
- To run the built executable you will need your own copy of *Transformed* for PC (Steam).

## 1. Set up the SDKs (once)

From the repository folder:

```
setup.bat
```

This downloads the public SDKs the game uses (Steamworks SDK 1.23a, zlib 1.3.1, the Wwise SDK v2012.2, the DXVK 3.2.1
source, and for upscaling AMD's FidelityFX SDK 2.4.0 (FSR), Intel's XeSS SDK 3.0.2 and NVIDIA's DLSS SDK 310.9.16), checks their hashes and unpacks them into `toolchains\sdk\`. Direct3D 9, DirectInput, XInput, XAudio2 and the
shader compiler come from the Windows SDK that Visual Studio installs; the old DirectX SDK (June 2010) is not used.

DXVK runs the game's Direct3D 9 on Vulkan when the `vulkan` setting is on (the default), and it is built into the game as a static
library. Setup keeps only the parts the game uses: Direct3D 9 on Windows. It also downloads glslang 16.7.0 into
`toolchains\glslang\`, which turns DXVK's own shaders into SPIR-V headers. Setup makes five changes to DXVK's source,
on every run (`Update-DxvkSource` in `tools\setup.ps1`):

- In a 32-bit game DXVK lets 64 MB of discarded buffers go to the GPU per submission instead of 10 MB, because the game
  discards about 60 MB a frame.
- DXVK leaves Vulkan's `maintenance4` feature off, because with it on AMD's Windows driver does not compress most render
  targets, which made four-player races at 2560x1440 a third slower.
- `recon\ExternalLibraries\dxvk\SlUpscaler.cpp`, which puts the upscalers' commands into DXVK's, may use two of its classes'
  private parts.
- The same file adds the Vulkan extensions and features that DLSS or XeSS needs, when that one is chosen.
- `recon\ExternalLibraries\dxvk\SlRayTracing.cpp`, the `<raytracing>` settings, may use those private parts too, and when one is on
  DXVK's buffers can hold what the rays are traced through.

The Vulkan setting needs a graphics driver with Vulkan 1.3; without one, the game uses Direct3D 9.

Nothing is installed on the system. If a download fails, run `setup.bat` again: finished steps are skipped.

To keep the SDKs outside the repository, set the `SART_TOOLCHAINS` environment variable to a folder before you run
`setup.bat` and before you build.

## 2. Build

### Visual Studio

1. Open `SART.slnx` from the repository root.
2. Choose the `Release` or `Debug` configuration and the `x86` platform (`x64`: see below).
3. Choose **Build > Build Solution** (Ctrl+Shift+B).
4. To run the game under the debugger, press F5.

The debugger starts the game in the default Steam install folder. If the game is installed somewhere else, set the
`SartGameDir` environment variable to its folder before you start Visual Studio.

### Command line

```
build.bat            (Release)
build.bat Debug
build.bat Release /t:Rebuild
build.bat Release /p:Platform=x64
```

`build.bat` finds Visual Studio 2026 and builds `SART.slnx` with its MSBuild.

| Configuration | Output |
|---|---|
| Release | `build\PcDx9\Release\ASN_App_PcDx9_Final.exe` |
| Debug | `build\PcDx9\Debug\ASN_App_PcDx9_Debug.exe` |

The `x64` platform builds the same source as a 64-bit executable, into `build\PcDx9_x64\`. The game's files hold 32-bit
pointers, which `recon\Libraries\DataConvert` converts as they are loaded; saved games are the same as the 32-bit build's.
Its `steam_api64.dll` has to be next to the executable, and so do
`amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll` for FSR, `libxess.dll` for XeSS and `nvngx_dlss.dll` for DLSS; the build puts them there.
Run `setup.bat` again if the SDKs were set up before the `x64` platform or one of these was added (it needs the 64-bit Wwise and
Steam libraries and the upscalers').

## 3. Run

The built game needs Windows 10 or 11 (it uses XInput 1.4, XAudio2 2.9 and the shader compiler that are part of
Windows; the original's D3DX 9 is not used).

### Replace the game's executable

1. Right click game in Steam: **Manage > Browse local files**.
2. Rename `ASN_App_PcDx9_Final.exe` to `ASN_App_PcDx9_Final.exe.original` to keep the original.
3. Copy `build\PcDx9\Release\ASN_App_PcDx9_Final.exe` and `steam_appid.txt` from the repository into the game's
   folder. The executable reads the game's Steam app id from `steam_appid.txt` when it is started directly.
   For the 64-bit build, copy `ASN_App_PcDx9_Final.exe` and `steam_api64.dll` from `build\PcDx9_x64\Release\` instead,
   with `steam_appid.txt`. On a PC without Visual Studio it may also need Microsoft's
   [Visual C++ Redistributable (x64)](https://aka.ms/vc14/vc_redist.x64.exe).
4. Open `SART` folder in your documents, rename `settings.xml` to `settings.xml.original`
5. Copy `docs\settings.xml` from the repository into the `SART` folder. Open the file in notepad and adjust settings to
   your liking, see the [readme](README.md#settings) for more information.
6. Start the game from Steam, or start the executable in the game's folder.

To go back, delete `ASN_App_PcDx9_Final.exe`, `steam_appid.txt`, `settings.xml` (and `steam_api64.dll`) and rename the original files back to
`ASN_App_PcDx9_Final.exe` and `settings.xml`. Or let Steam restore it: **Properties > Installed Files > Verify integrity
of game files**

Note: Neither Steam nor the Steam app id is required to run the game. They are needed for save games and Steam features (online
play, achievements, stats).

### Alternative: run from the repository

Run the executable from the game folder with the Steam app id set:

```
cd /d "<game install directory>"
set SteamAppId=212480
set SteamGameId=212480
"<repository>\build\PcDx9\Release\ASN_App_PcDx9_Final.exe"
```
