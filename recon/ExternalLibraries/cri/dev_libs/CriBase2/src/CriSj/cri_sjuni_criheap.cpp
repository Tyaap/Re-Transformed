// on a heap beside it in the image.
//
// Names not from the matched symbols are descriptive
// guesses, as are all parameter lists.
//
// A joint made on a heap has the heap 8 bytes before it, and its interface's destroy entry set to
// criSj_DestroyByHeap.

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriSjObjects.h"

extern "C"
{
	void criSj_DestroyByHeap(CriSjObject* sj);
}

extern "C"
{
	CriSjUni* criSjUni_CreateByHeap(const CriSjUniConfig* config, _criheap_struct* heap, int kind)
	{
		const int size = criSjUni_CalculateWorkSize(config);
		CriSjHeapWork* const work = static_cast<CriSjHeapWork*>(criHeap_Alloc(heap, size + sizeof(CriSjHeapWork), "CriSjUni", 8, kind));
		CriSjUni* sj;
		if (work == 0)
		{
			criErr_NotifyGeneric(0, "E09021217B", -3);
			sj = 0;
		}
		else
		{
			work->m_heap = heap;
			sj = criSjUni_Create(config, work + 1, size);
			if (sj == 0)
			{
				criHeap_Free(heap, work);
			}
			sj->m_interface->m_destroy = criSj_DestroyByHeap;
		}
		return sj;
	}

	CriSjUni* criSj_CreateUniversalWithConfig(_criheap_struct* heap, int split, int chains, const CriSjHeapConfig* config)
	{
		CriSjUniConfig full;
		full.m_useCs = config->m_useCs;
		full.m_splitMerge = split;
		full.m_numChains = chains;
		return criSjUni_CreateByHeap(&full, heap, config->m_allocKind);
	}

	CriSjUni* criSj_CreateUniversal(_criheap_struct* heap, int split, int chains)
	{
		CriSjHeapConfig config;
		config.m_useCs = 1;
		config.m_allocKind = 1;
		return criSj_CreateUniversalWithConfig(heap, split, chains, &config);
	}

	// the heap is in the work in front of the joint (the CreateByHeap functions put it there)
	void criSj_DestroyByHeap(CriSjObject* sj)
	{
		CriSjHeapWork* const work = reinterpret_cast<CriSjHeapWork*>(sj) - 1;
		_criheap_struct* const heap = work->m_heap;
		criSj_DestroyCs(sj);
		criHeap_Free(heap, work);
	}
}  // extern "C"
