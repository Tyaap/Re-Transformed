#pragma once

struct IDirect3DDevice9;
class SlRenderContext;

class SlDisplay_Platform
{
public:
	static void ResizeTask(SlRenderContext& context, void* data);  // 0x00443440
	static void ResetLostDevice(SlRenderContext& context);  // 0x00443F90
	static void ResetDevice(SlRenderContext& context);  // 0x004434B0
	static void ShutdownTask(SlRenderContext& context, void* data);  // 0x00443970
	static void IssueEventQuery();  // 0x00443A90
	static void WaitForEventQuery();  // 0x00443AC0
};

void SlDisplay_Platform_Present(SlRenderContext& context, void* data);  // 0x00443C20
void SlScene_FlushPrims(SlRenderContext& context, void*);  // 0x00443F60
void SlRenderer_LockDevice(int lock);  // 0x00443460
void SlScene_QueuePrimFlush();  // 0x00447EB0

template <class T>
class SlResPtr;
class SlTexture;
extern SlResPtr<SlTexture> g_SlDefaultColourTarget;  // 0x00EBFF88
extern SlResPtr<SlTexture> g_SlDefaultDepthTarget;  // 0x00EBFF8C
extern IDirect3DDevice9* g_SlDisplay_D3DDevice;  // 0x00E99054
// Not from the original game: the uncapped frame rate work (SlDisplay_Platform.cpp).
extern double g_SlDisplay_MinPresentTime;
extern unsigned int g_SlDisplay_FullScreenRefresh;
// Not from the original game: nonzero asks for Direct3D 9 on Vulkan (DXVK, ExternalLibraries\dxvk\SlDxvk.h);
// g_SlDisplay_VulkanUsed is nonzero when the device was made through it
extern unsigned int g_SlDisplay_Vulkan;
extern unsigned int g_SlDisplay_VulkanUsed;
// Not from the original game: nonzero lets DXVK's dynamic buffers use Resizable BAR (SlDxvk_Direct3DCreate9)
extern unsigned int g_SlDisplay_VulkanResizableBar;
// Not from the original game: nonzero holds each frame until the GPU is ready for it (the <lowlatency> setting, an
// SlLatencySetting: SlFrameLatency.h)
extern unsigned int g_SlDisplay_LowLatency;

// SlDisplay::Present's data (SlDisplay_Platform_Present): the window IDirect3DDevice9::Present
// draws to and whether the back buffer flips (no data: the device's own window, flipped)
struct SlDisplayPresentParams
{
	explicit SlDisplayPresentParams(void* hDestWindow) : m_hDestWindow(hDestWindow), m_flip(1) {}

	void* m_hDestWindow; // +0x00
	int m_flip; // +0x04
};
extern int g_SlDisplay_Platform_WindowClosed;  // 0x00E9A900
