// Parameter lists are descriptive guesses.
//
// A joint's interface: destroy, reset, get, unget and put a chunk, the total size of a lane.

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
extern "C"
{
	const char* g_criSj_VersionString;                              // 0x00CDA4A8
}

extern "C"
{
	void criSj_Destroy(CriSjObject* sj)
	{
		g_criSj_VersionString = "\nCRI Stream Joint/PCx86 Ver.1.00.02 Build:Mar 12 2009 21:35:28\n\0Append: MSC1400\n";
		sj->m_interface->m_destroy(sj);
	}

	void criSj_Reset(CriSjObject* sj)
	{
		sj->m_interface->m_reset(sj);
	}

	void criSj_GetChunk(CriSjObject* sj, int lane, unsigned int bytes, CriSjChunk* chunk)
	{
		sj->m_interface->m_getChunk(sj, lane, bytes, chunk);
	}

	void criSj_UngetChunk(CriSjObject* sj, int lane, CriSjChunk* chunk)
	{
		sj->m_interface->m_ungetChunk(sj, lane, chunk);
	}

	void criSj_PutChunk(CriSjObject* sj, int lane, CriSjChunk* chunk)
	{
		sj->m_interface->m_putChunk(sj, lane, chunk);
	}

	int criSj_GetTotalSize(CriSjObject* sj, int lane)
	{
		return sj->m_interface->m_getTotalSize(sj, lane);
	}

	// a chunk split at the length given (the rest empty when it is shorter)
	void criSj_SplitChunk(const CriSjChunk* chunk, unsigned int len, CriSjChunk* first, CriSjChunk* rest)
	{
		first->m_data = chunk->m_data;
		first->m_size = chunk->m_size;
		rest->m_size = first->m_size;
		if (len < first->m_size)
		{
			first->m_size = len;
		}
		rest->m_size -= first->m_size;
		if (rest->m_size == 0)
		{
			rest->m_data = 0;
			return;
		}
		rest->m_data = first->m_data + first->m_size;
	}

	void criSj_GetInputChunk(CriSjObject* sj, CriSjChunk* chunk)
	{
		criSj_GetChunk(sj, 0, 0xFFFFFFFF, chunk);
	}

	// the bytes of an input chunk used put on lane 1, the rest given back to lane 0
	void criSj_PutInputChunk(CriSjObject* sj, const CriSjChunk* chunk, unsigned int used)
	{
		if (chunk->m_size < used)
		{
			used = chunk->m_size;
		}
		CriSjChunk first = *chunk;
		CriSjChunk rest;
		criSj_SplitChunk(&first, used, &first, &rest);
		criSj_PutChunk(sj, 1, &first);
		criSj_UngetChunk(sj, 0, &rest);
	}
}  // extern "C"
