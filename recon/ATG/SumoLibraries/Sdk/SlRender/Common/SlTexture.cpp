// The 0x20 bytes are a platform (Direct3D) sub-object. That class has no name or header, so
// the two are declared below as plain functions and called explicitly where the member's constructor /
// destructor would be called. The three Release calls and the clearing of three fields in ~SlTexture
// are probably the rest of that member's destructor.
// Descriptive guesses: every m_* field name,
// SlTexturePlatform_Construct / SlRenderDevice_UnregisterResource, SlTexture_Create,
// SlRenderAllocator and g_SlRenderAllocator, g_SlTextureCounter, PlatformUnknown
// and the locals. The reference returned by the create function is most likely a smart-pointer
// class in the original; it is a plain pointer here. SlTextureCreationParams keeps its
// offset names: only the two words (both 0x100, presumably width and height) suggest a meaning.
#include "SlRender/Common/SlTexture.h"
#include "SlMemory/Common/SlMemory.h"

#include "SlSceneManager/Common/SlResPtr.h"
#include "SlTexture.inl"
#include <d3d9.h>
#include <new>

#include "SlInterlocked.h"

// The table of function pointers SlRender allocates and frees through (see SlVertexDeclaration.cpp).
#include "SlRenderAllocator.h"
#include "SlResourceCounter.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"
#include "ATG/SumoLibraries/Sdk/SlRender/PcDx9/SlTexture_Platform.h"
SlResourceCounter g_SlTextureCounter("SlTexture");  // 0x00EBEF24  live SlTexture objects

// 0x00447770: looks the sub-object up in the same map; if it is there, destroys and frees the
// listener object and erases the entry.

SlTextureCreationParams::SlTextureCreationParams()
{
	m_usage = 0;
	m_pool = 1;
	m_width = 0x100;
	m_height = 0x100;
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

// 0x00440DB0 SlTexture::Create is the inline definition in SlTexture.inl (its callers
// inline it; the out-of-line copy is the one emitted where it is not inlined)

SlResPtr<SlTexture> SlTexture_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlTexture), 0x10);
	return SlResPtr<SlTexture>(new (memory) SlTexture());
}
