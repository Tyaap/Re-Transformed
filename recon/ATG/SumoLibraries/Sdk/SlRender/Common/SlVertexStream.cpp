#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlRenderDevice.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include <d3d9.h>
#include <map>
#include <new>
#include "SlRender/Common/SlRenderAllocator.h"
#include "SlRender/Common/SlResourceCounter.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"

// a new vertex stream, counted
SlResPtr<SlVertexStream> SlVertexStream_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlVertexStream), 0x10);
	SlVertexStream* const stream = new (memory) SlVertexStream();
	return SlResPtr<SlVertexStream>(stream);
}

// the device-side half of a stream, listening for device resets
SlVertexStream_Platform::SlVertexStream_Platform(SlVertexStream& owner)
	: m_pOwner(&owner), m_pVertexBuffer(0), m_lockFlags(0), m_pInitialData(0), m_usage(D3DUSAGE_DYNAMIC), m_pool(0)
{
	SlRenderDevice_AddListener<SlVertexStreamDeviceListener>(this, this);
}

SlVertexStream::SlVertexStream()
	: m_vertexCount(0), m_stride(0), m_platform(*this)
{
	InterlockedIncrement(&g_SlVertexStreamCounter.m_count);
}

SlVertexStream::~SlVertexStream()
{
	InterlockedDecrement(&g_SlVertexStreamCounter.m_count);
	SlRenderDevice_UnregisterResource(&m_platform);
	if (m_platform.m_pVertexBuffer != 0)
	{
		m_platform.m_pVertexBuffer->Release();
		m_platform.m_pVertexBuffer = 0;
	}
}

void SlVertexStream::Create(SlRenderContext& context, void* params)
{
	const SlVertexStreamCreationParams* const creation = static_cast<const SlVertexStreamCreationParams*>(params);
	m_vertexCount = creation->vertexCount;
	m_stride = creation->stride;
	m_platform.Create(context, params);
}
