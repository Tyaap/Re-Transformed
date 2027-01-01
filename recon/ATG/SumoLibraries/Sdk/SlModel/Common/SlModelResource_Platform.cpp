// A loaded stream's buffer pointer holds its data; registering makes the static (managed pool) Direct3D buffer from
// that data, and every part counts as live. A stream outside the managed pool would need its device listener.
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/PcDx9/SlVertexDeclaration_Platform.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlModelResource.h"
#include "SlRender/PcDx9/SlRenderDevice.h"
#include "SlRender/Common/SlResourceCounter.h"
#include "SlSceneManager/Common/SlRayTracedLighting.h"
#include <d3d9.h>

SlResourceCounter g_SlVertexDeclarationCounter("SlVertexDeclaration");  // 0x00EBFFA0
SlResourceCounter g_SlVertexStreamCounter("SlVertexStream");  // 0x00EBFFAC  the vertex streams
SlResourceCounter g_SlIndexStreamCounter("SlIndexStream");  // 0x00EBFFB8  the index streams

void SlModelResource_Platform::Register(SlRenderContext& context)
{
	for (unsigned int i = 0; i < m_numVertexStreams; ++i)
	{
		SlVertexStream_Platform& platform = m_pVertexStreams[i].m_platform;
		InterlockedIncrement(&g_SlVertexStreamCounter.m_count);
		platform.m_pInitialData = platform.m_pVertexBuffer;
		platform.m_pVertexBuffer = 0;
		platform.m_pool = D3DPOOL_MANAGED;
		platform.CreateFromInitialData(context);
		if (platform.m_pool != D3DPOOL_MANAGED)
		{
			SlRenderDevice_AddListener<SlVertexStreamDeviceListener>(&platform, &platform);
		}
	}
	for (unsigned int i = 0; i < m_numDeclarations; ++i)
	{
		InterlockedIncrement(&g_SlVertexDeclarationCounter.m_count);
		m_pDeclarations[i].m_platform.Commit(context);
	}
	if (m_pIndexStream != 0)
	{
		InterlockedIncrement(&g_SlIndexStreamCounter.m_count);
		m_pIndexStream->m_platform.Register(context);
	}
	if (m_pIndexStream2 != 0)
	{
		InterlockedIncrement(&g_SlIndexStreamCounter.m_count);
		m_pIndexStream2->m_platform.Register(context);
	}
}

void SlModelResource_Platform::UnRegister()
{
	SlRayTracedLighting::Forget(m_pResource->m_pMeshes, m_pResource->m_meshCount);  // not in the original
	for (unsigned int i = 0; i < m_numVertexStreams; ++i)
	{
		SlVertexStream_Platform& platform = m_pVertexStreams[i].m_platform;
		InterlockedDecrement(&g_SlVertexStreamCounter.m_count);
		if (platform.m_pool != D3DPOOL_MANAGED)
		{
			SlRenderDevice_RemoveListener(&platform);
		}
		if (platform.m_pVertexBuffer != 0)
		{
			platform.m_pVertexBuffer->Release();
		}
		platform.m_pVertexBuffer = 0;
	}
	for (unsigned int i = 0; i < m_numDeclarations; ++i)
	{
		IDirect3DVertexDeclaration9*& declaration = m_pDeclarations[i].m_platform.m_pDeclaration;
		InterlockedDecrement(&g_SlVertexDeclarationCounter.m_count);
		if (declaration != 0)
		{
			declaration->Release();
			declaration = 0;
		}
	}
	if (m_pIndexStream != 0)
	{
		InterlockedDecrement(&g_SlIndexStreamCounter.m_count);
		m_pIndexStream->m_platform.UnRegister();
	}
	if (m_pIndexStream2 != 0)
	{
		InterlockedDecrement(&g_SlIndexStreamCounter.m_count);
		m_pIndexStream2->m_platform.UnRegister();
	}
}
