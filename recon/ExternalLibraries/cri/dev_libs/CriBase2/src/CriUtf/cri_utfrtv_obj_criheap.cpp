// Parameter lists and every local name are descriptive
// guesses.

#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
extern "C"
{
	void* criUtfRtv_allocByCriHeap(_criheap_struct* heap, int size, const char* name, int align, int type)
	{
		int kind;
		switch (type)
		{
		case 0:
			kind = 0;
			break;
		case 1:
			kind = 1;
			break;
		case 2:
			kind = 2;
			break;
		case 3:
			kind = 3;
			break;
		default:
			criErr_NotifyGeneric(0, "E08092651B", -3);
			kind = 0;
			break;
		}
		return criHeap_Alloc(heap, size, name, align, kind);
	}

	void criUtfRtv_freeByCriHeap(_criheap_struct* heap, void* memory)
	{
		criHeap_Free(heap, memory);
	}

	// a retriever over the UTF table given, on the CRI heap given
	CriUtfRtv* criUtfRtv_CreateWithHeapType(_criheap_struct* heap, int type, const void* data, unsigned int size)
	{
		int kind;
		switch (type)
		{
		case 0:
			kind = 0;
			break;
		case 1:
			kind = 1;
			break;
		case 2:
			kind = 2;
			break;
		case 3:
			kind = 3;
			break;
		default:
			criErr_NotifyGeneric(0, "E08092650B", -3);
			kind = 0;
			break;
		}
		CriUtfHeap utfHeap;
		utfHeap.m_alloc = &criUtfRtv_allocByCriHeap;
		utfHeap.m_free = &criUtfRtv_freeByCriHeap;
		utfHeap.m_heap = heap;
		return criUtfRtv_CreateByUtfHeapWithHeapType(&utfHeap, kind, data, size);
	}

	CriUtfRtv* criUtfRtv_Create(_criheap_struct* heap, const void* data, unsigned int size)
	{
		return criUtfRtv_CreateWithHeapType(heap, 1, data, size);
	}
}  // extern "C"
