#pragma once
// Not from the original game: the frame limit for a variable refresh rate display (G-SYNC, FreeSync, Adaptive-Sync),
// chosen by itself.
//
// Such a display shows a frame when it is ready, but only up to its highest rate: with vsync on, frames that come as
// fast as that queue up behind it, two or three frames late. NVIDIA's driver is known to hold Direct3D games with
// Reflex just under that rate by itself. It does not do so for this game on Vulkan (driver 621.47), with vsync asked
// for by the game or forced on in the driver's settings. So the game holds itself there, at the rate the driver is
// reported to choose (r - r * r / 3600 for a rate of r: 138 at 144 Hz), while the variable refresh rate is in use.
//
// Whether it is in use:
// - NVIDIA's driver says so when asked.
// - No other driver does, nor Windows. There it is seen from the display's refreshes, which Windows signals on any
//   graphics card: with frames slower than the display's rate, a variable refresh rate follows the frames, a fixed one
//   stays as it is. Frames as fast as the display tell nothing, so the limit is then tried for a second or so,
//   and kept if the refreshes follow it. That is done once each time the window or the display changes.
//
// SART_VRRCHECK=1 leaves NVIDIA's answer out (to test the other way on its cards), SART_VRRLOG names a file for what
// was seen.

struct HWND__;

// game thread, with vsync and <lowlatency> on: the shortest time between two frames, in seconds, for the display the window is on (0:
// no limit). A thread of its own finds it out: the first call starts it
double SlDisplayVrr_FramePeriod(HWND__* window);
// game thread: a frame was handed to the render thread at the given time (QueryPerformanceCounter)
void SlDisplayVrr_FrameBuilt(__int64 now);
