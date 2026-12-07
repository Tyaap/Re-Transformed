// Parameter lists and every local name are descriptive
// guesses. The internal functions take the joint (and some arguments) in registers in the
// original (whole-program optimisation); here they are ordinary parameters.
//
// A ring buffer joint (0x48 bytes, 0x300 in a static pool): its interface, in use, its UUID,
// the data on lane 1 (+0xC) and the room on lane 0 (+0x10), the read positions of lanes 0 and 1
// (+0x14 / +0x18), the buffer (+0x1C), its size (+0x20) and the extra bytes past its end that
// mirror its start (+0x24), the bytes moved per lane (+0x28 ..), the error callback (+0x38 /
// +0x3C), the callback before data is put on lane 1 (+0x40 / +0x44).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriSj.h"
#include <string.h>

extern "C"
{
	int g_sjrbf_InitCount;                                          // 0x00CDC220
	void sjrbf_ErrCallback(void* object, int code);
	void sjrbf_Error(const char* code, const char* detail);
	void sjrbf_Init();
	void sjrbf_Finish();

	SjRbf g_sjrbf_Pool[0x300];                                       // 0x00FDF920
	extern SJ_IF g_sjrbf_Interface;                                     // 0x00BBD130
	extern const unsigned char g_sjrbf_Uuid[0x10] =
	{
		0x81, 0x9E, 0x9A, 0x3B, 0xBB, 0x0D, 0xD2, 0x11, 0xA6, 0xBF, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00,
	};    // 0x00A5D1C8

	void sjrbf_Reset(SjRbf* sj);
}

extern "C"
{
	void sjrbf_ErrCallback(void*, int)
	{
		SJERR_CallErr("SJRBF Error");
	}

	// an error: its code with the text given after it
	void sjrbf_Error(const char* code, const char* detail)
	{
		char message[0x40];
		criStr_Copy(message, 0x40, code);
		criStr_Append(message, 0x40, detail);
		SJERR_CallErr(message);
	}

	// the pool cleared for the first user
	void sjrbf_Init()
	{
		if (g_sjrbf_InitCount == 0)
		{
			memset(g_sjrbf_Pool, 0, 0xD800);
		}
		++g_sjrbf_InitCount;
	}

	void sjrbf_Finish()
	{
		if (--g_sjrbf_InitCount == 0)
		{
			memset(g_sjrbf_Pool, 0, 0xD800);
		}
	}

	void sjrbf_Destroy(SjRbf* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090201", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090202", " : Specified handle is invalid.");
			return;
		}
		memset(sj, 0, 0x48);
		sj->m_inUse = 0;
	}

	const void* sjrbf_GetUuid(SjRbf* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090203", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090204", " : Specified handle is invalid.");
			return 0;
		}
		return sj->m_uuid;
	}

	void sjrbf_EntryErrFunc(SjRbf* sj, SjErrorFn function, void* object)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090205", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090206", " : Specified handle is invalid.");
			return;
		}
		sj->m_errorFn = function;
		sj->m_errorObject = object;
	}

	// empty: all the buffer room on lane 0
	void sjrbf_Reset(SjRbf* sj)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090207", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090208", " : Specified handle is invalid.");
			return;
		}
		sj->m_lane1Data = 0;
		sj->m_lane0Room = sj->m_size;
		sj->m_readPosition0 = 0;
		sj->m_readPosition1 = 0;
		sj->m_count28 = 0;
		sj->m_count2C = 0;
		sj->m_count30 = 0;
		sj->m_count34 = 0;
	}

	int sjrbf_GetNumData(SjRbf* sj, int lane)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090209", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090210", " : Specified handle is invalid.");
			return 0;
		}
		if (lane == 1)
		{
			return sj->m_lane1Data;
		}
		if (lane == 0)
		{
			return sj->m_lane0Room;
		}
		// an invalid lane: reported to the error callback
		if (sj->m_errorFn != 0)
		{
			sj->m_errorFn(sj->m_errorObject, -3);
		}
		return 0;
	}

	// a chunk of a lane from its read position: at most the bytes asked for, the lane's bytes and
	// the bytes to the buffer's end (and its mirrored extra)
	void sjrbf_GetChunk(SjRbf* sj, int bytes, int lane, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090211", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090212", " : Specified handle is invalid.");
			return;
		}
		const int size = sj->m_size;
		if (size == 0)
		{
			sjrbf_Error("E2004090219", " : Illegal buffer size.");
			return;
		}
		if (lane == 0)
		{
			int length = size + (sj->m_extra - sj->m_readPosition0);
			if (sj->m_lane0Room < length)
			{
				length = sj->m_lane0Room;
			}
			chunk->len = length;
			if (length < bytes)
			{
				bytes = length;
			}
			chunk->len = bytes;
			chunk->data = sj->m_buffer + sj->m_readPosition0;
			sj->m_readPosition0 = (sj->m_readPosition0 + bytes) % sj->m_size;
			sj->m_lane0Room -= chunk->len;
			sj->m_count28 += chunk->len;
			return;
		}
		if (lane == 1)
		{
			int length = size + (sj->m_extra - sj->m_readPosition1);
			if (sj->m_lane1Data < length)
			{
				length = sj->m_lane1Data;
			}
			chunk->len = length;
			if (length < bytes)
			{
				bytes = length;
			}
			chunk->len = bytes;
			chunk->data = sj->m_buffer + sj->m_readPosition1;
			sj->m_readPosition1 = (sj->m_readPosition1 + bytes) % sj->m_size;
			sj->m_lane1Data -= chunk->len;
			sj->m_count30 += chunk->len;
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

	// a chunk put on a lane: data on lane 1 (copied to keep the extra bytes past the buffer's end and
	// its start the same), room on lane 0
	void sjrbf_PutChunk(SjRbf* sj, int lane, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090213", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090214", " : Specified handle is invalid.");
			return;
		}
		if (0 < chunk->len && chunk->data != 0)
		{
			if (lane == 1)
			{
				const SjPutCallbackFn callback = sj->m_putCallback;
				if (callback != 0)
				{
					callback(sj->m_putObject);
				}
				const int offset = static_cast<int>(chunk->data - sj->m_buffer);
				if (offset < sj->m_extra)
				{
					int length = sj->m_extra - offset;
					if (chunk->len < length)
					{
						length = chunk->len;
					}
					memcpy(sj->m_buffer + sj->m_size + offset, chunk->data, static_cast<unsigned int>(length));
				}
				int length = chunk->len;
				unsigned char* const buffer = sj->m_buffer;
				const int end = static_cast<int>(chunk->data - buffer) + length;
				if (sj->m_size < end)
				{
					const int over = end - sj->m_size;
					if (over <= length)
					{
						length = over;
					}
					memcpy(buffer, buffer + (end - length), static_cast<unsigned int>(length));
				}
				sj->m_lane1Data += chunk->len;
				sj->m_count34 += chunk->len;
				return;
			}
			if (lane == 0)
			{
				sj->m_lane0Room += chunk->len;
				sj->m_count2C += chunk->len;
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
	}

	// a chunk given back to the lane it was taken from (it must be the last one taken)
	void sjrbf_UngetChunk(SjRbf* sj, int lane, SJCK* chunk)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090215", " : NULL pointer is passed.");
			return;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090216", " : Specified handle is invalid.");
			return;
		}
		const int size = sj->m_size;
		if (size == 0)
		{
			sjrbf_Error("E2004090220", " : Illegal buffer size.");
			return;
		}
		const int length = chunk->len;
		if (0 < length && chunk->data != 0)
		{
			if (lane == 0)
			{
				const int position = (sj->m_readPosition0 - length + size) % size;
				if (position != static_cast<int>(chunk->data - sj->m_buffer) % size)
				{
					// an invalid lane: reported to the error callback
					if (sj->m_errorFn != 0)
					{
						sj->m_errorFn(sj->m_errorObject, -3);
					}
					sj->m_count28 -= chunk->len;
					return;
				}
				sj->m_readPosition0 = position;
				sj->m_lane0Room += chunk->len;
				sj->m_count28 -= chunk->len;
				return;
			}
			if (lane == 1)
			{
				const int position = (sj->m_readPosition1 - length + size) % size;
				if (position != static_cast<int>(chunk->data - sj->m_buffer) % size)
				{
					// an invalid lane: reported to the error callback
					if (sj->m_errorFn != 0)
					{
						sj->m_errorFn(sj->m_errorObject, -3);
					}
					sj->m_count30 -= chunk->len;
					return;
				}
				sj->m_readPosition1 = position;
				sj->m_lane1Data += chunk->len;
				sj->m_count30 -= chunk->len;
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
	}

	// whether a chunk of the bytes asked for can be taken from the lane; the bytes there are
	int sjrbf_IsGetChunk(SjRbf* sj, int lane, int bytes, int* available)
	{
		if (sj == 0)
		{
			sjrbf_Error("E2004090217", " : NULL pointer is passed.");
			return 0;
		}
		if (sj->m_inUse == 0)
		{
			sjrbf_Error("E2004090218", " : Specified handle is invalid.");
			return 0;
		}
		int length;
		if (lane == 0)
		{
			const int room = sj->m_extra - sj->m_readPosition0 + sj->m_size;
			length = sj->m_lane0Room;
			if (room <= sj->m_lane0Room)
			{
				length = room;
			}
			if (bytes <= length)
			{
				*available = bytes;
				return 1;
			}
		}
		else if (lane == 1)
		{
			const int room = sj->m_extra - sj->m_readPosition1 + sj->m_size;
			length = sj->m_lane1Data;
			if (room <= sj->m_lane1Data)
			{
				length = room;
			}
			if (bytes <= length)
			{
				*available = bytes;
				return 1;
			}
		}
		else
		{
			length = 0;
			// an invalid lane: reported to the error callback
			if (sj->m_errorFn != 0)
			{
				sj->m_errorFn(sj->m_errorObject, -3);
			}
		}
		*available = length;
		return length == bytes;
	}

	void SJRBF_Init()
	{
		SJCRS_Init();
		SJCRS_Lock();
		sjrbf_Init();
		SJCRS_Unlock();
	}

	void SJRBF_Finish()
	{
		SJCRS_Lock();
		sjrbf_Finish();
		SJCRS_Unlock();
		SJCRS_Finish();
	}

	// a free joint of the pool over the buffer given
	SjRbf* sjrbf_Create(void* buffer, int size, int extra)
	{
		int i = 0;
		for (; i < 0x300; ++i)
		{
			if (g_sjrbf_Pool[i].m_inUse == 0)
			{
				break;
			}
		}
		if (i == 0x300)
		{
			return 0;
		}
		SjRbf* const sj = &g_sjrbf_Pool[i];
		sj->m_buffer = static_cast<unsigned char*>(buffer);
		sj->m_extra = extra;
		sj->m_inUse = 1;
		sj->vtbl = &g_sjrbf_Interface;
		sj->m_size = size;
		sj->m_uuid = g_sjrbf_Uuid;
		sj->m_errorFn = sjrbf_ErrCallback;
		sj->m_errorObject = sj;
		sj->m_putCallback = 0;
		sj->m_putObject = 0;
		sjrbf_Reset(sj);
		return sj;
	}

	SjRbf* SJRBF_Create(void* buffer, int size, int extra)
	{
		SJCRS_Lock();
		SjRbf* const sj = sjrbf_Create(buffer, size, extra);
		SJCRS_Unlock();
		return sj;
	}

	// the joint's interface: the calls under the joints' lock
	void SJRBF_Destroy(SJ sj)
	{
		SJCRS_Lock();
		sjrbf_Destroy(static_cast<SjRbf*>(sj));
		SJCRS_Unlock();
	}

	const void* SJRBF_GetUuid(SJ sj)
	{
		SJCRS_Lock();
		const void* const uuid = sjrbf_GetUuid(static_cast<SjRbf*>(sj));
		SJCRS_Unlock();
		return uuid;
	}

	void SJRBF_EntryErrFunc(SJ sj, SjErrorFn function, void* object)
	{
		SJCRS_Lock();
		sjrbf_EntryErrFunc(static_cast<SjRbf*>(sj), function, object);
		SJCRS_Unlock();
	}

	void SJRBF_Reset(SJ sj)
	{
		SJCRS_Lock();
		sjrbf_Reset(static_cast<SjRbf*>(sj));
		SJCRS_Unlock();
	}

	int SJRBF_GetNumData(SJ sj, int lane)
	{
		SJCRS_Lock();
		const int count = sjrbf_GetNumData(static_cast<SjRbf*>(sj), lane);
		SJCRS_Unlock();
		return count;
	}

	void SJRBF_GetChunk(SJ sj, int lane, int bytes, SJCK* chunk)
	{
		SJCRS_Lock();
		sjrbf_GetChunk(static_cast<SjRbf*>(sj), bytes, lane, chunk);
		SJCRS_Unlock();
	}

	void SJRBF_PutChunk(SJ sj, int lane, SJCK* chunk)
	{
		SJCRS_Lock();
		sjrbf_PutChunk(static_cast<SjRbf*>(sj), lane, chunk);
		SJCRS_Unlock();
	}

	void SJRBF_UngetChunk(SJ sj, int lane, SJCK* chunk)
	{
		SJCRS_Lock();
		sjrbf_UngetChunk(static_cast<SjRbf*>(sj), lane, chunk);
		SJCRS_Unlock();
	}

	int SJRBF_IsGetChunk(SJ sj, int lane, int bytes, int* available)
	{
		SJCRS_Lock();
		const int result = sjrbf_IsGetChunk(static_cast<SjRbf*>(sj), lane, bytes, available);
		SJCRS_Unlock();
		return result;
	}

	// the interface of a ring buffer stream joint (its objects' vtbl): QueryInterface, AddRef and Release empty
	SJ_IF g_sjrbf_Interface =
	{
		0,
		0,
		0,
		&SJRBF_Destroy,
		&SJRBF_GetUuid,
		&SJRBF_Reset,
		&SJRBF_GetChunk,
		&SJRBF_UngetChunk,
		&SJRBF_PutChunk,
		&SJRBF_GetNumData,
		&SJRBF_IsGetChunk,
		&SJRBF_EntryErrFunc
	};    // 0x00BBD130
}  // extern "C"
