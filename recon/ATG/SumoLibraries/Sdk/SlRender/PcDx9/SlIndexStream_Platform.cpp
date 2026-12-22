#include "SlRender/Common/SlIndexStream.h"
#include "SlIndexStream_Platform.h"
#include "SlRenderContext.h"
#include "SlRenderDevice.h"
#include "SlRender/Common/SlStreamLock.h"
#include "SlCore/Common/SlDebug.h"
#include "SlRenderProbe.h"
#include <d3d9.h>
#include <string.h>

void SlIndexStream_Platform::Create(SlRenderContext& context, void* creationParams)
{
	const SlIndexStreamCreationParams* const params = static_cast<const SlIndexStreamCreationParams*>(creationParams);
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

	if (m_pIndexBuffer == 0)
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
		const unsigned int indexSize = m_pOwner->m_indexSize;
		context.m_pDevice->CreateIndexBuffer(m_pOwner->m_indexCount * indexSize, m_usage, indexSize != 2 ? D3DFMT_INDEX32 : D3DFMT_INDEX16,
			static_cast<D3DPOOL>(m_pool), &m_pIndexBuffer, 0);
	}
}

// 0x00447600
// newMemory: not in the original game. A NOOVERWRITE stream is locked with DISCARD: the driver gives it other memory, and
// the frames the GPU has yet to draw keep what was written for them.
void SlIndexStream_Platform::Lock(SlRenderContext& context, unsigned int offset, unsigned int size, void* lockResult, bool newMemory)
{
	SlIndexStreamLockResult* const result = static_cast<SlIndexStreamLockResult*>(lockResult);
	unsigned int tries = 0;

	result->indexSize = m_pOwner->m_indexSize;
	result->data = 0;

	// (the original gave no data while the device is lost, and most callers wrote to it anyway. Direct3D's locks work then
	// too, and what a managed-pool buffer is given stays; a default pool buffer may be missing until the reset)
	if (m_pIndexBuffer == 0)
	{
		result->data = m_pool == D3DPOOL_DEFAULT ? SlRenderDevice_GetLostMemory(m_pOwner->m_indexCount * m_pOwner->m_indexSize) : 0;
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
		m_pIndexBuffer->Lock(offset, size, &data, lockFlags);
		++tries;
		// not in the original game: the render probe counts the locks (SART_RENDER_PROBE)
		SlRenderProbe_Lock(m_pIndexBuffer, lockFlags, size);
	} while (data == 0);

	result->data = data;
	if (tries > 1)
	{
		SlDebugPrintf(SlDebugLevel_Warning, "\tIndex Buffer %08x Locked on #%i try", m_pIndexBuffer, tries);
	}
}

void SlIndexStream_Platform::Unlock(SlRenderContext&)
{
	if (m_pIndexBuffer != 0)
	{
		if (m_pIndexBuffer->Unlock() != 0)
		{
			SlDebugPrintf(SlDebugLevel_Info, "Index Buffer %08x Failed To Unlock", m_pIndexBuffer);
		}
	}
}

// a loaded stream: its buffer pointer holds the data, made into a managed-pool buffer
void SlIndexStream_Platform::Register(SlRenderContext& context)
{
	m_pInitialData = m_pIndexBuffer;
	m_pIndexBuffer = 0;
	m_pool = D3DPOOL_MANAGED;
	CreateFromInitialData(context);
	if (m_pool != D3DPOOL_MANAGED)
	{
		SlRenderDevice_AddListener<SlIndexStreamDeviceListener>(this, this);
	}
}

void SlIndexStream_Platform::Set(SlRenderContext& context)
{
	if (m_pIndexBuffer != 0)
	{
		context.m_pDevice->SetIndices(m_pIndexBuffer);
	}
}

void SlIndexStream_Platform::UnRegister()
{
	if (m_pool != D3DPOOL_MANAGED)
	{
		SlRenderDevice_RemoveListener(this);
	}
	if (m_pIndexBuffer != 0)
	{
		m_pIndexBuffer->Release();
	}
	m_pIndexBuffer = 0;
}

// 0x004476F0: a static (managed-pool, write-only) buffer filled once from m_pInitialData.
void SlIndexStream_Platform::CreateFromInitialData(SlRenderContext& context)
{
	if (m_pInitialData != 0)
	{
		m_usage = D3DUSAGE_WRITEONLY;

		context.m_pDevice->CreateIndexBuffer(m_pOwner->m_indexCount * m_pOwner->m_indexSize, D3DUSAGE_WRITEONLY,
			m_pOwner->m_indexSize != 2 ? D3DFMT_INDEX32 : D3DFMT_INDEX16, static_cast<D3DPOOL>(m_pool),
			&m_pIndexBuffer, 0);

		void* data;  // not initialised; the result of Lock is not checked
		m_pIndexBuffer->Lock(0, 0, &data, 0);
		memcpy(data, m_pInitialData, m_pOwner->m_indexSize * m_pOwner->m_indexCount);
		m_pIndexBuffer->Unlock();
	}
}

// After a device reset: a buffer that is gone is made again (filled from the initial data when
// there is any, empty otherwise)
void SlIndexStreamDeviceListener::OnDeviceReset(SlRenderContext& context)
{
	SlIndexStream_Platform* const platform = m_pOwner;
	if (platform != 0 && platform->m_pIndexBuffer == 0)
	{
		if (platform->m_pInitialData != 0)
		{
			platform->CreateFromInitialData(context);
			return;
		}
		const unsigned int indexSize = platform->m_pOwner->m_indexSize;
		context.m_pDevice->CreateIndexBuffer(platform->m_pOwner->m_indexCount * indexSize, platform->m_usage, indexSize != 2 ? D3DFMT_INDEX32 : D3DFMT_INDEX16,
			static_cast<D3DPOOL>(platform->m_pool), &platform->m_pIndexBuffer, 0);
	}
}

// When the device is lost: a buffer outside the managed pool is released
void SlIndexStreamDeviceListener::OnDeviceLost(SlRenderContext&)
{
	SlIndexStream_Platform* const platform = m_pOwner;
	if (platform != 0 && platform->m_pool != D3DPOOL_MANAGED)
	{
		IDirect3DIndexBuffer9* const buffer = platform->m_pIndexBuffer;
		if (buffer != 0)
		{
			platform->m_lockFlags |= SlIndexStream_Platform::kLockFlag_DeviceLost;
			buffer->Release();
		}
		platform->m_pIndexBuffer = 0;
	}
}
