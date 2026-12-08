#pragma once
// SlMemoryManager_FasterList's chunk header (0x20 bytes before every chunk's data): the guards ("TAG{" at the start,
// "}GAT" at the end), its neighbours in memory (the next and the previous), its neighbours on the free list (the next
// and the previous; kept in address order), its state word (0x80000000 free; otherwise the allocation number (23 bits),
// 0x800000 for memory taken from the top end and the alignment's log2 in bits 24-29) and its size. The manager holds
// one as the sentinel of both lists. Guessed: the names.

struct SlMemoryChunk
{
	unsigned int m_uGuardBegin; // +0x00 "TAG{"
	SlMemoryChunk* m_pNext; // +0x04 in memory
	SlMemoryChunk* m_pPrevious; // +0x08 in memory
	SlMemoryChunk* m_pNextFree; // +0x0C
	SlMemoryChunk* m_pPreviousFree; // +0x10
	unsigned int m_uState; // +0x14
	unsigned int m_uSize; // +0x18
	unsigned int m_uGuardEnd; // +0x1C "}GAT"

	// the chunk's data, straight after the header
	unsigned char* Data()
	{
		return reinterpret_cast<unsigned char*>(this + 1);
	}

	// the header at a place in the managed block (a new chunk is made there)
	static SlMemoryChunk* At(void* place)
	{
		return static_cast<SlMemoryChunk*>(place);
	}

	// the header of the chunk whose data starts at `data`
	static SlMemoryChunk* OfData(void* data)
	{
		return static_cast<SlMemoryChunk*>(data) - 1;
	}

	// the place straight after the chunk's data
	SlMemoryChunk* End()
	{
		return At(Data() + m_uSize);
	}
};
