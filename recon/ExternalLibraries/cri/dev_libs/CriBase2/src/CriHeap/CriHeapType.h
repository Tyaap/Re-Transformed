#pragma once
// The kind of a CRI heap block (criHeap_Alloc's last argument). CriAllocator::operator new takes it by value.
enum CriHeapType
{
	CRIHEAP_TYPE_FIX = 1
};
