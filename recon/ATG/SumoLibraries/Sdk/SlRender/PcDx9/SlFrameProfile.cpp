// Not from the original game: per-frame CPU and GPU timing (see SlFrameProfile.h).
#include "SlFrameProfile.h"
#include "SlRenderProbe.h"
#include "SlDisplay_Platform.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlRenderer.h"
#include <d3d9.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <share.h>
#include <intrin.h>

namespace
{
	enum
	{
		kSlots = 64,          // frames kept; a line is written this many frames back at most
		kWriteLag = 16,       // frames waited for the render thread and the GPU before a line is written
		kGpuSlots = 8,        // timestamp query sets in flight
		kColumns = kSlFrameProfile_Columns
	};

	struct SlFrameProfileRecord
	{
		volatile LONG m_frame;  // the frame this slot holds (0: none)
		unsigned int m_renderOnly;
		__int64 m_mainStart;
		double m_mainMs;
		double m_updateMs;
		double m_buildMs;
		double m_syncMs;
		volatile LONG m_mainDone;
		double m_renderMs;
		double m_renderCpuMs;
		double m_idleMs;
		double m_limitMs;
		double m_presentMs;
		volatile LONG m_renderDone;
		double m_gpuMs;
		volatile LONG m_gpuDone;
		double m_gpuQueue;
		double m_stallMs;
		double m_partWaitMs;
		double m_latencyMs;
		volatile LONG m_latencyDone;
		double m_mark;
		unsigned int m_bench;
	};
	struct SlFrameProfileFrameTask
	{
		LONG m_frame;
		unsigned int m_bench;
	};
	double g_SlFrameProfile_mark = -1.0;
	int g_SlFrameProfile_benchRead = 0;
	double g_SlFrameProfile_benchFrom = 0.0;
	double g_SlFrameProfile_benchTo = -1.0;
	// SART_BENCH's end as "t<n>": the window ends at the first car's nth transform (0: it ends at a distance)
	unsigned int g_SlFrameProfile_benchToTransform = 0;
	unsigned int g_SlFrameProfile_transforms = 0;
	// SART_BENCH's end as "end": the window ends when a car finishes the race
	unsigned int g_SlFrameProfile_benchToFinish = 0;
	unsigned int g_SlFrameProfile_finished = 0;
	// 1 once a frame was in the window, 2 once the window has been passed
	unsigned int g_SlFrameProfile_benchState = 0;

	struct SlFrameProfileGpuSlot
	{
		IDirect3DQuery9* m_pDisjoint;
		IDirect3DQuery9* m_pFrequency;
		IDirect3DQuery9* m_pBegin;
		IDirect3DQuery9* m_pEnd;
		LONG m_frame;
		int m_state;  // 0 free, 1 begun (its frame being drawn), 2 ended (waiting for the results)
	};

	int g_SlFrameProfile_enabled = -1;
	FILE* g_SlFrameProfile_file;
	__int64 g_SlFrameProfile_frequency;
	SlFrameProfileRecord g_SlFrameProfile_records[kSlots];

	// game thread
	LONG g_SlFrameProfile_frame;
	__int64 g_SlFrameProfile_syncWait;
	LONG g_SlFrameProfile_written;
	double g_SlFrameProfile_sum[kColumns];
	double g_SlFrameProfile_max[kColumns];
	unsigned int g_SlFrameProfile_count[kColumns];
	unsigned int g_SlFrameProfile_lines;

	// render thread
	LONG g_SlFrameProfile_renderFrame;
	__int64 g_SlFrameProfile_renderStart;
	__int64 g_SlFrameProfile_renderIdle;
	__int64 g_SlFrameProfile_renderStall;  // render thread: waits for read-backs this frame
	__int64 g_SlFrameProfile_partWait;  // render thread: waits for the particles' frame end this frame
	__int64 g_SlFrameProfile_presentBegin;
	ULONG64 g_SlFrameProfile_renderCycles;  // the render thread's cycles at the last present's end
	ULONG64 g_SlFrameProfile_presentCycles;  // ... and at this present's start
	unsigned __int64 g_SlFrameProfile_tscStart;  // the time stamp counter and the performance counter at the start,
	__int64 g_SlFrameProfile_qpcStart;  // for the cycles in a millisecond
	SlFrameProfileGpuSlot g_SlFrameProfile_gpu[kGpuSlots];
	int g_SlFrameProfile_gpuOpen = -1;  // the slot begun for the frame being drawn
	unsigned int g_SlFrameProfile_gpuBroken;  // queries not supported

	SlFrameProfileRecord& SlFrameProfile_Slot(LONG frame)
	{
		return g_SlFrameProfile_records[static_cast<unsigned int>(frame) % kSlots];
	}

	void SlFrameProfile_FrameTask(SlRenderContext&, void* payload)
	{
		const SlFrameProfileFrameTask* const task = static_cast<const SlFrameProfileFrameTask*>(payload);
		g_SlFrameProfile_renderFrame = task->m_frame;
		SlRenderProbe_FrameStart(task->m_bench);
	}

	void SlFrameProfile_ReleaseQuery(IDirect3DQuery9*& query)
	{
		if (query != 0)
		{
			query->Release();
			query = 0;
		}
	}

	void SlFrameProfile_ReleaseGpu()
	{
		for (int i = 0; i < kGpuSlots; ++i)
		{
			SlFrameProfileGpuSlot& slot = g_SlFrameProfile_gpu[i];
			SlFrameProfile_ReleaseQuery(slot.m_pDisjoint);
			SlFrameProfile_ReleaseQuery(slot.m_pFrequency);
			SlFrameProfile_ReleaseQuery(slot.m_pBegin);
			SlFrameProfile_ReleaseQuery(slot.m_pEnd);
			slot.m_state = 0;
		}
		g_SlFrameProfile_gpuOpen = -1;
	}

	bool SlFrameProfile_MakeQueries(SlFrameProfileGpuSlot& slot)
	{
		if (slot.m_pEnd != 0)
		{
			return true;
		}
		IDirect3DDevice9* const device = g_SlDisplay_D3DDevice;
		if (device == 0 || device->CreateQuery(D3DQUERYTYPE_TIMESTAMPDISJOINT, &slot.m_pDisjoint) != S_OK ||
			device->CreateQuery(D3DQUERYTYPE_TIMESTAMPFREQ, &slot.m_pFrequency) != S_OK ||
			device->CreateQuery(D3DQUERYTYPE_TIMESTAMP, &slot.m_pBegin) != S_OK ||
			device->CreateQuery(D3DQUERYTYPE_TIMESTAMP, &slot.m_pEnd) != S_OK)
		{
			SlFrameProfile_ReleaseQuery(slot.m_pDisjoint);
			SlFrameProfile_ReleaseQuery(slot.m_pFrequency);
			SlFrameProfile_ReleaseQuery(slot.m_pBegin);
			SlFrameProfile_ReleaseQuery(slot.m_pEnd);
			g_SlFrameProfile_gpuBroken = 1;
			return false;
		}
		return true;
	}

	// the results that are ready, without waiting
	void SlFrameProfile_PollGpu()
	{
		for (int i = 0; i < kGpuSlots; ++i)
		{
			SlFrameProfileGpuSlot& slot = g_SlFrameProfile_gpu[i];
			if (slot.m_state != 2)
			{
				continue;
			}
			BOOL disjoint = FALSE;
			UINT64 frequency = 0;
			UINT64 begin = 0;
			UINT64 end = 0;
			const HRESULT a = slot.m_pDisjoint->GetData(&disjoint, sizeof(disjoint), 0);
			const HRESULT b = slot.m_pFrequency->GetData(&frequency, sizeof(frequency), 0);
			const HRESULT c = slot.m_pBegin->GetData(&begin, sizeof(begin), 0);
			const HRESULT d = slot.m_pEnd->GetData(&end, sizeof(end), 0);
			if (a == S_FALSE || b == S_FALSE || c == S_FALSE || d == S_FALSE)
			{
				continue;
			}
			SlFrameProfileRecord& record = SlFrameProfile_Slot(slot.m_frame);
			if (record.m_frame == slot.m_frame)
			{
				const bool good = a == S_OK && b == S_OK && c == S_OK && d == S_OK && disjoint == FALSE && frequency != 0 && end >= begin;
				record.m_gpuMs = good ? static_cast<double>(end - begin) * 1000.0 / static_cast<double>(frequency) : -1.0;
				MemoryBarrier();
				record.m_gpuDone = 1;
			}
			slot.m_state = 0;
		}
	}

	void SlFrameProfile_Accumulate(int column, double value)
	{
		if (value < 0.0)
		{
			return;
		}
		g_SlFrameProfile_sum[column] += value;
		++g_SlFrameProfile_count[column];
		if (value > g_SlFrameProfile_max[column])
		{
			g_SlFrameProfile_max[column] = value;
		}
	}

	// game thread: the lines of the frames old enough
	void SlFrameProfile_Write(LONG upTo)
	{
		for (LONG frame = g_SlFrameProfile_written + 1; frame <= upTo; ++frame)
		{
			g_SlFrameProfile_written = frame;
			SlFrameProfileRecord& record = SlFrameProfile_Slot(frame);
			if (record.m_frame != frame || record.m_mainDone == 0)
			{
				continue;
			}
			MemoryBarrier();
			const bool rendered = record.m_renderDone != 0;
			const double renderMs = rendered ? record.m_renderMs : -1.0;
			const double renderCpuMs = rendered ? record.m_renderCpuMs : -1.0;
			const double idleMs = rendered ? record.m_idleMs : -1.0;
			const double limitMs = rendered ? record.m_limitMs : -1.0;
			const double presentMs = rendered ? record.m_presentMs : -1.0;
			const double gpuMs = record.m_gpuDone != 0 ? record.m_gpuMs : -1.0;
			const double gpuQueue = rendered ? record.m_gpuQueue : -1.0;
			const double stallMs = rendered ? record.m_stallMs : -1.0;
			const double partWaitMs = rendered ? record.m_partWaitMs : -1.0;
			const double latencyMs = record.m_latencyDone != 0 ? record.m_latencyMs : -1.0;
			fprintf(g_SlFrameProfile_file, "%ld,%u,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.0f,%.3f,%.1f,%u,%.3f,%.3f\n", frame,
				record.m_renderOnly, record.m_mainMs, record.m_updateMs, record.m_buildMs, record.m_syncMs, renderMs, renderCpuMs, idleMs,
				limitMs, presentMs, gpuMs, gpuQueue, stallMs, record.m_mark, record.m_bench, partWaitMs, latencyMs);
			const double values[kColumns] = { record.m_mainMs, record.m_updateMs, record.m_buildMs, record.m_syncMs, renderMs, renderCpuMs,
				idleMs, limitMs, presentMs, gpuMs, gpuQueue, stallMs, partWaitMs, latencyMs };
			for (int i = 0; i < kColumns; ++i)
			{
				SlFrameProfile_Accumulate(i, values[i]);
			}
			++g_SlFrameProfile_lines;
		}
		if ((g_SlFrameProfile_written & 63) == 0)
		{
			fflush(g_SlFrameProfile_file);
		}
	}
}

unsigned int SlFrameProfile_Enabled()
{
	if (g_SlFrameProfile_enabled < 0)
	{
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency);
		g_SlFrameProfile_frequency = frequency.QuadPart;
		char path[MAX_PATH];
		const DWORD length = GetEnvironmentVariableA("SART_FRAMETIME_LOG", path, sizeof(path));
		// shared for reading: the test runner may read the file while the game writes it
		g_SlFrameProfile_file = length != 0 && length < sizeof(path) ? _fsopen(path, "w", _SH_DENYWR) : 0;
		if (g_SlFrameProfile_file != 0)
		{
			fprintf(g_SlFrameProfile_file, "frame,renderOnly,mainMs,updateMs,buildMs,syncMs,renderMs,renderCpuMs,idleMs,limitMs,presentMs,gpuMs,gpuQueue,stallMs,mark,bench,partWaitMs,latencyMs\n");
			g_SlFrameProfile_tscStart = __rdtsc();
			g_SlFrameProfile_qpcStart = SlFrameProfile_Now();
		}
		MemoryBarrier();
		g_SlFrameProfile_enabled = g_SlFrameProfile_file != 0 ? 1 : 0;
	}
	return g_SlFrameProfile_enabled > 0 ? 1u : 0u;
}

unsigned int SlFrameProfile_Active()
{
	return g_SlFrameProfile_enabled > 0 ? 1u : 0u;
}

__int64 SlFrameProfile_Now()
{
	LARGE_INTEGER value;
	QueryPerformanceCounter(&value);
	return value.QuadPart;
}

double SlFrameProfile_Ms(__int64 ticks)
{
	return g_SlFrameProfile_frequency != 0 ? static_cast<double>(ticks) * 1000.0 / static_cast<double>(g_SlFrameProfile_frequency) : 0.0;
}

void SlFrameProfile_BeginFrame(unsigned int renderOnly)
{
	if (SlFrameProfile_Enabled() == 0)
	{
		return;
	}
	const __int64 now = SlFrameProfile_Now();
	if (g_SlFrameProfile_frame != 0)
	{
		SlFrameProfileRecord& previous = SlFrameProfile_Slot(g_SlFrameProfile_frame);
		if (previous.m_frame == g_SlFrameProfile_frame)
		{
			previous.m_mainMs = SlFrameProfile_Ms(now - previous.m_mainStart);
			MemoryBarrier();
			previous.m_mainDone = 1;
		}
	}
	const LONG frame = ++g_SlFrameProfile_frame;
	SlFrameProfileRecord& record = SlFrameProfile_Slot(frame);
	record.m_frame = 0;
	MemoryBarrier();
	record.m_renderOnly = renderOnly;
	record.m_mainStart = now;
	record.m_mainMs = record.m_updateMs = record.m_buildMs = record.m_syncMs = 0.0;
	record.m_renderMs = record.m_renderCpuMs = record.m_idleMs = record.m_limitMs = record.m_presentMs = 0.0;
	record.m_gpuMs = -1.0;
	record.m_gpuQueue = -1.0;
	record.m_stallMs = 0.0;
	record.m_partWaitMs = 0.0;
	record.m_mark = g_SlFrameProfile_mark;
	if (g_SlFrameProfile_benchRead == 0)
	{
		g_SlFrameProfile_benchRead = 1;
		char text[64];
		const DWORD length = GetEnvironmentVariableA("SART_BENCH", text, sizeof(text));
		char end[8] = { 0 };
		if (length != 0 && length < sizeof(text) && sscanf(text, "%lf,%7s", &g_SlFrameProfile_benchFrom, end) == 2 &&
			strcmp(end, "end") == 0)
		{
			g_SlFrameProfile_benchToFinish = 1;
			g_SlFrameProfile_benchTo = 1.0e30;
		}
		else if (length != 0 && length < sizeof(text) && sscanf(text, "%lf,t%u", &g_SlFrameProfile_benchFrom, &g_SlFrameProfile_benchToTransform) == 2 &&
			g_SlFrameProfile_benchToTransform != 0)
		{
			g_SlFrameProfile_benchTo = 1.0e30;
		}
		else if (length != 0 && length < sizeof(text) && sscanf(text, "%lf,%lf", &g_SlFrameProfile_benchFrom, &g_SlFrameProfile_benchTo) != 2)
		{
			g_SlFrameProfile_benchTo = -1.0;
		}
	}
	const bool ended = g_SlFrameProfile_benchToFinish != 0 ? g_SlFrameProfile_finished != 0
		: g_SlFrameProfile_benchToTransform != 0 ? g_SlFrameProfile_transforms >= g_SlFrameProfile_benchToTransform
		: g_SlFrameProfile_mark > g_SlFrameProfile_benchTo;
	record.m_bench = g_SlFrameProfile_mark >= g_SlFrameProfile_benchFrom && !ended && g_SlFrameProfile_benchState < 2 ? 1u : 0u;
	if (record.m_bench != 0)
	{
		g_SlFrameProfile_benchState = 1;
	}
	else if (g_SlFrameProfile_benchState == 1)
	{
		g_SlFrameProfile_benchState = 2;
	}
	record.m_mainDone = record.m_renderDone = record.m_gpuDone = record.m_latencyDone = 0;
	MemoryBarrier();
	record.m_frame = frame;
	g_SlFrameProfile_syncWait = 0;
	SlFrameProfileFrameTask task;
	task.m_frame = frame;
	task.m_bench = record.m_bench;
	SlRenderer::QueueFunctionTask(&SlFrameProfile_FrameTask, &task, sizeof(task));
	if (frame > kWriteLag)
	{
		SlFrameProfile_Write(frame - kWriteLag);
	}
}

void SlFrameProfile_SetMark(double mark, unsigned int transforms, unsigned int finished)
{
	g_SlFrameProfile_mark = mark;
	g_SlFrameProfile_transforms = transforms;
	g_SlFrameProfile_finished = finished;
}

double SlFrameProfile_GetMark()
{
	return g_SlFrameProfile_mark;
}

long SlFrameProfile_GetFrame()
{
	return g_SlFrameProfile_frame;
}

void SlFrameProfile_FrameFinished(long frame, __int64 latency)
{
	SlFrameProfileRecord& record = SlFrameProfile_Slot(frame);
	if (g_SlFrameProfile_enabled > 0 && frame != 0 && record.m_frame == frame)
	{
		record.m_latencyMs = SlFrameProfile_Ms(latency);
		MemoryBarrier();
		record.m_latencyDone = 1;
	}
}

unsigned int SlFrameProfile_BenchDone()
{
	return g_SlFrameProfile_benchState == 2 ? 1u : 0u;
}

void SlFrameProfile_EndFrame(__int64 update, __int64 build)
{
	if (g_SlFrameProfile_enabled <= 0 || g_SlFrameProfile_frame == 0)
	{
		return;
	}
	SlFrameProfileRecord& record = SlFrameProfile_Slot(g_SlFrameProfile_frame);
	record.m_updateMs = SlFrameProfile_Ms(update);
	record.m_buildMs = SlFrameProfile_Ms(build - g_SlFrameProfile_syncWait);
	record.m_syncMs = SlFrameProfile_Ms(g_SlFrameProfile_syncWait);
}

void SlFrameProfile_AddSyncWait(__int64 ticks)
{
	g_SlFrameProfile_syncWait += ticks;
}

__int64 SlFrameProfile_SyncWaitThisFrame()
{
	return g_SlFrameProfile_syncWait;
}

void SlFrameProfile_AddRenderIdle(__int64 ticks)
{
	g_SlFrameProfile_renderIdle += ticks;
}

void SlFrameProfile_AddRenderStall(__int64 ticks)
{
	g_SlFrameProfile_renderStall += ticks;
}

void SlFrameProfile_AddParticleWait(__int64 ticks)
{
	g_SlFrameProfile_partWait += ticks;
}

void SlFrameProfile_PresentBegin()
{
	if (g_SlFrameProfile_enabled <= 0)
	{
		return;
	}
	g_SlFrameProfile_presentBegin = SlFrameProfile_Now();
	QueryThreadCycleTime(GetCurrentThread(), &g_SlFrameProfile_presentCycles);
	// the frame's last GPU command: the end stamp goes in before the present
	if (g_SlFrameProfile_gpuOpen >= 0)
	{
		SlFrameProfileGpuSlot& slot = g_SlFrameProfile_gpu[g_SlFrameProfile_gpuOpen];
		slot.m_pEnd->Issue(D3DISSUE_END);
		slot.m_pFrequency->Issue(D3DISSUE_END);
		slot.m_pDisjoint->Issue(D3DISSUE_END);
		slot.m_frame = g_SlFrameProfile_renderFrame;
		slot.m_state = 2;
		g_SlFrameProfile_gpuOpen = -1;
	}
}

void SlFrameProfile_PresentEnd()
{
	if (g_SlFrameProfile_enabled <= 0)
	{
		return;
	}
	const __int64 now = SlFrameProfile_Now();
	SlRenderProbe_FrameEnd();
	const LONG frame = g_SlFrameProfile_renderFrame;
	if (frame != 0 && g_SlFrameProfile_renderStart != 0)
	{
		SlFrameProfileRecord& record = SlFrameProfile_Slot(frame);
		if (record.m_frame == frame && record.m_renderDone == 0)
		{
			const __int64 busy = g_SlFrameProfile_presentBegin - g_SlFrameProfile_renderStart - g_SlFrameProfile_renderIdle;
			record.m_renderMs = SlFrameProfile_Ms(busy > 0 ? busy : 0);
			// thread cycles are time stamp counter cycles: their rate measured against the performance counter so far
			const double elapsedMs = SlFrameProfile_Ms(now - g_SlFrameProfile_qpcStart);
			const double cyclesPerMs = elapsedMs > 0.0 ? static_cast<double>(__rdtsc() - g_SlFrameProfile_tscStart) / elapsedMs : 0.0;
			record.m_renderCpuMs = cyclesPerMs > 0.0 && g_SlFrameProfile_renderCycles != 0
				? static_cast<double>(g_SlFrameProfile_presentCycles - g_SlFrameProfile_renderCycles) / cyclesPerMs : -1.0;
			record.m_idleMs = SlFrameProfile_Ms(g_SlFrameProfile_renderIdle);
			record.m_stallMs = SlFrameProfile_Ms(g_SlFrameProfile_renderStall);
			record.m_partWaitMs = SlFrameProfile_Ms(g_SlFrameProfile_partWait);
			// (limit: the original's present wait, none now; the column keeps its place)
			record.m_presentMs = SlFrameProfile_Ms(now - g_SlFrameProfile_presentBegin);
			MemoryBarrier();
			record.m_renderDone = 1;
		}
	}
	g_SlFrameProfile_renderStart = now;
	g_SlFrameProfile_renderIdle = 0;
	g_SlFrameProfile_renderStall = 0;
	g_SlFrameProfile_partWait = 0;
	QueryThreadCycleTime(GetCurrentThread(), &g_SlFrameProfile_renderCycles);
	if (g_SlFrameProfile_gpuBroken != 0)
	{
		return;
	}
	SlFrameProfile_PollGpu();
	if (frame != 0)
	{
		int pending = 0;
		for (int i = 0; i < kGpuSlots; ++i)
		{
			pending += g_SlFrameProfile_gpu[i].m_state == 2 ? 1 : 0;
		}
		SlFrameProfileRecord& record = SlFrameProfile_Slot(frame);
		if (record.m_frame == frame)
		{
			record.m_gpuQueue = static_cast<double>(pending);
		}
	}
	// the next frame's first GPU command: the begin stamp
	for (int i = 0; i < kGpuSlots; ++i)
	{
		SlFrameProfileGpuSlot& slot = g_SlFrameProfile_gpu[i];
		if (slot.m_state == 0 && SlFrameProfile_MakeQueries(slot))
		{
			slot.m_pDisjoint->Issue(D3DISSUE_BEGIN);
			slot.m_pBegin->Issue(D3DISSUE_END);
			slot.m_state = 1;
			g_SlFrameProfile_gpuOpen = i;
			break;
		}
	}
}

void SlFrameProfile_DeviceReset()
{
	if (g_SlFrameProfile_enabled <= 0)
	{
		return;
	}
	SlRenderProbe_DeviceReset();
	SlFrameProfile_ReleaseGpu();
}

unsigned int SlFrameProfile_TakeSummary(double averages[kSlFrameProfile_Columns], double maxima[kSlFrameProfile_Columns])
{
	for (int i = 0; i < kColumns; ++i)
	{
		averages[i] = g_SlFrameProfile_count[i] != 0 ? g_SlFrameProfile_sum[i] / g_SlFrameProfile_count[i] : -1.0;
		maxima[i] = g_SlFrameProfile_count[i] != 0 ? g_SlFrameProfile_max[i] : -1.0;
		g_SlFrameProfile_sum[i] = 0.0;
		g_SlFrameProfile_max[i] = 0.0;
		g_SlFrameProfile_count[i] = 0;
	}
	const unsigned int lines = g_SlFrameProfile_lines;
	g_SlFrameProfile_lines = 0;
	return lines;
}

void SlFrameProfile_Close()
{
	SlRenderProbe_Close();
	if (g_SlFrameProfile_file != 0)
	{
		// the render thread may still be writing a frame's row: it stops taking new ones first
		g_SlFrameProfile_enabled = 0;
		Sleep(100);
		fflush(g_SlFrameProfile_file);
		fclose(g_SlFrameProfile_file);
		g_SlFrameProfile_file = 0;
	}
	g_SlFrameProfile_enabled = 0;
}
