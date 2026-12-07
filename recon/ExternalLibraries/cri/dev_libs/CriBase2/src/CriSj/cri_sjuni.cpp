// beside it in the image (decomp/_unsorted/sub_00900000.cpp).
//
// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists. Several helpers take arguments in registers in the
// original (whole-program optimisation); here they are ordinary parameters.
//
// A universal joint (0x28 bytes): its interface, its name, its lock (+0x8), chunks may be split
// and merged (+0xC), the four lanes' chains (+0x10), the chain pool (+0x20) and its free list
// (+0x24). A chain (0x10 bytes): the next, the chunk (+0x8: data, size).
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriSjObjects.h"
#include <string.h>

extern "C"
{
	extern CriSjInterface g_criSjUni_Interface;                                   // 0x00BBD16C

	void criSjUni_ReleaseChunkChain(CriSjChain* chain, CriSjUni* sj);
	void criSjUni_enterCs(CriSjObject* sj);
	void criSjUni_leaveCs(CriSjObject* sj);
}

extern "C"
{
	int criSjUni_CalculateWorkSize(const CriSjUniConfig* config)
	{
		int base = 0x30;
		if (config->m_useCs == 1)
		{
			base = 0x78;
		}
		return config->m_numChains * static_cast<int>(sizeof(CriSjChain)) + 8 + base;
	}

	CriSjChain* criSjUni_AllocateChunkChain(CriSjUni* sj)
	{
		CriSjChain* chain = sj->m_freeChains;
		if (chain == 0)
		{
			chain = 0;
		}
		else
		{
			sj->m_freeChains = chain->m_next;
			memset(chain, 0, 0x10);
		}
		return chain;
	}

	void criSjUni_ReleaseChunkChain(CriSjChain* chain, CriSjUni* sj)
	{
		memset(chain, 0, sizeof(CriSjChain));
		chain->m_next = sj->m_freeChains;
		sj->m_freeChains = chain;
	}

	void criSjUni_enterCs(CriSjObject* sj)
	{
		if (sj->m_cs != 0)
		{
			criCs_Enter(sj->m_cs);
		}
	}

	void criSjUni_leaveCs(CriSjObject* sj)
	{
		if (sj->m_cs != 0)
		{
			criCs_Leave(sj->m_cs);
		}
	}

	// a universal joint in the work given: the object, its lock when asked for, the chain pool
	CriSjUni* criSjUni_Create(const CriSjUniConfig* config, void* work, int size)
	{
		CriFixedAllocator allocator;
		criFixedAllocator_Create(work, size, &allocator);
		CriSjUni* const sj = static_cast<CriSjUni*>(criFixedAllocator_Allocate(&allocator, sizeof(CriSjUni), 8));
		memset(sj, 0, sizeof(CriSjUni));
		sj->m_interface = &g_criSjUni_Interface;
		sj->m_name = "CriSjUni";
		if (config->m_useCs == 1)
		{
			CRITICAL_SECTION* const cs = criCs_Create(criFixedAllocator_Allocate(&allocator, 0x48, 1), 0x48);
			sj->m_cs = cs;
			if (cs == 0)
			{
				criErr_Notify(0, "E09021213:Failed in criCs_Create().");
				return 0;
			}
		}
		else
		{
			sj->m_cs = 0;
		}
		sj->m_splitMerge = config->m_splitMerge;
		sj->m_lanes[0] = 0;
		sj->m_lanes[1] = 0;
		sj->m_lanes[2] = 0;
		sj->m_lanes[3] = 0;
		sj->m_chainPool = static_cast<CriSjChain*>(criFixedAllocator_Allocate(&allocator, config->m_numChains * sizeof(CriSjChain), 8));
		sj->m_freeChains = 0;
		for (unsigned int i = 0; i < static_cast<unsigned int>(config->m_numChains); ++i)
		{
			criSjUni_ReleaseChunkChain(&sj->m_chainPool[i], sj);
		}
		criFixedAllocator_Destroy(&allocator);
		return sj;
	}

	int criSjUni_GetNumChainPool(CriSjUni* sj)
	{
		criSjUni_enterCs(sj);
		int count = 0;
		for (CriSjChain* chain = sj->m_freeChains; chain != 0; chain = chain->m_next)
		{
			++count;
		}
		criSjUni_leaveCs(sj);
		return count;
	}

	// every lane emptied, its chains back in the pool
	void criSjUni_Reset(CriSjObject* object)
	{
		CriSjUni* const sj = static_cast<CriSjUni*>(object);
		criSjUni_enterCs(sj);
		CriSjChain** lane = sj->m_lanes;
		for (int i = 4; i != 0; --i)
		{
			while (*lane != 0)
			{
				CriSjChain* const chain = *lane;
				*lane = chain->m_next;
				criSjUni_ReleaseChunkChain(chain, sj);
			}
			*lane = 0;
			++lane;
		}
		criSjUni_leaveCs(sj);
	}

	int criSjUni_GetTotalSize(CriSjObject* object, int lane)
	{
		CriSjUni* const sj = static_cast<CriSjUni*>(object);
		criSjUni_enterCs(sj);
		int size = 0;
		for (const CriSjChain* chain = sj->m_lanes[lane]; chain != 0; chain = chain->m_next)
		{
			size += chain->m_chunk.m_size;
		}
		criSjUni_leaveCs(sj);
		return size;
	}

	// the first chunk of a lane (split to the bytes asked for when the joint allows it)
	void criSjUni_GetChunk(CriSjObject* object, int lane, unsigned int bytes, CriSjChunk* chunk)
	{
		CriSjUni* const sj = static_cast<CriSjUni*>(object);
		criSjUni_enterCs(sj);
		CriSjChain** const head = &sj->m_lanes[lane];
		CriSjChain* const chain = *head;
		if (chain == 0)
		{
			chunk->m_data = 0;
			chunk->m_size = 0;
		}
		else
		{
			CriSjChunk first = chain->m_chunk;
			if (bytes < first.m_size)
			{
				if (sj->m_splitMerge == 1)
				{
					CriSjChunk rest;
					criSj_SplitChunk(&first, bytes, &first, &rest);
					*chunk = first;
					chain->m_chunk = rest;
				}
				else
				{
					chunk->m_data = 0;
					chunk->m_size = 0;
				}
			}
			else
			{
				*chunk = first;
				*head = chain->m_next;
				criSjUni_ReleaseChunkChain(chain, sj);
			}
		}
		criSjUni_leaveCs(sj);
	}

	// a chunk added at the end of a lane (merged with the last when they adjoin)
	void criSjUni_PutChunk(CriSjObject* object, int lane, CriSjChunk* chunk)
	{
		CriSjUni* const sj = static_cast<CriSjUni*>(object);
		if (chunk->m_size != 0 && chunk->m_data != 0)
		{
			criSjUni_enterCs(sj);
			CriSjChain* last = 0;
			CriSjChain** at = &sj->m_lanes[lane];
			while (*at != 0)
			{
				last = *at;
				at = &last->m_next;
			}
			if (sj->m_splitMerge == 1 && last != 0 && last->m_chunk.m_data + last->m_chunk.m_size == chunk->m_data)
			{
				last->m_chunk.m_size = chunk->m_size + last->m_chunk.m_size;
			}
			else
			{
				CriSjChain* const chain = criSjUni_AllocateChunkChain(sj);
				if (chain != 0)
				{
					chain->m_chunk = *chunk;
					*at = chain;
				}
			}
			criSjUni_leaveCs(sj);
		}
	}

	// a chunk added at the start of a lane (merged with the first when they adjoin)
	void criSjUni_UngetChunk(CriSjObject* object, int lane, CriSjChunk* chunk)
	{
		CriSjUni* const sj = static_cast<CriSjUni*>(object);
		if (chunk->m_size != 0 && chunk->m_data != 0)
		{
			criSjUni_enterCs(sj);
			CriSjChain** const head = &sj->m_lanes[lane];
			CriSjChain* const first = *head;
			if (sj->m_splitMerge == 1 && first != 0 && chunk->m_data + chunk->m_size == first->m_chunk.m_data)
			{
				first->m_chunk.m_data = chunk->m_data;
				first->m_chunk.m_size += chunk->m_size;
			}
			else
			{
				CriSjChain* const chain = criSjUni_AllocateChunkChain(sj);
				if (chain != 0)
				{
					chain->m_chunk = *chunk;
					chain->m_next = *head;
					*head = chain;
				}
			}
			criSjUni_leaveCs(sj);
		}
	}

	// the interface of a chained (unified) stream joint
	CriSjInterface g_criSjUni_Interface =
	{
		&criSj_DestroyCs,
		&criSjUni_Reset,
		&criSjUni_GetChunk,
		&criSjUni_UngetChunk,
		&criSjUni_PutChunk,
		&criSjUni_GetTotalSize
	};    // 0x00BBD16C
}  // extern "C"
