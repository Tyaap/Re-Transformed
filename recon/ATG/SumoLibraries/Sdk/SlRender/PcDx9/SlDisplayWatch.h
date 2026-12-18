#pragma once
// Not from the original game: every frame presented, scaled down, recorded for as long as the game runs, for the
// long flicker test (tests\watch_flicker.ps1). SART_WATCH names the file. Nothing waits for the GPU: a frame's copy is
// read three frames later, and written by its own thread.
//
// The file: for each frame a SlDisplayWatchFrame, then its pixels (24-bit BGR rows, top first, no padding).
#include <d3d9.h>

struct SlDisplayWatchFrame
{
	unsigned int m_magic;    // 'WFRM'
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_number;   // frames presented before it: a number left out is a frame that was not recorded
	double m_presentMs;      // when it was presented, from the first
	unsigned int m_tick;     // the time shown (SlDisplay_CaptureTag)
	float m_alpha;
	unsigned int m_renderOnly;
	float m_exposure;        // the tone mapping scale the frame was drawn with
};

// nonzero: SART_WATCH is set
unsigned int SlDisplayWatch_Active();

// render thread: the tone mapping scale of the frame being drawn
void SlDisplayWatch_Exposure(float scale);

// render thread, just before the present: takes the back buffer's copy, and hands on the one of three frames ago
void SlDisplayWatch_Present(IDirect3DDevice9* device, __int64 presentCounter, unsigned int tick, float alpha, unsigned int renderOnly);

// render thread, before a device reset: the surfaces released (the frames in them are lost)
void SlDisplayWatch_Release();

// the game closing: the frames handed on are written
void SlDisplayWatch_Finish();
