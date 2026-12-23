#pragma once

// Not in the original game: Direct3D 9 on Vulkan, through DXVK linked into the game (PcDx9\dxvk_PcDx9_10.vcxproj).
// The game's Direct3D 9 calls are unchanged; only the IDirect3D9 they start from differs. The <vulkan> setting
// (SART_VULKAN) chooses it; SlRenderContext::CreateDevice falls back to the system's Direct3D 9 when this gives 0.

struct IDirect3D9;

// DXVK's IDirect3D9 (Direct3DCreate9 of its d3d9.dll), or 0 when Vulkan can't be used: no Vulkan driver or no
// device that DXVK supports. Its log goes to DXVK_LOG_PATH when that is set, else to Documents\SART.
// resizableBar: dynamic buffers in cached memory (d3d9.cachedWriteOnlyBuffers, the <resizablebar> setting), else
// write-combined
IDirect3D9* SlDxvk_Direct3DCreate9(bool resizableBar);

// Called before the present of the given frame, on a device made through the above: finished(frame) is called, on a
// thread of DXVK's, once the GPU has done all of the frame, its copy to the screen's image included.
struct IDirect3DDevice9;
void SlDxvk_SignalFrame(IDirect3DDevice9* device, unsigned __int64 frame, void (*finished)(unsigned __int64 frame));
