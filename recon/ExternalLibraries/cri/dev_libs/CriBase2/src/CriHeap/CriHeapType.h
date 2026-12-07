#pragma once
// Types.h: include (CriAllocator::operator new takes it by value)
// Hand-written. The kind of a CRI heap block (criHeap_Alloc's last argument). Known: the game allocates with 1.
// The name: CRI Movie 2.68 (the type and the enumerator; the game confirms only the value it uses).
enum CriHeapType
{
	CRIHEAP_TYPE_FIX = 1
};
