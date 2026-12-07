#pragma once
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SePtr.h"
#include "Libraries/Water/Common/WaterSceneTaskWindow.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class SlRenderContext;
class SlSceneObject;
class WaterSceneTaskCreationParams;
class WaterSimulationNode;
struct WaterValueListNode;

// WaterSceneTaskHD.cpp: its free functions
void WaterSceneTask_SetSettings(const WaterSceneTaskCreationParams* settings);  // 0x00460140
void WaterSceneTask_FrameTask(SlRenderContext&, void*);                         // 0x00460170
void WaterManager_QueueFlush();                                                   // 0x004603F0
void WaterSceneTaskHD_QueueAdd(const SlSimdMath::SlMatrix4& matrix, WaterSimulationNode* entity);  // 0x004609F0
void WaterSceneTaskHD_QueueMove(const SlSimdMath::SlMatrix4& matrix, WaterSimulationNode* entity);  // 0x00460B20
void WaterSceneTaskHD_QueueBegin(SlSceneObject* object);                        // 0x00460BF0
void WaterSceneTaskHD_BeginTask(SlRenderContext&, void* data);                  // 0x00460C10
void WaterSceneTaskHD_QueueEnd(SlSceneObject* object);                          // 0x00460C50
void WaterSceneTaskHD_EndTask(SlRenderContext&, void* data);                    // 0x00460C70
void WaterSceneTaskHD_QueueRemove(WaterSimulationNode* entity);                 // 0x00460CB0
void WaterSceneTaskHD_AddUnique(WaterValueListNode** list, void* value);          // 0x00460E00
void WaterSceneTaskHD_RemoveValue(WaterValueListNode** list, void* value);        // 0x00460E40

extern bool g_Water_bLatePass;                                              // 0x00BC0984
extern __m128 g_Water13_LightVector;                              // 0x00EC0070
extern WaterValueListNode* g_WaterSceneTask_DrawList;                     // 0x00E9A920
extern unsigned int g_WaterSceneTask_ActiveCount;                           // 0x00E9A92C

class SlSceneManager;

// Base class given by hand (docs/Overrides.csv).
class WaterSceneTask : public SlSceneTask
{
public:
    int Id() const;
    class GuardSceneObject;
    ~WaterSceneTask();
    static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }  // inline
    // Id() const;  // 0x0045FF00
    int Is(unsigned int);  // 0x0045FF30
    static void AddWindow(const SePtr<SeWindowNode >&);  // 0x00460270 [scored]
    static void RemoveWindow(const SePtr<SeWindowNode >&);  // 0x00460390 [callgraph2]
    WaterSceneTask();  // 0x00460E90
    // ~WaterSceneTask();  // 0x00460F10
    // ~WaterSceneTask();  // 0x00460F90
    void Process(SlRenderContext&, SlSceneManager*);  // 0x00461030

    WaterSceneTaskWindow m_window; // +0x108
};
