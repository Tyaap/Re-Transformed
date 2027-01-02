#pragma once

// Not in the original game: Direct3D 9 on Vulkan, through DXVK linked into the game (PcDx9\dxvk_PcDx9_10.vcxproj).
// The game's Direct3D 9 calls are unchanged; only the IDirect3D9 they start from differs. The <vulkan> setting
// (SART_VULKAN) chooses it; SlRenderContext::CreateDevice falls back to the system's Direct3D 9 when this gives 0.

struct IDirect3D9;
struct IDirect3DDevice9;

// DXVK's IDirect3D9 (Direct3DCreate9 of its d3d9.dll), or 0 when Vulkan can't be used: no Vulkan driver or no
// device that DXVK supports. Its log goes to DXVK_LOG_PATH when that is set, else to Documents\SART.
// resizableBar (the <resizablebar> setting): dynamic buffers in write-combined memory, the GPU's own where the CPU can
// write to it (Resizable BAR); else in cached system memory (d3d9.cachedWriteOnlyBuffers)
// exclusive: the full screen is the game's alone, as Direct3D 9's is (<fullscreen> 1)
IDirect3D9* SlDxvk_Direct3DCreate9(bool resizableBar, bool exclusive);

// HDR output (SlHdr.h): the back buffer formats for it allowed, before the device is made; whether the screen the window is on
// shows HDR10 (or scRGB) now; the back buffer's colour space set, after each reset (neither: the ordinary one), with the
// brightest the picture gets in nits; and the brightest the screen reports, 0 when it doesn't
void SlDxvk_UnlockHdrFormats(IDirect3D9* d3d);
bool SlDxvk_IsHdrSupported(IDirect3DDevice9* device, bool scRgb);
bool SlDxvk_SetHdr(IDirect3DDevice9* device, bool hdr10, bool scRgb, float peak);
float SlDxvk_GetHdrPeak(IDirect3DDevice9* device);
