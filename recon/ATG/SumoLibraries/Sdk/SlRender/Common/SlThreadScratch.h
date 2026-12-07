#pragma once
// Hand-written (docs/Overrides.csv: hand). Each render thread's scratch memory, kept in one
// thread-local block: a frame slot per queued frame (two when the render thread runs ahead), its
// three address arrays, and the memory behind them. The block can be moved while frames are in
// flight: SlThreadScratch_BeginMove allocates a second block, SlThreadScratch_Advance takes the
// slots over to it one frame at a time, and SeThread_ResumeIfWaiting lets the move finish.
//
// Guessed: the names. Not verified against the running game.
#include <new>

// the memory of the frame slots and its address arrays, which follow the slots in the same block
struct SlScratchLanes
{
	void Layout();                  // 0x00440C00

	char** m_starts;                // +0x00
	char** m_tops;                  // +0x04
	char** m_ends;                  // +0x08
	char* m_memory;                 // +0x0C
	unsigned int m_count;           // +0x10
	unsigned int m_stride;          // +0x14
	unsigned int m_usableSize;      // +0x18
	unsigned int m_allocatedSize;   // +0x1C
};

// the stages of a move of the scratch block
enum SlScratchMoveState
{
	kScratchMove_Idle = 0,
	kScratchMove_TakeSlot0 = 1,     // the next frame 1 -> slot 0 is in the new block
	kScratchMove_TakeSlot1 = 2,     // the next frame 0 -> slot 1 is at the start of the old block
	kScratchMove_Relayout = 3,      // the next frame 0 -> the old block's arrays are rebuilt
	kScratchMove_Release = 4,       // the next frame 1 -> the new block is freed
	kScratchMove_Waiting = 5        // until SeThread_ResumeIfWaiting
};

// the slots, the lanes and the move state are in the thread's SlThreadLocalStorage
// (SlCore/PcDx9/SlThread_Platform.h)

// a third argument the PC body never reads (SlPrimitivePool::Render passes 0); its
// meaning and name are guessed
void* SlThreadScratch_Alloc(unsigned int size, unsigned int alignment, unsigned int flags = 0);   // 0x00449120
void SlThreadScratch_Free(void* memory, unsigned int size, unsigned int alignment);     // 0x00449160

// Objects made on the scratch memory and destroyed there (SlPrimitivePool::Render builds one
// SlPrimitive with a counted placement-new loop). The names are guessed.
template <class T>
inline T* SlThreadScratch_New(int count)
{
	T* const items = static_cast<T*>(SlThreadScratch_Alloc(count * sizeof(T), 0x10, 0));
	for (int i = 0; i < count; ++i)
	{
		new (&items[i]) T();
	}
	return items;
}

template <class T>
inline void SlThreadScratch_Delete(T* items, int count)
{
	for (int i = 0; i < count; ++i)
	{
		items[i].~T();
	}
	SlThreadScratch_Free(items, count * sizeof(T), 0x10);
}
void SlThreadScratch_Init(unsigned int count, unsigned int size);                       // 0x00448F20
void SlThreadScratch_BeginMove();                                                       // 0x00448FB0
void SeThread_ResumeIfWaiting();                                                        // 0x00449010
void SlThreadScratch_Advance();                                                         // 0x00449030
