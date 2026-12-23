#pragma once
// Not from the original game: per-frame CPU and GPU timing for the automated tests (tests\run_game_tests.ps1).
// With SART_FRAMETIME_LOG set to a file, every frame gets one CSV line, written about 16 frames late (when its
// GPU time has come back):
//
//   frame       the game thread's frame number
//   renderOnly  1 for an uncapped frame that ran no update
//   mainMs      game thread, start of this frame to start of the next
//   updateMs    game thread: clock, update and synchronised update (0 on a render-only frame)
//   buildMs     game thread: interpolation and render traversal, without the wait below
//   syncMs      game thread waiting for the render thread at the frame hand-over
//   renderMs    render thread busy on this frame: its commands and draw calls, without waits and present
//   renderCpuMs the part of renderMs the render thread was running on a CPU (thread cycle count). Drivers may
//               spin while they wait for the GPU, so close to renderMs does not prove the CPU is the limit
//   idleMs      render thread waiting for the game thread
//   limitMs     0: the original's present wait (the frame cap is the game thread's now); the column keeps its place
//   presentMs   render thread inside IDirect3DDevice9::Present (vsync, or a GPU queue that is full)
//   gpuMs       GPU, from the frame's first command to its last (timestamp queries; -1 when unavailable)
//   gpuQueue    frames presented whose GPU work was still unfinished just after this frame's present (this one
//               included): 1 means the GPU keeps up, 2 or more that frames queue for it (the GPU is the limit)
//   stallMs     the part of renderMs spent waiting for the GPU to read results back (the tone mapping's luminance)
//   mark        what the game marked the frame with (SlFrameProfile_SetMark: the first car's race distance in m)
//   bench       1 inside the benchmark window, SART_BENCH: "from,to" (the mark from and to), "from,t<n>" (from the
//               mark until the first car's nth transform) or "from,end" (from the mark until a car finishes the
//               race); the window is passed once only
//   partWaitMs  the part of renderMs spent waiting for the particles' frame end (SeParticleManager::RenderTaskOnRender)
//   latencyMs   from the time the frame shows (its build's start) to the GPU finishing it (SlFrameLatency.h; the Vulkan
//               renderer only, else -1)
//
// The game thread's frame N is drawn by the render thread while the game thread builds N+1, so the columns
// of one line are the same frame on both threads.

// nonzero when SART_FRAMETIME_LOG is set (read on first use, on the game thread)
unsigned int SlFrameProfile_Enabled();
// nonzero once enabled (any thread; never reads the setting)
unsigned int SlFrameProfile_Active();

// the QueryPerformanceCounter value and its frequency
__int64 SlFrameProfile_Now();
double SlFrameProfile_Ms(__int64 ticks);

// game thread: a frame starts (queues the frame number for the render thread) ...
void SlFrameProfile_BeginFrame(unsigned int renderOnly);
// ... and ends with its times in counter ticks
void SlFrameProfile_EndFrame(__int64 update, __int64 build);
// game thread: the mark of the frames built from now (the race sets the first car's race distance), the first
// car's transforms so far and whether any car has finished the race
void SlFrameProfile_SetMark(double mark, unsigned int transforms, unsigned int finished);
// game thread: the mark last set (-1 before the race sets one)
double SlFrameProfile_GetMark();
// game thread: the number of the frame begun last (0: none)
long SlFrameProfile_GetFrame();
// any thread: the GPU has finished a frame, so long after the time it shows
void SlFrameProfile_FrameFinished(long frame, __int64 latency);
// game thread: nonzero once the benchmark window has been passed (the self-test then quits)
unsigned int SlFrameProfile_BenchDone();
// game thread: time spent waiting for the render thread (SlRenderer::Sync)
void SlFrameProfile_AddSyncWait(__int64 ticks);
// game thread: the wait counted since the frame began
__int64 SlFrameProfile_SyncWaitThisFrame();

// render thread: time spent waiting for the game thread
void SlFrameProfile_AddRenderIdle(__int64 ticks);
// render thread: time it waited for the GPU to read something back
void SlFrameProfile_AddRenderStall(__int64 ticks);
// render thread: time it waited for the particles' frame end (SeParticleManager::RenderTaskOnRender)
void SlFrameProfile_AddParticleWait(__int64 ticks);
// render thread, in the present: on entry, after Present
void SlFrameProfile_PresentBegin();
void SlFrameProfile_PresentEnd();
// render thread: the device is about to be reset (queries released, made again later)
void SlFrameProfile_DeviceReset();

// game thread, about once a second: averages and maxima since the last call, for the self-test log
// (main, update, build, sync, render, renderCpu, idle, limit, present, gpu in ms, gpuQueue in frames, stall, partWait, latency in ms).
// Returns the frames counted.
enum { kSlFrameProfile_Columns = 14 };
unsigned int SlFrameProfile_TakeSummary(double averages[kSlFrameProfile_Columns], double maxima[kSlFrameProfile_Columns]);

// game thread: the file is closed (at exit)
void SlFrameProfile_Close();
