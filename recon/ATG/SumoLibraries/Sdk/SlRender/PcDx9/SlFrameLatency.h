#pragma once
// Not from the original game: the <lowlatency> setting, and the frames' latency for the tests.
//
// The game thread builds a frame while the render thread and the GPU are still at the ones before it, so when the GPU
// is the limit a frame waits its turn with its controls already read. With <lowlatency> on, the main loop holds a
// frame's build until the GPU is about to finish the frame before it (SeApp_TickGroupBuildAt). Only the build waits:
// the ticks run on. DXVK says when the GPU has finished a frame, so only the Vulkan renderer has it.

struct IDirect3DDevice9;

// game thread: when the next frame may be built (now or earlier: at once), given how long a build takes. A finished
// frame signals the event (0 with the setting off), which may bring the time forward
__int64 SlFrameLatency_BuildAt(__int64 now, __int64 buildTime);
void* SlFrameLatency_Event();
// game thread, before the frame's first command: a frame showing the game at the given time is about to be built
void SlFrameLatency_BeginFrame(__int64 shown);

// render thread, around the present
void SlFrameLatency_BeforePresent(IDirect3DDevice9* device);
void SlFrameLatency_AfterPresent();
