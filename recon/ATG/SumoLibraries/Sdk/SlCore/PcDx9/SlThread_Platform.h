#pragma once
// Hand-written: the thread (SlThread_Platform, 0x18 bytes) and its creation parameters,
// laid out from SlThread_Platform::Run / ThreadMain (ATG/SumoLibraries/Sdk/SlCore/PcDx9/SlThread_Platform.cpp)
// and the threads' owners (SlParticle_TaskListThread, SlFile, SlFileSystemDefault, SlAnimManager,
// SlAudio_Wwise), which store the entry and its argument in the thread before Run.
// The thread's first word points at the object holding the entry and argument; a thread made by
// the constructor points at itself. ThreadMain runs the entry and keeps its result as the exit code.
// Not verified against the running game. The names are assumed.

#include "SlRender/Common/SlThreadScratch.h"

namespace SlSimdMath
{
	class SlMatrix4;
}
class SeWorkspace;
class SeNodeBase;
class SeProject;

// Each thread's own data, one thread-local block (the original's TLS +0x8..+0x7C; the offsets below
// are in the block). The Wii U keeps the same groups in a 0x30-byte block it allocates per thread
// (SlThread_Platform::AllocateThisThreadsThreadLocalStorage 0x02E6D9DC): the thread type
// (SlThread_Platform::Get/SetCurrentThreadType), the matrix stack (SlMatrixStack), the scratch areas
// (SlGraphicsAllocator_Platform::TempAlloc*) and the owners of new nodes (SeNodeBase::SetOwnerWorkspace /
// SetOwnerProject / SetOwnerFile). The type and variable names are guessed.
struct SlThreadLocalStorage
{
	SlSimdMath::SlMatrix4* m_pMatrixStackTop;     // +0x00 the current matrix
	unsigned int m_current;                       // +0x04 the current scratch slot
	char** m_tops;                                // +0x08 each slot's next free address
	char** m_starts;                              // +0x0C
	char** m_ends;                                // +0x10
	unsigned int m_count;                         // +0x14 the slots
	SlSimdMath::SlMatrix4* m_pMatrixStackBottom;  // +0x18
	SlSimdMath::SlMatrix4* m_pMatrixStackEnd;     // +0x1C
	SlScratchLanes m_lanes;                       // +0x20
	SlScratchLanes m_moveLanes;                   // +0x40
	int m_moveState;                              // +0x60 SlScratchMoveState
	SeWorkspace* m_pOwnerWorkspace;               // +0x64
	SeNodeBase* m_pOwnerFile;                     // +0x68 the file being loaded
	SeProject* m_pOwnerProject;                   // +0x6C
	int m_threadType;                             // +0x70 1: the main thread, 2: the render thread, 3: the file thread
};

extern __declspec(thread) SlThreadLocalStorage g_tlsThreadLocalStorage;

// a thread's entry: given the thread's argument, returns its exit code
typedef unsigned int (*SlThreadEntryFn)(void* data);

class SlThreadCreationParams
{
public:
	SlThreadEntryFn m_pEntry;             // +0x00
	void* m_pData;                          // +0x04
	unsigned int m_stackSize;               // +0x08 0 for the default
	const char* m_pName;                    // +0x0C
	int m_priority;                         // +0x10 -99999 for the default
	unsigned int m_affinity;                // +0x14 0x80000000 for any
};

class SlThread_Platform
{
public:
	SlThread_Platform()
		: m_pSelf(this), m_hThread(reinterpret_cast<void*>(-1)), m_threadId(0xFFFFFFFF), m_exitCode(-1), m_pEntry(0), m_pData(0)
	{
	}

	int Wait(int);                                          // 0x00605CD0
	static unsigned long __stdcall ThreadMain(void*);      // 0x00605D20
	void Run(SlThreadCreationParams&);                   // 0x00605D40

	// the entry and its data kept, then the thread made
	void Start(SlThreadCreationParams& creation)
	{
		m_pEntry = creation.m_pEntry;
		m_pData = creation.m_pData;
		Run(creation);
	}

	SlThread_Platform* m_pSelf;           // +0x00
	void* m_hThread;                        // +0x04 -1 once closed
	unsigned long m_threadId;               // +0x08
	int m_exitCode;                         // +0x0C -1 while running
	SlThreadEntryFn m_pEntry;             // +0x10
	void* m_pData;                          // +0x14
};
