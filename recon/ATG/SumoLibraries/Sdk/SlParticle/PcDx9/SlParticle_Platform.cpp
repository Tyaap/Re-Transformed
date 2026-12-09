#include "SlParticle/Common/SePointerArray.h"
#include "SlParticle/Common/SlParticleAffectorClasses.h"
#include "SlParticle/Common/SlParticleSystem.h"
#include "SlParticle/Common/SlParticleContainer.h"
#include "SlParticle/Common/SlParticle_Platform.h"
#include "SlParticle/Common/SlParticle_TaskListThread.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlParticle/Common/SlParticleInitParams.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "SlCore/Common/SlStringT.h"
#include "SlParticle/Common/SlSemaphore.h"
#include "SlCore/Common/SlMutex.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlParticle/Common/SlParticleAllocator.h"
#include "SlCore/Common/SlDebug.h"
#include "SlParticle/Common/SlParticleContainer_Platform.h"
#include "SlParticle/Common/SlParticleAffector_Platform.h"
#include "SlParticle/Common/SlParticleEmitter_Platform.h"
#include "SlParticle/Common/SlParticle.h"
#include <string.h>
#include <windows.h>

// The frame. The containers to update this frame are listed in the task array; each gets a task on the next thread in
// turn with eight bytes of task data from the frame's particle memory (the container and a random number from the table
// indexed by the frame). EndUpdate queues the frame's end on thread 0: every container's spawn events given particle
// slots and run, its affectors applied by type, its new particles made live with its bounds, the bounds of the systems
// to render gathered and their sprites' corners worked out; then the frame is signalled (the frames last added and
// signalled). WaitForUpdateFrameEnd waits for that (10 s, then reports and waits for ever). The sync controller thread
// lets the task threads through their sync points together.

namespace
{
	const unsigned int kMaxThreads = 4;
	const unsigned int kTaskCapacity = 256;
}

GameAllocatorFunctions* g_pGlobalAllocator;  // 0x00BC58C0

// The particle task buffer: a block of words, a lock, a slow event and an array of tasks.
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

	unsigned int m_unknown0; // +0x00
	unsigned int m_unknown4; // +0x04
	unsigned int m_unknown8; // +0x08
	unsigned int m_unknownC; // +0x0C
	unsigned int m_unknown10; // +0x10
	SlMutex m_lock; // +0x14
	SlEventSlow m_signal; // +0x30
	unsigned int m_capacity; // +0x38
	void* m_pTasks; // +0x3C
};

unsigned int g_SlParticle_NumThreads;  // 0x00BC663C
// The systems whose bounds are gathered for rendering.
SePointerArray g_SlParticle_RenderSystems;  // 0x00B1546C
unsigned int g_SlParticle_LastAddedFrame = 0xFFFFFFFF;  // 0x00B154A8
unsigned int g_SlParticle_LastSignalledFrame = 0xFFFFFFFF;  // 0x00B154AC
SePointerArray SlParticle_Platform::ms_UpdatingContainers;  // 0x00B154B0
SlThread_Platform g_SlParticle_SyncControllerThread;  // 0x00B154D0
SlSemaphore g_SlParticle_SyncSemaphore;  // 0x00B154E8 signalled at a frame's end
SlParticle_TaskListThread SlParticle_Platform::ms_TaskThread[4];  // 0x00BC6650
ParticleTaskBuffer s_particleTaskBuffer;  // 0x00BC6850
SlMutex g_unknown00BC6890;  // 0x00BC6890
SlSemaphoreSlow g_SlParticle_StartSemaphore;  // 0x00BC68AC  the sync controller waits on it for a frame
SlSemaphoreSlow g_SlParticle_DoneSemaphore;  // 0x00BC68B8  the sync controller signals it when the frame is done
SlMutex g_unknown00BC68C4;  // 0x00BC68C4
void* g_SlParticle_Memory;  // 0x00BC6638
unsigned int g_SlParticle_MemorySize;  // 0x00BC6630
unsigned int g_SlParticle_MemoryUsed;  // 0x00BC6634
unsigned int g_SlParticle_SyncControllerStop;  // 0x00BC6644

unsigned int g_SlParticle_NextThread;  // 0x00BC6640
unsigned int g_unknown00BC6648;  // 0x00BC6648
unsigned int g_unknown00BC664C;  // 0x00BC664C
unsigned int g_SlFrameCounter;  // 0x00BC5940
extern const unsigned int g_SlParticle_RandomTable[512] =
{
	22, 206, 86, 146, 164, 436, 36, 458, 300, 496, 328, 304, 272, 134, 314, 184,
	212, 160, 316, 72, 494, 124, 178, 318, 16, 470, 176, 256, 346, 218, 402, 292,
	284, 394, 24, 66, 46, 388, 278, 258, 322, 210, 506, 302, 274, 444, 32, 432,
	276, 186, 358, 214, 398, 56, 34, 396, 312, 88, 240, 26, 290, 82, 70, 194,
	428, 418, 170, 126, 50, 490, 116, 422, 508, 14, 6, 370, 390, 288, 54, 2,
	308, 492, 180, 106, 486, 110, 64, 376, 4, 20, 452, 438, 406, 112, 76, 342,
	374, 412, 122, 336, 98, 208, 372, 294, 280, 222, 42, 504, 446, 196, 340, 236,
	424, 204, 442, 68, 226, 332, 190, 38, 320, 460, 44, 168, 366, 248, 128, 352,
	62, 364, 130, 58, 78, 468, 462, 434, 232, 220, 166, 298, 400, 74, 108, 92,
	94, 60, 140, 484, 354, 414, 80, 408, 384, 198, 120, 466, 0, 162, 216, 380,
	254, 450, 30, 96, 118, 324, 464, 448, 440, 344, 392, 386, 156, 416, 510, 348,
	188, 498, 264, 242, 234, 8, 40, 356, 152, 172, 488, 360, 260, 228, 114, 404,
	306, 476, 10, 410, 426, 102, 138, 142, 250, 310, 244, 144, 420, 84, 456, 252,
	48, 52, 246, 174, 474, 132, 502, 296, 136, 326, 478, 202, 500, 230, 90, 350,
	362, 282, 104, 100, 266, 148, 472, 150, 286, 238, 262, 154, 224, 158, 182, 330,
	368, 268, 378, 382, 28, 192, 480, 200, 270, 334, 338, 430, 454, 482, 12, 18,
	105, 17, 171, 267, 447, 259, 121, 47, 299, 185, 489, 173, 451, 315, 505, 45,
	169, 199, 281, 1, 25, 77, 409, 473, 265, 123, 135, 293, 353, 327, 197, 149,
	501, 207, 417, 311, 41, 155, 69, 429, 35, 273, 61, 119, 91, 357, 511, 363,
	99, 301, 399, 137, 23, 345, 439, 157, 195, 297, 333, 317, 303, 503, 117, 471,
	255, 125, 181, 291, 75, 243, 191, 253, 55, 13, 487, 165, 365, 237, 383, 491,
	27, 403, 465, 393, 141, 355, 49, 453, 379, 101, 375, 213, 205, 289, 215, 261,
	111, 367, 39, 163, 59, 231, 51, 369, 467, 249, 509, 373, 479, 389, 459, 11,
	79, 331, 269, 189, 339, 233, 187, 493, 131, 251, 235, 201, 139, 3, 295, 53,
	407, 175, 277, 313, 283, 93, 87, 441, 325, 475, 457, 463, 179, 81, 469, 271,
	263, 347, 449, 21, 351, 423, 321, 57, 161, 153, 483, 43, 217, 31, 359, 159,
	223, 227, 415, 63, 309, 425, 127, 385, 319, 211, 421, 329, 147, 115, 477, 323,
	443, 401, 65, 33, 275, 307, 143, 285, 37, 361, 167, 209, 257, 71, 341, 73,
	499, 445, 203, 279, 371, 67, 221, 413, 485, 103, 95, 219, 193, 419, 151, 83,
	29, 19, 481, 507, 435, 109, 461, 5, 337, 287, 247, 455, 113, 305, 387, 177,
	145, 343, 377, 129, 427, 229, 335, 239, 431, 349, 7, 85, 381, 225, 241, 391,
	395, 495, 89, 97, 183, 433, 133, 107, 397, 405, 245, 411, 437, 497, 9, 15,
}; // 0x009F0B00

// The task function each container type's update runs on a thread: the sprite update, the render prepare, the spawn
// tasks and an empty entry. The threads ignore what they return.
SlParticleTaskFn g_SlParticle_ContainerUpdateThreadFuncs[4] =
{
	&SlParticle_ContainerUpdate_Sprite,
	&SlParticle_ContainerRenderPrepare,
	&SlParticle_SpawnParticles,
	0
};
// The task function of each affector type.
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
	for (unsigned int i = 0; i < g_SlParticle_NumThreads; ++i)
	{
		SlParticle_TaskListThread& thread = ms_TaskThread[i];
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

// the end of the render preparation: nothing to wait for
void SlParticle_Platform::EndRenderPrepare()
{
}

// the start of the particle render: nothing to set up
void SlParticle_Platform::StartRender()
{
}

// the end of the particle render: nothing to finish
void SlParticle_Platform::EndRender()
{
}

// a game starting: nothing to reset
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
		g_SlParticle_Memory = g_SlParticleAllocator.m_pAllocHigh(g_SlParticle_MemorySize, 16);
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
		void* const tasks = g_SlParticleAllocator.m_pAllocLow(kTaskCapacity * sizeof(void*), 16);
		ms_UpdatingContainers.m_ppData = static_cast<void**>(tasks);
		if (ms_UpdatingContainers.m_ppData != 0)
		{
			memset(ms_UpdatingContainers.m_ppData, 0, kTaskCapacity * sizeof(void*));
			ms_UpdatingContainers.m_uCapacity = kTaskCapacity;
		}
		ms_UpdatingContainers.m_uCount = 0;
	}
	ms_UpdatingContainers.m_uGrowBy = 16;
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
		if (g_SlParticle_MemoryUsed + sizeof(SlParticleContainerTaskData) <= g_SlParticle_MemorySize)
		{
			data = reinterpret_cast<SlParticleContainerTaskData*>(static_cast<char*>(g_SlParticle_Memory) + g_SlParticle_MemoryUsed);
			data->m_pContainer = container;
			data->m_random = random;
			g_SlParticle_MemoryUsed += sizeof(SlParticleContainerTaskData);
		}
		if (data != 0)
		{
			ms_TaskThread[g_SlParticle_NextThread].AddTask(function, data);
			g_SlParticle_NextThread = (g_SlParticle_NextThread + 1) % g_SlParticle_NumThreads;
		}
		else
		{
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\SlParticle_Platform.cpp", 297);
			SlDebugPrintf(SlDebugLevel_Error, "Out Of Task Data Buffer! %i/%i used. %i Updating containers this frame",
				g_SlParticle_MemoryUsed, g_SlParticle_MemorySize, ms_UpdatingContainers.m_uCount);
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
