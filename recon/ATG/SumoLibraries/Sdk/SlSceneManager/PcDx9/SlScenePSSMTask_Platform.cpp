#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include "SlScenePSSMTask_Platform.h"
#include "SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlRenderer.h"

void SlScenePSSMTask_Platform::Init(SlRenderContext& context, unsigned int size, unsigned int splits)
{
	const unsigned int height = size * splits;
	SlResPtr<SlTexture>& shadow = m_pTask->m_shadowTexture;
	if (SlRenderer_IsDeferredShading() == 0)
	{
		shadow = SlSceneTaskHelper_Platform::CreateRenderTarget(context, size, height, SlTextureFormat_D24S8, 1, 1);
		m_colourTarget = SlSceneTaskHelper_Platform::CreateRenderTarget(context, size, height, SlTextureFormat_A8R8G8B8, 1, 1);
		m_depthTarget = SlSceneTaskHelper_Platform::CreateRenderTarget(context, size, height, SlTextureFormat_L8, 1, 1);
	}
	else
	{
		shadow = SlSceneTaskHelper_Platform::CreateRenderTarget(context, size, height, SlTextureFormat_INTZ, 1, 1);
		m_depthTarget = SlSceneTaskHelper_Platform::CreateRenderTarget(context, size, height, SlTextureFormat_L8, 1, 1);
	}
}

// the task's colour target: the second depth target for the deferred renderer, else the colour one
void SlScenePSSMTask_Platform::PrepareRender(SlRenderContext&, unsigned int)
{
	if (SlRenderer_IsDeferredShading() == 0)
	{
		m_pTask->m_renderTarget.m_colour[0].m_texture = m_colourTarget;
	}
	else
	{
		m_pTask->m_renderTarget.m_colour[0].m_texture = m_depthTarget;
	}
}
