// Guessed: Lock and Unlock (names), the lock result.
#include "SlRender/Common/SlVertexStream.h"
#include "SlVertexStream_Platform.h"
#include "SlRenderContext.h"
#include "SlRenderDevice.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlCore/Common/SlDebug.h"
#include "SlRenderProbe.h"
#include <d3d9.h>
#include <string.h>

class SlVertexDeclaration;

// a dynamic stream goes in the default pool (locked with DISCARD, or NOOVERWRITE when asked), a
// static one in the managed pool; with initial data the buffer is made and filled at once
void SlVertexStream_Platform::Create(SlRenderContext& context, void* creationParams)
{
	const SlVertexStreamCreationParams* const params = static_cast<const SlVertexStreamCreationParams*>(creationParams);
	const unsigned int lockFlags = params->lockFlags;

	m_usage = (params->dynamic != 0 ? D3DUSAGE_DYNAMIC : 0) | D3DUSAGE_WRITEONLY;
	m_pool = params->dynamic == 0 ? D3DPOOL_MANAGED : D3DPOOL_DEFAULT;

	unsigned int dynamicLockFlags;
	if (params->dynamic == 0)
	{
		dynamicLockFlags = 0;
	}
	else
	{
		dynamicLockFlags = params->noOverwrite != 0 ? D3DLOCK_NOOVERWRITE : D3DLOCK_DISCARD;
	}
	m_lockFlags = dynamicLockFlags | lockFlags | D3DLOCK_NOSYSLOCK;

	if (m_pVertexBuffer == 0)
	{
		if (m_pInitialData != 0)
		{
			CreateFromInitialData(context);
			return;
		}
		if (m_pool == D3DPOOL_DEFAULT && SlDisplay_Platform_SimulatedLoss() != 0)
		{
			return;  // as on a lost device; the listener makes it after the reset
		}
		context.m_pDevice->CreateVertexBuffer(m_pOwner->m_stride * m_pOwner->m_vertexCount, m_usage, 0,
			static_cast<D3DPOOL>(m_pool), &m_pVertexBuffer, 0);
	}
}

// a static (write-only) buffer filled once from m_pInitialData
void SlVertexStream_Platform::CreateFromInitialData(SlRenderContext& context)
{
	m_usage = D3DUSAGE_WRITEONLY;
	context.m_pDevice->CreateVertexBuffer(m_pOwner->m_stride * m_pOwner->m_vertexCount, D3DUSAGE_WRITEONLY, 0,
		static_cast<D3DPOOL>(m_pool), &m_pVertexBuffer, 0);
	void* data;
	m_pVertexBuffer->Lock(0, 0, &data, 0);
	memcpy(data, m_pInitialData, m_pOwner->m_stride * m_pOwner->m_vertexCount);
	m_pVertexBuffer->Unlock();
}

// newMemory: not in the original game. A NOOVERWRITE stream is locked with DISCARD: the driver gives it other memory, and
// the frames the GPU has yet to draw keep what was written for them.
void SlVertexStream_Platform::Lock(SlRenderContext& context, unsigned int offset, unsigned int size, void* lockResult, bool newMemory)
{
	SlVertexStreamLockResult* const result = static_cast<SlVertexStreamLockResult*>(lockResult);
	unsigned int tries = 0;
	result->data = 0;
	// (the original gave no data while the device is lost, and most callers wrote to it anyway. Direct3D's locks work then
	// too, and what a managed-pool buffer is given stays; a default pool buffer may be missing until the reset)
	if (m_pVertexBuffer == 0)
	{
		result->data = m_pool == D3DPOOL_DEFAULT ? SlRenderDevice_GetLostMemory(m_pOwner->m_stride * m_pOwner->m_vertexCount) : 0;
		return;
	}

	void* data = 0;
	do
	{
		if (tries > kMaxLockTries - 1)
		{
			return;
		}
		if ((m_lockFlags & kLockFlag_DeviceLost) != 0)
		{
			m_lockFlags &= ~kLockFlag_DeviceLost;
		}
		const unsigned int lockFlags = newMemory ? (m_lockFlags & ~D3DLOCK_NOOVERWRITE) | D3DLOCK_DISCARD : m_lockFlags;
		m_pVertexBuffer->Lock(offset, size, &data, lockFlags);
		++tries;
		// not in the original game: the render probe counts the locks (SART_RENDER_PROBE)
		SlRenderProbe_Lock(m_pVertexBuffer, lockFlags, size);
	} while (data == 0);

	result->data = data;
	if (tries > 1)
	{
		SlDebugPrintf(SlDebugLevel_Warning, "\tVertex Buffer %08x Locked on #%i try", m_pVertexBuffer, tries);
	}
}

void SlVertexStream_Platform::Unlock(SlRenderContext&)
{
	if (m_pVertexBuffer != 0)
	{
		if (m_pVertexBuffer->Unlock() != 0)
		{
			SlDebugPrintf(SlDebugLevel_Info, "Vertex Stream %08x Failed To Unlock", m_pVertexBuffer);
		}
	}
}

void SlVertexStream_Platform::Set(SlRenderContext& context, unsigned int stream, const SlResPtr<SlVertexDeclaration>&, unsigned int first)
{
	if (m_pVertexBuffer != 0)
	{
		const unsigned int stride = m_pOwner->m_stride;
		context.m_pDevice->SetStreamSource(stream, m_pVertexBuffer, stride * first, stride);
	}
}

// After a device reset: a buffer that is gone is made again (filled from the initial data when
// there is any, empty otherwise)
void SlVertexStreamDeviceListener::OnDeviceReset(SlRenderContext& context)
{
	SlVertexStream_Platform* const platform = m_pOwner;
	if (platform != 0 && platform->m_pVertexBuffer == 0)
	{
		if (platform->m_pInitialData != 0)
		{
			platform->CreateFromInitialData(context);
			return;
		}
		context.m_pDevice->CreateVertexBuffer(platform->m_pOwner->m_stride * platform->m_pOwner->m_vertexCount, platform->m_usage, 0,
			static_cast<D3DPOOL>(platform->m_pool), &platform->m_pVertexBuffer, 0);
	}
}

// When the device is lost: a buffer outside the managed pool is released
void SlVertexStreamDeviceListener::OnDeviceLost(SlRenderContext&)
{
	SlVertexStream_Platform* const platform = m_pOwner;
	if (platform != 0 && platform->m_pool != D3DPOOL_MANAGED)
	{
		if (platform->m_pVertexBuffer != 0)
		{
			platform->m_lockFlags |= SlVertexStream_Platform::kLockFlag_DeviceLost;
			platform->m_pVertexBuffer->Release();
		}
		platform->m_pVertexBuffer = 0;
	}
}
