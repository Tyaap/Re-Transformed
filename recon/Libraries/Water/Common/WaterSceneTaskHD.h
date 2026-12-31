#pragma once
#include "SlMaths/Common/SlMatrix4.h"
#include "SeCore/Common/SePtr.h"
#include "WaterSceneTaskWindow.h"
#include "SlSceneManager/Common/SlSceneRtti.h"
#include "SlSceneManager/Common/SlSceneTask.h"

class SlRenderContext;
class SlSceneObject;
class WaterSceneTaskCreationParams;
class Water13SceneObject;
struct SceneEntityListNode;

// WaterSceneTaskHD.cpp: its free functions
void WaterSceneTask_InitialiseStatic(const WaterSceneTaskCreationParams* settings);  // 0x00460140
void WaterSceneTask_InitialiseStatic(SlRenderContext&, void*);  // 0x00460170
void WaterSceneTask_PostUpdate();  // 0x004603F0
void WaterManager_FlushScene();  // not in the original: WaterSceneTask_PostUpdateTask's work after the tasks (render thread)
void WaterSceneTask_AddWater(const SlSimdMath::SlMatrix4& matrix, Water13SceneObject* entity);  // 0x004609F0
void WaterSceneTask_UpdateWaterMatrix(const SlSimdMath::SlMatrix4& matrix, Water13SceneObject* entity);  // 0x00460B20
void WaterSceneTask_ActivateRenderWater(SlSceneObject* object);  // 0x00460BF0
void WaterSceneTask_ActivateRenderWater(SlRenderContext&, void* data);  // 0x00460C10
void WaterSceneTask_DeactivateRenderWater(SlSceneObject* object);  // 0x00460C50
void WaterSceneTask_DeactivateRenderWater(SlRenderContext&, void* data);  // 0x00460C70
void WaterSceneTask_RemoveWater(Water13SceneObject* entity);  // 0x00460CB0
void WaterSceneTask_AddEntity(SceneEntityListNode** list, void* value);  // 0x00460E00
void WaterSceneTask_RemoveEntity(SceneEntityListNode** list, void* value);  // 0x00460E40

class SlSceneManager;

class WaterSceneTask : public SlSceneTask
{
public:
	int Id() const;  // 0x0045FF00
	class GuardSceneObject;
	~WaterSceneTask();
	static int ClassId() { static int s_id = SlSceneRtti::CreateId(); return s_id; }
	int Is(unsigned int id);  // 0x0045FF30
	static void AddWindow(const SePtr<SeWindowNode>& window);  // 0x00460270
	static void RemoveWindow(const SePtr<SeWindowNode>& window);  // 0x00460390
	WaterSceneTask();  // 0x00460E90
	void Process(SlRenderContext& context, SlSceneManager* manager);  // 0x00461030

	WaterSceneTaskWindow m_window; // +0x108
	static SceneEntityListNode* sm_pSceneWaterList;  // 0x00E9A91C
	static SceneEntityListNode* sm_pSceneTrailList;  // 0x00E9A920
	static WaterSceneTaskWindow* sm_pInactiveWindowAndTaskList;  // 0x00E9A924
	static WaterSceneTaskWindow* sm_pActiveWindowAndTaskList;  // 0x00E9A928
	static unsigned int sm_uiActiveWindowCount;  // 0x00E9A92C
	static unsigned int sm_uiBuildTrailsFrameId;  // 0x00E9A930
	static unsigned int sm_uiTrailsBuiltFrameId;  // 0x00E9A934
	static WaterSceneTaskCreationParams sm_tParams;  // 0x00EC0044
	static SlSceneRef<WaterSceneTask::GuardSceneObject> sm_pGuardSceneObject;  // 0x00EC006C
	static SlMutex sm_tWindowAndTaskListMutex;  // 0x00EC0080
	static bool sm_bWaterIsTranslucent;  // 0x00BC0984
	static __m128 sm_vShadowLightColour;  // 0x00EC0070
};
