#pragma once
// Hand-written: the water scene task's worker thread. The main side writes commands into a ring
// (0x88 bytes a command, a kind) and the thread draws them, so that filling the water's
// vertex and index streams does not hold up the render thread. Two slow semaphores count the
// free and the submitted slots; two slow events tell the render thread a batch is finished.
// Known: the ring, the kinds, the semaphores, the events, the creation parameters (the constructor). Guessed: every name.
// Not verified against the running game.
#include "ATG/SumoLibraries/Sdk/SlMaths/Common/SlMatrix4.h"
#include "SlCore/PcDx9/SlThread_Platform.h"

class SlRenderContext;
class WaterTrail;
class WaterSimulationNode;
class WaterRenderNode;
struct WaterSimulationBatch;

// the thread's creation parameters and the sizes of the water batches
class WaterSceneTaskCreationParams_Platform : public SlThreadCreationParams
{
public:
	WaterSceneTaskCreationParams_Platform();                            // 0x00469170

	unsigned int m_trailCommands;           // +0x18 commands kept for the trails
	unsigned int m_renderCommands;          // +0x1C commands kept for the render nodes
	unsigned int m_drawMask;                // +0x20 the layers drawn
	unsigned int m_lightPassMask;           // +0x24 the passes of the shadow casting light
};

enum WaterSceneCommandKind
{
	kWaterCommand_BeginRender = 0,          // the render streams locked
	kWaterCommand_DrawRender = 1,           // a render node filled
	kWaterCommand_EndRender = 2,            // the render pass event set
	kWaterCommand_BeginTrail = 3,           // the trail streams locked
	kWaterCommand_DrawTrail = 4,            // a trail filled
	kWaterCommand_EndTrail = 5,             // the trail pass event set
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
			unsigned short* m_pIndices;     // +0x00
			void* m_pVertices;              // +0x04
			float m_depthRatio;             // +0x08 near / (far - near)
		} m_streams;
		::WaterTrail* m_pTrail;             // +0x00
		struct
		{
			WaterCommandMatrix m_worldView;       // +0x00
			WaterCommandMatrix m_frustum;         // +0x40
			WaterSimulationBatch* m_pBatch;       // +0x80
		} m_trail;
	};
	int m_kind;                             // +0x84
};

// the render / trail done events (SlEventSlow.h)
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlEventSlow.h"

class WaterSceneTask;

// the platform parameters with the water scene task's defaults
class WaterSceneTaskCreationParams : public WaterSceneTaskCreationParams_Platform
{
public:
	WaterSceneTaskCreationParams();                                     // 0x00460120
};

extern WaterSceneTaskCreationParams g_WaterSceneTask_Settings;                    // 0x00EC0044

void WaterSceneTask_StartThread();                                                  // 0x004691A0
WaterSceneCommand* WaterSceneTask_BeginCommand();                                 // 0x004692F0
void WaterSceneTask_EndCommand();                                                   // 0x00469330
void WaterSceneTask_AddBeginRender(SlRenderContext& context);                     // 0x004693A0
void WaterSceneTask_AddDrawRender(SlRenderContext& context, const WaterRenderNode* node);   // 0x004693D0
void WaterSceneTask_AddEndRender();                                                 // 0x00469410
void WaterSceneTask_AddEndTrail();                                                  // 0x00469660
void WaterSceneTask_WaitRender();                                                   // 0x00469680
void WaterSceneTask_WaitTrail();                                                    // 0x00469700

void WaterSceneTask_AddBegin(SlRenderContext& context, WaterSceneTask* task);               // 0x00469430
void WaterSceneTask_AddLitDraw(SlRenderContext& context, const WaterSimulationNode* node);  // 0x004694C0
