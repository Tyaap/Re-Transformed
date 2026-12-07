// Parameter lists and every local name are descriptive
// guesses. The internal functions take the joint (and some arguments) in registers in the
// original (whole-program optimisation); here they are ordinary parameters.
//
// A memory joint (0x24 bytes, 0x60 in a static pool): its interface, in use, its UUID, the data
// left on lane 1 (+0xC), the read position (+0x10), the memory (+0x14), its size (+0x18), the
// error callback (+0x1C / +0x20). Lane 0 holds nothing.

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriSj.h"
#include <string.h>

extern "C"
{
	int g_sjmem_InitCount;                                          // 0x00CDC21C
	void SJMEM_Error(void* object, int code);
	void sjmem_Init();
	void sjmem_Finish();

	SjMem g_sjmem_Pool[0x60];                                       // 0x00FED120
	extern SJ_IF g_sjmem_Interface;                                  // 0x00BBD100
	extern const unsigned char g_sjmem_Uuid[0x10] =
	{
		0x41, 0xEE, 0x9E, 0xDD, 0x79, 0x16, 0xD2, 0x11, 0x93, 0x6C, 0x00, 0x60, 0x08, 0x94, 0x48, 0xBC,
	};    // 0x00A5D0A4

	void sjmem_Reset(SjMem* sj);
}

extern "C"
{
	void SJMEM_Error(void*, int)
	{
		SJERR_CallErr("SJMEM Error");
	}

	// the pool cleared for the first user
	void sjmem_Init()
	{
		if (g_sjmem_InitCount == 0)
		{
			memset(g_sjmem_Pool, 0, sizeof(g_sjmem_Pool));
		}
		++g_sjmem_InitCount;
	}

	void sjmem_Finish()
	{
		if (--g_sjmem_InitCount == 0)
		{
			memset(g_sjmem_Pool, 0, 0xD80);
		}
	}

	void sjmem_Destroy(SjMem* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090231", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090232", " : Specified handle is invalid.");
			return;
		}
		sj->vtbl = 0;
		sj->m_uuid = 0;
		sj->m_lane1Data = 0;
		sj->m_readPosition = 0;
		sj->m_data = 0;
		sj->m_size = 0;
		sj->m_errorFn = 0;
		sj->m_errorObject = 0;
		sj->m_inUse = 0;
	}

	const void* sjmem_GetUuid(SjMem* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090233", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090234", " : Specified handle is invalid.");
			return 0;
		}
		return sj->m_uuid;
	}

	void sjmem_EntryErrFunc(SjMem* sj, SjErrorFn function, void* object)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090235", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090236", " : Specified handle is invalid.");
			return;
		}
		sj->m_errorFn = function;
		sj->m_errorObject = object;
	}

	void sjmem_Reset(SjMem* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090237", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090238", " : Specified handle is invalid.");
			return;
		}
		sj->m_lane1Data = sj->m_size;
		sj->m_readPosition = 0;
	}

	int sjmem_GetNumData(SjMem* sj, int lane)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090239", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090240", " : Specified handle is invalid.");
			return 0;
		}
		if (lane == 1)
		{
			return sj->m_lane1Data;
		}
		if (lane != 0)
		{
			// an invalid lane: reported to the error callback
			if (sj->m_errorFn != 0)
			{
				sj->m_errorFn(sj->m_errorObject, -3);
			}
		}
		return 0;
	}

	// a chunk of the memory from the read position (lane 1; lane 0 is always empty)
	void sjmem_GetChunk(SjMem* sj, int lane, int bytes, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090241", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090242", " : Specified handle is invalid.");
			return;
		}
		if (lane == 0)
		{
			chunk->len = 0;
			chunk->data = 0;
			return;
		}
		if (lane == 1)
		{
			int length = sj->m_lane1Data;
			if (bytes <= sj->m_lane1Data)
			{
				length = bytes;
			}
			chunk->len = length;
			chunk->data = sj->m_data + sj->m_readPosition;
			sj->m_readPosition += length;
			sj->m_lane1Data -= chunk->len;
			return;
		}
		chunk->len = 0;
		chunk->data = 0;
		// an invalid lane: reported to the error callback
		if (sj->m_errorFn != 0)
		{
			sj->m_errorFn(sj->m_errorObject, -3);
		}
	}

	// chunks put back are dropped (the memory is read once)
	void sjmem_PutChunk(SjMem* sj, int lane, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090243", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090244", " : Specified handle is invalid.");
			return;
		}
		if (0 < chunk->len && chunk->data != 0 && lane != 0 && lane != 1)
		{
			chunk->len = 0;
			chunk->data = 0;
			// an invalid lane: reported to the error callback
			if (sj->m_errorFn != 0)
			{
				sj->m_errorFn(sj->m_errorObject, -3);
			}
		}
	}

	// a chunk given back to lane 1 (it must be the last one taken)
	void sjmem_UngetChunk(SjMem* sj, int lane, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090245", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090246", " : Specified handle is invalid.");
			return;
		}
		if (chunk->len < 1 || chunk->data == 0)
		{
			return;
		}
		if (lane != 0)
		{
			if (lane != 1)
			{
				chunk->len = 0;
				chunk->data = 0;
				// an invalid lane: reported to the error callback
				if (sj->m_errorFn != 0)
				{
					sj->m_errorFn(sj->m_errorObject, -3);
				}
				return;
			}
			int position = sj->m_readPosition - chunk->len;
			if (position < 1)
			{
				position = 0;
			}
			sj->m_readPosition = position;
			int left = sj->m_lane1Data + chunk->len;
			if (sj->m_size < left)
			{
				left = sj->m_size;
			}
			sj->m_lane1Data = left;
			if (position == chunk->data - sj->m_data)
			{
				return;
			}
		}
		// an invalid lane: reported to the error callback
		if (sj->m_errorFn != 0)
		{
			sj->m_errorFn(sj->m_errorObject, -3);
		}
	}

	int sjmem_IsGetChunk(SjMem* sj, int lane, int bytes, int* available)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090247", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090248", " : Specified handle is invalid.");
			return 0;
		}
		if (lane == 0)
		{
			*available = 0;
			return bytes == 0;
		}
		if (lane == 1)
		{
			const int left = sj->m_lane1Data;
			if (left < bytes)
			{
				*available = left;
				return left == bytes;
			}
			*available = bytes;
			return 1;
		}
		// an invalid lane: reported to the error callback
		if (sj->m_errorFn != 0)
		{
			sj->m_errorFn(sj->m_errorObject, -3);
		}
		*available = 0;
		return bytes == 0;
	}

	void SJMEM_Init()
	{
		SJCRS_Init();
		SJCRS_Lock();
		sjmem_Init();
		SJCRS_Unlock();
	}

	void SJMEM_Finish()
	{
		SJCRS_Lock();
		sjmem_Finish();
		SJCRS_Unlock();
		SJCRS_Finish();
	}

	// a free joint of the pool over the memory given
	SjMem* sjmem_Create(void* data, int size)
	{
		int i = 0;
		for (; i < 0x60; ++i)
		{
			if (g_sjmem_Pool[i].m_inUse == 0)
			{
				break;
			}
		}
		if (i == 0x60)
		{
			return 0;
		}
		SjMem* const sj = &g_sjmem_Pool[i];
		sj->m_data = static_cast<unsigned char*>(data);
		sj->m_inUse = 1;
		sj->vtbl = &g_sjmem_Interface;
		sj->m_size = size;
		sj->m_uuid = g_sjmem_Uuid;
		sj->m_errorFn = SJMEM_Error;
		sj->m_errorObject = sj;
		sjmem_Reset(sj);
		return sj;
	}

	SjMem* SJMEM_Create(void* data, int size)
	{
		SJCRS_Lock();
		SjMem* const sj = sjmem_Create(data, size);
		SJCRS_Unlock();
		return sj;
	}

	// the joint's interface: the calls under the joints' lock
	void SJMEM_Destroy(SJ sj)
	{
		SJCRS_Lock();
		sjmem_Destroy(static_cast<SjMem*>(sj));
		SJCRS_Unlock();
	}

	const void* SJMEM_GetUuid(SJ sj)
	{
		SJCRS_Lock();
		const void* const uuid = sjmem_GetUuid(static_cast<SjMem*>(sj));
		SJCRS_Unlock();
		return uuid;
	}

	void SJMEM_EntryErrFunc(SJ sj, SjErrorFn function, void* object)
	{
		SJCRS_Lock();
		sjmem_EntryErrFunc(static_cast<SjMem*>(sj), function, object);
		SJCRS_Unlock();
	}

	void SJMEM_Reset(SJ sj)
	{
		SJCRS_Lock();
		sjmem_Reset(static_cast<SjMem*>(sj));
		SJCRS_Unlock();
	}

	int SJMEM_GetNumData(SJ sj, int lane)
	{
		SJCRS_Lock();
		const int count = sjmem_GetNumData(static_cast<SjMem*>(sj), lane);
		SJCRS_Unlock();
		return count;
	}

	void SJMEM_GetChunk(SJ sj, int lane, int bytes, SJCK* chunk)
	{
		SJCRS_Lock();
		sjmem_GetChunk(static_cast<SjMem*>(sj), lane, bytes, chunk);
		SJCRS_Unlock();
	}

	void SJMEM_PutChunk(SJ sj, int lane, SJCK* chunk)
	{
		SJCRS_Lock();
		sjmem_PutChunk(static_cast<SjMem*>(sj), lane, chunk);
		SJCRS_Unlock();
	}

	void SJMEM_UngetChunk(SJ sj, int lane, SJCK* chunk)
	{
		SJCRS_Lock();
		sjmem_UngetChunk(static_cast<SjMem*>(sj), lane, chunk);
		SJCRS_Unlock();
	}

	int SJMEM_IsGetChunk(SJ sj, int lane, int bytes, int* available)
	{
		SJCRS_Lock();
		const int result = sjmem_IsGetChunk(static_cast<SjMem*>(sj), lane, bytes, available);
		SJCRS_Unlock();
		return result;
	}

	// the interface of a memory stream joint (its objects' vtbl): QueryInterface, AddRef and Release empty
	SJ_IF g_sjmem_Interface =
	{
		0,
		0,
		0,
		&SJMEM_Destroy,
		&SJMEM_GetUuid,
		&SJMEM_Reset,
		&SJMEM_GetChunk,
		&SJMEM_UngetChunk,
		&SJMEM_PutChunk,
		&SJMEM_GetNumData,
		&SJMEM_IsGetChunk,
		&SJMEM_EntryErrFunc
	};    // 0x00BBD100
}  // extern "C"
