#pragma once
// Not from the original game: what the render thread spends its time on, for benchmarks (tests\render_bench.ps1).
// With SART_RENDER_PROBE set to a file, and only for the frames inside the benchmark window (SlFrameProfile_SetMark,
// SART_BENCH):
//   - every Direct3D 9 device call that sets state or draws is counted and timed, and a call that sets what is
//     already set is counted as redundant (the device's vtable is patched; the calls themselves are unchanged)
//   - the render thread is sampled about 2000 times a second: where it is, and the game code return addresses on
//     its stack (for time inside the driver), raw for tests\render_probe.py to name from the .map file
// The file is written when the game closes.
struct IDirect3DDevice9;

// after the device is made (any thread, once)
void SlRenderProbe_Attach(IDirect3DDevice9* device);
// render thread, as each frame's commands start: whether the frame is in the window
void SlRenderProbe_FrameStart(unsigned int inWindow);
// render thread, after the frame's present
void SlRenderProbe_FrameEnd();
// render thread: the device was reset (the state it holds is the defaults again)
void SlRenderProbe_DeviceReset();
// game thread, at exit: the file is written
void SlRenderProbe_Close();
