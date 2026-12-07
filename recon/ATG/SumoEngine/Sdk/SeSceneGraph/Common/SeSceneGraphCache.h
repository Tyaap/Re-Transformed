#pragma once
// Hand-written. The scene graph cache: the graph flattened into "cache lines" (one per graph node, in depth-first order, each
// knowing the size of its subtree) and the lists of nodes to update, to transform and to render, rebuilt incrementally from
// per-line dirty bits when the graph or a node's state changes. Names from the original's symbols: SeSceneGraphCache_v2
// (SeCore, SeGlobalNodeStateDirtyFlags_v2.cpp): the allocators AllocHigh / AllocLow / Free, DirtyFlags, CacheLine,
// CacheManipulation<T>, ms_tDirtyFlags, ms_tCacheLines; SeSceneGraphCache_v25::Cache (SeRender, SeSceneGraphWindowCache_v2.cpp):
// the node lists, the manipulations and the passes (Reset, Initialise, UpdateNodes, UpdateWorldTransforms, ReAllocateMemory,
// Traverse, DoCleanGraph, DoCleanUpdate, DoCleanRender); SlTPodArray<T> and SlTBitArray<unsigned int> (SlCore containers).
// Member names are descriptive: the original build has no field names. Not verified against the running game.
#include "SeCore/Common/SePtr.h"
#include "SlCore/Common/SlCore.h"
#include "SlMemory/Common/SlMemory.h"
#include <list>
#include <new>
#include <string.h>

class SeNodeBase;
class SeGraphNode;
class SeInstanceSceneNode;

namespace SeSceneGraphCache_v2
{
	void* AllocHigh(unsigned int size, unsigned int alignment);  // 0x0050C7B0
	void* AllocLow(unsigned int size, unsigned int alignment);   // 0x0050C790
	void Free(void* memory);                                     // 0x0050C7D0
}

// A growable array of plain data. Its storage comes from its allocator hooks when they are set,
// else from the global allocator (array new, 16-byte aligned).
template <class T>
class SlTPodArray
{
public:
	typedef void* (*AllocFn)(unsigned int size, unsigned int alignment);
	typedef void (*FreeFn)(void* memory);

	enum
	{
		kAlignment = sizeof(T) < 0x10 ? sizeof(T) : 0x10
	};

	AllocFn m_pfnAlloc;        // +0x00
	AllocFn m_pfnAllocLow;     // +0x04 (temporary storage while the array is moved)
	FreeFn m_pfnFree;          // +0x08
	T* m_pData;                // +0x0C
	unsigned int m_uSize;      // +0x10
	unsigned int m_uCapacity;  // +0x14
	unsigned int m_uGrowBy;    // +0x18

	SlTPodArray(AllocFn alloc, AllocFn allocLow, FreeFn free, unsigned int growBy)
		: m_pfnAlloc(alloc), m_pfnAllocLow(allocLow), m_pfnFree(free), m_pData(0), m_uSize(0), m_uCapacity(0),
		m_uGrowBy(growBy)
	{
		// all three hooks or none: without one, the global allocator
		if (m_pfnAlloc == 0 || m_pfnAllocLow == 0 || m_pfnFree == 0)
		{
			m_pfnAlloc = 0;
			m_pfnAllocLow = 0;
			m_pfnFree = 0;
		}
	}

	~SlTPodArray()
	{
		Deallocate();
	}

	T* AllocateStorage(unsigned int count) const
	{
		if (m_pfnAlloc != 0)
		{
			return static_cast<T*>(m_pfnAlloc(count * sizeof(T), kAlignment));
		}
		return reinterpret_cast<T*>(new (0x10) char[count * sizeof(T)]);
	}

	void FreeStorage(T* data) const
	{
		if (m_pfnFree != 0)
		{
			m_pfnFree(data);
		}
		else
		{
			delete[] reinterpret_cast<char*>(data);
		}
	}

	// frees the storage and empties the array
	void Deallocate()
	{
		FreeStorage(m_pData);
		m_pData = 0;
		m_uSize = 0;
		m_uCapacity = 0;
	}

	// grows the capacity to at least `capacity`, by m_uGrowBy at least
	void Reserve(unsigned int capacity)
	{
		if (m_uCapacity < capacity)
		{
			unsigned int grow = capacity - m_uCapacity;
			if (grow < m_uGrowBy)
			{
				grow = m_uGrowBy;
			}
			m_uCapacity += grow;
			T* const data = AllocateStorage(m_uCapacity);
			if (m_uSize != 0)
			{
				memcpy(data, m_pData, m_uSize * sizeof(T));
			}
			FreeStorage(m_pData);
			m_pData = data;
		}
	}

	// a new last element, not initialised
	T& Append()
	{
		Reserve(m_uSize + 1);
		++m_uSize;
		return m_pData[m_uSize - 1];
	}

	void PushBack(const T& value)
	{
		Reserve(m_uSize + 1);
		m_pData[m_uSize] = value;
		++m_uSize;
	}

	T& Back()
	{
		return m_pData[m_uSize - 1];
	}

	// the last element, dropped (its storage stays valid until the next push)
	T& BackAndPop()
	{
		--m_uSize;
		return m_pData[m_uSize];
	}

	bool IsEmpty() const
	{
		return m_uSize == 0;
	}

	// moves the elements to fresh storage of `capacity` elements (through the low heap when the
	// array has its own allocator), leaving the capacity as it is
	void Reallocate(unsigned int capacity)
	{
		if (m_pfnAlloc == 0)
		{
			T* const data = reinterpret_cast<T*>(new (0x10) char[capacity * sizeof(T)]);
			if (m_uSize != 0)
			{
				memcpy(data, m_pData, m_uSize * sizeof(T));
			}
			delete[] reinterpret_cast<char*>(m_pData);
			m_pData = data;
		}
		else
		{
			T* const temporary = static_cast<T*>(m_pfnAllocLow(capacity * sizeof(T), kAlignment));
			if (m_uSize != 0)
			{
				memcpy(temporary, m_pData, m_uSize * sizeof(T));
			}
			m_pfnFree(m_pData);
			m_pData = static_cast<T*>(m_pfnAlloc(capacity * sizeof(T), kAlignment));
			if (m_uSize != 0)
			{
				memcpy(m_pData, temporary, m_uSize * sizeof(T));
			}
			m_pfnFree(temporary);
		}
	}

	unsigned int GetSize() const { return m_uSize; }
	T& operator[](unsigned int index) { return m_pData[index]; }
	const T& operator[](unsigned int index) const { return m_pData[index]; }
	T* begin() const { return m_pData; }
	T* end() const { return m_pData + m_uSize; }
};

// A growable array of bits, a word per 32 (the same layout as SlTPodArray<unsigned int>, sizes
// in bits; the global allocator path is 4-byte aligned).
template <class T>
class SlTBitArray
{
public:
	typedef void* (*AllocFn)(unsigned int size, unsigned int alignment);
	typedef void (*FreeFn)(void* memory);

	AllocFn m_pfnAlloc;        // +0x00
	AllocFn m_pfnAllocLow;     // +0x04
	FreeFn m_pfnFree;          // +0x08
	T* m_pData;                // +0x0C
	unsigned int m_uSize;      // +0x10 bits
	unsigned int m_uCapacity;  // +0x14 bits
	unsigned int m_uGrowBy;    // +0x18 bits

	SlTBitArray(AllocFn alloc, AllocFn allocLow, FreeFn free, unsigned int growBy)
		: m_pfnAlloc(alloc), m_pfnAllocLow(allocLow), m_pfnFree(free), m_pData(0), m_uSize(0), m_uCapacity(0),
		m_uGrowBy(growBy)
	{
		// all three hooks or none: without one, the global allocator
		if (m_pfnAlloc == 0 || m_pfnAllocLow == 0 || m_pfnFree == 0)
		{
			m_pfnAlloc = 0;
			m_pfnAllocLow = 0;
			m_pfnFree = 0;
		}
	}

	~SlTBitArray()
	{
		Deallocate();
	}

	static unsigned int WordCount(unsigned int bits)
	{
		return bits == 0 ? 0 : ((bits - 1) >> 5) + 1;
	}

	T* AllocateStorage(unsigned int words) const
	{
		if (m_pfnAlloc != 0)
		{
			return static_cast<T*>(m_pfnAlloc(words * 4, 4));
		}
		return new (4) T[words];
	}

	void FreeStorage(T* data) const
	{
		if (m_pfnFree != 0)
		{
			m_pfnFree(data);
		}
		else
		{
			delete[] reinterpret_cast<char*>(data);
		}
	}

	void Deallocate()
	{
		FreeStorage(m_pData);
		m_pData = 0;
		m_uSize = 0;
		m_uCapacity = 0;
	}

	// moves the words to fresh storage for `bits` bits (through the low heap when the array has its
	// own allocator), leaving the capacity as it is
	void Reallocate(unsigned int bits)
	{
		const unsigned int words = WordCount(bits);
		if (m_pfnAlloc == 0)
		{
			T* const data = new (4) T[words];
			if (m_uSize != 0)
			{
				memcpy(data, m_pData, (m_uSize + 7) >> 3);
			}
			delete[] m_pData;
			m_pData = data;
		}
		else
		{
			T* const temporary = static_cast<T*>(m_pfnAllocLow(words * 4, 4));
			if (m_uSize != 0)
			{
				memcpy(temporary, m_pData, (m_uSize + 7) >> 3);
			}
			m_pfnFree(m_pData);
			m_pData = static_cast<T*>(m_pfnAlloc(words * 4, 4));
			if (m_uSize != 0)
			{
				memcpy(m_pData, temporary, (m_uSize + 7) >> 3);
			}
			m_pfnFree(temporary);
		}
	}

	void Reserve(unsigned int bits)
	{
		if (m_uCapacity < bits)
		{
			unsigned int grow = bits - m_uCapacity;
			if (grow < m_uGrowBy)
			{
				grow = m_uGrowBy;
			}
			m_uCapacity += grow;
			T* const data = AllocateStorage(WordCount(m_uCapacity));
			if (m_uSize != 0)
			{
				memcpy(data, m_pData, (m_uSize + 7) >> 3);
			}
			FreeStorage(m_pData);
			m_pData = data;
		}
	}

	void Resize(unsigned int bits)
	{
		Reserve(bits);
		m_uSize = bits;
	}

	void PushBackSet()
	{
		Reserve(m_uSize + 1);
		const unsigned int bit = m_uSize++;
		m_pData[bit >> 5] |= 1u << (bit & 0x1F);
	}

	void SetBit(unsigned int bit)
	{
		m_pData[bit >> 5] |= 1u << (bit & 0x1F);
	}

	void ClearAllBits()
	{
		memset(m_pData, 0, WordCount(m_uSize) * 4);
	}

	void SetAllBits()
	{
		memset(m_pData, 0xFF, WordCount(m_uSize) * 4);
	}

	void SetBits(unsigned int first, unsigned int count)
	{
		const unsigned int firstWord = first >> 5;
		const unsigned int lastWord = (first + count) >> 5;
		const unsigned int below = (1u << ((first + count) & 0x1F)) - 1;
		const unsigned int from = ~((1u << (first & 0x1F)) - 1);
		if (firstWord == lastWord)
		{
			m_pData[firstWord] |= below & from;
			return;
		}
		m_pData[firstWord] |= from;
		const int middle = static_cast<int>(lastWord - firstWord) - 1;
		if (middle > 0)
		{
			memset(&m_pData[firstWord + 1], 0xFF, middle * 4);
		}
		if (below != 0)
		{
			m_pData[lastWord] |= below;
		}
	}

	void ClearBits(unsigned int first, unsigned int count)
	{
		const unsigned int firstWord = first >> 5;
		const unsigned int lastWord = (first + count) >> 5;
		const unsigned int before = (1u << (first & 0x1F)) - 1;
		const unsigned int below = (1u << ((first + count) & 0x1F)) - 1;
		if (firstWord == lastWord)
		{
			m_pData[firstWord] &= ~(below & ~before);
			return;
		}
		m_pData[firstWord] &= before;
		const int middle = static_cast<int>(lastWord - firstWord) - 1;
		if (middle > 0)
		{
			memset(&m_pData[firstWord + 1], 0, middle * 4);
		}
		if (below != 0)
		{
			m_pData[lastWord] &= ~below;
		}
	}

	// the first set bit at or after `bit` (the size when there is none)
	unsigned int FindNextSetBit(unsigned int bit) const
	{
		unsigned int word = bit >> 5;
		unsigned int bits = m_pData[word] & ~((1u << (bit & 0x1F)) - 1);
		while (bits == 0 && word < (m_uSize - 1) >> 5)
		{
			bits = m_pData[++word];
		}
		const unsigned int found = SlLowestBit_Slow(bits) + word * 32;
		return found <= m_uSize ? found : m_uSize;
	}

	// removes `count` bits at `first`, moving the later bits down
	void RemoveBits(unsigned int first, unsigned int count)
	{
		if (count == 0)
		{
			return;
		}
		T* to = &m_pData[first >> 5];
		T* from = &m_pData[(first + count) >> 5];
		T* const last = &m_pData[m_uSize >> 5];
		const unsigned int shift = count & 0x1F;
		const unsigned int keep = (1u << (first & 0x1F)) - 1;
		if (shift == 0)
		{
			T* const next = from + 1;
			*to = (~keep & *from) | (*to & keep);
			if (next <= last)
			{
				memmove(to + 1, next, (last - next) * 4 + 4);
			}
		}
		else
		{
			const T word = *from;
			if (((first + count) & 0x1F) < shift)
			{
				*to = ((word << (32 - shift)) & ~keep) | (*to & keep);
			}
			else
			{
				++from;
				*to = ((word >> shift) & ~keep) | (*to & keep);
				*to |= *from << (32 - shift);
			}
			for (; from <= last; ++from)
			{
				++to;
				*to = (*from >> shift) | (from[1] << (32 - shift));
			}
		}
		m_uSize -= count;
	}

	void InsertBits(unsigned int first, unsigned int count);     // 0x0054F650
	void InsertSetBits(unsigned int first, unsigned int count);  // 0x0054FB60
};

namespace SeSceneGraphCache_v2
{
	// One graph node of the flattened graph. The counts cover the node's whole subtree; while a
	// pass walks into a subtree they hold the positions the subtree started at instead.
	struct CacheLine
	{
		SeGraphNode* m_pNode;             // +0x00
		unsigned int m_uLineCount;          // +0x04 lines in the subtree, this one included
		unsigned int m_uUpdateNodeCount;    // +0x08 entries in the update list
		unsigned int m_uRenderNodeCount;    // +0x0C entries in the render list
		unsigned int m_uTransformNodeCount; // +0x10 entries in the world transform list
		unsigned int m_uAddedVersion;       // +0x14 the graph version that added the line
	};

	// What changed since the cache was last cleaned, a bit per cache line (SeNodeBase's state
	// changes set them: the node's line, or line 0 for the scene list).
	struct DirtyFlags
	{
		unsigned int m_uFlags;                       // +0x00 bit 0 graph, 1 update lists, 2 render list
		SlTBitArray<unsigned int> m_tUpdate;         // +0x04
		SlTBitArray<unsigned int> m_tWorldTransform; // +0x20
		SlTBitArray<unsigned int> m_tRender;         // +0x3C
		SlTBitArray<unsigned int> m_tGraph;          // +0x58

		DirtyFlags();   // 0x0050F350
		~DirtyFlags();  // 0x0050F200

		void Initialise();  // 0x0050F470: one more line, dirty in every array
	};

	extern SlTPodArray<CacheLine> ms_tCacheLines;  // 0x00AF0068 (initialised before the dirty flags)
	extern DirtyFlags ms_tDirtyFlags;              // 0x00BC3E58

	// The edits to one cached array, recorded in order as runs of kept, inserted and removed
	// elements, then applied in one pass.
	template <class T>
	class CacheManipulation
	{
	public:
		enum Operation
		{
			kKeep = 0,
			kInsert = 1,
			kRemove = 2
		};

		struct Run
		{
			unsigned int m_uCount;
			unsigned int m_uOperation;
		};

		SlTPodArray<Run> m_tRuns;        // +0x00
		SlTPodArray<T> m_tInserted;      // +0x1C
		SlTPodArray<T>* m_pTarget;       // +0x38
		unsigned int m_uKept;            // +0x3C
		unsigned int m_uRemoved;         // +0x40

		CacheManipulation()  // 0x0054F590
			: m_tRuns(&AllocHigh, &AllocLow, &Free, 0x400), m_tInserted(&AllocHigh, &AllocLow, &Free, 0x1000),
			m_pTarget(0)
		{
		}

		~CacheManipulation()  // 0x0054E340
		{
		}

		void Reset()  // 0x0054F4A0
		{
			m_tRuns.m_uSize = 0;
			m_tInserted.m_uSize = 0;
			m_tRuns.Append();
			m_tRuns.Back().m_uCount = 0;
			m_tRuns.Back().m_uOperation = kKeep;
			m_uKept = 0;
			m_uRemoved = 0;
		}

		// the run that the next elements of `operation` go to
		Run& RunOf(unsigned int operation)
		{
			if (m_tRuns.Back().m_uOperation != operation)
			{
				if (m_tRuns.Back().m_uCount != 0)
				{
					m_tRuns.Append().m_uCount = 0;
				}
				m_tRuns.Back().m_uOperation = operation;
			}
			return m_tRuns.Back();
		}

		void Keep(unsigned int count)
		{
			RunOf(kKeep).m_uCount += count;
			m_uKept += count;
		}

		void Remove(unsigned int count)
		{
			RunOf(kRemove).m_uCount += count;
			m_uRemoved += count;
		}

		void Insert(const T& value)
		{
			++RunOf(kInsert).m_uCount;
			m_tInserted.PushBack(value);
		}

		// inserts an element filled in later; returns its index in m_tInserted
		unsigned int InsertLater()
		{
			++RunOf(kInsert).m_uCount;
			m_tInserted.Append();
			return m_tInserted.m_uSize - 1;
		}

		// the size of the target so far, once applied
		unsigned int GetActiveCount() const
		{
			return m_tInserted.m_uSize + m_uKept;
		}

		// whether the next element of the target not yet kept or removed is `value`
		bool IsNext(const T& value) const
		{
			const unsigned int index = m_uKept + m_uRemoved;
			return index < m_pTarget->m_uSize && m_pTarget->m_pData[index] == value;
		}

		void Apply();
	};
}

// The cache passes (recon/ATG/SumoEngine/Sdk/SeRender/Common/SeSceneGraphWindowCache_v2.cpp).
namespace SeSceneGraphCache_v25
{
	// a window's scenes
	typedef ::std::list<SePtr<SeInstanceSceneNode> > SceneList;

	class Cache
	{
	public:
		static void ReAllocateMemory();
		static void Reset();
		static void Traverse(SeSceneGraphCache_v2::CacheManipulation<SeSceneGraphCache_v2::CacheLine>& lines, SeGraphNode* node,
			unsigned int flagsSet, unsigned int flagsClear, bool siblings, SeGraphNode* animator);
		static void DebugDumpNode(SeGraphNode* node);
		void RenderScenes(const SceneList& scenes);  // on a window's render cache
		static void Initialise(unsigned int initialNodeReservation);
		static void DoCleanGraph();
		static void DoCleanUpdate();
		static void DoCleanRender();
		static void DebugDump(unsigned int section);
		static void UpdateNodes();
		static void UpdateWorldTransforms();

		static unsigned int ms_uiInitialNodeReservation;                                            // 0x00B06EF0
		static SlTPodArray<SeNodeBase*> ms_tActiveOnUpdateNodeCache;
		static SlTPodArray<SeNodeBase*> ms_tActiveTransformNodeCache;
		static SlTPodArray<SeNodeBase*> ms_tActiveOnRenderNodeCache;
		static SlTPodArray<unsigned int> ms_tCacheStack;
		static SlTPodArray<unsigned int> ms_tActivateStack;
		static bool ms_bDumpSceneGraph;                                                             // 0x00BC4134
		static unsigned int ms_uiRenderCacheVersion;                                                // 0x00BC4138
		static SeSceneGraphCache_v2::CacheManipulation<SeNodeBase*> ms_tNodeManipulation1;      // 0x00BC4140
		static SeSceneGraphCache_v2::CacheManipulation<SeNodeBase*> ms_tNodeManipulation2;      // 0x00BC4188
		static SeSceneGraphCache_v2::CacheManipulation<SeNodeBase*> ms_tNodeManipulation3;      // 0x00BC41D0
		static SeSceneGraphCache_v2::CacheManipulation<SeSceneGraphCache_v2::CacheLine> ms_tCacheManipulation;  // 0x00BC4218
	};

	// A window's render cache (SeWindowNode's; the original's SeSceneGraphCache_v2::RenderCache). Its Reset and
	// ReAllocateMemory are empty on both platforms.
	class RenderCache : public Cache
	{
	public:
		void Reset();             // 0x0075B850 (folded empty body; called by SeWindowNode::OnDelete)
		void ReAllocateMemory();  // 0x0075B850 (folded empty body; called by SeWindowManager::OnLevelUnloaded)
	};
}
