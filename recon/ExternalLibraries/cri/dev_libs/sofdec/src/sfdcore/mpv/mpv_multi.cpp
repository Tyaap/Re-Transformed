// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists.
//
// A multi-decoder (0x4D80 bytes, 32 in a static pool): in use, the decoder's slice interface
// (+0x4: decode a slice, make a context, release it), its threads' affinity (+0x8; 0x5A5A5A5A
// until set), aborted (+0xC), the next slice to decode (+0x80), the slices (+0x100 the limit,
// +0x104 the count; 0x80 bytes each from +0x280: the offset, then the results +0x294 ..), two
// copies of the picture's joint (+0x180 the one scanned, +0x200 the one the workers copy).
// The workers (3, 0x80 bytes each): a delegate thread, the call running on it, its processor,
// the delegate's work.
#include "CriApi.h"
#include "CriMpvDecoder.h"
#include <string.h>
#include <windows.h>

extern "C"
{
	struct MpvMultiArgument
	{
		MpvMulti* m_multi;
		MpvDecoder* m_context;
	};

	MpvMultiWorker* g_mpvmulti_Workers;                             // 0x00E98668
	int g_mpvmulti_NumWorkers;                                      // 0x00E9866C
	MpvMulti* g_mpvmulti_Pool;                                      // 0x00E98670
	CRITICAL_SECTION* g_mpvmulti_Lock;                                          // 0x00E98674
	int g_mpvmulti_InitCount;                                       // 0x00E98678
	unsigned char g_mpvmulti_LockWork[0x1C];                        // 0x00DFD3C8
	int g_mpvmulti_Threads;                                         // 0x00DFD3E4
	unsigned char g_mpvmulti_WorkerWork[0x180 + 0x80];              // 0x00DFD3E8 the workers, at its first 128-byte boundary
	unsigned char g_mpvmulti_PoolWork[0x9B000 + 0x80];              // 0x00DFD5E8 the pool, likewise

	void mpvmulti_DecServer(void* work);
}

extern "C"
{
	void mpvmulti_lock()
	{
		CRICRS_Enter(g_mpvmulti_Lock);
	}

	void mpvmulti_unlock()
	{
		CRICRS_Leave(g_mpvmulti_Lock);
	}

	DWORD mpvmulti_GetNumberOfProcessors()
	{
		SYSTEM_INFO info;
		GetSystemInfo(&info);
		return info.dwNumberOfProcessors;
	}

	// the workers bound to the processors of the mask, one each in turn (32 when it runs out)
	void MPVMULTI_SetAffinity(MpvMulti* multi, unsigned int mask)
	{
		if (multi->m_affinity != mask)
		{
			unsigned int cpu = 0;
			multi->m_affinity = mask;
			for (int i = 0; i < g_mpvmulti_NumWorkers; ++i)
			{
				while (cpu < 0x20)
				{
					if ((mask & 1 << cpu) != 0)
					{
						CRIDLG_SetAffinity(g_mpvmulti_Workers[i].m_dlg, 1 << cpu);
						break;
					}
					++cpu;
				}
				g_mpvmulti_Workers[i].m_processor = cpu;
				++cpu;
			}
		}
	}

	void MPVMULTI_RequestStop(MpvMulti* multi)
	{
		multi->m_aborted = 1;
		mpvmulti_lock();
		multi->m_next = 0x96;
		mpvmulti_unlock();
	}

	// a free multi-decoder of the pool, cleared and marked in use
	MpvMulti* mpvmulti_CreateMulti()
	{
		for (int i = 0; i < 0x20; ++i)
		{
			MpvMulti* const multi = g_mpvmulti_Pool + i;
			if (multi->m_inUse == 0)
			{
				memset(multi, 0, sizeof(MpvMulti));
				multi->m_inUse = 1;
				return multi;
			}
		}
		return 0;
	}

	void MPVMULTI_Destroy(MpvMulti* multi)
	{
		multi->m_inUse = 0;
	}

	// the picture's joint copied twice (the one scanned for slices, the one the workers start from)
	MpvSjObject* mpvmulti_CopyWorkSj(MpvMulti* multi, SJ sj)
	{
		SJCRS_Lock();
		multi->m_scanSj = *static_cast<const MpvSjObject*>(sj);
		multi->m_workerSj = *static_cast<const MpvSjObject*>(sj);
		SJCRS_Unlock();
		return &multi->m_scanSj;
	}

	// a slice to decode at the offset given (at most 150)
	int mpvmulti_RequestDecSlice(MpvMulti* multi, int offset)
	{
		const int count = multi->m_count;
		if (count >= 0x96)
		{
			return -1;
		}
		multi->m_tasks[count].m_offset = offset;
		MpvMultiTask* const task = &multi->m_tasks[count];
		task->m_decoded = 0;
		task->m_errors = 0;
		task->m_rangeStart = 0;
		task->m_rangeEnd = 0;
		multi->m_count = count + 1;
		return 0;
	}

	// the next slice for a worker: its number and a joint at its start; 1 when none is left
	int mpvmulti_GetNextTask(MpvMulti* multi, MpvSjObject* sj, int* index)
	{
		mpvmulti_lock();
		const int next = multi->m_next;
		if (next < multi->m_limit && next < multi->m_count)
		{
			*index = next;
			*sj = multi->m_workerSj;
			MPV_MoveChunk2(sj, 1, multi->m_tasks[next].m_offset);
			multi->m_next = next + 1;
			mpvmulti_unlock();
			return 0;
		}
		mpvmulti_unlock();
		return 1;
	}

	// the gaps between the list's ranges (count +0x100; 0x80 bytes each, the start and end at
	// +0x29C / +0x2A0) up to the last given are sent to the target (the list's object +0x4, slot 3)
	void mpvmulti_ConcealTaskGap(int last, MpvDecoder* target, const MpvMulti* list)
	{
		if (list->m_aborted != 0)
		{
			return;
		}
		const MpvSendGapFn send = list->m_interface->m_sendGap;
		int end = -1;
		for (int i = 0; i < list->m_limit; ++i)
		{
			if (end + 1 < list->m_tasks[i].m_rangeStart)
			{
				send(target, end, list->m_tasks[i].m_rangeStart);
			}
			if (end < list->m_tasks[i].m_rangeEnd)
			{
				end = list->m_tasks[i].m_rangeEnd;
			}
		}
		if (end < last)
		{
			send(target, end, last + 1);
		}
	}

	// the multi-threaded decoding set up once, with more than one processor: the lock, the pool and
	// three delegate threads
	void MPVMULTI_Init()
	{
		++g_mpvmulti_InitCount;
		if (g_mpvmulti_InitCount == 1 && 1 < static_cast<int>(mpvmulti_GetNumberOfProcessors()))
		{
			g_mpvmulti_Lock = CRICRS_Create(g_mpvmulti_LockWork, 0x1C);
			g_mpvmulti_Pool = reinterpret_cast<MpvMulti*>(reinterpret_cast<unsigned int>(g_mpvmulti_PoolWork + 0x7F) & 0xFFFFFF80);
			memset(g_mpvmulti_Pool, 0, 0x9B000);
			g_mpvmulti_Workers = reinterpret_cast<MpvMultiWorker*>(reinterpret_cast<unsigned int>(g_mpvmulti_WorkerWork + 0x7F) & 0xFFFFFF80);
			memset(g_mpvmulti_Workers, 0, 0x180);
			g_mpvmulti_NumWorkers = 3;
			CRIDLG_Init();
			g_mpvmulti_Threads = g_mpvmulti_NumWorkers;
			for (int i = 0; i < g_mpvmulti_NumWorkers; ++i)
			{
				CriDelegateObj* const dlg = CRIDLG_Create(g_mpvmulti_Workers[i].m_dlgWork, 0x50);
				g_mpvmulti_Workers[i].m_dlg = dlg;
				if (dlg == 0)
				{
					MPVERR_SetCode(0, static_cast<int>(0xFF030602));
					return;
				}
			}
		}
	}

	void MPVMULTI_Finish()
	{
		--g_mpvmulti_InitCount;
		if (g_mpvmulti_InitCount == 0)
		{
			if (static_cast<int>(mpvmulti_GetNumberOfProcessors()) <= 1)
			{
				return;
			}
			if (g_mpvmulti_Lock != 0)
			{
				CRICRS_Destroy(g_mpvmulti_Lock);
				g_mpvmulti_Lock = 0;
			}
			for (int i = g_mpvmulti_NumWorkers - 1; i >= 0; --i)
			{
				if (g_mpvmulti_Workers[i].m_dlg != 0)
				{
					CRIDLG_Destroy(g_mpvmulti_Workers[i].m_dlg);
					g_mpvmulti_Workers[i].m_dlg = 0;
				}
			}
			CRIDLG_Finish();
		}
		if (g_mpvmulti_InitCount < 0)
		{
			g_mpvmulti_InitCount = 0;
		}
	}

	MpvMulti* MPVMULTI_Create()
	{
		if (1 < static_cast<int>(mpvmulti_GetNumberOfProcessors()))
		{
			MpvMulti* const multi = mpvmulti_CreateMulti();
			if (multi != 0)
			{
				multi->m_affinity = 0x5A5A5A5A;
				return multi;
			}
			MPVERR_SetCode(0, static_cast<int>(0xFF030601));
		}
		return 0;
	}

	// a worker: slices decoded with its context until none is left, the decoding fails or it is
	// aborted
	void mpvmulti_DecServer(void* work)
	{
		MpvMultiArgument* const argument = static_cast<MpvMultiArgument*>(work);
		MpvMulti* const multi = argument->m_multi;
		MpvDecoder* const context = argument->m_context;
		while (multi->m_aborted == 0)
		{
			MpvSjObject sj;
			int index;
			if (mpvmulti_GetNextTask(multi, &sj, &index) != 0)
			{
				return;
			}
			int result[6];
			multi->m_interface->m_decodeSlice(context, &sj, result);
			multi->m_tasks[index].m_decoded = result[2] + result[0];
			multi->m_tasks[index].m_errors = result[1];
			multi->m_tasks[index].m_rangeStart = result[3];
			multi->m_tasks[index].m_rangeEnd = result[4];
			if (result[5] != 0)
			{
				return;
			}
		}
	}

	// a picture's slices found and decoded by the workers and this thread together; the joint moved
	// past the picture and the slices' results summed
	int MPVMULTI_DecPicture(MpvMulti* multi, SJ sj, MpvFrame*, MpvMultiInfo* info)
	{
		int threads = g_mpvmulti_Threads;
		unsigned int last = 0;
		info->m_decoded = 0;
		info->m_errors = 0;
		info->m_used = 0;
		if (multi->m_affinity == 0 || multi->m_affinity == 0x5A5A5A5A)
		{
			return 0;
		}
		info->m_used = 1;
		multi->m_interface = info->m_interface;
		multi->m_next = 0;
		multi->m_limit = 0x96;
		multi->m_count = 0;
		MpvSjObject* const work = mpvmulti_CopyWorkSj(multi, sj);
		const int total = work->vtbl->GetNumData(work, 1);
		info->m_slices = 0;
		if (multi->m_aborted != 0)
		{
			return 0;
		}
		unsigned int code;
		while ((MPV_GoGetNextDelimSj(work, &code) & 1) != 0)
		{
			++info->m_slices;
			if (last != code)
			{
				const int left = work->vtbl->GetNumData(work, 1);
				const int failed = mpvmulti_RequestDecSlice(multi, total - left);
				last = code;
				if (failed != 0)
				{
					++info->m_decoded;
					break;
				}
			}
			MPV_MoveChunk(work, 1, 4);
			if (multi->m_aborted != 0)
			{
				return 0;
			}
		}
		multi->m_limit = multi->m_count;
		int workers = g_mpvmulti_NumWorkers;
		if (threads <= workers)
		{
			workers = threads;
		}
		MpvMultiArgument arguments[3];
		for (int i = 0; i < workers; ++i)
		{
			if (g_mpvmulti_Workers[i].m_processor < 0x20)
			{
				arguments[i].m_multi = multi;
				arguments[i].m_context = multi->m_interface->m_makeContext(info->m_decoder, i + 1);
				g_mpvmulti_Workers[i].m_call = CRIDLG_TryBeginInvoke(g_mpvmulti_Workers[i].m_dlg, mpvmulti_DecServer, &arguments[i]);
			}
			else
			{
				arguments[i].m_context = 0;
				g_mpvmulti_Workers[i].m_call = -1;
			}
		}
		MpvMultiArgument own;
		own.m_context = info->m_decoder;
		own.m_multi = multi;
		mpvmulti_DecServer(&own);
		if (multi->m_aborted != 0)
		{
			for (int i = 0; i < workers; ++i)
			{
				multi->m_interface->m_releaseContext(arguments[i].m_context);
			}
		}
		for (int i = 0; i < workers; ++i)
		{
			const int call = g_mpvmulti_Workers[i].m_call;
			if (-1 < call)
			{
				CRIDLG_EndInvoke(g_mpvmulti_Workers[i].m_dlg, call);
			}
		}
		const int left = work->vtbl->GetNumData(work, 1);
		SJCK chunk;
		sj->vtbl->GetChunk(sj, 1, total - left, &chunk);
		sj->vtbl->PutChunk(sj, 0, &chunk);
		mpvmulti_ConcealTaskGap(info->m_lastMacroblock, info->m_decoder, multi);
		for (int i = 0; i < multi->m_limit; ++i)
		{
			info->m_decoded += multi->m_tasks[i].m_decoded;
			info->m_errors += multi->m_tasks[i].m_errors;
		}
		return 0;
	}
}  // extern "C"
