#pragma once

class SlSemaphore;
class SlSemaphoreSlow;
class SlThread_Platform;

class SePointerArray;
class SlParticleContainer;
class SlParticleInitParams;
class SlParticle_TaskListThread;

typedef unsigned int (*SlParticleTaskFn)(void* data);

class SlParticle_Platform
{
public:
	static SlParticle_TaskListThread ms_TaskThread[4];  // 0x00BC6650
	static SePointerArray ms_UpdatingContainers;  // 0x00B154B0
	static void StartRender();  // 0x0075B850 (empty body)
	static void EndRender();  // 0x0075B850 (empty body)
	static void GameStart();  // Guessed name; 0x0075B850 (empty on PC; called by SeInstanceParticleSystemNode::OnGameStart)
	static void EndRenderPrepare();  // empty on PC
	static void StartRenderPrepare();  // 0x0061BCF0
	static void StartUpdate();  // 0x0061BDF0
	static void WaitForUpdateFrameEnd();  // 0x0061BE50
	static unsigned int TaskSyncController_ThreadFunc(void*);  // 0x0061BEA0
	static void Shutdown();  // 0x0061C0B0
	static void Init(const SlParticleInitParams&);  // 0x0061C200
	static void AddContainerUpdateTask(SlParticleContainer*);  // 0x0061C470
	static unsigned int UpdateFrameEnd_Task(void*);  // 0x0061C630
	static void EndUpdate();  // 0x0061C7E0
	static SlSemaphore ms_UpdateRenderPrepareEndSemaphore;  // 0x00B154E8
	static void* ms_pTaskDataBuffer;  // 0x00BC6638
	static unsigned int ms_uiTaskDataBufferSize;  // 0x00BC6630
	static unsigned int ms_uiTaskDataBufferFilled;  // 0x00BC6634
	static unsigned int ms_uiCurrentTaskThread;  // 0x00BC6640
	static unsigned int ms_numThreads;  // 0x00BC663C
	static unsigned int ms_bEndTaskSyncControllerThread;  // 0x00BC6644
	static SlThread_Platform ms_TaskSyncControllerThread;  // 0x00B154D0
	static SlSemaphoreSlow ms_PerformThreadSynchronisationSemaphoreBegun;  // 0x00BC68AC
	static SlSemaphoreSlow ms_PerformThreadSynchronisationSemaphoreEnded;  // 0x00BC68B8
	static unsigned int ms_uiFrameEndTaskAdded;  // 0x00B154A8
	static unsigned int ms_uiFrameEndTaskSignaled;  // 0x00B154AC
	static SlParticleTaskFn ms_ContainerUpdateThreadFuncs[4];
	static SlParticleTaskFn ms_AffectorThreadFuncs[3];
};

extern SePointerArray g_SlParticle_RenderSystems;  // 0x00B1546C
extern const unsigned int g_SlParticle_RandomTable[512];  // 0x009F0B00
