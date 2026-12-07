#pragma once
#include <stddef.h>
// Hand-written. The CRI heap (cri_heap.cpp): a 0x18-byte header over the memory it manages, then
// a list of blocks, each 0x16 bytes (0x1A with the data's distance) before its data. C linkage.

class _criheap_struct;

// the heap's interface: allocate fixed (from the bottom), temporary (from the top), dynamic (not
// supported), free
struct CriHeapInterface
{
	void* (*m_allocFix)(_criheap_struct* heap, int size, const char* name, int align);
	void* (*m_allocTemporary)(_criheap_struct* heap, int size, const char* name, int align);
	void* (*m_allocDynamic)(_criheap_struct* heap, int size, const char* name, int align);
	int (*m_free)(_criheap_struct* heap, void* memory);
};

// a block: the previous and next blocks, the data's size, in use, its kind (0 free, 1 fixed from
// the bottom, 2 temporary from the top), the padding before and after the data, the name
// packed: a block header is 0x16 bytes with the name pointer at +0x12 (no natural layout)
#pragma pack(push, 1)
struct CriHeapBlock
{
	CriHeapBlock* previous;
	CriHeapBlock* next;
	int size;
	unsigned char used;
	unsigned char kind;
	unsigned short padding;
	unsigned short tail;
	const char* name;
};
#pragma pack(pop)

// a heap: its interface, its size, the most ever used, the size used, its first and last blocks
class _criheap_struct
{
public:
	const CriHeapInterface* m_interface;
	int m_size;
	int m_peakUsed;
	int m_used;
	CriHeapBlock* m_first;
	CriHeapBlock* m_last;
};

// the movie player's heap users (cri_heap_users.cpp)
extern int g_criHeap_UsersError;                                       // 0x00C57C2C
void criHeap_InitializeUsers(int* error);                              // 0x008F58A6
