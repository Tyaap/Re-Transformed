// On PC a constant buffer is plain memory: the platform part points back at the buffer and Lock
// returns its data without touching the render context.
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlConstantBuffer.h"
#include "SlRenderContext.h"
#include <d3d9.h>
#include "SlRender/Common/SlRenderAllocator.h"

float* SlConstantBuffer_Platform::Lock(SlRenderContext& context)
{
	return m_pBuffer->m_pData;
}

void SlConstantBuffer::Initialise(unsigned int reg, unsigned int size, SlConstantBufferDescRef desc)
{
	m_desc = desc;
	m_slot = -1;
	m_size = size;
	m_locked = 0;
	m_pData = static_cast<float*>(g_SlRenderAllocator.Alloc(size, 0x10));
	m_register = reg;
	const SlConstantBufferDesc* const description = m_platform.m_pBuffer->m_desc.m_pDesc;
	m_pRegisters = description != 0 ? description->m_pRegisters : 0;
}
