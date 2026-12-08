#include "SlTexture.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "SlTexture.inl"
#include "SlInterlocked.h"
#include "SlRenderAllocator.h"
#include "SlResourceCounter.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include <d3d9.h>
#include <new>

SlResourceCounter g_SlTextureCounter("SlTexture");  // 0x00EBEF24  live SlTexture objects

SlTextureCreationParams::SlTextureCreationParams()
{
	m_usage = 0;
	m_pool = 1;
	m_width = 256;
	m_height = 256;
	m_depth = 1;
	m_format = 1;
	m_arraySize = 1;
	m_renderTarget = 0;
	m_ownsSurface = 0;
	m_cubeMap = 0;
	m_compressed = 0;
	m_creationFlags = 0;
}

// 0x00440CA0
SlTexture::SlTexture()
{
	m_width = 0;
	m_height = 0;
	m_depth = 0;
	m_format = 0;
	m_arraySize = 0;
	m_cubeMap = 0;
	SlTexturePlatform_Construct(&m_platform, this);
	InterlockedIncrement(&g_SlTextureCounter.m_count);
}

// 0x00440CF0
SlTexture::~SlTexture()
{
	InterlockedDecrement(&g_SlTextureCounter.m_count);

	SlRenderDevice_UnregisterResource(&m_platform);
	if (m_platform.m_pTexture != 0)
	{
		m_platform.m_pTexture->Release();
	}
	m_platform.m_pTexture = 0;
	if (m_platform.m_pSurface != 0)
	{
		m_platform.m_pSurface->Release();
	}
	m_platform.m_pSurface = 0;
	if (m_platform.m_pSurfaceC != 0)
	{
		m_platform.m_pSurfaceC->Release();
	}
	m_platform.m_pSurfaceC = 0;
}

// SlTexture's scalar deleting destructor: the references that drop the last count call it with 0 and free the memory
// through the render allocator themselves
void* __fastcall SlTexture_DeletingDestructor(SlTexture* texture, int, unsigned int flags)
{
	InterlockedDecrement(&g_SlTextureCounter.m_count);
	SlRenderDevice_UnregisterResource(&texture->m_platform);
	if (texture->m_platform.m_pTexture != 0)
	{
		texture->m_platform.m_pTexture->Release();
	}
	texture->m_platform.m_pTexture = 0;
	if (texture->m_platform.m_pSurface != 0)
	{
		texture->m_platform.m_pSurface->Release();
	}
	texture->m_platform.m_pSurface = 0;
	if (texture->m_platform.m_pSurfaceC != 0)
	{
		texture->m_platform.m_pSurfaceC->Release();
	}
	texture->m_platform.m_pSurfaceC = 0;
	if ((flags & 1) != 0)
	{
		operator delete(texture);
	}
	return texture;
}

SlResPtr<SlTexture> SlTexture_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlTexture), 16);
	return SlResPtr<SlTexture>(new (memory) SlTexture());
}
