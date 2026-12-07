#pragma once
#include "SeCore/Common/SePtr.h"
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlCore/Common/SlDebug.h"
#include "string.h"

class SeNodeBase;

template <class T>
class Se_TRefCountPtrArray
{
public:
    SePtr<T> RemoveAt(unsigned int, T**);  // 0x004F4950
    SePtr<T> Remove(T*, T**);  // 0x004F57C0
    SePtr<T> RemovePtr(SePtr<T>, T**);  // 0x004F6100
    ~Se_TRefCountPtrArray() { const unsigned int count = InterlockedExchangeAdd(&m_count, 0); InterlockedExchange(&m_count, 0); for (unsigned int i = 0; i < count; ++i) { if (m_items[i] != 0) { m_items[i]->Release(); m_items[i] = 0; } } T** const items = m_items; if (items != 0) { if (g_pGlobalAllocator == 0) { g_pGlobalAllocator = GetGlobalAllocator(); } g_pGlobalAllocator->Free(items, 1); } m_items = 0; InterlockedExchange(&m_capacity, 0); }
    void Destroy() { const unsigned int count = InterlockedExchangeAdd(&m_count, 0); InterlockedExchange(&m_count, 0); for (unsigned int i = 0; i < count; ++i) { if (m_items[i] != 0) { m_items[i]->Release(); m_items[i] = 0; } } T** const items = m_items; if (items != 0) { if (g_pGlobalAllocator == 0) { g_pGlobalAllocator = GetGlobalAllocator(); } g_pGlobalAllocator->Free(items, 1); } m_items = 0; InterlockedExchange(&m_capacity, 0); }  // every item released and the storage freed (OnDeleteObjects)
    Se_TRefCountPtrArray() { InterlockedExchange(&m_count, 0); InterlockedExchange(&m_capacity, 0); m_items = 0; InterlockedExchange(&m_count, 0); InterlockedExchange(&m_capacity, 0); }
    void Clear() { const unsigned int count = InterlockedExchangeAdd(&m_count, 0); InterlockedExchange(&m_count, 0); for (unsigned int i = 0; i < count; ++i) { if (m_items[i] != 0) { m_items[i]->Release(); m_items[i] = 0; } } }
    void Reserve(unsigned int capacity) { T** const items = new (0x10) T*[capacity]; memcpy(items, m_items, InterlockedExchangeAdd(&m_count, 0) * sizeof(T*)); if (m_items != 0) { delete[] m_items; } m_items = items; InterlockedExchange(&m_capacity, capacity); }
    unsigned int Add(T* node) { if (InterlockedExchangeAdd(&m_count, 0) == InterlockedExchangeAdd(&m_capacity, 0)) { Reserve(InterlockedExchangeAdd(&m_capacity, 0) == 0 ? 4 : InterlockedExchangeAdd(&m_capacity, 0) + InterlockedExchangeAdd(&m_capacity, 0) / 2); } m_items[InterlockedIncrement(&m_count) - 1] = node; node->m_refCount.Increment(); return InterlockedExchangeAdd(&m_count, 0); }  // a node appended and counted, the storage grown by half from four (guessed name; in line in SeProject::RegisterNodeWithProject 005792A0: the count read first 00579303, the grow capacity + capacity / 2 with the plain read first 0057932C)
    // a full array grows by half (the first holds 4); the node referenced unless null (guessed name;
    // in line in SeResourceManager's job queue)
    void PushBack(const SePtr<T>& node) { if (InterlockedExchangeAdd(&m_count, 0) == InterlockedExchangeAdd(&m_capacity, 0)) { const long capacity = InterlockedExchangeAdd(&m_capacity, 0) == 0 ? 4 : InterlockedExchangeAdd(&m_capacity, 0) + InterlockedExchangeAdd(&m_capacity, 0) / 2; T** const items = new (0x10u) T*[capacity]; memcpy(items, m_items, InterlockedExchangeAdd(&m_count, 0) * sizeof(T*)); delete[] m_items; m_items = items; InterlockedExchange(&m_capacity, capacity); } T* const added = node.Get(); m_items[InterlockedIncrement(&m_count) - 1] = added; if (added != 0) { added->m_refCount.Increment(); } InterlockedExchangeAdd(&m_count, 0); }

    volatile long m_count; // +0x0
    volatile long m_capacity; // +0x4
    T** m_items; // +0x8
};

// Header definitions (the Remove message prints this header's __FILE__, line 0x1DA); emitted in the first object
// that uses them, SeAudio_WwiseManager.
// the last element takes the place of the one removed, whose reference goes with the returned
// pointer; "moved" gets the element now in that place
template <class T>
inline SePtr<T> Se_TRefCountPtrArray<T>::RemoveAt(unsigned int index, T** moved)
{
	SePtr<T> removed(m_items[index]);
	InterlockedDecrement(&m_count);
	const long last = InterlockedExchangeAdd(&m_count, 0);
	m_items[index] = m_items[last];
	if (moved != 0)
	{
		*moved = m_items[index];
	}
	T* node = removed.Get();
	SeNodeRelease::Release(node);
	return removed;
}

template <class T>
inline SePtr<T> Se_TRefCountPtrArray<T>::Remove(T* node, T** moved)
{
	unsigned int index = 0;
	if (InterlockedExchangeAdd(&m_count, 0) != 0)
	{
		do
		{
			if (m_items[index] == node)
			{
				break;
			}
			++index;
		} while (index < static_cast<unsigned int>(InterlockedExchangeAdd(&m_count, 0)));
	}
	if (index == static_cast<unsigned int>(InterlockedExchangeAdd(&m_count, 0)))
	{
		SlDebugPrintfNoLevel("%s(%d)\n", "z:\\asr2\\trunk\\code\\atg\\sumoengine\\sdk\\secore\\common\\SeTRefCountedPointerArray.h", 0x1DA);
		SlDebugPrintf(SlDebugLevel_Error, "Se_RefCountPtrArray::Remove: pointer was not in the list");
		return SePtr<T>();
	}
	const SePtr<T> removed(RemoveAt(index, moved));
	return removed;
}

// a node out of a counted array, the array's own reference handed back (the node passed by
// value is let go)
template <class T>
inline SePtr<T> Se_TRefCountPtrArray<T>::RemovePtr(SePtr<T> node, T** moved)
{
	const SePtr<T>& removed = Remove(node.Get(), moved);
	return removed;
}
