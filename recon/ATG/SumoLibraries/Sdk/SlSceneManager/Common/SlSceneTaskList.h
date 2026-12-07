#pragma once

// A window's list of scene tasks: a std::list of counted task pointers whose nodes come from a
// fixed pool of its own (the original's: std::list<SlSceneTask *, SlStlAllocator<SlSceneTask *, 12u>>; the
// node block, the pool, its allocator and the list are kept together, as the resource
// database's tables do, SlResourceDatabaseTables.h; names descriptive).
#include "SlSceneTask.h"
#include "SlRender/PcDx9/SlNodePool.h"
#include "SlSceneAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlSceneManager/Common/SlSceneRef.h"
#include <list>

class SlSceneManager;
class SlRenderContext;

typedef SlNodePoolAllocator<SlSceneTask*> SlSceneTaskAllocator;
typedef ::std::list<SlSceneTask*, SlSceneTaskAllocator> SlSceneTaskPtrs;

// the list's nodes (next, previous, task: 12 bytes) in one block from the scene allocator, and
// the free list over it
class SlSceneTaskNodeStorage
{
public:
	enum { kNodeSize = 0xC };

	explicit SlSceneTaskNodeStorage(unsigned int capacity)
	{
		m_pBlock = g_SlSceneAllocator.m_pAllocLow(kNodeSize * capacity, 0x10);
		m_pool.Init(m_pBlock, kNodeSize, capacity);
	}
	~SlSceneTaskNodeStorage()
	{
		if (m_pBlock != 0)
		{
			g_SlSceneAllocator.m_pFree(m_pBlock);
		}
	}

	void* m_pBlock;                 // +0x0
	SlNodePool m_pool;            // +0x4
};

// the node storage, the allocator over its pool and the list on it
class SlSceneTaskPtrList
{
public:
	explicit SlSceneTaskPtrList(unsigned int capacity);                     // 0x006366D0
	// ~SlSceneTaskPtrList (implicit): the list, then the block

	SlSceneTaskNodeStorage m_nodes;   // +0x0
	SlSceneTaskAllocator m_allocator; // +0x20
	SlSceneTaskPtrs m_tasks;          // +0x24
};

class SlSceneTaskList : public SlSceneTaskPtrList
{
public:
	explicit SlSceneTaskList(unsigned int capacity);                        // 0x00636770
	~SlSceneTaskList();                                                     // 0x00636790

	void Remove(const SlSceneRef<SlSceneTask>& task);                  // 0x00636540
	void ClearTasks();                                                      // 0x00636600
	void Process(SlRenderContext& context, SlSceneManager* manager);    // 0x00636680
	void Add(const SlSceneRef<SlSceneTask>& task);                     // 0x00636800
	void AddFront(const SlSceneRef<SlSceneTask>& task);                // 0x00636860
	int InsertBefore(const SlSceneRef<SlSceneTask>& task, const SlSceneRef<SlSceneTask>& before);   // 0x006368C0
	int InsertAfter(const SlSceneRef<SlSceneTask>& task, const SlSceneRef<SlSceneTask>& after);     // 0x00636940
};
