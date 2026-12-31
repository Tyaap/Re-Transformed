#pragma once
// The water scene task's worker thread. The main side writes commands into a ring (0x88 bytes a command, a kind) and
// the thread draws them, so that filling the water's vertex and index streams does not hold up the render thread. Two
// slow semaphores count the free and the submitted slots; two slow events tell the render thread a batch is finished.
// Guessed: every name.
#include "SlMaths/Common/SlMatrix4.h"
#include "SlCore/PcDx9/SlThread_Platform.h"

class SlSemaphoreSlow;

class SlRenderContext;
class WaterTrail;
class Water13SceneObject;
class WaterTrailSceneObject;
struct WaterSimulationBatch;

// the thread's creation parameters and the sizes of the water batches
class WaterSceneTaskCreationParams_Platform : public SlThreadCreationParams
{
public:
	WaterSceneTaskCreationParams_Platform();  // 0x00469170

	unsigned int m_waterCommands; // +0x18 commands kept for the waters
	unsigned int m_trailCommands; // +0x1C commands kept for the trails
	unsigned int m_drawMask; // +0x20 the layers drawn
	unsigned int m_lightPassMask; // +0x24 the passes of the shadow casting light
};

enum WaterSceneCommandKind
{
	kWaterCommand_StartTrails = 0,          // the trail streams locked for the trails
	kWaterCommand_BuildTrail = 1,           // a trail filled in
	kWaterCommand_EndTrails = 2,            // the trails event set
	kWaterCommand_StartWaters = 3,           // the simulation streams locked
	kWaterCommand_BuildWater = 4,            // a water filled in
	kWaterCommand_EndWaters = 5,             // the waters event set
	kWaterCommand_Exit = 6
};

// a matrix as a command holds it (a plain copy, so that it can share the command's union)
struct WaterCommandMatrix
{
	float m[4][4];
};

struct WaterSceneCommand
{
	union
	{
		struct
		{
			unsigned short* m_pIndices; // +0x00
			void* m_pVertices; // +0x04
			float m_depthRatio; // +0x08 near / (far - near)
		} m_streams;
		WaterTrail* m_pTrail; // +0x00
		struct
		{
			WaterCommandMatrix m_worldView; // +0x00
			WaterCommandMatrix m_frustum; // +0x40
			WaterSimulationBatch* m_pBatch; // +0x80
		} m_trail;
	};
	int m_kind; // +0x84
};

// the trails / waters done events (SlEventSlow.h)
#include "SlCore/Common/SlEventSlow.h"

class WaterSceneTask;

// the platform parameters with the water scene task's defaults
class WaterSceneTaskCreationParams : public WaterSceneTaskCreationParams_Platform
{
public:
	WaterSceneTaskCreationParams();  // 0x00460120
};

class WaterSceneTask_Platform
{
public:
	static int sm_uiJobIndex;  // 0x00E9A940
	static unsigned int sm_uiMaxJobCount;  // 0x00E9A944
	static WaterSceneCommand* sm_pJobs;  // 0x00E9A948
	static SlSemaphoreSlow sm_tJobsPending;  // 0x00EC053C
	static SlSemaphoreSlow sm_tJobsFree;  // 0x00EC0548
	static SlThread_Platform sm_tThread;  // 0x00BC1BCC
	static SlEventSlow sm_tTrailsBufferLock;  // 0x00EC0554
	static SlEventSlow sm_tWatersBufferLock;  // 0x00EC055C
};

void WaterSceneTask_Platform_InitialiseStatic();  // 0x004691A0
WaterSceneCommand* WaterSceneTask_Platform_OpenJob();  // 0x004692F0
void WaterSceneTask_Platform_CloseJob();  // 0x00469330
void WaterSceneTask_WaitIdle();
void WaterSceneTask_Platform_StartTrails(SlRenderContext& context);  // 0x004693A0
void WaterSceneTask_Platform_Build(SlRenderContext& context, const WaterTrailSceneObject* node);  // 0x004693D0
void WaterSceneTask_Platform_EndTrails();  // 0x00469410
void WaterSceneTask_Platform_EndWaters();  // 0x00469660
void WaterSceneTask_Platform_WaitForTrails();  // 0x00469680
void WaterSceneTask_Platform_WaitForWaters();  // 0x00469700

void WaterSceneTask_Platform_StartWaters(SlRenderContext& context, WaterSceneTask* task);  // 0x00469430
void WaterSceneTask_Platform_Build(SlRenderContext& context, const Water13SceneObject* node);  // 0x004694C0
