# Building Re-Transformed

## Minimum requirements

- 64-bit Windows 10 or 11 (includes Windows PowerShell 5.1 and the .NET Framework 4.x that the scripts use).
- About 5 GB of free disk space.
- An internet connection for the first setup.
- To run the built executable you will need your own copy of *Transformed* for PC (Steam).

## 1. Set up the toolchain (once)

From the repository folder:

```
setup.bat
```

This downloads the Visual C++ 2010 SP1 toolchain and the SDKs, checks their hashes and unpacks them into
`toolchains\`. Nothing is installed on the system. If a download fails, run `setup.bat` again: finished steps are
skipped.

To keep the toolchain outside the repository, set the `SART_TOOLCHAINS` environment variable to a folder before you
run `setup.bat` and `build.bat`.

## 2. Build

```
build.bat            (Release)
build.bat Debug
build.bat Release /t:Rebuild
```

| Configuration | Output |
|---|---|
| Release | `build\PcDx9\Release\ASN_App_PcDx9_Final.exe` |
| Debug | `build\PcDx9\Debug\ASN_App_PcDx9_Debug.exe` |

Alternative: build directly with MSBuild 4.0, read `build.bat` for details.

### Alternative: Visual Studio

You need:

- Visual Studio 2022 version 17.13 or later (any edition), with the **Desktop development with C++** workload.
- The toolchain from step 1.

Steps:

1. Open `SART.slnx` from the repository root.
2. Choose the `Release` or `Debug` configuration and the `x86` platform.
3. Choose **Build > Build Solution** (Ctrl+Shift+B).
4. To debug, press F5.

If the game is installed somewhere other than the default Steam install location:

1. In **Solution Explorer**, right-click the `ASN_App` project and choose **Properties**.
2. Set **Configuration** to **All Configurations**.
3. Under **Configuration Properties > Debugging**, set **Working Directory** to the game's folder.
4. Choose **OK**.

## 3. Run

### Replace the game's executable

1. Right click game in Steam: **Manage > Browse local files**.
2. Rename `ASN_App_PcDx9_Final.exe` to `ASN_App_PcDx9_Final.exe.original` to keep the original.
3. Copy `build\PcDx9\Release\ASN_App_PcDx9_Final.exe` and `steam_appid.txt` from the repository into the game's
   folder. The executable reads the game's Steam app id from `steam_appid.txt` when it is started directly.
4. Start the game from Steam, or start the executable in the game's folder.

To go back, delete `ASN_App_PcDx9_Final.exe`, `steam_appid.txt` and rename the original file back to
`ASN_App_PcDx9_Final.exe`. Or let Steam restore it: **Properties > Installed Files > Verify integrity of game files**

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
