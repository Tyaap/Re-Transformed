#pragma once
// Not in the original game: the libraries that make a picture of the screen's size from smaller ones of several frames.
// They are DLLs beside the exe, loaded when chosen (DLSS's by NVIDIA's driver); their commands go into
// DXVK's. Only in the 64-bit build: none of them has a 32-bit library.

struct IDirect3DDevice9;
struct IDirect3DTexture9;
struct SlUpscalerContext;  // one view's earlier frames

// the values of the upscaler setting
enum SlUpscaler
{
	kSlUpscaler_Off,   // a smaller scene is only stretched, after the anti-aliasing
	kSlUpscaler_FSR,   // AMD's FSR 4 or, on cards that can't run it, 3.1 (SlFsr.cpp)
	kSlUpscaler_DLSS,  // NVIDIA's DLSS (SlDlss.cpp)
	kSlUpscaler_XeSS,  // Intel's XeSS (SlXess.cpp)
	kSlUpscaler_Count
};

struct SlUpscalerFrame
{
	IDirect3DTexture9* m_pColour;    // linear light, m_width by m_height as the next three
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

// Before the device is made: DLSS and XeSS need Vulkan extensions that DXVK doesn't turn on
void SlUpscaler_Choose(unsigned int upscaler);
// Before DXVK's instance is made: whether the chosen one draws nothing while DXVK uses VK_EXT_descriptor_heap (DLSS)
bool SlUpscaler_IsWithoutDescriptorHeap();
// whether the chosen one's library is there and the device has what it needs
bool SlUpscaler_IsAvailable();
// device: DXVK's. context: made when it is 0 or for other sizes. False when it can't be used; the output is untouched
bool SlUpscaler_Upscale(IDirect3DDevice9* device, SlUpscalerContext*& context, const SlUpscalerFrame& frame);
void SlUpscaler_Release(SlUpscalerContext*& context);
