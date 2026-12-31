// A heap: its interface (allocate fixed, temporary, dynamic, free), its size, the most ever used, the size used, its
// first and last blocks. A block (kDataOffset bytes before its data): the previous and next blocks, the data's size, in use,
// its kind (0 free, 1 fixed from the bottom, 2 temporary from the top), the padding before and after the data, the
// name. The dword before the data holds the data's distance from the block.
#include "ExternalLibraries/cri/dev_libs/sofdec/src/sfdcore/mpv/CriApi.h"
#include "CriHeap.h"
#include <string.h>

extern "C"
{
	unsigned short criheap_CalcPadding(const void* block, int align);
	static _criheap_struct* criheap_InitMemory(_criheap_struct* heap, int size);

	CRITICAL_SECTION* g_criheap_cs;  // 0x00C57E68
	int g_criheap_init_count;  // 0x00C57E64
	const char* g_criheap_VersionString;  // 0x00C57E60
	unsigned char g_criheap_cs_work[0x48];  // 0x00C57E70
	extern CriHeapInterface g_criheap_Interface;  // 0x00BBC0E8

	int criheap_freeUnsafe(_criheap_struct* heap, char* data);
}

namespace
{
	typedef CriHeapBlock Block;

	// from a block to its data, without the padding: the block, then the dword with the data's distance
	const int kDataOffset = sizeof(Block) + sizeof(int);
}

extern "C"
{
	// a free block for fixed memory, from the top down: one big enough (free or temporary), or a
	// temporary one of just this size
	Block* findFreeBlockFix(_criheap_struct* heap, int size, int align)
	{
		Block* block = heap->m_last;
		for (;;)
		{
			if (block->used == 0)
			{
				const unsigned short padding = criheap_CalcPadding(block, align);
				if (static_cast<int>(padding + size) <= (block->padding + block->tail + block->size))
				{
					if (block->kind == 0 || block->kind == 2)
					{
						return block;
					}
				}
				if (block->size == size && block->padding == padding && block->kind == 2)
				{
					return block;
				}
			}
			block = block->previous;
			if (block == 0)
			{
				return 0;
			}
		}
	}

	// a free block for the method: fixed (from the bottom up: one of just this size, or the free
	// space), temporary (findFreeBlockFix); dynamic memory is not supported
	Block* findFreeBlock(int method, _criheap_struct* heap, int size, int align)
	{
		Block* block = 0;
		switch (method)
		{
		case 1:
			for (block = heap->m_first; block != 0; block = block->next)
			{
				if (block->used == 0)
				{
					if (block->size == size && block->padding == criheap_CalcPadding(block, align))
					{
						break;
					}
					if (block->kind == 0)
					{
						break;
					}
				}
			}
			break;
		case 2:
			block = findFreeBlockFix(heap, size, align);
			break;
		case 3:
			criErr_Notify(0, "E2009030950:Dynamic memory allocation is not supported yet.");
			break;
		default:
			criErr_Notify(0, "E2009030951:Specified memory allocation method is invalid.");
			break;
		}
		return block;
	}

	// fixed memory at the start of a free block: the block itself when it fits exactly, else the
	// rest split off as a new free block after it
	Block* criheap_allocFixFromBlock(_criheap_struct* heap, int size, const char* name, int align, Block* block)
	{
		const unsigned int extent = block->padding + block->size + block->tail + kDataOffset;
		const int oldSize = block->size;
		const unsigned short padding = criheap_CalcPadding(block, align);
		if (size == oldSize && padding == block->padding)
		{
			if (block->kind == 0)
			{
				return 0;
			}
			block->name = name;
			block->kind = 1;
			block->used = 1;
			{
				const unsigned int padding = block->padding;
				*reinterpret_cast<unsigned int*>((padding + kDataOffset + 3 + reinterpret_cast<size_t>(block) & ~static_cast<size_t>(7)) - 4) = padding + kDataOffset;
			}
			heap->m_used += block->tail + block->padding + kDataOffset + block->size;
			return block;
		}
		const int end = padding + size + kDataOffset;
		const unsigned short nextPadding = criheap_CalcPadding(reinterpret_cast<const void*>(end + reinterpret_cast<size_t>(block) + 7 & ~static_cast<size_t>(7)), 0);
		if (static_cast<int>(block->padding + block->size + block->tail + kDataOffset) < (nextPadding + end + kDataOffset))
		{
			return 0;
		}
		char* const at = reinterpret_cast<char*>(block) + end;
		Block* const rest = reinterpret_cast<Block*>(reinterpret_cast<size_t>(at + 7) & ~static_cast<size_t>(7));
		const unsigned int gap = static_cast<unsigned short>(reinterpret_cast<char*>(rest) - at);
		memset(rest, 0, sizeof(Block));
		const unsigned short restPadding = criheap_CalcPadding(rest, 0);
		rest->padding = restPadding;
		rest->previous = block;
		rest->size = static_cast<int>(extent - kDataOffset - restPadding - gap - end + kDataOffset) - kDataOffset;
		rest->next = block->next;
		block->padding = padding;
		block->size = size;
		block->tail = static_cast<unsigned short>(gap);
		block->name = name;
		block->next = rest;
		block->kind = 1;
		block->used = 1;
		{
			const unsigned int padding = block->padding;
			*reinterpret_cast<unsigned int*>((padding + kDataOffset + 3 + reinterpret_cast<size_t>(block) & ~static_cast<size_t>(7)) - 4) = padding + kDataOffset;
		}
		heap->m_used += block->tail + block->padding + kDataOffset + block->size;
		if (rest->next == 0)
		{
			heap->m_last = rest;
		}
		else
		{
			rest->next->previous = rest;
		}
		return block;
	}

	// temporary memory at the end of a free block (aligned down from the next block): split off as
	// a new block when there is room before it, else the block itself
	Block* criheap_allocTemporaryFromBlock(_criheap_struct* heap, int size, const char* name, int align, Block* block)
	{
		char* end = reinterpret_cast<char*>(block->next);
		if (end == 0)
		{
			end = reinterpret_cast<char*>(heap) + heap->m_size;
		}
		if (size == block->size)
		{
			const unsigned short padding = criheap_CalcPadding(block, align);
			if (padding == block->padding)
			{
				if (block->kind == 0)
				{
					return 0;
				}
				block->name = name;
				block->kind = 2;
				block->used = 1;
				{
					const unsigned int padding = block->padding;
					*reinterpret_cast<unsigned int*>((padding + kDataOffset + 3 + reinterpret_cast<size_t>(block) & ~static_cast<size_t>(7)) - 4) = padding + kDataOffset;
				}
				heap->m_used += block->tail + block->padding + kDataOffset + block->size;
				return block;
			}
		}
		if (align <= 8)
		{
			align = 8;
		}
		if (align % 8 != 0)
		{
			align = (align * 8 - 0x40) / 8;
		}
		const size_t data = reinterpret_cast<size_t>(end - size) / static_cast<unsigned int>(align) * static_cast<unsigned int>(align);
		const short tail = static_cast<short>(reinterpret_cast<size_t>(end) - size) - static_cast<short>(data);
		Block* const split = reinterpret_cast<Block*>(data - kDataOffset & ~static_cast<size_t>(7));
		if (reinterpret_cast<Block*>(reinterpret_cast<char*>(block) + block->padding + kDataOffset) <= split)
		{
			const unsigned short padding = static_cast<unsigned short>(static_cast<short>(data) - static_cast<short>(reinterpret_cast<size_t>(split)) - kDataOffset);
			split->padding = padding;
			split->size = size;
			split->kind = 2;
			split->tail = static_cast<unsigned short>(tail);
			split->name = name;
			split->next = block->next;
			split->previous = block;
			split->used = 1;
			{
				const unsigned int padding = split->padding;
				*reinterpret_cast<unsigned int*>((padding + kDataOffset + 3 + reinterpret_cast<size_t>(split) & ~static_cast<size_t>(7)) - 4) = padding + kDataOffset;
			}
			heap->m_used += split->tail + split->padding + kDataOffset + split->size;
			block->padding = criheap_CalcPadding(block, 0);
			if (block->next != 0)
			{
				block->next->previous = split;
			}
			block->tail = 0;
			block->next = split;
			block->size = static_cast<int>(reinterpret_cast<char*>(split) - reinterpret_cast<char*>(block)) - static_cast<unsigned short>(block->padding + kDataOffset);
			if (split->next == 0)
			{
				heap->m_last = split;
			}
			return split;
		}
		if (block->kind == 0)
		{
			return 0;
		}
		block->padding = static_cast<unsigned short>(static_cast<short>(data) - static_cast<short>(reinterpret_cast<size_t>(block)) - kDataOffset);
		block->tail = static_cast<unsigned short>(tail);
		block->name = name;
		block->size = size;
		block->kind = 2;
		block->used = 1;
		{
			const unsigned int padding = block->padding;
			*reinterpret_cast<unsigned int*>((padding + kDataOffset + 3 + reinterpret_cast<size_t>(block) & ~static_cast<size_t>(7)) - 4) = padding + kDataOffset;
		}
		heap->m_used += block->tail + block->padding + kDataOffset + block->size;
		return block;
	}

	// memory of the kind asked for (the most used kept); its data
	char* criheap_allocUnsafe(_criheap_struct* heap, int size, int kind, const char* name, int align)
	{
		if (size < 0)
		{
			return 0;
		}
		Block* block = findFreeBlock(kind, heap, size, align);
		if (block == 0)
		{
			return 0;
		}
		switch (kind)
		{
		case 1:
			block = criheap_allocFixFromBlock(heap, size, name, align, block);
			break;
		case 2:
			block = criheap_allocTemporaryFromBlock(heap, size, name, align, block);
			break;
		default:
			block = 0;
			break;
		}
		if (heap->m_peakUsed < heap->m_used)
		{
			heap->m_peakUsed = heap->m_used;
		}
		if (block == 0)
		{
			return 0;
		}
		return reinterpret_cast<char*>(block) + block->padding + kDataOffset;
	}

	char* criheap_allocFixUnsafe(_criheap_struct* heap, int size, const char* name, int align)
	{
		return criheap_allocUnsafe(heap, size, 1, name, align);
	}

	char* criheap_allocTemporaryUnsafe(_criheap_struct* heap, int size, const char* name, int align)
	{
		return criheap_allocUnsafe(heap, size, 2, name, align);
	}

	char* criheap_allocDynamicUnsafe(_criheap_struct* heap, int size, const char* name, int align)
	{
		return criheap_allocUnsafe(heap, size, 3, name, align);
	}

	// a block freed, merged with the free blocks either side of it
	void deleteMemBlock(Block* block, _criheap_struct* heap)
	{
		if (block->used == 1)
		{
			heap->m_used += -kDataOffset - block->tail - block->padding - block->size;
		}
		Block* const next = block->next;
		Block* const previous = block->previous;
		Block* afterNext = 0;
		if (next != 0)
		{
			afterNext = next->next;
		}
		block->used = 0;
		Block* merged = block;
		if (previous != 0 && previous->used == 0)
		{
			previous->next = next;
			previous->size += block->tail + block->padding + kDataOffset + block->size;
			if (next != 0)
			{
				next->previous = previous;
			}
			merged = previous;
			if (previous->next == 0)
			{
				heap->m_last = previous;
			}
		}
		if (next != 0 && next->used == 0)
		{
			merged->next = next->next;
			merged->size += next->tail + next->padding + kDataOffset + next->size;
			if (next->next != 0)
			{
				next->next->previous = merged;
			}
			if (merged == block)
			{
				if (afterNext == 0)
				{
					heap->m_last = block;
				}
			}
			else if (afterNext == 0)
			{
				heap->m_last = merged;
			}
			if (next->kind == 0)
			{
				merged->kind = 0;
			}
			if (next->name == 0)
			{
				merged->name = 0;
			}
			{
				const unsigned int padding = merged->padding;
				*reinterpret_cast<unsigned int*>((padding + kDataOffset + 3 + reinterpret_cast<size_t>(merged) & ~static_cast<size_t>(7)) - 4) = padding + kDataOffset;
			}
		}
	}

	// a block freed: temporary memory merged away; fixed memory made free (with the free space
	// after it, back to the last fixed block before it); the data's size, or -1
	int free_mblk(Block* block, _criheap_struct* heap)
	{
		int size = block->size;
		if (block->kind == 2)
		{
			deleteMemBlock(block, heap);
		}
		else if (block->kind == 1)
		{
			heap->m_used += -kDataOffset - block->tail - block->padding - size;
			Block* const next = block->next;
			if (next == 0 || next->kind != 0)
			{
				block->used = 0;
				if (next == 0)
				{
					block->kind = 0;
					block->name = 0;
				}
			}
			else
			{
				const unsigned short tail = next->tail;
				const unsigned short padding = next->padding;
				const int nextSize = next->size;
				while (block->previous != 0 && block->previous->used != 1)
				{
					block = block->previous;
				}
				block->used = 0;
				block->kind = 0;
				const short own = static_cast<short>(criheap_CalcPadding(block, 0));
				block->tail = 0;
				block->name = 0;
				block->padding = static_cast<unsigned short>(own);
				block->size = tail + padding + nextSize + kDataOffset + static_cast<int>(reinterpret_cast<char*>(next) - reinterpret_cast<char*>(block)) -
					static_cast<unsigned short>(own + kDataOffset);
				Block* const after = next->next;
				block->next = after;
				if (after == 0)
				{
					heap->m_last = block;
				}
				else
				{
					after->previous = block;
				}
			}
		}
		else
		{
			size = -1;
		}
		return size;
	}

	int criheap_freeUnsafe(_criheap_struct* heap, char* data)
	{
		const char* message;
		if (data == 0)
		{
			message = "E08062600H:Pointer was NULL.";
		}
		else
		{
			if (reinterpret_cast<char*>(heap) <= data && data <= reinterpret_cast<char*>(heap) + heap->m_size)
			{
				return free_mblk(reinterpret_cast<Block*>(data - *reinterpret_cast<int*>(data - 4)), heap);
			}
			message = "E08021401H:Bad pointer was appointed.";
		}
		criErr_Notify(0, message);
		return 0;
	}

	int criHeap_EnterCriticalSection()
	{
		if (g_criheap_cs == 0)
		{
			criErr_Notify(0, "E08052300H:CRI Heap is not initialized.");
			return -1;
		}
		criCs_Enter(g_criheap_cs);
		return 0;
	}

	int criHeap_LeaveCriticalSection()
	{
		if (g_criheap_cs == 0)
		{
			criErr_Notify(0, "E08052301H:CRI Heap is not initialized.");
			return -1;
		}
		criCs_Leave(g_criheap_cs);
		return 0;
	}

	int criHeap_GetPeakUsedSize(const _criheap_struct* heap)
	{
		return heap->m_peakUsed;
	}

	void criheap_occurFatalError(void* object, const char* message, unsigned int code)
	{
		criErr_NotifyAll(0, message, code, 0, object);
	}

	void criheap_finalize()
	{
		--g_criheap_init_count;
		if (g_criheap_init_count == 0 && g_criheap_cs != 0)
		{
			criCs_Destroy(g_criheap_cs);
			g_criheap_cs = 0;
		}
	}

	void* criHeap_AllocFix(_criheap_struct* heap, int size, const char* name, int align)
	{
		if (heap->m_interface->m_allocFix != 0)
		{
			return heap->m_interface->m_allocFix(heap, size, name, align);
		}
		criheap_occurFatalError(0, "E05063002H", 0);
		return 0;
	}

	void* criHeap_AllocTemporary(_criheap_struct* heap, int size, const char* name, int align)
	{
		if (heap->m_interface->m_allocTemporary != 0)
		{
			return heap->m_interface->m_allocTemporary(heap, size, name, align);
		}
		criheap_occurFatalError(0, "E05063003H", 0);
		return 0;
	}

	void* criHeap_Alloc(_criheap_struct* heap, int size, const char* name, int align, int kind)
	{
		if (kind == 1)
		{
			return criHeap_AllocFix(heap, size, name, align);
		}
		if (kind != 2)
		{
			criErr_Notify(0, "E08032601H:Invalid allocation type.");
			return 0;
		}
		return criHeap_AllocTemporary(heap, size, name, align);
	}

	int criHeap_Free(_criheap_struct* heap, void* memory)
	{
		if (heap->m_interface->m_free != 0)
		{
			return heap->m_interface->m_free(heap, memory);
		}
		criheap_occurFatalError(0, "E05063005H", 0);
		return 0;
	}

	// a heap over the memory given (more than its header)
	_criheap_struct* criHeap_Create(void* memory, int size)
	{
		if (size <= static_cast<int>(sizeof(_criheap_struct)))
		{
			return 0;
		}
		memset(memory, 0, sizeof(_criheap_struct));
		_criheap_struct* const heap = criheap_InitMemory(static_cast<_criheap_struct*>(memory), size);
		heap->m_interface = &g_criheap_Interface;
		return heap;
	}

	void criHeap_Destroy(_criheap_struct* heap)
	{
		Block* block = heap->m_first;
		do
		{
			Block* const next = block->next;
			deleteMemBlock(block, heap);
			block = next;
		} while (block != 0);
	}

	// the heap interface's entries: the unsafe calls under the heap's lock
	void* criheap_allocFix(_criheap_struct* heap, int size, const char* name, int align)
	{
		criHeap_EnterCriticalSection();
		char* const memory = criheap_allocFixUnsafe(heap, size, name, align);
		criHeap_LeaveCriticalSection();
		return memory;
	}

	void* criheap_allocTemporary(_criheap_struct* heap, int size, const char* name, int align)
	{
		criHeap_EnterCriticalSection();
		char* const memory = criheap_allocTemporaryUnsafe(heap, size, name, align);
		criHeap_LeaveCriticalSection();
		return memory;
	}

	void* criheap_allocDynamic(_criheap_struct* heap, int size, const char* name, int align)
	{
		criHeap_EnterCriticalSection();
		char* const memory = criheap_allocDynamicUnsafe(heap, size, name, align);
		criHeap_LeaveCriticalSection();
		return memory;
	}

	int criheap_free(_criheap_struct* heap, void* data)
	{
		criHeap_EnterCriticalSection();
		const int result = criheap_freeUnsafe(heap, static_cast<char*>(data));
		criHeap_LeaveCriticalSection();
		return result;
	}

	void criheap_initialize()
	{
		++g_criheap_init_count;
		if (g_criheap_init_count == 1)
		{
			g_criheap_VersionString = "\nCRI Heap/PCx86 Ver.1.20.05 Build:Mar 12 2009 21:35:28\n\0Append: MSC1400\n";
			criBaseVersion_ImplantVersionInformation();
			g_criheap_cs = criCs_Create(g_criheap_cs_work, 0x48);
			if (g_criheap_cs == 0)
			{
				criErr_Notify(0, "E08021401H:Faild to create critical section.");
			}
		}
	}
}  // extern "C"

extern "C"
{
	// the padding that aligns a block's data (kDataOffset past the block) to the alignment (at least 8)
	unsigned short criheap_CalcPadding(const void* block, int align)
	{
		if (align < 8)
		{
			align = 8;
		}
		const unsigned int remainder = static_cast<unsigned int>((reinterpret_cast<size_t>(block) + kDataOffset) % static_cast<unsigned int>(align));
		return static_cast<unsigned short>(remainder != 0 ? align - remainder : 0);
	}

	// a heap's memory made one free block after the header
	static _criheap_struct* criheap_InitMemory(_criheap_struct* heap, int size)
	{
		char* const memory = reinterpret_cast<char*>(&heap[1]);  // the memory after the header
		CriHeapBlock* const block = reinterpret_cast<CriHeapBlock*>(reinterpret_cast<size_t>(memory + 7) & ~static_cast<size_t>(7));
		int lead = static_cast<int>(reinterpret_cast<char*>(block) - memory);
		heap->m_size = size;
		memset(block, 0, sizeof(Block));
		const unsigned short padding = criheap_CalcPadding(block, 0);
		block->next = 0;
		block->tail = 0;
		block->padding = padding;
		block->kind = 0;
		block->size = size - (padding + kDataOffset) - lead - sizeof(_criheap_struct);
		*reinterpret_cast<int*>((reinterpret_cast<size_t>(reinterpret_cast<char*>(block) + padding + kDataOffset + 3) & ~static_cast<size_t>(7)) - 4) = padding + kDataOffset;
		lead += sizeof(_criheap_struct);
		heap->m_first = block;
		heap->m_last = block;
		heap->m_used = lead;
		heap->m_peakUsed = lead;
		return heap;
	}
}

extern "C"
{
	// a heap's allocators (the locked ones)
	CriHeapInterface g_criheap_Interface =
	{
		&criheap_allocFix,
		&criheap_allocTemporary,
		&criheap_allocDynamic,
		&criheap_free
	};  // 0x00BBC0E8
}
