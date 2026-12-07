// Parameter lists and every local name are descriptive
// guesses.
//
// A UTF heap: allocate (heap, size, name, align, type), free (heap, memory), the heap.
// A retriever (CriUtfRtv) is aligned to 16 within its allocation; it points at its own copy of
// the UTF heap it was made on.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include <string.h>
#include <mmintrin.h>
#include <math.h>

extern "C"
{
	int g_criUtfRtv_ReportErrors;                                     // 0x00CDA4AC
}

// kept: the 2.68 cri_base cri_utfrtv_obj_heap.obj has it as a static (criutfrtv_Align); the PC inlines it at both sites.
// the first 16-aligned address in an allocation
static unsigned char* criutfrtv_Align(unsigned char* allocation)
{
	const unsigned int misalign = reinterpret_cast<unsigned int>(allocation) & 0xF;
	return misalign != 0 ? allocation + (0x10 - misalign) : allocation;
}

extern "C"
{
	void criUtfHeap_Free(const CriUtfHeap* heap, void* memory)
	{
		heap->m_free(heap->m_heap, memory);
	}

	void criUtfRtv_Destroy(CriUtfRtv* utf)
	{
		CriUtfHeap* const heap = utf->m_heap;
		if (utf->m_fields != 0 && heap != 0)
		{
			criUtfHeap_Free(heap, utf->m_tableAllocation);
		}
		for (unsigned int i = 0; i < 4; ++i)
		{
			if (utf->m_indexes[i].m_table != 0)
			{
				criUtfRtv_DeleteIndexTableForFastSearch(utf, i);
			}
		}
		criUtfHeap_Free(heap, utf->m_allocation);
	}

	// a retriever over the UTF table given, its object and fields allocated on the UTF heap
	CriUtfRtv* criUtfRtv_CreateByUtfHeapWithHeapType(const CriUtfHeap* heap, int type, const void* data, unsigned int size)
	{
		if (heap == 0)
		{
			criErr_NotifyGeneric(0, "E06100303", -2);
			return 0;
		}
		unsigned char* const allocation = static_cast<unsigned char*>(heap->m_alloc(heap->m_heap, sizeof(CriUtfRtv), "@UTF1", 0x10, type));
		const char* code;
		if (allocation == 0)
		{
			if (g_criUtfRtv_ReportErrors == 0)
			{
				return 0;
			}
			code = "E06100300";
		}
		else
		{
			memset(allocation, 0, sizeof(CriUtfRtv));
			CriUtfRtv* const utf = reinterpret_cast<CriUtfRtv*>(criutfrtv_Align(allocation));
			const unsigned char* const table = static_cast<const unsigned char*>(data);
			const unsigned int fields = criUtfRtv_GetNumFields(table, size);
			const unsigned int bytes = static_cast<unsigned short>(fields) * sizeof(CriUtfField);
			unsigned char* const tableAllocation = static_cast<unsigned char*>(criUtfHeap_Alloc(heap, bytes, "@UTF2", 0x10, type));
			if (tableAllocation != 0)
			{
				memset(tableAllocation, 0, bytes);
				CriUtfField* const fieldTable = reinterpret_cast<CriUtfField*>(criutfrtv_Align(tableAllocation));
				if (criUtfRtv_SetupMembers(utf, allocation, fields & 0xFFFF, fieldTable, tableAllocation, table, size, heap, type) == 0)
				{
					criUtfRtv_Destroy(utf);
					return 0;
				}
				return utf;
			}
			utf->m_allocation = allocation;
			utf->m_heap = &utf->m_heapCopy;
			utf->m_heapCopy = *heap;
			utf->m_type = type;
			utf->m_fields = 0;
			utf->m_tableAllocation = 0;
			criUtfRtv_Destroy(utf);
			if (g_criUtfRtv_ReportErrors == 0)
			{
				return 0;
			}
			code = "E06100302";
		}
		criErr_NotifyGeneric(0, code, -3);
		return 0;
	}
}  // extern "C"

extern "C"
{
	// memory from a UTF heap
	void* criUtfHeap_Alloc(const CriUtfHeap* heap, unsigned int size, const char* name, int align, int type)
	{
		return heap->m_alloc(heap->m_heap, static_cast<int>(size), name, align, type);
	}
}  // extern "C"
