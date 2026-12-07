#pragma once
// Hand-written: the command SlRenderer::Init queues for the render thread (0x7C bytes after the 0x10
// command header): a copy of the renderer's init parameters (0x2C bytes), a copy of the display's
// (0x4C bytes, the window first) and the caller's callback, which the render thread calls with the
// command once the device is up.
// The display's fields are known from SlRenderContext::CreateDevice.
#include "SlFile/Common/SlHeapAllocator.h"
#include <guiddef.h>

class SlRenderContext;
struct IDirect3D9;
struct IDirect3DDevice9;

struct SlRendererInitParams
{
	unsigned int m_listenerCount;       // +0x00 room in the render device's listener map
	SlAllocator::HeapAllocator* m_pRenderAllocator; // +0x04 0: the default
	SlAllocator::HeapAllocator* m_pGpuAllocator; // +0x08 0: the default
	unsigned int m_commandRingSize;     // +0x0C
	unsigned int m_scratchSize;         // +0x10 of each of the render thread's scratch slots
	unsigned int m_scratchCount;        // +0x14
	unsigned int m_unknown18[2];        // +0x18
	unsigned int m_stackSize;           // +0x20 of the render thread
	int m_priority;                     // +0x24
	unsigned int m_affinity;            // +0x28

	SlRendererInitParams();             // 0x00440EA0
};

struct SlDisplayInitParams
{
	void* m_window;                     // +0x00
	IDirect3D9* m_pD3D;               // +0x04 made here when 0
	IDirect3DDevice9* m_pDevice;      // +0x08 made here when 0
	unsigned int m_unknownC[2];        // +0x0C
	int m_width;                        // +0x14
	int m_height;                       // +0x18
	int m_colourBits;                   // +0x1C
	union
	{
		struct
		{
			int m_adapterGuidWord0;            // +0x20
			int m_adapterGuidWord1;            // +0x24
			int m_adapterGuidWord2;            // +0x28
			int m_adapterGuidWord3;            // +0x2C
		};
		GUID m_adapterIdentifier;       // +0x20 the adapter to use (the first when no adapter has it)
	};
	const char* m_title;                // +0x30 the window's title
	unsigned int m_fullScreen;          // +0x34
	unsigned int m_unknown38;           // +0x38
	unsigned int m_depthTarget;         // +0x3C a default depth target is made
	int m_vsync;                        // +0x40 0: present immediately
	int m_noIntZ;                       // +0x44 the "nointz" switch
	int m_presentInterval;              // +0x48 0: immediately, else 1 << (n - 1)

	SlDisplayInitParams();              // 0x00442E60
};

typedef void (*SlRendererInitCallback)(SlRenderContext& context, void* command);

struct SlRendererInitCommand
{
	SlRendererInitParams m_renderer;  // +0x00
	SlDisplayInitParams m_display;    // +0x2C
	SlRendererInitCallback m_callback;// +0x78
};
