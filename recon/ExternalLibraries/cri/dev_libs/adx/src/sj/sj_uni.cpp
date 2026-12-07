// universal joint (the original file is not named in the image; by the library's naming it is
// sj_uni.c, beside sj_mem.c and sj_rbf.c).
//
// Every name is a descriptive guess (after the library's
// sj_mem / sj_rbf), as are all parameter lists. The internal functions take the joint (and some
// arguments) in registers in the original (whole-program optimisation); here they are ordinary
// parameters.
//
// A universal joint (0x30 bytes, 0xC0 in a static pool): its interface, in use (+0x4), chunks may
// be split and merged (+0x5), its UUID (+0x8), the chains (+0xC, 0x10 bytes each: the next, the
// chunk at +0x8) and their count (+0x10), the free chains (+0x14), the four lanes (+0x18), the
// error callback (+0x28 / +0x2C).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriSj.h"
#include <string.h>

// the version banner, kept as data (no code reads it). Name Guessed
extern "C" const char g_sj_BuildString[] = "\nSJ/PCx86 Ver.6.44 Build:Mar 19 2009 16:00:55\n"; // 0x00A5D198

extern "C"
{
	int g_sjuni_InitCount;                                          // 0x00CDC218
	char g_sjuni_Pool[0x2400];                                      // 0x00FEDEA0

	void sjuni_Init();
	void sjuni_Finish();
}

extern "C"
{
	void sjuni_Init()
	{
		if (g_sjuni_InitCount == 0)
		{
			memset(g_sjuni_Pool, 0, sizeof(g_sjuni_Pool));
		}
		++g_sjuni_InitCount;
	}

	void sjuni_Finish()
	{
		if (--g_sjuni_InitCount == 0)
		{
			memset(g_sjuni_Pool, 0, 0x2400);
		}
	}

	void sjuni_Destroy(SjUni* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090261", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090262", " : Specified handle is invalid.");
			return;
		}
		memset(sj, 0, 0x30);
		sj->m_inUse = 0;
	}

	const void* sjuni_GetUuid(SjUni* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090263", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090264", " : Specified handle is invalid.");
			return 0;
		}
		return sj->m_uuid;
	}

	void sjuni_EntryErrFunc(SjUni* sj, SjErrorFn function, void* object)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090265", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090266", " : Specified handle is invalid.");
			return;
		}
		sj->m_errorFn = function;
		sj->m_errorObject = object;
	}

	// every chain made free again, the lanes empty
	void sjuni_Reset(SjUni* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090267", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090268", " : Specified handle is invalid.");
			return;
		}
		SjChain* const chains = sj->m_chains;
		int i = 0;
		sj->m_freeChains = chains;
		for (; i < sj->m_chainCount - 1; ++i)
		{
			SjChain* const chain = &chains[i];
			chain->m_next = chain + 1;
			chain->m_chunk.data = 0;
			chain->m_chunk.len = 0;
		}
		SjChain* const last = &chains[i];
		last->m_next = 0;
		last->m_chunk.data = 0;
		last->m_chunk.len = 0;
		sj->m_lanes[0] = 0;
		sj->m_lanes[1] = 0;
		sj->m_lanes[2] = 0;
		sj->m_lanes[3] = 0;
	}

	int sjuni_GetNumData(SjUni* sj, unsigned int lane)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090269", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090270", " : Specified handle is invalid.");
			return 0;
		}
		if (lane <= 3)
		{
			int size = 0;
			for (const SjChain* chain = sj->m_lanes[lane]; chain != 0; chain = chain->m_next)
			{
				size += chain->m_chunk.len;
			}
			return size;
		}
		// an invalid lane: reported to the error callback
		if (sj->m_errorFn != 0)
		{
			sj->m_errorFn(sj->m_errorObject, -3);
		}
		return 0;
	}

	// the first chunk of a lane (split to the bytes asked for when the joint allows it)
	void sjuni_GetChunk(SjUni* sj, unsigned int lane, int bytes, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090271", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090272", " : Specified handle is invalid.");
			return;
		}
		if (lane <= 3)
		{
			SjChain* const chain = sj->m_lanes[lane];
			if (chain != 0)
			{
				SJCK first = chain->m_chunk;
				if (first.len <= bytes)
				{
					*chunk = first;
					sj->m_lanes[lane] = chain->m_next;
					chain->m_next = sj->m_freeChains;
					sj->m_freeChains = chain;
					return;
				}
				if (sj->m_splitMerge == 1)
				{
					SJCK rest;
					SJ_SplitChunk(&first, bytes, &first, &rest);
					*chunk = first;
					chain->m_chunk = rest;
					return;
				}
			}
		}
		else
		{
			// an invalid lane: reported to the error callback
			if (sj->m_errorFn != 0)
			{
				sj->m_errorFn(sj->m_errorObject, -3);
			}
		}
		chunk->data = 0;
		chunk->len = 0;
	}

	// a chunk added at the end of a lane (merged with the last when they adjoin)
	void sjuni_PutChunk(SjUni* sj, unsigned int lane, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090273", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090274", " : Specified handle is invalid.");
			return;
		}
		if (lane <= 3)
		{
			if (0 < chunk->len && chunk->data != 0)
			{
				SjChain** at = &sj->m_lanes[lane];
				SjChain* last = 0;
				for (SjChain* chain = *at; chain != 0; chain = chain->m_next)
				{
					at = &chain->m_next;
					last = chain;
				}
				if (sj->m_splitMerge == 1 && last != 0 && last->m_chunk.data + last->m_chunk.len == chunk->data)
				{
					last->m_chunk.len += chunk->len;
				}
				else
				{
					SjChain* const chain = sj->m_freeChains;
					if (chain != 0)
					{
						sj->m_freeChains = chain->m_next;
						chain->m_next = 0;
						chain->m_chunk = *chunk;
						*at = chain;
						return;
					}
					// an invalid lane: reported to the error callback
					if (sj->m_errorFn != 0)
					{
						sj->m_errorFn(sj->m_errorObject, -3);
					}
				}
			}
			return;
		}
		// an invalid lane: reported to the error callback
		if (sj->m_errorFn != 0)
		{
			sj->m_errorFn(sj->m_errorObject, -3);
		}
	}

	// a chunk added at the start of a lane (merged with the first when they adjoin)
	void sjuni_UngetChunk(SjUni* sj, unsigned int lane, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090275", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090276", " : Specified handle is invalid.");
			return;
		}
		if (lane <= 3)
		{
			if (0 < chunk->len && chunk->data != 0)
			{
				SjChain* const first = sj->m_lanes[lane];
				if (sj->m_splitMerge == 1 && first != 0 && chunk->data + chunk->len == first->m_chunk.data)
				{
					first->m_chunk.data = chunk->data;
					first->m_chunk.len += chunk->len;
				}
				else
				{
					SjChain* const chain = sj->m_freeChains;
					if (chain != 0)
					{
						sj->m_freeChains = chain->m_next;
						chain->m_next = 0;
						chain->m_chunk = *chunk;
						chain->m_next = sj->m_lanes[lane];
						sj->m_lanes[lane] = chain;
						return;
					}
					// an invalid lane: reported to the error callback
					if (sj->m_errorFn != 0)
					{
						sj->m_errorFn(sj->m_errorObject, -3);
					}
				}
			}
			return;
		}
		// an invalid lane: reported to the error callback
		if (sj->m_errorFn != 0)
		{
			sj->m_errorFn(sj->m_errorObject, -3);
		}
	}

	// whether the first chunk of a lane holds the bytes asked for (exactly, unless it may be split)
	int sjuni_IsGetChunk(SjUni* sj, unsigned int lane, int* available, int bytes)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090277", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090278", " : Specified handle is invalid.");
			return 0;
		}
		*available = 0;
		if (lane <= 3)
		{
			const SjChain* const chain = sj->m_lanes[lane];
			if (chain != 0)
			{
				const SJCK chunk = chain->m_chunk;
				*available = chunk.len;
				if (sj->m_splitMerge == 1)
				{
					return chunk.len >= bytes;
				}
				return chunk.len == bytes;
			}
		}
		else
		{
			// an invalid lane: reported to the error callback
			if (sj->m_errorFn != 0)
			{
				sj->m_errorFn(sj->m_errorObject, -3);
			}
		}
		return 0;
	}

	void SJUNI_Init()
	{
		SJCRS_Init();
		SJCRS_Lock();
		sjuni_Init();
		SJCRS_Unlock();
	}

	void SJUNI_Finish()
	{
		SJCRS_Lock();
		sjuni_Finish();
		SJCRS_Unlock();
		SJCRS_Finish();
	}

	// the joint's interface: the calls under the joints' lock
	void SJUNI_Destroy(SJ sj)
	{
		SJCRS_Lock();
		sjuni_Destroy(static_cast<SjUni*>(sj));
		SJCRS_Unlock();
	}

	const void* SJUNI_GetUuid(SJ sj)
	{
		SJCRS_Lock();
		const void* const uuid = sjuni_GetUuid(static_cast<SjUni*>(sj));
		SJCRS_Unlock();
		return uuid;
	}

	void SJUNI_EntryErrFunc(SJ sj, SjErrorFn function, void* object)
	{
		SJCRS_Lock();
		sjuni_EntryErrFunc(static_cast<SjUni*>(sj), function, object);
		SJCRS_Unlock();
	}

	void SJUNI_Reset(SJ sj)
	{
		SJCRS_Lock();
		sjuni_Reset(static_cast<SjUni*>(sj));
		SJCRS_Unlock();
	}

	int SJUNI_GetNumData(SJ sj, int lane)
	{
		SJCRS_Lock();
		const int count = sjuni_GetNumData(static_cast<SjUni*>(sj), lane);
		SJCRS_Unlock();
		return count;
	}

	void SJUNI_GetChunk(SJ sj, int lane, int bytes, SJCK* chunk)
	{
		SJCRS_Lock();
		sjuni_GetChunk(static_cast<SjUni*>(sj), lane, bytes, chunk);
		SJCRS_Unlock();
	}

	void SJUNI_PutChunk(SJ sj, int lane, SJCK* chunk)
	{
		SJCRS_Lock();
		sjuni_PutChunk(static_cast<SjUni*>(sj), lane, chunk);
		SJCRS_Unlock();
	}

	void SJUNI_UngetChunk(SJ sj, int lane, SJCK* chunk)
	{
		SJCRS_Lock();
		sjuni_UngetChunk(static_cast<SjUni*>(sj), lane, chunk);
		SJCRS_Unlock();
	}

	int SJUNI_IsGetChunk(SJ sj, int lane, int bytes, int* available)
	{
		SJCRS_Lock();
		const int result = sjuni_IsGetChunk(static_cast<SjUni*>(sj), lane, available, bytes);
		SJCRS_Unlock();
		return result;
	}

	// the interface of a universal stream joint (no universal joint is created in this build; the table
	// is kept): QueryInterface, AddRef and Release empty
	SJ_IF g_sjuni_Interface =
	{
		0,
		0,
		0,
		&SJUNI_Destroy,
		&SJUNI_GetUuid,
		&SJUNI_Reset,
		&SJUNI_GetChunk,
		&SJUNI_UngetChunk,
		&SJUNI_PutChunk,
		&SJUNI_GetNumData,
		&SJUNI_IsGetChunk,
		&SJUNI_EntryErrFunc
	};    // 0x00BBD0D0
}  // extern "C"
