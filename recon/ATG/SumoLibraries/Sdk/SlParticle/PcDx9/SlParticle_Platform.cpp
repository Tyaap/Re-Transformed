#include "ATG/SumoLibraries/Sdk/SlParticle/Common/SePointerArray.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlParticle/Common/SlParticleContainer.h"

#include "SlParticle/Common/SlParticle_Platform.h"
#include "SlParticle/Common/SlParticle_TaskListThread.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlParticle/Common/SlParticleInitParams.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlSemaphoreSlow.h"
#include "SlCore/Common/SlStringT.h"
#include <string.h>
#include <windows.h>
#include "SlParticle/Common/SlSemaphore.h"
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlMutex.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticle/Common/SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "SlParticle/Common/SlParticleContainer_Platform.h"
#include "SlParticle/Common/SlParticleAffector_Platform.h"
#include "SlParticle/Common/SlParticleEmitter_Platform.h"
#include "SlParticle/Common/SlParticle.h"

// The frame on the PC. The containers to update this frame are listed in the task array
// ; each gets a task on the next thread in turn with eight bytes of task
// data from the frame's particle memory (the container and a random number from the table
// indexed by the frame). EndUpdate queues the frame's end on thread 0:
// every container's spawn events given particle slots and run, its affectors applied by type
// , its new particles made live with its bounds, the bounds of the systems to render
// gathered and their sprites' corners worked out; then the frame is
// signalled (the frames last added and signalled). WaitForUpdateFrameEnd waits for that (10 s, then reports and waits for ever). The sync
// controller thread lets the task threads through their sync points together.

GameAllocatorFunctions* g_pGlobalAllocator;                        // 0x00BC58C0

// The particle task buffer: only constructed and destroyed in this build. A block of
// words, a lock, a slow event and an array of tasks.
class ParticleTaskBuffer
{
public:
	ParticleTaskBuffer()
		: m_unknown0(0), m_unknown4(0), m_unknown8(0), m_unknownC(0), m_capacity(0), m_pTasks(0)
	{
	}

	~ParticleTaskBuffer()
	{
		if (m_pTasks != 0)
		{
			if (g_pGlobalAllocator == 0)
			{
				g_pGlobalAllocator = GetGlobalAllocator();
			}
			g_pGlobalAllocator->Free(m_pTasks, 1);
			m_pTasks = 0;
		}
		m_capacity = 0;
		m_unknown0 = 0;
		m_unknown4 = 0;
		m_unknown8 = 0;
		m_unknownC = 0;
		m_unknown10 = 0;
	}

	unsigned int m_unknown0;                                               // +0x00
	unsigned int m_unknown4;                                               // +0x04
	unsigned int m_unknown8;                                               // +0x08
	unsigned int m_unknownC;                                               // +0x0C
	unsigned int m_unknown10;                                              // +0x10
	SlMutex m_lock;                                                   // +0x14
	SlEventSlow m_signal;                                             // +0x30
	unsigned int m_capacity;                                            // +0x38
	void* m_pTasks;                                                     // +0x3C
};

unsigned int g_SlParticle_NumThreads;                                        // 0x00BC663C
// The systems whose bounds are gathered for rendering. Constant-initialized:
// its dynamic initializer only registers the destructor with atexit.
SePointerArray g_SlParticle_RenderSystems;                                 // 0x00B1546C (constant-initialized)
unsigned int g_SlParticle_LastAddedFrame = 0xFFFFFFFF;                // 0x00B154A8
unsigned int g_SlParticle_LastSignalledFrame = 0xFFFFFFFF;            // 0x00B154AC
SePointerArray SlParticle_Platform::ms_UpdatingContainers;                     // 0x00B154B0
SlThread_Platform g_SlParticle_SyncControllerThread;                      // 0x00B154D0
SlSemaphore g_SlParticle_SyncSemaphore;                                   // 0x00B154E8 signalled at a frame's end
SlParticle_TaskListThread SlParticle_Platform::ms_TaskThread[4];               // 0x00BC6650
ParticleTaskBuffer s_particleTaskBuffer;                             // 0x00BC6850
SlMutex g_unknown00BC6890;                                       // 0x00BC6890
// the containers updated this frame (SlParticle_Platform::ms_UpdatingContainers; constant-initialized)
SlSemaphoreSlow g_SlParticle_StartSemaphore;                              // 0x00BC68AC  the sync controller waits on it for a frame
SlSemaphoreSlow g_SlParticle_DoneSemaphore;                               // 0x00BC68B8  the sync controller signals it when the frame is done
SlMutex g_unknown00BC68C4;                                       // 0x00BC68C4
void* g_SlParticle_Memory;                                                  // 0x00BC6638
unsigned int g_SlParticle_MemorySize;                                        // 0x00BC6630
unsigned int g_SlParticle_MemoryUsed;                                        // 0x00BC6634
unsigned int g_SlParticle_SyncControllerStop;                                // 0x00BC6644

namespace
{
	const unsigned int kMaxThreads = 4;
	const unsigned int kTaskCapacity = 0x100;
}

unsigned int g_SlParticle_NextThread;                                        // 0x00BC6640
unsigned int g_unknown00BC6648;                                          // 0x00BC6648
unsigned int g_unknown00BC664C;                                          // 0x00BC664C
unsigned int g_SlFrameCounter;                                               // 0x00BC5940
extern const unsigned int g_SlParticle_RandomTable[512] = { 0x16, 0xCE, 0x56, 0x92, 0xA4, 0x1B4, 0x24, 0x1CA, 0x12C, 0x1F0, 0x148, 0x130, 0x110, 0x86, 0x13A, 0xB8, 0xD4, 0xA0, 0x13C, 0x48, 0x1EE, 0x7C, 0xB2, 0x13E, 0x10, 0x1D6, 0xB0, 0x100, 0x15A, 0xDA, 0x192, 0x124, 0x11C, 0x18A, 0x18, 0x42, 0x2E, 0x184, 0x116, 0x102, 0x142, 0xD2, 0x1FA, 0x12E, 0x112, 0x1BC, 0x20, 0x1B0, 0x114, 0xBA, 0x166, 0xD6, 0x18E, 0x38, 0x22, 0x18C, 0x138, 0x58, 0xF0, 0x1A, 0x122, 0x52, 0x46, 0xC2, 0x1AC, 0x1A2, 0xAA, 0x7E, 0x32, 0x1EA, 0x74, 0x1A6, 0x1FC, 0xE, 6, 0x172, 0x186, 0x120, 0x36, 2, 0x134, 0x1EC, 0xB4, 0x6A, 0x1E6, 0x6E, 0x40, 0x178, 4, 0x14, 0x1C4, 0x1B6, 0x196, 0x70, 0x4C, 0x156, 0x176, 0x19C, 0x7A, 0x150, 0x62, 0xD0, 0x174, 0x126, 0x118, 0xDE, 0x2A, 0x1F8, 0x1BE, 0xC4, 0x154, 0xEC, 0x1A8, 0xCC, 0x1BA, 0x44, 0xE2, 0x14C, 0xBE, 0x26, 0x140, 0x1CC, 0x2C, 0xA8, 0x16E, 0xF8, 0x80, 0x160, 0x3E, 0x16C, 0x82, 0x3A, 0x4E, 0x1D4, 0x1CE, 0x1B2, 0xE8, 0xDC, 0xA6, 0x12A, 0x190, 0x4A, 0x6C, 0x5C, 0x5E, 0x3C, 0x8C, 0x1E4, 0x162, 0x19E, 0x50, 0x198, 0x180, 0xC6, 0x78, 0x1D2, 0, 0xA2, 0xD8, 0x17C, 0xFE, 0x1C2, 0x1E, 0x60, 0x76, 0x144, 0x1D0, 0x1C0, 0x1B8, 0x158, 0x188, 0x182, 0x9C, 0x1A0, 0x1FE, 0x15C, 0xBC, 0x1F2, 0x108, 0xF2, 0xEA, 8, 0x28, 0x164, 0x98, 0xAC, 0x1E8, 0x168, 0x104, 0xE4, 0x72, 0x194, 0x132, 0x1DC, 0xA, 0x19A, 0x1AA, 0x66, 0x8A, 0x8E, 0xFA, 0x136, 0xF4, 0x90, 0x1A4, 0x54, 0x1C8, 0xFC, 0x30, 0x34, 0xF6, 0xAE, 0x1DA, 0x84, 0x1F6, 0x128, 0x88, 0x146, 0x1DE, 0xCA, 0x1F4, 0xE6, 0x5A, 0x15E, 0x16A, 0x11A, 0x68, 0x64, 0x10A, 0x94, 0x1D8, 0x96, 0x11E, 0xEE, 0x106, 0x9A, 0xE0, 0x9E, 0xB6, 0x14A, 0x170, 0x10C, 0x17A, 0x17E, 0x1C, 0xC0, 0x1E0, 0xC8, 0x10E, 0x14E, 0x152, 0x1AE, 0x1C6, 0x1E2, 0xC, 0x12, 0x69, 0x11, 0xAB, 0x10B, 0x1BF, 0x103, 0x79, 0x2F, 0x12B, 0xB9, 0x1E9, 0xAD, 0x1C3, 0x13B, 0x1F9, 0x2D, 0xA9, 0xC7, 0x119, 1, 0x19, 0x4D, 0x199, 0x1D9, 0x109, 0x7B, 0x87, 0x125, 0x161, 0x147, 0xC5, 0x95, 0x1F5, 0xCF, 0x1A1, 0x137, 0x29, 0x9B, 0x45, 0x1AD, 0x23, 0x111, 0x3D, 0x77, 0x5B, 0x165, 0x1FF, 0x16B, 0x63, 0x12D, 0x18F, 0x89, 0x17, 0x159, 0x1B7, 0x9D, 0xC3, 0x129, 0x14D, 0x13D, 0x12F, 0x1F7, 0x75, 0x1D7, 0xFF, 0x7D, 0xB5, 0x123, 0x4B, 0xF3, 0xBF, 0xFD, 0x37, 0xD, 0x1E7, 0xA5, 0x16D, 0xED, 0x17F, 0x1EB, 0x1B, 0x193, 0x1D1, 0x189, 0x8D, 0x163, 0x31, 0x1C5, 0x17B, 0x65, 0x177, 0xD5, 0xCD, 0x121, 0xD7, 0x105, 0x6F, 0x16F, 0x27, 0xA3, 0x3B, 0xE7, 0x33, 0x171, 0x1D3, 0xF9, 0x1FD, 0x175, 0x1DF, 0x185, 0x1CB, 0xB, 0x4F, 0x14B, 0x10D, 0xBD, 0x153, 0xE9, 0xBB, 0x1ED, 0x83, 0xFB, 0xEB, 0xC9, 0x8B, 3, 0x127, 0x35, 0x197, 0xAF, 0x115, 0x139, 0x11B, 0x5D, 0x57, 0x1B9, 0x145, 0x1DB, 0x1C9, 0x1CF, 0xB3, 0x51, 0x1D5, 0x10F, 0x107, 0x15B, 0x1C1, 0x15, 0x15F, 0x1A7, 0x141, 0x39, 0xA1, 0x99, 0x1E3, 0x2B, 0xD9, 0x1F, 0x167, 0x9F, 0xDF, 0xE3, 0x19F, 0x3F, 0x135, 0x1A9, 0x7F, 0x181, 0x13F, 0xD3, 0x1A5, 0x149, 0x93, 0x73, 0x1DD, 0x143, 0x1BB, 0x191, 0x41, 0x21, 0x113, 0x133, 0x8F, 0x11D, 0x25, 0x169, 0xA7, 0xD1, 0x101, 0x47, 0x155, 0x49, 0x1F3, 0x1BD, 0xCB, 0x117, 0x173, 0x43, 0xDD, 0x19D, 0x1E5, 0x67, 0x5F, 0xDB, 0xC1, 0x1A3, 0x97, 0x53, 0x1D, 0x13, 0x1E1, 0x1FB, 0x1B3, 0x6D, 0x1CD, 5, 0x151, 0x11F, 0xF7, 0x1C7, 0x71, 0x131, 0x183, 0xB1, 0x91, 0x157, 0x179, 0x81, 0x1AB, 0xE5, 0x14F, 0xEF, 0x1AF, 0x15D, 7, 0x55, 0x17D, 0xE1, 0xF1, 0x187, 0x18B, 0x1EF, 0x59, 0x61, 0xB7, 0x1B1, 0x85, 0x6B, 0x18D, 0x195, 0xF5, 0x19B, 0x1B5, 0x1F1, 9, 0xF }; // 0x009F0B00

// SlParticle_Platform::ms_ContainerUpdateThreadFuncs, the task functions the threads are
// given, by container type (the PC functions return nothing; the threads ignore the result): the sprite update; the words
// after it are the render-prepare and spawn tasks and an empty end.
SlParticleTaskFn g_SlParticle_ContainerUpdateThreadFuncs[4] =
{
	&SlParticle_ContainerUpdate_Sprite,
	&SlParticle_ContainerRenderPrepare,
	&SlParticle_SpawnParticles,
	0
};
// SlParticle_Platform::ms_AffectorThreadFuncs: each affector type's task
SlParticleTaskFn g_SlParticle_AffectorThreadFuncs[3] =
{
	&SlParticle_AffectorTask_Basic,
	&SlParticle_AffectorTask_Collision,
	&SlParticle_AffectorTask_Turbulance
};

void SlParticle_Platform::StartRenderPrepare()
{
	g_SlParticle_NextThread = 0;
}

// past the sync point: the released semaphore signalled, no longer busy
void SlParticle_TaskListThread::ReleaseSync()
{
	m_released.Signal();
	m_busy = 0;
}

// a task thread's last task: it leaves its loop
unsigned int SlParticle_TaskListThread::ThreadTask_ShutdownThread(void* thread)
{
	static_cast<SlParticle_TaskListThread*>(thread)->m_stop = 1;
	return 0;
}

// the thread's constructor and destructor are the members' (the thread, the buffer and the two slow
// semaphores)
void SlParticle_TaskBuffer::Shutdown()
{
	if (m_pTasks != 0)
	{
		delete[] m_pTasks;
		m_pTasks = 0;
	}
	m_capacity = 0;
	m_read = 0;
	m_write = 0;
	m_readCount = 0;
	m_writeCount = 0;
	m_waiting = 0;
	m_event.Destroy();
}

// a new frame: no containers, the particle memory refilled with 0xB4
void SlParticle_Platform::StartUpdate()
{
	for (unsigned int i = 0; i < g_SlParticle_NumThreads; ++i)
	{
		// The empty function called here is left out; its name is unknown.
	}
	ms_UpdatingContainers.m_uCount = 0;
	g_unknown00BC6648 = 0;
	g_unknown00BC664C = 0;
	g_SlParticle_MemoryUsed = 0;
	memset(g_SlParticle_Memory, 0xB4, g_SlParticle_MemorySize);
	g_SlParticle_NextThread = 0;
}

void SlParticle_Platform::WaitForUpdateFrameEnd()
{
	if (!g_SlParticle_SyncSemaphore.Wait(10000))
	{
		if (IsDebuggerPresent())
		{
			__debugbreak();
		}
		SlDebugPrintfNoLevel("SlParticle_Platform::WaitForUpdateFrameEnd() Failed. Last Added %i. Last Signalled %i", g_SlParticle_LastAddedFrame, g_SlParticle_LastSignalledFrame);
		g_SlParticle_SyncSemaphore.Wait(INFINITE);
	}
}

// the sync controller: the task threads let through together
unsigned int SlParticle_Platform::TaskSyncController_ThreadFunc(void*)
{
	while (g_SlParticle_SyncControllerStop == 0)
	{
		g_SlParticle_DoneSemaphore.Signal();
		g_SlParticle_StartSemaphore.Wait();
		if (g_SlParticle_SyncControllerStop != 0)
		{
			g_SlParticle_DoneSemaphore.Signal();
			return 0;
		}
		for (unsigned int i = 0; i < g_SlParticle_NumThreads; ++i)
		{
			SlParticle_TaskListThread* const thread = &ms_TaskThread[i];
			thread->m_busy = 1;
			thread->m_reached.Wait();
		}
		for (unsigned int i = 0; i < g_SlParticle_NumThreads; ++i)
		{
			ms_TaskThread[i].ReleaseSync();
		}
	}
	return 0;
}

SlParticle_TaskListThread::~SlParticle_TaskListThread()
{
}

// every task thread stopped and its task buffer given back, the sync controller stopped, the
// lists and the frame's memory freed
void SlParticle_Platform::Shutdown()
{
	SlParticle_TaskListThread* const threads = ms_TaskThread;
	for (unsigned int i = 0; i < g_SlParticle_NumThreads; ++i)
	{
		SlParticle_TaskListThread& thread = threads[i];
		if (thread.m_running != 0)
		{
			thread.AddTask(&SlParticle_TaskListThread::ThreadTask_ShutdownThread, &thread);
			thread.m_thread.Wait(-1);
			thread.m_tasks.Shutdown();
		}
	}
	if (g_SlParticle_NumThreads > 1)
	{
		g_SlParticle_SyncControllerStop = 1;
		g_SlParticle_StartSemaphore.Signal();
		g_SlParticle_SyncControllerThread.Wait(-1);
	}
	if (ms_UpdatingContainers.m_ppData != 0)
	{
		g_SlParticleAllocator.m_pFree(ms_UpdatingContainers.m_ppData);
		ms_UpdatingContainers.m_ppData = 0;
	}
	ms_UpdatingContainers.m_uCount = 0;
	ms_UpdatingContainers.m_uCapacity = 0;
	if (g_SlParticle_Memory != 0)
	{
		g_SlParticleAllocator.m_pFree(g_SlParticle_Memory);
		g_SlParticle_Memory = 0;
	}
}

// the end of the render preparation: nothing to wait for on PC
void SlParticle_Platform::EndRenderPrepare()
{
}

// the start of the particle render: nothing to set up on PC
void SlParticle_Platform::StartRender()
{
}

// a game starting: nothing to reset on PC
void SlParticle_Platform::GameStart()
{
}

void SlParticle_Platform::Init(const SlParticleInitParams& params)
{
	unsigned int numThreads = params.m_numThreads;
	if (numThreads >= kMaxThreads)
	{
		numThreads = kMaxThreads;
	}
	g_SlParticle_NumThreads = numThreads;
	for (unsigned int i = 0; i < g_SlParticle_NumThreads; ++i)
	{
		SlStringT<char> name;
		name.Sprintf("SlParticleThread#%i", i);
		ms_TaskThread[i].Init(name.AsChar(), params.m_taskCapacity);
	}
	if (g_SlParticle_Memory == 0)
	{
		g_SlParticle_MemorySize = params.m_memorySize;
		g_SlParticle_Memory = g_SlParticleAllocator.m_pAllocHigh(g_SlParticle_MemorySize, 0x10);
		memset(g_SlParticle_Memory, 0xFA, g_SlParticle_MemorySize);
		g_SlParticle_MemoryUsed = 0;
	}
	if (ms_UpdatingContainers.m_uCapacity < kTaskCapacity)
	{
		if (ms_UpdatingContainers.m_ppData != 0)
		{
			g_SlParticleAllocator.m_pFree(ms_UpdatingContainers.m_ppData);
			ms_UpdatingContainers.m_ppData = 0;
		}
		ms_UpdatingContainers.m_uCount = 0;
		ms_UpdatingContainers.m_uCapacity = 0;
		void* const tasks = g_SlParticleAllocator.m_pAllocLow(kTaskCapacity * 4, 0x10);
		ms_UpdatingContainers.m_ppData = static_cast<void**>(tasks);
		if (ms_UpdatingContainers.m_ppData != 0)
		{
			memset(ms_UpdatingContainers.m_ppData, 0, kTaskCapacity * 4);
			ms_UpdatingContainers.m_uCapacity = kTaskCapacity;
		}
		ms_UpdatingContainers.m_uCount = 0;
	}
	ms_UpdatingContainers.m_uGrowBy = 0x10;
	g_SlParticle_SyncSemaphore.Create(0, 1);
	g_SlParticle_StartSemaphore.Create(1, 0);
	g_SlParticle_DoneSemaphore.Create(1, 0);
	if (g_SlParticle_NumThreads > 1)
	{
		SlThreadCreationParams creation;
		creation.m_pData = 0;
		creation.m_stackSize = 0;
		creation.m_priority = -99999;
		creation.m_affinity = 0x80000000;
		creation.m_pEntry = &SlParticle_Platform::TaskSyncController_ThreadFunc;
		creation.m_pName = "SlParticleTaskSyncController";
		g_SlParticle_SyncControllerStop = 0;
		g_SlParticle_SyncControllerThread.Start(creation);
	}
}

// a container with live particles gets an update task on the next thread; it is listed either way
void SlParticle_Platform::AddContainerUpdateTask(SlParticleContainer* container)
{
	const SlParticleContainerBuffer& buffer = container->m_buffers[g_SlParticle_BufferIndex.Get()];
	if (buffer.m_count != 0 && ms_TaskThread[g_SlParticle_NextThread].m_running != 0)
	{
		const SlParticleTaskFn function = g_SlParticle_ContainerUpdateThreadFuncs[container->m_updateFuncIndex];
		const unsigned int random = g_SlParticle_RandomTable[(g_SlFrameCounter + reinterpret_cast<unsigned int>(container)) & 0x1FF];
		// eight bytes of task data from the frame's particle memory
		SlParticleContainerTaskData* data = 0;
		if (g_SlParticle_MemoryUsed + 8 <= g_SlParticle_MemorySize)
		{
			data = reinterpret_cast<SlParticleContainerTaskData*>(static_cast<char*>(g_SlParticle_Memory) + g_SlParticle_MemoryUsed);
			data->m_pContainer = container;
			data->m_random = random;
			g_SlParticle_MemoryUsed += 8;
		}
		if (data != 0)
		{
			ms_TaskThread[g_SlParticle_NextThread].AddTask(function, data);
			g_SlParticle_NextThread = (g_SlParticle_NextThread + 1) % g_SlParticle_NumThreads;
		}
		else
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlParticle_Platform.cpp", 0x129);
			SlDebugPrintf(SlDebugLevel_Error, "Out Of Task Data Buffer! %i/%i used. %i Updating containers this frame", g_SlParticle_MemoryUsed, g_SlParticle_MemorySize, ms_UpdatingContainers.m_uCount);
		}
	}
	ms_UpdatingContainers.Add(container);
}

SlParticle_TaskListThread::SlParticle_TaskListThread()
	: m_running(0), m_stop(0), m_busy(0)
{
}

// the frame's end, run as one task
unsigned int SlParticle_Platform::UpdateFrameEnd_Task(void*)
{
	// the container array is read again in each loop
	unsigned int count = ms_UpdatingContainers.m_uCount;
	if (count != 0)
	{
		for (unsigned int i = 0; i < ms_UpdatingContainers.m_uCount; ++i)
		{
			SlParticle_ContainerReserve(static_cast<SlParticleContainer*>(ms_UpdatingContainers.m_ppData[i]));
		}
		count = ms_UpdatingContainers.m_uCount;
		unsigned int frame = g_SlFrameCounter;
		for (unsigned int i = 0; i < count; ++i)
		{
			SlParticleContainer* const container = static_cast<SlParticleContainer*>(ms_UpdatingContainers.m_ppData[i]);
			for (unsigned int event = 0; event < container->m_events.m_used; ++event)
			{
				SlParticleSpawnTaskData task;
				task.m_pEvent = &container->m_events.m_pData[event];
				task.m_random = g_SlParticle_RandomTable[frame & 0x1FF];
				++frame;
				SlParticle_SpawnParticles(&task);
				count = ms_UpdatingContainers.m_uCount;
			}
			g_SlParticle_NextThread = (g_SlParticle_NextThread + 1) % g_SlParticle_NumThreads;
		}
		for (unsigned int i = 0; i < count; ++i)
		{
			SlParticleContainer* const container = static_cast<SlParticleContainer*>(ms_UpdatingContainers.m_ppData[i]);
			for (unsigned int affector = 0; affector < container->m_affectors.m_uCount; ++affector)
			{
				SlParticleAffectorTaskData task;
				task.m_pContainer = container;
				task.m_pAffector = static_cast<SlInstanceParticleAffector*>(container->m_affectors.m_ppData[affector]);
				const int type = task.m_pAffector->m_pDefinition->m_type;
				g_SlParticle_AffectorThreadFuncs[type](&task);
				count = ms_UpdatingContainers.m_uCount;
			}
		}
		for (unsigned int i = 0; i < ms_UpdatingContainers.m_uCount; ++i)
		{
			SlParticle_ContainerUpdateAABB(static_cast<SlParticleContainer*>(ms_UpdatingContainers.m_ppData[i]));
		}
	}
	const unsigned int systems = g_SlParticle_RenderSystems.m_uCount;
	for (unsigned int i = 0; i < systems; ++i)
	{
		SlInstanceParticleSystem* const system = static_cast<SlInstanceParticleSystem*>(g_SlParticle_RenderSystems.m_ppData[i]);
		SlParticle_SystemUpdateAABB(system);
		const unsigned int systemContainers = system->m_containers.m_uCount;
		for (unsigned int j = 0; j < systemContainers; ++j)
		{
			SlParticle_ContainerRenderPrepare(system->m_containers.m_ppData[j]);
		}
	}
	const unsigned int frame = g_SlFrameCounter;
	g_SlParticle_LastAddedFrame = frame;
	g_SlParticle_SyncSemaphore.Signal();
	g_SlParticle_LastSignalledFrame = frame;
	return 0;
}

void SlParticle_Platform::EndUpdate()
{
	ms_TaskThread[0].AddTask(&SlParticle_Platform::UpdateFrameEnd_Task, 0);
}
