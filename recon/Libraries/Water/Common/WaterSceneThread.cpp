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

unsigned int WaterSceneTask_Platform_WorkFunc(void*);

SlThread_Platform WaterSceneTask_Platform::sm_tThread;  // 0x00BC1BCC

int WaterSceneTask_Platform::sm_uiJobIndex;  // 0x00E9A940
unsigned int WaterSceneTask_Platform::sm_uiMaxJobCount;  // 0x00E9A944
WaterSceneCommand* WaterSceneTask_Platform::sm_pJobs;  // 0x00E9A948

SlSemaphoreSlow WaterSceneTask_Platform::sm_tJobsPending;  // 0x00EC053C
SlSemaphoreSlow WaterSceneTask_Platform::sm_tJobsFree;  // 0x00EC0548
SlEventSlow WaterSceneTask_Platform::sm_tTrailsBufferLock;  // 0x00EC0554
SlEventSlow WaterSceneTask_Platform::sm_tWatersBufferLock;  // 0x00EC055C
// not in the original: the commands queued and the commands done (WaterSceneTask_WaitIdle)
static volatile long g_WaterSceneTask_Queued = 0;
static volatile long g_WaterSceneTask_Done = 0;

WaterSceneTaskCreationParams_Platform::WaterSceneTaskCreationParams_Platform()
{
	m_pData = 0;
	m_stackSize = 0;
	m_priority = -99999;
	m_pEntry = &WaterSceneTask_Platform_WorkFunc;
	m_pName = "WaterThread";
	m_affinity = 2;
}

void WaterSceneTask_Platform_InitialiseStatic()
{
	WaterSceneTask_Platform::sm_uiMaxJobCount = WaterSceneTask::sm_tParams.m_trailCommands + 2 + WaterSceneTask::sm_tParams.m_waterCommands;
	WaterSceneTask_Platform::sm_pJobs = new WaterSceneCommand[WaterSceneTask_Platform::sm_uiMaxJobCount];
	WaterSceneTask_Platform::sm_tJobsPending.Create(WaterSceneTask_Platform::sm_uiMaxJobCount, 0);
	WaterSceneTask_Platform::sm_tJobsFree.Create(WaterSceneTask_Platform::sm_uiMaxJobCount, WaterSceneTask_Platform::sm_uiMaxJobCount);
	WaterSceneTask_Platform::sm_tTrailsBufferLock.Create();
	WaterSceneTask_Platform::sm_tWatersBufferLock.Create();
	WaterSceneTask_Platform::sm_tThread.m_pEntry = WaterSceneTask::sm_tParams.m_pEntry;
	WaterSceneTask_Platform::sm_uiJobIndex = 0;
	WaterSceneTask_Platform::sm_tThread.m_pData = WaterSceneTask::sm_tParams.m_pData;
	WaterSceneTask_Platform::sm_tThread.Run(WaterSceneTask::sm_tParams);
}

WaterSceneCommand* WaterSceneTask_Platform_OpenJob()
{
	WaterSceneTask_Platform::sm_tJobsFree.Wait();
	return &WaterSceneTask_Platform::sm_pJobs[WaterSceneTask_Platform::sm_uiJobIndex];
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

void WaterSceneTask_Platform_CloseJob()
{
	InterlockedIncrement(&g_WaterSceneTask_Queued);
	WaterSceneTask_Platform::sm_tJobsPending.Signal();
	++WaterSceneTask_Platform::sm_uiJobIndex;
	if (static_cast<unsigned int>(WaterSceneTask_Platform::sm_uiJobIndex) >= WaterSceneTask_Platform::sm_uiMaxJobCount)
	{
		WaterSceneTask_Platform::sm_uiJobIndex = 0;
	}
}

void WaterSceneTask_Platform_StartTrails(SlRenderContext& context)
{
	WaterSceneCommand* const command = WaterSceneTask_Platform_OpenJob();
	command->m_kind = kWaterCommand_StartTrails;
	WaterTrail_Platform_LockBuffers(context, &command->m_streams.m_pVertices, &command->m_streams.m_pIndices);
	WaterSceneTask_Platform_CloseJob();
}

void WaterSceneTask_Platform_Build(SlRenderContext& context, const WaterTrailSceneObject* node)
{
	WaterSceneCommand* const command = WaterSceneTask_Platform_OpenJob();
	command->m_kind = kWaterCommand_BuildTrail;
	SlModelLibrary::SetWorldMatrix(context, node->m_matrix);
	command->m_pTrail = node->m_pTrail;
	WaterSceneTask_Platform_CloseJob();
}

void WaterSceneTask_Platform_EndTrails()
{
	WaterSceneTask_Platform_OpenJob()->m_kind = kWaterCommand_EndTrails;
	WaterSceneTask_Platform_CloseJob();
}

void WaterSceneTask_Platform_StartWaters(SlRenderContext& context, WaterSceneTask* task)
{
	WaterSceneCommand* const command = WaterSceneTask_Platform_OpenJob();
	command->m_kind = kWaterCommand_StartWaters;
	const SlSceneCamera* const sceneCamera = task->GetSceneCamera().Get();
	const SlCamera* const camera = sceneCamera->m_pCamera.Get();
	const float farPlane = camera->m_far;
	command->m_streams.m_depthRatio = farPlane / (camera->m_near - farPlane);
	++SeTickRate::g_statWaterViews;
	Water13Renderable_Platform_LockBuffers(context, &command->m_streams.m_pVertices, &command->m_streams.m_pIndices);
	WaterSceneTask_Platform_CloseJob();
}

void WaterSceneTask_Platform_Build(SlRenderContext& context, const Water13SceneObject* node)
{
	WaterSceneCommand* const command = WaterSceneTask_Platform_OpenJob();
	command->m_kind = kWaterCommand_BuildWater;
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
	WaterSceneTask_Platform_CloseJob();
}

void WaterSceneTask_Platform_EndWaters()
{
	WaterSceneTask_Platform_OpenJob()->m_kind = kWaterCommand_EndWaters;
	WaterSceneTask_Platform_CloseJob();
}

void WaterSceneTask_Platform_WaitForTrails()
{
	WaterSceneTask_Platform::sm_tTrailsBufferLock.Wait();
	WaterTrail_Platform_UnlockBuffers();
}

void WaterSceneTask_Platform_WaitForWaters()
{
	WaterSceneTask_Platform::sm_tWatersBufferLock.Wait();
	Water13Renderable_Platform_UnlockBuffers();
}

unsigned int WaterSceneTask_Platform_WorkFunc(void*)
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
		WaterSceneTask_Platform::sm_tJobsPending.Wait();
		const WaterSceneCommand* const command = &WaterSceneTask_Platform::sm_pJobs[index];
		switch (command->m_kind)
		{
		case kWaterCommand_StartTrails:
			renderIndices = command->m_streams.m_pIndices;
			renderVertices = command->m_streams.m_pVertices;
			renderVertexCursor = 0;
			renderIndexCursor = 0;
			break;
		case kWaterCommand_BuildTrail:
			command->m_pTrail->m_platform.BuildMesh(renderVertexCursor, renderIndexCursor, static_cast<WaterTrailVertex*>(renderVertices), renderIndices);
			break;
		case kWaterCommand_EndTrails:
			WaterSceneTask_Platform::sm_tTrailsBufferLock.Signal();
			break;
		case kWaterCommand_StartWaters:
			simulationIndices = command->m_streams.m_pIndices;
			simulationVertices = command->m_streams.m_pVertices;
			depthRatio = command->m_streams.m_depthRatio;
			simulationVertexCursor = 0;
			simulationIndexCursor = 0;
			break;
		case kWaterCommand_BuildWater:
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
			Water13Renderable_Platform_BuildMesh(command->m_trail.m_pBatch, &simulationIndexCursor, simulationVertices, worldView.AsMatrix4(),
				frustum.AsMatrix4(), depthRatio, &simulationVertexCursor, simulationIndices);
			break;
		}
		case kWaterCommand_EndWaters:
			WaterSceneTask_Platform::sm_tWatersBufferLock.Signal();
			break;
		case kWaterCommand_Exit:
			exit = true;
			break;
		}
		InterlockedIncrement(&g_WaterSceneTask_Done);
		WaterSceneTask_Platform::sm_tJobsFree.Signal();
		++index;
		if (index >= WaterSceneTask_Platform::sm_uiMaxJobCount)
		{
			index = 0;
		}
	} while (!exit);
	return 0;
}
