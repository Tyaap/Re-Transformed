#pragma once
// Not from the original game: frame capture for the automated tests (tests\run_game_tests.ps1 -Capture). The game
// thread tags each frame and asks for a burst; the render thread copies the back buffer of the next frames just
// before they are presented, and a writer thread saves them afterwards as frame_NNN.bmp with frames.csv, so the
// capture costs the frames a read-back but no file writing.

// The frame the game thread is about to render: the counter when its time was sampled, the clock's 60 Hz steps so
// far, how far towards the next (0 to 1), and whether it is a render-only frame. Queued with the frame's render
// commands, so the render thread takes it in order. Call it before the frame renders.
void SlDisplay_CaptureTag(__int64 counter, unsigned int steps, float alpha, unsigned int renderOnly);

// Captures the next frames presented into folder (made if missing); frames at most 6000 (SART_CAPTURE_WIDTH scales
// them down to that width: a long burst at a high resolution doesn't fit in memory). A burst that is still running is
// not replaced.
void SlDisplay_CaptureBegin(const char* folder, unsigned int frames);

// The game closing, its last frame handed over: a burst still being taken is written with the frames it has.
void SlDisplay_CaptureFinish();

// nonzero while a burst is being captured or written
unsigned int SlDisplay_CaptureBusy();
