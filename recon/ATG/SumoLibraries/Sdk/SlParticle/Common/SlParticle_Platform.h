#pragma once

class SePointerArray;
class SlParticleContainer;
class SlParticleInitParams;
class SlParticle_TaskListThread;

class SlParticle_Platform
{
public:
    static SlParticle_TaskListThread ms_TaskThread[4];  // 0x00BC6650
    static SePointerArray ms_UpdatingContainers;  // 0x00B154B0
    static void StartRender();  // 0x0075B850 (folded empty body; Wii U StartRender__19SlParticle_PlatformSFv)
    static void GameStart();  // Guessed name; 0x0075B850 (folded empty body; PC only, called by SeInstanceParticleSystemNode::OnGameStart)
    static void EndRenderPrepare();  // empty on PC (calls reach the shared empty function 0x0075B850)
    static void StartRenderPrepare();  // 0x0061BCF0
    static void StartUpdate();  // 0x0061BDF0
    static void WaitForUpdateFrameEnd();  // 0x0061BE50
    static unsigned int TaskSyncController_ThreadFunc(void*);  // 0x0061BEA0
    static void Shutdown();  // 0x0061C0B0
    static void Init(const SlParticleInitParams&);  // 0x0061C200
    static void AddContainerUpdateTask(SlParticleContainer*);  // 0x0061C470
    static unsigned int UpdateFrameEnd_Task(void*);  // 0x0061C630
    static void EndUpdate();  // 0x0061C7E0
};

extern unsigned int g_SlFrameCounter;                                       // 0x00BC5940
extern SePointerArray g_SlParticle_RenderSystems;                // 0x00B1546C
extern const unsigned int g_SlParticle_RandomTable[0x200];                  // 0x009F0B00
