#include "SlRender/Common/SlRenderTarget.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlTexture.h"

SlRenderTarget::ColourTargetInfo::ColourTargetInfo() : m_flags(2), m_mipLevel(0), m_face(0)
{
}

// a viewport and scissor covering a whole texture
void SlViewport_SetFromTexture(const SlResPtr<SlTexture>* texture, SlViewport* viewport)
{
	int width;
	int height;
	(*texture)->m_platform.GetSize(&width, &height);
	viewport->m_minZ = 0.0f;
	viewport->m_maxZ = 1.0f;
	viewport->m_x = 0;
	viewport->m_y = 0;
	viewport->m_scissorX = 0;
	viewport->m_scissorY = 0;
	viewport->m_width = static_cast<unsigned short>(width);
	viewport->m_height = static_cast<unsigned short>(height);
	viewport->m_scissorWidth = static_cast<unsigned short>(width);
	viewport->m_scissorHeight = static_cast<unsigned short>(height);
}
