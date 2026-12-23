#pragma once

// Not in the original game: Direct3D 9 on Vulkan, through DXVK linked into the game (PcDx9\dxvk_PcDx9_10.vcxproj).
// The game's Direct3D 9 calls are unchanged; only the IDirect3D9 they start from differs. The <vulkan> setting
// (SART_VULKAN) chooses it; SlRenderContext::CreateDevice falls back to the system's Direct3D 9 when this gives 0.

struct IDirect3D9;

// DXVK's IDirect3D9 (Direct3DCreate9 of its d3d9.dll), or 0 when Vulkan can't be used: no Vulkan driver or no
// device that DXVK supports. Its log goes to DXVK_LOG_PATH when that is set, else to Documents\SART.
// resizableBar (the <resizablebar> setting): dynamic buffers in write-combined memory, the GPU's own where the CPU can
// write to it (Resizable BAR); else in cached system memory (d3d9.cachedWriteOnlyBuffers)
// exclusive: the full screen is the game's alone, as Direct3D 9's is (<fullscreen> 1)
IDirect3D9* SlDxvk_Direct3DCreate9(bool resizableBar, bool exclusive);
