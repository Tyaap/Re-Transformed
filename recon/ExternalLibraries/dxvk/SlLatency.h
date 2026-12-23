#pragma once

// Not in the original game: what the <lowlatency> setting (SlFrameLatency.h) needs of DXVK and of the graphics driver.
//
// AMD's Anti-Lag 2 (VK_AMD_anti_lag) and NVIDIA's Reflex (VK_NV_low_latency2) are the drivers' own waits: told of each
// frame's start and present, the driver says when to begin the next one. DXVK turns Reflex on where the driver has it
// (64-bit only) but leaves its use to the game; Anti-Lag 2 is turned on here.

struct IDirect3DDevice9;

enum SlLatencySetting
{
	kSlLatency_Off,
	kSlLatency_Driver,  // the driver's, or the game's own where the driver has none
	kSlLatency_Game,    // the game's own, from when the GPU finishes its frames
	kSlLatency_Count
};

// before the device is made: the setting
void SlLatency_Choose(unsigned int setting);
// whether the driver's wait is used; if not, the game does its own
bool SlLatency_IsDriver();

// Game thread: ask the driver when to begin the given frame (once a frame). ready is called on another thread, which
// does the waiting.
void SlLatency_RequestFrame(unsigned __int64 frame, void (*ready)(unsigned __int64 frame));
// game thread: the frame's build has begun; it has ended
void SlLatency_BeginBuild(unsigned __int64 frame);
void SlLatency_EndBuild(unsigned __int64 frame);
// render thread: the frame's first command
void SlLatency_BeginRender(IDirect3DDevice9* device, unsigned __int64 frame);
// Render thread, before the frame's present: finished is called, on a thread of DXVK's, once the GPU has done all of
// the frame, its copy to the screen's image included.
void SlLatency_BeforePresent(IDirect3DDevice9* device, unsigned __int64 frame, void (*finished)(unsigned __int64 frame));
