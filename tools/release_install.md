## Installation instructions

There are two downloads, **64-bit** and **32-bit**. They play the same and share saved games and settings, so you can switch at any time. If one gives you trouble, try the other.

1. Right click game in Steam: **Manage > Browse local files**.
2. Rename `ASN_App_PcDx9_Final.exe` to `ASN_App_PcDx9_Final.exe.original` to keep the original.
3. Copy `ASN_App_PcDx9_Final.exe` and `steam_appid.txt` from the ZIP into the game's
   folder.
   - **64-bit only:** also copy `steam_api64.dll` into the game's folder. Keep the `steam_api.dll` that is already there.
   - **64-bit only, optional:** copy `amd_fidelityfx_loader_vk.dll` and `amd_fidelityfx_upscaler_vk.dll` too if you want to use AMD FSR, or `libxess.dll` for Intel XeSS (the `upscaler` setting). NVIDIA DLSS needs no file: it comes from the NVIDIA driver.
   - **64-bit only:** if Windows says that `VCRUNTIME140_1.dll` or `MSVCP140.dll` is missing, install Microsoft's [Visual C++ Redistributable (x64)](https://aka.ms/vc14/vc_redist.x64.exe).
4. Open `SART` folder in your documents, rename `settings.xml` to `settings.xml.original`
5. Copy `settings.xml` from the ZIP into the `SART` folder. Open the file in notepad and adjust settings to your liking, see the [readme](https://github.com/Tyaap/Re-Transformed/blob/enhanced/README.md#settings) for more information.
6. Start the game from Steam.

To go back, delete `ASN_App_PcDx9_Final.exe`, `steam_appid.txt`, `settings.xml` (and `steam_api64.dll`, `amd_fidelityfx_loader_vk.dll`, `amd_fidelityfx_upscaler_vk.dll`, `libxess.dll`) and rename the original files back to `ASN_App_PcDx9_Final.exe` and `settings.xml`. Or let Steam restore it: **Properties > Installed Files > Verify integrity of game files**
