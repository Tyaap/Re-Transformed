// Each display maps to a device (one word per display); the display is cloned onto
// the device in the clone mode unless that is 2 (off). The device maps are plain
// ints here (console SlDisplayDeviceMap).
// The mode's name is descriptive.
#include "SlMemory/Common/SlMemory.h"
#include "SlDisplay.h"
#include <d3d9.h>
#include "SlRenderEventCallback.h"
#include "SlRenderer.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"
#include "SlRender/PcDx9/SlRenderStateManager_Platform.h"
#include "SlRender/PcDx9/SlRenderContext.h"

unsigned int SlDisplay::ms_uDisplayFrameID = 1u;                                 // 0x00BC0D54
int SlDisplay::ms_DisplayDeviceClone = 2;                        // 0x00BC0E14
int SlDisplay::ms_DisplayDeviceMap[2] = { 0, 1 };                                // 0x00BC1318

int SlDisplay::IsDisplayCloned()
{
	return ms_DisplayDeviceClone != 2;
}

void SlDisplay::SetDisplayMap(int display, int device)
{
	ms_DisplayDeviceMap[display] = device;
}

void SlDisplay::SetCloneDisplay(int device)
{
	ms_DisplayDeviceClone = device;
}

void SlDisplay::SetCloneDisplayOff()
{
	ms_DisplayDeviceClone = 2;
}

// the renderer's shutdown task: the platform display's
void SlDisplay::Shutdown(SlRenderContext& context, void* data)
{
	SlDisplay_Platform::ShutdownTask(context, data);
}

// BeginScene / EndScene: the Direct3D device begins / ends its scene and the registered scene
// callbacks are told (with the context and themselves).
void SlDisplay::BeginScene(SlRenderContext& context, void*)
{
	g_SlDisplay_D3DDevice->BeginScene();
	for (ISlRenderEventCallback* callback = SlRenderer::ms_pEventCallbacks[kSlRenderEvent_BeginScene]; callback != 0; callback = callback->m_pNext)
	{
		callback->ExecuteRenderEvent(context, callback);
	}
}

void SlDisplay::EndScene(SlRenderContext& context, void*)
{
	g_SlDisplay_D3DDevice->EndScene();
	for (ISlRenderEventCallback* callback = SlRenderer::ms_pEventCallbacks[kSlRenderEvent_EndScene]; callback != 0; callback = callback->m_pNext)
	{
		callback->ExecuteRenderEvent(context, callback);
	}
}

void SlDisplay::Present(SlRenderContext& context, void* data)
{
	for (ISlRenderEventCallback* callback = SlRenderer::ms_pEventCallbacks[kSlRenderEvent_PrePresent]; callback != 0; callback = callback->m_pNext)
	{
		callback->ExecuteRenderEvent(context, callback);
	}
	SlDisplay_Platform_Present(context, data);
	SlRenderer::InvalidateCurrentRenderTarget(context);
	context.m_stateDepth = 0;
	context.m_pMaterial = 0;
	for (unsigned int i = 0; i < 8; ++i)
	{
		context.m_stageTextures[i] = 0;
	}
	SlRenderStateManager_Platform::SetState(context, context.m_stateStack[context.m_stateDepth].m_block, 1);
	for (ISlRenderEventCallback* callback = SlRenderer::ms_pEventCallbacks[kSlRenderEvent_PostPresent]; callback != 0; callback = callback->m_pNext)
	{
		callback->ExecuteRenderEvent(context, callback);
	}
	if (++ms_uDisplayFrameID == 0)
	{
		ms_uDisplayFrameID = 1;
	}
}
