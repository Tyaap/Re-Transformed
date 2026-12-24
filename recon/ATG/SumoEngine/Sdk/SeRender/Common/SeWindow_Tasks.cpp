#include "SlRender/Common/SlMaterial2.h"
#include "SeWindow.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SeWindowCameraPayload.h"

// the render task: the flag the main render pass reads (it clears every window's targets while it
// is set)
void SeWindowManager::SetPreRenderClearBackBuffer_Task(SlRenderContext&, void* data)
{
	m_bPreClearBackBuffer = *static_cast<const unsigned int*>(data);
}

void SeWindowNode::OnUpdateCameraTask(SlRenderContext&, void* data)
{
	const SeWindowCameraPayload* const payload = static_cast<const SeWindowCameraPayload*>(data);
	SlSimdMath::CopyMatrix(m_viewMatrix, payload->m_matrix);
	m_cameraAspect = payload->m_aspect;
	m_cameraFovY = payload->m_fovY;
	m_cameraNear = payload->m_near;
	m_cameraFar = payload->m_far;
	m_cameraProjection = payload->m_projection;
}

// The render thread's copy of the active list: each task changes it, then releases the
// reference the queuing side took for it.
void SeWindowManager::AddActiveWindowHead_Task(SlRenderContext&, void* window)
{
	if (ms_pActiveRenderTaskWindows != 0)  // not in the original: the test (the list goes when the game closes)
	{
		ms_pActiveRenderTaskWindows->push_front(SePtr<SeWindowNode>(static_cast<SeWindowNode*>(window)));
	}
	static_cast<SeNodeBase*>(window)->Release();
}

void SeWindowManager::AddActiveWindow_Task(SlRenderContext&, void* window)
{
	if (ms_pActiveRenderTaskWindows != 0)  // not in the original: the test (the list goes when the game closes)
	{
		ms_pActiveRenderTaskWindows->push_back(SePtr<SeWindowNode>(static_cast<SeWindowNode*>(window)));
	}
	static_cast<SeNodeBase*>(window)->Release();
}

void SeWindowManager::RemoveActiveWindow_Task(SlRenderContext&, void* window)
{
	if (ms_pActiveRenderTaskWindows != 0)  // not in the original: the test (the list goes when the game closes)
	{
		ms_pActiveRenderTaskWindows->remove(SePtr<SeWindowNode>(static_cast<SeWindowNode*>(window)));
	}
	static_cast<SeNodeBase*>(window)->Release();
}

void SeWindowManager::DestroyActiveWindows_Task(SlRenderContext&, void*)
{
	m_pFrameTarget.Reset();
	m_pFrameTarget2.Reset();
	ms_pDefaultWindow = static_cast<SeWindowNode*>(0);
	ms_pActiveWindow = 0;
	m_pSelectedWindow = static_cast<SeWindowNode*>(0);
	m_pVertexDeclaration.Reset();
	m_pVertexDeclaration_PTC.Reset();
	m_pMaterial.Reset();
	ms_pActiveRenderWindows->clear();
	SeSceneGraphCache_v25::Cache::Reset();
	delete ms_pActiveRenderWindows;
	ms_pActiveRenderTaskWindows->clear();
	delete ms_pActiveRenderTaskWindows;
	ms_pActiveRenderTaskWindows = 0;  // (kept in the original)
	ms_pActiveRenderWindows = 0;
}
