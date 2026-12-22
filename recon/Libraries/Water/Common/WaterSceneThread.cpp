// the library is built for UNICODE: its events are made with CreateEventW (SlEventSlow::Create)
#define UNICODE
#define _UNICODE
#include "WaterSceneThread.h"
#include "SlModel/Common/SlCamera.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlModel/Common/SlModelLibrary.h"
#include "SlSceneManager/Common/SlSceneCamera.h"
#include "SlRender/Common/SlVertexStream.h"
#include "Water13Renderable.h"
#include "WaterSceneTaskHD.h"
#include "WaterTrailTypes.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlSceneManager/Common/SlSceneRef.h"
#include "SlCore/Common/SlSemaphoreSlow.h"
#include "WaterNodes.h"
#include "WaterSimulationBatch.h"
#include "Libraries/Water/PcDx9/Water13Renderable_Platform.h"
#include <d3d9.h>
#include "SeCore/Common/SeTickRate.h"
#include <stdlib.h>

unsigned int WaterSceneTask_ThreadMain(void*);

SlThread_Platform g_WaterSceneTask_Thread;  // 0x00BC1BCC

int g_WaterSceneTask_NextCommand;  // 0x00E9A940
unsigned int g_WaterSceneTask_CommandCapacity;  // 0x00E9A944
WaterSceneCommand* g_WaterSceneTask_Commands;  // 0x00E9A948

SlSemaphoreSlow g_WaterSceneTask_Submitted;  // 0x00EC053C
SlSemaphoreSlow g_WaterSceneTask_FreeSlots;  // 0x00EC0548
SlEventSlow g_WaterSceneTask_RenderDone;  // 0x00EC0554
SlEventSlow g_WaterSceneTask_TrailDone;  // 0x00EC055C
float g_WaterSceneTask_StepBehind = 0.0f;
// not in the original: the commands queued and the commands done (WaterSceneTask_WaitIdle)
static volatile long g_WaterSceneTask_Queued = 0;
static volatile long g_WaterSceneTask_Done = 0;

WaterSceneTaskCreationParams_Platform::WaterSceneTaskCreationParams_Platform()
{
	m_pData = 0;
	m_stackSize = 0;
	m_priority = -99999;
	m_pEntry = &WaterSceneTask_ThreadMain;
	m_pName = "WaterThread";
	m_affinity = 2;
}

void WaterSceneTask_StartThread()
{
	g_WaterSceneTask_CommandCapacity = g_WaterSceneTask_Settings.m_renderCommands + 2 + g_WaterSceneTask_Settings.m_trailCommands;
	g_WaterSceneTask_Commands = new WaterSceneCommand[g_WaterSceneTask_CommandCapacity];
	g_WaterSceneTask_Submitted.Create(g_WaterSceneTask_CommandCapacity, 0);
	g_WaterSceneTask_FreeSlots.Create(g_WaterSceneTask_CommandCapacity, g_WaterSceneTask_CommandCapacity);
	g_WaterSceneTask_RenderDone.Create();
	g_WaterSceneTask_TrailDone.Create();
	g_WaterSceneTask_Thread.m_pEntry = g_WaterSceneTask_Settings.m_pEntry;
	g_WaterSceneTask_NextCommand = 0;
	g_WaterSceneTask_Thread.m_pData = g_WaterSceneTask_Settings.m_pData;
	g_WaterSceneTask_Thread.Run(g_WaterSceneTask_Settings);
}

WaterSceneCommand* WaterSceneTask_BeginCommand()
{
	g_WaterSceneTask_FreeSlots.Wait();
	return &g_WaterSceneTask_Commands[g_WaterSceneTask_NextCommand];
}

// Not in the original: waits until the water thread has done every command queued. For the render thread, before what
// the commands use goes: a water resource unloaded (the menu's, as a race loads) left the water thread drawing it.
void WaterSceneTask_WaitIdle()
{
	while (g_WaterSceneTask_Done != g_WaterSceneTask_Queued)
	{
		SwitchToThread();
	}
}

void WaterSceneTask_EndCommand()
{
	InterlockedIncrement(&g_WaterSceneTask_Queued);
	g_WaterSceneTask_Submitted.Signal();
	++g_WaterSceneTask_NextCommand;
	if (static_cast<unsigned int>(g_WaterSceneTask_NextCommand) >= g_WaterSceneTask_CommandCapacity)
	{
		g_WaterSceneTask_NextCommand = 0;
	}
}

void WaterSceneTask_AddBeginRender(SlRenderContext& context)
{
	WaterSceneCommand* const command = WaterSceneTask_BeginCommand();
	command->m_kind = kWaterCommand_BeginRender;
	WaterScene_LockRenderStreams(context, &command->m_streams.m_pVertices, &command->m_streams.m_pIndices);
	WaterSceneTask_EndCommand();
}

void WaterSceneTask_AddDrawRender(SlRenderContext& context, const WaterRenderNode* node)
{
	WaterSceneCommand* const command = WaterSceneTask_BeginCommand();
	command->m_kind = kWaterCommand_DrawRender;
	SlModelLibrary::SetWorldMatrix(context, node->m_matrix);
	command->m_pTrail = node->m_pTrail;
	WaterSceneTask_EndCommand();
}

void WaterSceneTask_AddEndRender()
{
	WaterSceneTask_BeginCommand()->m_kind = kWaterCommand_EndRender;
	WaterSceneTask_EndCommand();
}

void WaterSceneTask_AddBegin(SlRenderContext& context, WaterSceneTask* task)
{
	WaterSceneCommand* const command = WaterSceneTask_BeginCommand();
	command->m_kind = kWaterCommand_BeginTrail;
	const SlSceneCamera* const sceneCamera = task->GetSceneCamera().Get();
	const SlCamera* const camera = sceneCamera->m_pCamera.Get();
	const float farPlane = camera->m_far;
	command->m_streams.m_depthRatio = farPlane / (camera->m_near - farPlane);
	// not in the original: the waves at the frame's time (the render thread's, set with the frame's matrices)
	const float behind = SeTickRate::g_renderStepBehind;
	command->m_streams.m_stepBehind = behind < 0.0f ? 0.0f : (behind > SeTickRate::kMaxFrameOffset ? SeTickRate::kMaxFrameOffset : behind);
	++SeTickRate::g_statWaterViews;
	if (command->m_streams.m_stepBehind > 0.0f)
	{
		++SeTickRate::g_statWaterShifted;
	}
	WaterScene_LockSimulationStreams(context, &command->m_streams.m_pVertices, &command->m_streams.m_pIndices);
	WaterSceneTask_EndCommand();
}

void WaterSceneTask_AddLitDraw(SlRenderContext& context, const WaterSimulationNode* node)
{
	WaterSceneCommand* const command = WaterSceneTask_BeginCommand();
	command->m_kind = kWaterCommand_DrawTrail;
	SlModelLibrary::SetWorldMatrix(context, node->m_matrix);
	command->m_trail.m_pBatch = &node->GetRenderable()->m_batch;
	for (unsigned int i = 0; i < 4; ++i)
	{
		command->m_trail.m_worldView.m[i][0] = context.m_worldView.row[i].X();
		command->m_trail.m_worldView.m[i][1] = context.m_worldView.row[i].Y();
		command->m_trail.m_worldView.m[i][2] = context.m_worldView.row[i].Z();
		command->m_trail.m_worldView.m[i][3] = context.m_worldView.row[i].W();
	}
	for (unsigned int i = 0; i < 4; ++i)
	{
		command->m_trail.m_frustum.m[i][0] = context.m_wvpFrustum.row[i].X();
		command->m_trail.m_frustum.m[i][1] = context.m_wvpFrustum.row[i].Y();
		command->m_trail.m_frustum.m[i][2] = context.m_wvpFrustum.row[i].Z();
		command->m_trail.m_frustum.m[i][3] = context.m_wvpFrustum.row[i].W();
	}
	WaterSceneTask_EndCommand();
}

void WaterSceneTask_AddEndTrail()
{
	WaterSceneTask_BeginCommand()->m_kind = kWaterCommand_EndTrail;
	WaterSceneTask_EndCommand();
}

void WaterSceneTask_WaitRender()
{
	g_WaterSceneTask_RenderDone.Wait();
	WaterScene_UnlockRenderStreams();
}

void WaterSceneTask_WaitTrail()
{
	g_WaterSceneTask_TrailDone.Wait();
	WaterScene_UnlockSimulationStreams();
}

unsigned int WaterSceneTask_ThreadMain(void*)
{
	void* simulationVertices = 0;
	unsigned short* simulationIndices = 0;
	float depthRatio = 0.0f;
	void* renderVertices = 0;
	unsigned short* renderIndices = 0;
	unsigned int index = 0;
	unsigned int simulationVertexCursor = 0;
	unsigned int simulationIndexCursor = 0;
	unsigned int renderVertexCursor = 0;
	unsigned int renderIndexCursor = 0;
	bool exit = false;
	do
	{
		g_WaterSceneTask_Submitted.Wait();
		const WaterSceneCommand* const command = &g_WaterSceneTask_Commands[index];
		switch (command->m_kind)
		{
		case kWaterCommand_BeginRender:
			renderIndices = command->m_streams.m_pIndices;
			renderVertices = command->m_streams.m_pVertices;
			renderVertexCursor = 0;
			renderIndexCursor = 0;
			break;
		case kWaterCommand_DrawRender:
			command->m_pTrail->m_platform.BuildMesh(renderVertexCursor, renderIndexCursor, static_cast<WaterTrailVertex*>(renderVertices), renderIndices);
			break;
		case kWaterCommand_EndRender:
			g_WaterSceneTask_RenderDone.Signal();
			break;
		case kWaterCommand_BeginTrail:
			simulationIndices = command->m_streams.m_pIndices;
			simulationVertices = command->m_streams.m_pVertices;
			depthRatio = command->m_streams.m_depthRatio;
			g_WaterSceneTask_StepBehind = command->m_streams.m_stepBehind;
			simulationVertexCursor = 0;
			simulationIndexCursor = 0;
			break;
		case kWaterCommand_DrawTrail:
		{
			SlSimdMath::SlMatrix4A worldView;
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_worldView.m[0])).Store(worldView.r0);
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_worldView.m[1])).Store(worldView.r1);
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_worldView.m[2])).Store(worldView.r2);
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_worldView.m[3])).Store(worldView.r3);
			SlSimdMath::SlMatrix4A frustum;
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_frustum.m[0])).Store(frustum.r0);
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_frustum.m[1])).Store(frustum.r1);
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_frustum.m[2])).Store(frustum.r2);
			SlSimdMath::SlVec(_mm_loadu_ps(command->m_trail.m_frustum.m[3])).Store(frustum.r3);
			WaterScene_DrawSimulation(command->m_trail.m_pBatch, &simulationIndexCursor, simulationVertices, worldView.AsMatrix4(),
				frustum.AsMatrix4(), depthRatio, &simulationVertexCursor, simulationIndices);
			break;
		}
		case kWaterCommand_EndTrail:
			g_WaterSceneTask_TrailDone.Signal();
			break;
		case kWaterCommand_Exit:
			exit = true;
			break;
		}
		InterlockedIncrement(&g_WaterSceneTask_Done);
		g_WaterSceneTask_FreeSlots.Signal();
		++index;
		if (index >= g_WaterSceneTask_CommandCapacity)
		{
			index = 0;
		}
	} while (!exit);
	return 0;
}
