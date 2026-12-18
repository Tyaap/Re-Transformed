// Not from the original game: the recording for the long flicker test (SlDisplayWatch.h).
#include <windows.h>
#include "SlDisplayWatch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace
{
	const unsigned int kWidth = 384;     // the recorded frames', at most
	const unsigned int kReadBacks = 4;   // copies on their way from the GPU
	const unsigned int kQueued = 128;    // frames waiting to be written (the disk busy for two seconds)
	const unsigned int kHalvings = 4;

	struct ReadBack
	{
		IDirect3DSurface9* m_surface;
		SlDisplayWatchFrame m_frame;
		unsigned int m_taken;
	};

	FILE* g_file;
	IDirect3DSurface9* g_steps[kHalvings + 1];  // the back buffer halved until it is small, so that every pixel counts
	unsigned int g_stepCount;
	unsigned int g_backWidth;
	unsigned int g_backHeight;
	unsigned int g_width;
	unsigned int g_height;
	ReadBack g_readBacks[kReadBacks];
	unsigned int g_next;
	unsigned int g_number;
	__int64 g_firstCounter;
	float g_exposure;

	unsigned char* g_queue[kQueued];  // a SlDisplayWatchFrame and its pixels
	size_t g_queueBytes[kQueued];
	volatile LONG g_queueIn;
	volatile LONG g_queueOut;
	HANDLE g_queueEvent;
	HANDLE g_writer;
	volatile LONG g_finish;

	DWORD WINAPI Writer(void*)
	{
		for (;;)
		{
			while (g_queueOut != g_queueIn)
			{
				const unsigned int slot = static_cast<unsigned int>(g_queueOut) % kQueued;
				fwrite(g_queue[slot], 1, g_queueBytes[slot], g_file);
				InterlockedIncrement(&g_queueOut);
			}
			if (g_finish != 0)
			{
				return 0;
			}
			WaitForSingleObject(g_queueEvent, 100);
		}
	}

	bool Create(IDirect3DDevice9* device, const D3DSURFACE_DESC& back)
	{
		SlDisplayWatch_Release();
		g_backWidth = back.Width;
		g_backHeight = back.Height;
		g_width = back.Width < kWidth ? back.Width : kWidth;
		g_height = back.Height * g_width / back.Width;
		unsigned int width = back.Width;
		unsigned int height = back.Height;
		while (g_stepCount < kHalvings && width >= g_width * 2)
		{
			const bool last = width < g_width * 4;
			width = last ? g_width : width / 2;
			height = last ? g_height : height / 2;
			if (device->CreateRenderTarget(width, height, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &g_steps[g_stepCount], 0) != D3D_OK)
			{
				return false;
			}
			++g_stepCount;
		}
		if (width != g_width || g_stepCount == 0)
		{
			if (device->CreateRenderTarget(g_width, g_height, D3DFMT_X8R8G8B8, D3DMULTISAMPLE_NONE, 0, FALSE, &g_steps[g_stepCount], 0) != D3D_OK)
			{
				return false;
			}
			++g_stepCount;
		}
		for (unsigned int i = 0; i < kReadBacks; ++i)
		{
			if (device->CreateOffscreenPlainSurface(g_width, g_height, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &g_readBacks[i].m_surface, 0) != D3D_OK)
			{
				return false;
			}
		}
		return true;
	}

	// the copy taken kReadBacks - 1 frames ago, to the writer (left out when the disk is behind)
	void HandOn(ReadBack& readBack)
	{
		const unsigned int slot = static_cast<unsigned int>(g_queueIn) % kQueued;
		D3DLOCKED_RECT locked;
		if (g_queueIn - g_queueOut >= static_cast<LONG>(kQueued) || readBack.m_surface->LockRect(&locked, 0, D3DLOCK_READONLY) != D3D_OK)
		{
			return;
		}
		const size_t bytes = sizeof(SlDisplayWatchFrame) + g_width * g_height * 3;
		if (g_queueBytes[slot] != bytes)
		{
			free(g_queue[slot]);
			g_queue[slot] = static_cast<unsigned char*>(malloc(bytes));
			g_queueBytes[slot] = g_queue[slot] != 0 ? bytes : 0;
		}
		if (g_queue[slot] != 0)
		{
			memcpy(g_queue[slot], &readBack.m_frame, sizeof(SlDisplayWatchFrame));
			unsigned char* out = g_queue[slot] + sizeof(SlDisplayWatchFrame);
			for (unsigned int y = 0; y < g_height; ++y)
			{
				const unsigned char* in = static_cast<const unsigned char*>(locked.pBits) + y * locked.Pitch;
				for (unsigned int x = 0; x < g_width; ++x, in += 4, out += 3)
				{
					out[0] = in[0];
					out[1] = in[1];
					out[2] = in[2];
				}
			}
			InterlockedIncrement(&g_queueIn);
			SetEvent(g_queueEvent);
		}
		readBack.m_surface->UnlockRect();
	}
}

unsigned int SlDisplayWatch_Active()
{
	static int s_active = -1;
	if (s_active < 0)
	{
		const char* const path = getenv("SART_WATCH");
		s_active = path != 0 && path[0] != 0 ? 1 : 0;
	}
	return static_cast<unsigned int>(s_active);
}

void SlDisplayWatch_Exposure(float scale)
{
	g_exposure = scale;
}

void SlDisplayWatch_Present(IDirect3DDevice9* device, __int64 presentCounter, unsigned int tick, float alpha, unsigned int renderOnly)
{
	if (SlDisplayWatch_Active() == 0 || g_finish != 0)
	{
		return;
	}
	if (g_writer == 0)
	{
		g_file = fopen(getenv("SART_WATCH"), "wb");
		if (g_file == 0)
		{
			g_finish = 1;
			return;
		}
		setvbuf(g_file, 0, _IOFBF, 4 << 20);
		g_firstCounter = presentCounter;
		g_queueEvent = CreateEventA(0, FALSE, FALSE, 0);
		g_writer = CreateThread(0, 0, Writer, 0, 0, 0);
	}
	LARGE_INTEGER frequency;
	QueryPerformanceFrequency(&frequency);
	SlDisplayWatchFrame frame;
	frame.m_magic = 0x4D524657;
	frame.m_number = g_number++;
	frame.m_presentMs = static_cast<double>(presentCounter - g_firstCounter) * 1000.0 / static_cast<double>(frequency.QuadPart);
	frame.m_tick = tick;
	frame.m_alpha = alpha;
	frame.m_renderOnly = renderOnly;
	frame.m_exposure = g_exposure;
	IDirect3DSurface9* back = 0;
	if (device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back) != D3D_OK)
	{
		return;
	}
	D3DSURFACE_DESC desc;
	back->GetDesc(&desc);
	if ((g_stepCount != 0 && desc.Width == g_backWidth && desc.Height == g_backHeight) || Create(device, desc))
	{
		ReadBack& readBack = g_readBacks[g_next];
		if (readBack.m_taken != 0)
		{
			HandOn(readBack);
		}
		frame.m_width = g_width;
		frame.m_height = g_height;
		readBack.m_frame = frame;
		readBack.m_taken = 1;
		IDirect3DSurface9* from = back;
		for (unsigned int i = 0; i < g_stepCount; ++i)
		{
			if (device->StretchRect(from, 0, g_steps[i], 0, D3DTEXF_LINEAR) != D3D_OK)
			{
				readBack.m_taken = 0;
			}
			from = g_steps[i];
		}
		if (device->GetRenderTargetData(from, readBack.m_surface) != D3D_OK)
		{
			readBack.m_taken = 0;
		}
		g_next = (g_next + 1) % kReadBacks;
	}
	else
	{
		SlDisplayWatch_Release();
	}
	back->Release();
}

void SlDisplayWatch_Release()
{
	for (unsigned int i = 0; i < g_stepCount; ++i)
	{
		g_steps[i]->Release();
		g_steps[i] = 0;
	}
	g_stepCount = 0;
	for (unsigned int i = 0; i < kReadBacks; ++i)
	{
		if (g_readBacks[i].m_surface != 0)
		{
			g_readBacks[i].m_surface->Release();
			g_readBacks[i].m_surface = 0;
		}
		g_readBacks[i].m_taken = 0;
	}
	g_next = 0;
}

void SlDisplayWatch_Finish()
{
	if (g_writer != 0)
	{
		InterlockedExchange(&g_finish, 1);
		SetEvent(g_queueEvent);
		WaitForSingleObject(g_writer, 10000);
		fflush(g_file);
	}
}
