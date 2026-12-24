#include "ExternalLibraries/cri/dev_libs/CriBase2/src/CriAdxDec/CriAdx.h"
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriSjObjects.h"
#include <mmintrin.h>
#include <math.h>
#include <string.h>

extern "C"
{
	CriSjRbf* criSjRbf_CreateByHeap(const CriSjRbfConfig* config, _criheap_struct* heap, int kind)
	{
		const int size = criSjRbf_CalculateWorkSize(config);
		CriSjHeapWork* const work = static_cast<CriSjHeapWork*>(criHeap_Alloc(heap, size + sizeof(CriSjHeapWork), "CriSjRbf", 8, kind));
		CriSjRbf* sj;
		if (work == 0)
		{
			criErr_NotifyGeneric(0, "E09021703B", -3);
			sj = 0;
		}
		else
		{
			work->m_heap = heap;
			sj = criSjRbf_Create(config, work + 1, size);
			if (sj == 0)
			{
				criHeap_Free(heap, work);
			}
			else  // not in the original: the test
			{
				sj->m_interface->m_destroy = criSj_DestroyByHeap;
			}
		}
		return sj;
	}
}  // extern "C"

extern "C"
{
	CriSjRbf* criSj_CreateRingBufferWithConfig(_criheap_struct* heap, int size, int extra, int align, const char* name, const CriSjHeapConfig* config)
	{
		CriSjRbfConfig full;
		full.m_useCs = config->m_useCs;
		full.m_size = size;
		full.m_extra = extra;
		full.m_align = align;
		full.m_name = name;
		return criSjRbf_CreateByHeap(&full, heap, config->m_allocKind);
	}

	CriSjRbf* criSj_CreateRingBuffer(_criheap_struct* heap, int size, int extra, int align, const char* name)
	{
		CriSjHeapConfig config;
		config.m_useCs = 1;
		config.m_allocKind = 1;
		return criSj_CreateRingBufferWithConfig(heap, size, extra, align, name, &config);
	}
}  // extern "C"
