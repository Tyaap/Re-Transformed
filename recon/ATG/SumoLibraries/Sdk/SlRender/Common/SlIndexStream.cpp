#include "SlRender/Common/SlIndexStream.h"
#include "SlVertexDeclaration.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlVertexStream.h"
#include "SlRender/PcDx9/SlRenderDevice.h"
#include "SlSceneManager/Common/SlResPtr.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include <d3d9.h>
#include <map>
#include "SlRenderAllocator.h"
#include "SlResourceCounter.h"
#include "SlRender/PcDx9/SlTexture_Platform.h"

SlRenderDevice* g_SlRenderDevice;                                         // 0x00E9905C

// the device-side half of a stream, listening for device resets
SlIndexStream_Platform::SlIndexStream_Platform(SlIndexStream& owner)
	: m_pOwner(&owner), m_pIndexBuffer(0), m_lockFlags(0), m_pInitialData(0), m_usage(D3DUSAGE_DYNAMIC), m_pool(0)
{
	SlRenderDevice_AddListener<SlIndexStreamDeviceListener>(this, this);
}

SlIndexStream::SlIndexStream()
	: m_indexCount(0), m_indexSize(2), m_platform(*this)
{
	InterlockedIncrement(&g_SlIndexStreamCounter.m_count);
}

SlIndexStream::~SlIndexStream()
{
	InterlockedDecrement(&g_SlIndexStreamCounter.m_count);
	SlRenderDevice_UnregisterResource(&m_platform);
	if (m_platform.m_pIndexBuffer != 0)
	{
		m_platform.m_pIndexBuffer->Release();
		m_platform.m_pIndexBuffer = 0;
	}
}

void SlIndexStream::Create(SlRenderContext& context, void* params)
{
	const SlIndexStreamCreationParams* const creation = static_cast<const SlIndexStreamCreationParams*>(params);
	m_indexCount = creation->indexCount;
	m_indexSize = creation->indexSize;
	m_platform.Create(context, params);
}

// a new index stream, counted
SlResPtr<SlIndexStream> SlIndexStream_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlIndexStream), 0x10);
	SlIndexStream* const stream = new (memory) SlIndexStream();
	return SlResPtr<SlIndexStream>(stream);
}
