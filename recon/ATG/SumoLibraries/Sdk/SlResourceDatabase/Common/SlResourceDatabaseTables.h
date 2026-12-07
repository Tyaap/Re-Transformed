#pragma once
// Hand-written: the resource database's tables (SlResourceDatabase::m_pDatabase, the
// handler tables m_pUnregisterHandlers / m_pRegisterHandlers). Each is 0x38
// bytes from SlResourceAllocator::ms_tCpuAllocator: a block of (count + 2) tree nodes and the pool
// over it, the pool's allocator and a std::multimap drawing its nodes from the pool
// (the original's trees use SlStlAllocator<..., node size, true>). The same shape as
// SlRenderDevice's listener map (SlRenderDevice.h).
#include "SlResourceAllocator.h"
#include "SlRender/PcDx9/SlNodePool.h"
#include "SlResourceDatabase.h"
#include <map>
#include <utility>

// a table's nodes: one block from the CPU allocator (16-byte aligned) and the free list over it
class SlResourceNodeStorage
{
public:
	SlResourceNodeStorage(unsigned int nodeSize, unsigned int capacity)
	{
		m_pBlock = SlResourceAllocator::ms_tCpuAllocator.m_pAllocLow(nodeSize * capacity, 0x10);
		m_pool.Init(m_pBlock, nodeSize, capacity);
	}

	void* m_pBlock;                 // +0x00
	SlNodePool m_pool;            // +0x04
};

typedef std::pair<const unsigned int, SlResourceDatabase::HandlerEntry> SlResourceHandlerValue;
typedef SlNodePoolAllocator<SlResourceHandlerValue> SlResourceHandlerAllocator;
typedef std::multimap<unsigned int, SlResourceDatabase::HandlerEntry, std::less<unsigned int>, SlResourceHandlerAllocator> SlResourceHandlerMap;

// the register / unregister handlers by resource type (nodes of 0x18 bytes)
class SlResourceHandlerTable
{
public:
	enum { kNodeSize = 0x18 };

	explicit SlResourceHandlerTable(unsigned int count);    // 0x00627550

	SlResourceNodeStorage m_nodes;            // +0x00
	SlResourceHandlerAllocator m_allocator;   // +0x20
	SlResourceHandlerMap m_map;               // +0x24
};

typedef std::pair<unsigned int, unsigned int> SlResourceKey;     // {name hash, type}
typedef std::pair<const SlResourceKey, SlResourceDatabase::DatabaseEntry> SlResourceEntryValue;
typedef SlNodePoolAllocator<SlResourceEntryValue> SlResourceEntryAllocator;
typedef std::multimap<SlResourceKey, SlResourceDatabase::DatabaseEntry, std::less<SlResourceKey>, SlResourceEntryAllocator> SlResourceEntryMap;

// the registered resources by {name hash, type} (nodes of 0x24 bytes)
class SlResourceEntryTable
{
public:
	enum { kNodeSize = 0x24 };

	explicit SlResourceEntryTable(unsigned int count);      // 0x00627610

	SlResourceNodeStorage m_nodes;            // +0x00
	SlResourceEntryAllocator m_allocator;     // +0x20
	SlResourceEntryMap m_map;                 // +0x24
};
