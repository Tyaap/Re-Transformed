#pragma once
// Hand-written. The debug heap (SlMemory/Common/SlDebugHeap.h, the original's symbols SlDebugHeap<SlMutex>::
// AddAllocation / RemoveAllocation / RegisterMemoryManager / Validate): every tracked block is a
// node of a height-balanced binary tree keyed by the block's address, the nodes come from a fixed
// pool through a free list (linked through the right link), all under one mutex.
// what AddAllocation writes into a node
// (block, size, sequence number, the heap's name, a 16-entry call stack) and the out-of-memory
// callback at +0x1270. Assumed: the pool of 36 nodes filling +0x70..+0x1270 (nothing here touches
// it), the member names. Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"

// a tracked block
struct SlDebugHeapNode
{
	unsigned int m_key;                     // +0x00 the block's address
	unsigned int m_size;                    // +0x04
	unsigned int m_sequence;                // +0x08 the heap's allocation counter at the time
	char m_heapName[0x24];                  // +0x0C copied from the debug heap (0x23 characters)
	void* m_callStack[16];                  // +0x30 return addresses, zero-terminated when shorter
	int m_height;                           // +0x70 0 for a leaf
	SlDebugHeapNode* m_pLeft;               // +0x74
	SlDebugHeapNode* m_pRight;              // +0x78 (the free list's link too)
	SlDebugHeapNode* m_pParent;             // +0x7C
};

template <class TMutex>
class SlDebugHeap
{
public:
	// a manager whose allocations this heap tracks (eight slots; a full table is left as it is)
	void RegisterMemoryManager(const void* manager)
	{
		for (unsigned int i = 0; i < 8; ++i)
		{
			if (m_apManagers[i] == manager)
			{
				return;
			}
		}
		for (unsigned int i = 0; i < 8; ++i)
		{
			if (m_apManagers[i] == 0)
			{
				m_apManagers[i] = manager;
				return;
			}
		}
	}

	bool FullSanityCheck()
	{
		return true;
	}

	void AddAllocation(const void* memory, unsigned int size, bool fromHigh);  // 0x00503560
	void RemoveAllocation(const void* memory);                                 // 0x0050DAA0

	// the tree
	bool Insert(SlDebugHeapNode* node);                                         // 0x00503250
	bool Remove(SlDebugHeapNode* node);                                         // 0x0050D3B0
	void BalanceNodes(SlDebugHeapNode* node);                                      // 0x00503030
	SlDebugHeapNode* RotateLR(SlDebugHeapNode** link);                   // 0x00502C60
	SlDebugHeapNode* RotateRL(SlDebugHeapNode** link);                   // 0x00502D20

	// the node's height from its children's; the left height less the right one
	int GetBalance(SlDebugHeapNode* node)
	{
		int left = 0;
		int right = 0;
		if (node->m_pLeft != 0)
		{
			left = node->m_pLeft->m_height + 1;
		}
		if (node->m_pRight != 0)
		{
			right = node->m_pRight->m_height + 1;
		}
		node->m_height = right < left ? left : right;
		return left - right;
	}

	// the node's height from its children's
	void RecalculateDepth(SlDebugHeapNode* node)
	{
		int left = 0;
		int right = 0;
		if (node->m_pLeft != 0)
		{
			left = node->m_pLeft->m_height + 1;
		}
		if (node->m_pRight != 0)
		{
			right = node->m_pRight->m_height + 1;
		}
		node->m_height = right < left ? left : right;
	}

	// the subtree at the link turned left (its right child on top); the new top
	SlDebugHeapNode* RotateRR(SlDebugHeapNode** link)
	{
		SlDebugHeapNode* const node = *link;
		SlDebugHeapNode* const top = node->m_pRight;
		SlDebugHeapNode* const moved = top->m_pLeft;
		*link = top;
		top->m_pParent = node->m_pParent;
		top->m_pLeft = node;
		node->m_pParent = top;
		node->m_pRight = moved;
		if (moved != 0)
		{
			moved->m_pParent = node;
		}
		RecalculateDepth(node);
		RecalculateDepth(top);
		return top;
	}

	// the subtree at the link turned right (its left child on top); the new top
	SlDebugHeapNode* RotateLL(SlDebugHeapNode** link)
	{
		SlDebugHeapNode* const node = *link;
		SlDebugHeapNode* const top = node->m_pLeft;
		SlDebugHeapNode* const moved = top->m_pRight;
		*link = top;
		top->m_pParent = node->m_pParent;
		top->m_pRight = node;
		node->m_pParent = top;
		node->m_pLeft = moved;
		if (moved != 0)
		{
			moved->m_pParent = node;
		}
		RecalculateDepth(node);
		RecalculateDepth(top);
		return top;
	}

	SlDebugHeapNode* m_pRoot;               // +0x00
	SlDebugHeapNode* m_pFree;               // +0x04
	TMutex m_mutex;                         // +0x08
	unsigned int m_sequence;                // +0x24 counts the allocations added
	unsigned int m_allocCount;               // +0x28
	char m_name[0x24];                      // +0x2C
	const void* m_apManagers[8];            // +0x50
	SlDebugHeapNode m_nodes[36];            // +0x70 (assumed: the pool)
	void (*m_pOutOfMemory)(unsigned int size); // +0x1270 called when a block of this size could not be had
};

// The members are defined here and instantiated by their users (SeApp for the insert side,
// SeMemoryManager_Allocate for the remove side).
#include <string.h>
#include "SlCore/Common/SlDebug.h"

int SlGetCallStack(void** addresses, int count, int skip);                // 0x00605BA0 (SlCallStack.cpp)

extern bool gFastRun;                                                      // 0x00E9A466 (no tracking at all while set)
extern int g_SlDebugHeap_ExhaustedReported;                                // 0x00BC3E18

// the subtree at the link turned twice: the left child's right child on top, the left child to
// its left, the old top to its right; the new top
template <class TMutex>
SlDebugHeapNode* SlDebugHeap<TMutex>::RotateLR(SlDebugHeapNode** link)
{
	SlDebugHeapNode* const node = *link;
	SlDebugHeapNode* const left = node->m_pLeft;
	SlDebugHeapNode* const top = left->m_pRight;
	SlDebugHeapNode* const topLeft = top->m_pLeft;
	SlDebugHeapNode* const topRight = top->m_pRight;
	*link = top;
	top->m_pParent = node->m_pParent;
	top->m_pLeft = left;
	left->m_pParent = top;
	top->m_pRight = node;
	node->m_pParent = top;
	left->m_pRight = topLeft;
	if (topLeft != 0)
	{
		topLeft->m_pParent = left;
	}
	node->m_pLeft = topRight;
	if (topRight != 0)
	{
		topRight->m_pParent = node;
	}
	RecalculateDepth(left);
	RecalculateDepth(node);
	RecalculateDepth(top);
	return top;
}

// the mirror: the right child's left child on top, the old top to its left, the right child to its
// right; the new top
template <class TMutex>
SlDebugHeapNode* SlDebugHeap<TMutex>::RotateRL(SlDebugHeapNode** link)
{
	SlDebugHeapNode* const node = *link;
	SlDebugHeapNode* const right = node->m_pRight;
	SlDebugHeapNode* const top = right->m_pLeft;
	SlDebugHeapNode* const topLeft = top->m_pLeft;
	SlDebugHeapNode* const topRight = top->m_pRight;
	*link = top;
	top->m_pParent = node->m_pParent;
	top->m_pLeft = node;
	node->m_pParent = top;
	top->m_pRight = right;
	right->m_pParent = top;
	node->m_pRight = topLeft;
	if (topLeft != 0)
	{
		topLeft->m_pParent = node;
	}
	right->m_pLeft = topRight;
	if (topRight != 0)
	{
		topRight->m_pParent = right;
	}
	RecalculateDepth(node);
	RecalculateDepth(right);
	RecalculateDepth(top);
	return top;
}

// the heights fixed from the node up to the root, every subtree whose sides differ by more than
// one turned (once when the heavy child leans the same way or not at all, twice otherwise)
template <class TMutex>
void SlDebugHeap<TMutex>::BalanceNodes(SlDebugHeapNode* node)
{
	while (node != 0)
	{
		SlDebugHeapNode* const parent = node->m_pParent;
		SlDebugHeapNode** link = &m_pRoot;
		if (parent != 0)
		{
			link = parent->m_pLeft == node ? &parent->m_pLeft : &parent->m_pRight;
		}
		int balance = GetBalance(node);
		while (balance < -1 || balance > 1)
		{
			if (balance < -1)
			{
				if (GetBalance(node->m_pRight) <= 0)
				{
					node = RotateRR(link);
				}
				else
				{
					node = RotateRL(link);
				}
			}
			else
			{
				if (GetBalance(node->m_pLeft) >= 0)
				{
					node = RotateLL(link);
				}
				else
				{
					node = RotateLR(link);
				}
			}
			balance = GetBalance(node);
		}
		node = node->m_pParent;
	}
}

// the node put in the tree by its key (larger keys to the right), the tree rebalanced from its
// parent; false when a node with that key is there already
template <class TMutex>
bool SlDebugHeap<TMutex>::Insert(SlDebugHeapNode* node)
{
	SlDebugHeapNode* at = m_pRoot;
	if (at == 0)
	{
		m_pRoot = node;
		return true;
	}
	const unsigned int key = node->m_key;
	while (at != 0)
	{
		if (key > at->m_key)
		{
			if (at->m_pRight == 0)
			{
				at->m_pRight = node;
				node->m_pParent = at;
				break;
			}
			at = at->m_pRight;
		}
		else if (key < at->m_key)
		{
			if (at->m_pLeft == 0)
			{
				at->m_pLeft = node;
				node->m_pParent = at;
				break;
			}
			at = at->m_pLeft;
		}
		else
		{
			return false;
		}
	}
	BalanceNodes(at);
	return true;
}

// a block handed out: a node from the free list records it (size, sequence number, the heap's
// name, the call stack) and goes into the tree, all under the lock. A failed allocation from the
// high end calls the out-of-memory callback with the size and crashes on purpose; an empty free
// list is reported once.
template <class TMutex>
void SlDebugHeap<TMutex>::AddAllocation(const void* memory, unsigned int size, bool fromHigh)
{
	if (gFastRun)
	{
		return;
	}
	m_mutex.Lock();
	if (memory == 0)
	{
		if (fromHigh)
		{
			if (m_pOutOfMemory != 0)
			{
				m_pOutOfMemory(size);
			}
			*static_cast<volatile int*>(0) = 0;
			m_mutex.Unlock();
			return;
		}
	}
	else
	{
		SlDebugHeapNode* const node = m_pFree;
		if (node != 0)
		{
			m_pFree = node->m_pRight;
			node->m_size = size;
			node->m_pRight = 0;
			node->m_key = reinterpret_cast<unsigned int>(memory);
			node->m_sequence = m_sequence;
			strncpy(node->m_heapName, m_name, 0x23);
			++m_sequence;
			const int depth = SlGetCallStack(node->m_callStack, 16, 1);
			if (depth < 16)
			{
				node->m_callStack[depth] = 0;
			}
			node->m_pLeft = 0;
			node->m_pRight = 0;
			node->m_pParent = 0;
			node->m_height = 0;
			Insert(node);
			m_mutex.Unlock();
			return;
		}
		if (g_SlDebugHeap_ExhaustedReported == 0)
		{
			g_SlDebugHeap_ExhaustedReported = 1;
			SlDebugPrintfNoLevel("%s(%d)\n", "Z:\\ASR2\\Trunk\\Code\\ATG\\SumoLibraries\\Sdk\\SlCore\\PcDx9\\PropertySheets\\..\\..\\..\\SlMemory/Common/SlDebugHeap.h", 0xF6);
			SlDebugPrintfNoLevel("-EW: SlDebugHeap: Debug Heap is Exhausted.");
		}
	}
	m_mutex.Unlock();
}

// a node taken out of the tree: replaced by its in-order predecessor when it has two children, by
// its only child otherwise; the tree is rebalanced from where the change was and the node's links
// cleared. False when the node is not in the tree.
template <class TMutex>
bool SlDebugHeap<TMutex>::Remove(SlDebugHeapNode* node)
{
	if (node == 0)
	{
		return false;
	}
	SlDebugHeapNode** link;
	if (node->m_pParent != 0)
	{
		link = node->m_pParent->m_pLeft == node ? &node->m_pParent->m_pLeft : &node->m_pParent->m_pRight;
	}
	else
	{
		if (m_pRoot != node)
		{
			return false;
		}
		link = &m_pRoot;
	}
	SlDebugHeapNode* from;
	if (node->m_pLeft != 0 && node->m_pRight != 0)
	{
		SlDebugHeapNode* last = node->m_pLeft;
		while (last->m_pRight != 0)
		{
			last = last->m_pRight;
		}
		if (last == node->m_pLeft)
		{
			*link = last;
			last->m_pParent = node->m_pParent;
			last->m_pRight = node->m_pRight;
			if (last->m_pRight != 0)
			{
				last->m_pRight->m_pParent = last;
			}
			from = last;
		}
		else
		{
			from = last->m_pParent;
			from->m_pRight = last->m_pLeft;
			if (last->m_pLeft != 0)
			{
				last->m_pLeft->m_pParent = last->m_pParent;
			}
			*link = last;
			last->m_pParent = node->m_pParent;
			last->m_pLeft = node->m_pLeft;
			if (last->m_pLeft != 0)
			{
				last->m_pLeft->m_pParent = last;
			}
			last->m_pRight = node->m_pRight;
			if (last->m_pRight != 0)
			{
				last->m_pRight->m_pParent = last;
			}
		}
	}
	else if (node->m_pLeft != 0)
	{
		*link = node->m_pLeft;
		node->m_pLeft->m_pParent = node->m_pParent;
		from = node->m_pParent;
	}
	else if (node->m_pRight != 0)
	{
		*link = node->m_pRight;
		node->m_pRight->m_pParent = node->m_pParent;
		from = node->m_pParent;
	}
	else
	{
		*link = 0;
		from = node->m_pParent;
	}
	BalanceNodes(from);
	node->m_pLeft = 0;
	node->m_pRight = 0;
	node->m_pParent = 0;
	node->m_height = 0;
	return true;
}

// the block's node taken out of the tree and put on the free list (linked through its right link),
// under the lock; nothing while tracking is switched off
template <class TMutex>
void SlDebugHeap<TMutex>::RemoveAllocation(const void* memory)
{
	if (gFastRun)
	{
		return;
	}
	m_mutex.Lock();
	const unsigned int key = reinterpret_cast<unsigned int>(memory);
	SlDebugHeapNode* node = m_pRoot;
	while (node != 0)
	{
		const unsigned int nodeKey = node->m_key;
		if (key > nodeKey)
		{
			node = node->m_pRight;
		}
		else if (key < nodeKey)
		{
			node = node->m_pLeft;
		}
		else
		{
			Remove(node);
			node->m_pRight = m_pFree;
			m_pFree = node;
			break;
		}
	}
	m_mutex.Unlock();
}
