// Not from the original game: frames held until the GPU is ready for them (see SlFrameLatency.h).
#include "SlFrameLatency.h"
#include "SlFrameProfile.h"
#include "SlDisplay_Platform.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlRenderer.h"
#include "ExternalLibraries/dxvk/SlLatency.h"
#include <windows.h>

namespace
{
	enum
	{
		kFrames = 16,         // frames kept (only a few are ever under way)
		kOverlapPercent = 30, // the render thread gets a frame this much of a frame before the GPU finishes the last: the GPU
		                      // then has its first commands in time (with none it waited, for about a tenth of the frame rate)
		kLongestHoldMs = 100  // a frame's build waits no longer than this after the last one, whatever the GPU does
	};

	struct SlFrameLatencyFrame
	{
		__int64 m_shown;     // the time the frame shows
		__int64 m_started;   // when the render thread began it (0: not yet)
		long m_profile;      // its number in the frame profile
	};

	// (the lock: the game thread, the render thread and DXVK's thread that waits for the GPU)
	SRWLOCK g_SlFrameLatency_lock = SRWLOCK_INIT;
	SlFrameLatencyFrame g_SlFrameLatency_frames[kFrames];
	unsigned __int64 g_SlFrameLatency_built;     // the last frame begun by the game thread
	unsigned __int64 g_SlFrameLatency_finished;  // the last frame the GPU has finished
	__int64 g_SlFrameLatency_finishedAt;
	__int64 g_SlFrameLatency_estimate;           // how long a frame takes, from the render thread's start (or the frame
	                                             // before it finishing, when that is later) to the GPU's end
	unsigned __int64 g_SlFrameLatency_asked;     // game thread: the last frame the driver was asked about
	unsigned __int64 g_SlFrameLatency_ready;     // the last frame the driver has said to begin
	unsigned __int64 g_SlFrameLatency_drawn;     // render thread: the frame it is at
	unsigned __int64 g_SlFrameLatency_signalled; // render thread: the last frame DXVK was asked to report

	HANDLE SlFrameLatency_GetEvent()
	{
		static const HANDLE event = CreateEventA(0, FALSE, FALSE, 0);
		return event;
	}

	__int64 SlFrameLatency_Frequency()
	{
		static LARGE_INTEGER frequency;
		if (frequency.QuadPart == 0)
		{
			QueryPerformanceFrequency(&frequency);
		}
		return frequency.QuadPart;
	}

	bool SlFrameLatency_IsHolding()
	{
		return g_SlDisplay_LowLatency != 0 && g_SlDisplay_VulkanUsed != 0;
	}

	// (frames are counted for the profile's sake too, to compare with the setting off)
	bool SlFrameLatency_IsCounting()
	{
		return g_SlDisplay_VulkanUsed != 0 && (g_SlDisplay_LowLatency != 0 || SlFrameProfile_Active() != 0);
	}

	// the GPU has finished a frame (DXVK's thread), or the frame was not presented (the render thread)
	void SlFrameLatency_Finished(unsigned __int64 number)
	{
		LARGE_INTEGER now;
		QueryPerformanceCounter(&now);
		AcquireSRWLockExclusive(&g_SlFrameLatency_lock);
		if (number <= g_SlFrameLatency_finished)
		{
			ReleaseSRWLockExclusive(&g_SlFrameLatency_lock);
			return;
		}
		const SlFrameLatencyFrame frame = g_SlFrameLatency_frames[number % kFrames];
		const __int64 begun = frame.m_started > g_SlFrameLatency_finishedAt ? frame.m_started : g_SlFrameLatency_finishedAt;
		g_SlFrameLatency_estimate += (now.QuadPart - begun - g_SlFrameLatency_estimate) / 4;
		g_SlFrameLatency_finished = number;
		g_SlFrameLatency_finishedAt = now.QuadPart;
		ReleaseSRWLockExclusive(&g_SlFrameLatency_lock);
		SetEvent(SlFrameLatency_GetEvent());
		SlFrameProfile_FrameFinished(frame.m_profile, now.QuadPart - frame.m_shown);
	}

	// the driver says to begin a frame (SlLatency's thread)
	void SlFrameLatency_Ready(unsigned __int64 number)
	{
		AcquireSRWLockExclusive(&g_SlFrameLatency_lock);
		g_SlFrameLatency_ready = number;
		ReleaseSRWLockExclusive(&g_SlFrameLatency_lock);
		SetEvent(SlFrameLatency_GetEvent());
	}

	void SlFrameLatency_FrameTask(SlRenderContext&, void* payload)
	{
		const unsigned __int64 number = *static_cast<const unsigned __int64*>(payload);
		LARGE_INTEGER now;
		QueryPerformanceCounter(&now);
		g_SlFrameLatency_drawn = number;
		AcquireSRWLockExclusive(&g_SlFrameLatency_lock);
		g_SlFrameLatency_frames[number % kFrames].m_started = now.QuadPart;
		ReleaseSRWLockExclusive(&g_SlFrameLatency_lock);
		SlLatency_BeginRender(g_SlDisplay_D3DDevice, number);
	}
}

void* SlFrameLatency_Event()
{
	return SlFrameLatency_IsHolding() ? SlFrameLatency_GetEvent() : 0;
}

__int64 SlFrameLatency_BuildAt(__int64 now, __int64 buildTime)
{
	if (!SlFrameLatency_IsHolding())
	{
		return now;
	}
	AcquireSRWLockShared(&g_SlFrameLatency_lock);
	const unsigned __int64 built = g_SlFrameLatency_built;
	const unsigned __int64 finished = g_SlFrameLatency_finished;
	const SlFrameLatencyFrame frame = g_SlFrameLatency_frames[built % kFrames];
	const __int64 finishedAt = g_SlFrameLatency_finishedAt;
	const __int64 estimate = g_SlFrameLatency_estimate;
	const unsigned __int64 ready = g_SlFrameLatency_ready;
	ReleaseSRWLockShared(&g_SlFrameLatency_lock);
	if (SlLatency_IsDriver())
	{
		if (g_SlFrameLatency_asked != built + 1)
		{
			g_SlFrameLatency_asked = built + 1;
			SlLatency_RequestFrame(built + 1, &SlFrameLatency_Ready);
		}
		return ready > built ? now : frame.m_shown + SlFrameLatency_Frequency() * kLongestHoldMs / 1000;
	}
	if (finished >= built)
	{
		return now;
	}
	// (a late guess costs little: the frame finishing ends the wait)
	const __int64 longest = frame.m_shown + SlFrameLatency_Frequency() * kLongestHoldMs / 1000;
	if (built - finished > 1 || frame.m_started == 0)
	{
		return longest;
	}
	const __int64 begun = frame.m_started > finishedAt ? frame.m_started : finishedAt;
	const __int64 at = begun + estimate * (100 - kOverlapPercent) / 100 - buildTime;
	return at < longest ? at : longest;
}

void SlFrameLatency_BeginFrame(__int64 shown)
{
	if (!SlFrameLatency_IsCounting())
	{
		return;
	}
	AcquireSRWLockExclusive(&g_SlFrameLatency_lock);
	const unsigned __int64 number = ++g_SlFrameLatency_built;
	SlFrameLatencyFrame& frame = g_SlFrameLatency_frames[number % kFrames];
	frame.m_shown = shown;
	frame.m_started = 0;
	frame.m_profile = SlFrameProfile_GetFrame();
	ReleaseSRWLockExclusive(&g_SlFrameLatency_lock);
	SlLatency_BeginBuild(number);
	SlRenderer::QueueFunctionTask(&SlFrameLatency_FrameTask, &number, sizeof(number));
}

void SlFrameLatency_EndFrame()
{
	if (SlFrameLatency_IsCounting())
	{
		SlLatency_EndBuild(g_SlFrameLatency_built);
	}
}

void SlFrameLatency_BeforePresent(IDirect3DDevice9* device)
{
	if (g_SlFrameLatency_drawn > g_SlFrameLatency_signalled)
	{
		g_SlFrameLatency_signalled = g_SlFrameLatency_drawn;
		SlLatency_BeforePresent(device, g_SlFrameLatency_drawn, &SlFrameLatency_Finished);
	}
}

void SlFrameLatency_AfterPresent()
{
	// (no present: the device is lost or being reset, or the window has closed)
	if (g_SlFrameLatency_drawn > g_SlFrameLatency_signalled)
	{
		g_SlFrameLatency_signalled = g_SlFrameLatency_drawn;
		SlFrameLatency_Finished(g_SlFrameLatency_drawn);
	}
}
