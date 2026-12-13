#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlScenePSSMTask.h"
#include "SlScenePSSMTask_Platform.h"
#include "SlSceneTaskHelper_Platform.h"
#include "SlRender/Common/SlTexture.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include <d3d9.h>

namespace
{
	bool Made(const SlResPtr<SlTexture>& texture)
	{
		return texture.Get() != 0 && texture.Get()->m_platform.m_p2D != 0;
	}
}

unsigned int SlScenePSSMTask_Platform::Init(SlRenderContext& context, unsigned int size, unsigned int columns, unsigned int rows)
{
	// not in the original: the size the device's largest texture allows for the grid
	D3DCAPS9 caps;
	unsigned int most = 4096;
	if (context.m_pDevice != 0 && SUCCEEDED(context.m_pDevice->GetDeviceCaps(&caps)))
	{
		const unsigned int across = caps.MaxTextureWidth / columns;
		const unsigned int down = caps.MaxTextureHeight / rows;
		most = across < down ? across : down;
	}
	while (size > most && size > 64)
	{
		size /= 2;
	}
	SlResPtr<SlTexture>& shadow = m_pTask->m_shadowTexture;
	// not in the original: half the size again while the textures can't be made (out of memory)
	for (;;)
	{
		const unsigned int width = size * columns;
		const unsigned int height = size * rows;
		bool made;
		if (SlRenderer_IsDeferredShading() == 0)
		{
			shadow = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_D24S8, 1, 1);
			m_colourTarget = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_A8R8G8B8, 1, 1);
			m_depthTarget = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_L8, 1, 1);
			made = Made(shadow) && Made(m_colourTarget) && Made(m_depthTarget);
		}
		else
		{
			shadow = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_INTZ, 1, 1);
			m_depthTarget = SlSceneTaskHelper_Platform::CreateRenderTarget(context, width, height, SlTextureFormat_L8, 1, 1);
			made = Made(shadow) && Made(m_depthTarget);
		}
		if (made || size <= 256)
		{
			return size;
		}
		shadow = static_cast<SlTexture*>(0);
		m_colourTarget = static_cast<SlTexture*>(0);
		m_depthTarget = static_cast<SlTexture*>(0);
		size /= 2;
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
