#pragma once
#include <string.h>
// Hand-written: a list of referenced nodes (the file's lists, the particle and the window managers').
// Not verified against the running game. Guessed: the class names.
#include "ATG/SumoEngine/Sdk/SeCore/Common/SeNodeRelease.h"
#include "SlRender/Common/SlInterlocked.h"
#include "SlMemory/Common/SlMemory.h"

class SeNodeBase;

// A list of referenced nodes whose count and capacity are read and written interlocked.
class SeNodeRefArrayData
{
public:
	// every reference dropped and the storage given back
	void Destroy()
	{
		const unsigned int count = static_cast<unsigned int>(InterlockedExchangeAdd(&m_count, 0));
		InterlockedExchange(&m_count, 0);
		for (unsigned int i = 0; i < count; ++i)
		{
			if (m_ppItems[i] != 0)
			{
				// released, then the slot cleared (SeFile::~SeFile 0x005644D0 inlines this)
				m_ppItems[i]->Release();
				m_ppItems[i] = 0;
			}
		}
		SeNodeBase** const items = m_ppItems;
		if (items != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(items, 1);
		}
		m_ppItems = 0;
		InterlockedExchange(&m_capacity, 0);
	}

	// every reference dropped (the storage kept)
	void Clear()
	{
		const unsigned long count = static_cast<unsigned long>(InterlockedExchangeAdd(&m_count, 0));
		InterlockedExchange(&m_count, 0);
		for (unsigned long i = 0; i < count; ++i)
		{
			if (m_ppItems[i] != 0)
			{
				SeNodeRelease::Release(m_ppItems[i]);
			}
		}
	}

	// storage for capacity nodes (the count kept)
	void Reserve(unsigned int capacity)
	{
		if (g_pGlobalAllocator == 0)
		{
			g_pGlobalAllocator = GetGlobalAllocator();
		}
		SeNodeBase** const bigger = static_cast<SeNodeBase**>(g_pGlobalAllocator->Alloc(capacity * 4, 0x10, 1, 0));
		memcpy(bigger, m_ppItems, InterlockedExchangeAdd(&m_count, 0) * 4);
		if (m_ppItems != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(m_ppItems, 1);
		}
		m_ppItems = bigger;
		InterlockedExchange(&m_capacity, static_cast<long>(capacity));
	}

	// the node appended, holding a reference; the storage grows by half (4 at first). Its index.
	int PushBack(SeNodeBase* node)
	{
		const long count = InterlockedExchangeAdd(&m_count, 0);
		if (count == InterlockedExchangeAdd(&m_capacity, 0))
		{
			const long size = InterlockedExchangeAdd(&m_capacity, 0);
			unsigned int grown = 4;
			if (size != 0)
			{
				const long capacity = InterlockedExchangeAdd(&m_capacity, 0);
				grown = static_cast<unsigned int>(capacity + InterlockedExchangeAdd(&m_capacity, 0) / 2);
			}
			SeNodeBase** const bigger = new (0x10) SeNodeBase*[grown];
			memcpy(bigger, m_ppItems, InterlockedExchangeAdd(&m_count, 0) * 4);
			if (m_ppItems != 0)
			{
				delete[] m_ppItems;
			}
			m_ppItems = bigger;
			InterlockedExchange(&m_capacity, static_cast<long>(grown));
		}
		const long at = InterlockedIncrement(&m_count);
		m_ppItems[at - 1] = node;
		if (node != 0)
		{
			node->m_refCount.Increment();
		}
		return InterlockedExchangeAdd(&m_count, 0) - 1;
	}

	long volatile m_count;              // +0x00
	long volatile m_capacity;           // +0x04
	SeNodeBase** m_ppItems;           // +0x08
	unsigned int m_unknownC;            // +0x0C
};

class SeNodeRefArray : public SeNodeRefArrayData
{
public:
	SeNodeRefArray()
	{
		InterlockedExchange(&m_count, 0);
		InterlockedExchange(&m_capacity, 0);
		m_ppItems = 0;
		InterlockedExchange(&m_count, 0);
		InterlockedExchange(&m_capacity, 0);
	}

	~SeNodeRefArray()
	{
		Destroy();
	}
};
