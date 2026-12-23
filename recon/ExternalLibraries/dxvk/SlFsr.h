#pragma once
// Not in the original game: AMD's FSR 3.1 (FidelityFX SDK), which makes a picture of the screen's size from smaller ones of
// several frames. Its Vulkan library (amd_fidelityfx_vk.dll, beside the exe) is loaded when it is first asked for, and
// its commands go into DXVK's. Only in the 64-bit build: AMD makes no 32-bit library.

struct IDirect3DDevice9;
struct IDirect3DTexture9;
struct SlFsrContext;  // one view's earlier frames

struct SlFsrFrame
{
	IDirect3DTexture9* m_pColour;    // linear light, m_width by m_height as the next two
	IDirect3DTexture9* m_pDepth;     // R32F
	IDirect3DTexture9* m_pMotion;    // from where a pixel is to where it was, in the picture's widths and heights
	IDirect3DTexture9* m_pReactive;  // R16F, 0 to 1: how little of the earlier frames to use (what has no motion of its own)
	IDirect3DTexture9* m_pOutput;    // a 16-bit float render target
	unsigned int m_width;
	unsigned int m_height;
	unsigned int m_outputWidth;
	unsigned int m_outputHeight;
	float m_jitterX;                 // how far the picture is moved, in its pixels to the right and down
	float m_jitterY;
	float m_milliseconds;            // since the last frame
	float m_near;
	float m_far;
	float m_fovY;                    // radians
	bool m_reset;                    // nothing of the earlier frames is to be used
};

// whether the library is there
bool SlFsr_IsAvailable();
// device: DXVK's. context: made when it is 0 or for other sizes. False when FSR can't be used; the output is untouched
bool SlFsr_Upscale(IDirect3DDevice9* device, SlFsrContext*& context, const SlFsrFrame& frame);
void SlFsr_Release(SlFsrContext*& context);
