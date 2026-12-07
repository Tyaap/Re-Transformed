// The runtime primitives' render side: their render buffer (SlRuntimePrimRenderBuffer, two
// SlPrimitivePools, each pool's vertex / index stream pairs) and the
// render thread's tasks that set the buffer chain up and tear it down.
#include "SlMemory/Common/SlMemory.h"
#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlMaterial2.h"

#include "SlRender/Common/SlRenderer.h"
#include "SlRuntimePrim.h"
#include "SlRuntimePrim/Common/SlRuntimePrim_RenderTasks.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/Common/SlPrimitive.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlRendererStatics.h"
#include "ATG/SumoLibraries/Sdk/SlRuntimePrim/Common/SlRuntimePrimStreams.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlVertexElement.h"
#include "SlCore/Common/SlDebug.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"

// A pool of runtime primitives (SlPrimitivePool): the list is made by Initialise
// (a std::vector<SlRtPrimitive*>); the first word is
// only ever set here. SlRuntimePrimRenderBuffer builds two (its constructor passes this
// constructor to __vec_new).
SlPrimitivePool::SlPrimitivePool()
{
	m_current = -1;
	m_pPrimitives = 0;
}

// a reset device loses the buffers: the one being drawn from is dropped
void SlRuntimePrimRenderBuffer::cb_Present_DeviceReset(SlRenderContext&)
{
	if (this == SlRuntimePrim::ms_pReadBuffer)
	{
		SlRuntimePrim::ms_pReadBuffer = 0;
		SlDebugPrintf(SlDebugLevel_Info, "Device Reset occurred! RuntimePrims have been discarded.");
	}
}

// Writing ends by giving the device back.
void SlRuntimePrimRenderBuffer::cb_EndWrite(unsigned int)
{
	SlRenderer_LockDevice(0);
}

void SlRuntimePrimStreamPair::Lock(SlRenderContext& context)
{
	if (m_locked == 0)
	{
		m_indexCount = 0;
		m_vertexCount = 0;
		SlIndexStreamLockResult indexLock;
		indexLock.indexSize = m_indexStream->m_indexSize;
		m_indexStream->m_platform.Lock(context, 0, 0, &indexLock);
		SlVertexStreamLockResult vertexLock;
		vertexLock.stride = m_vertexStream->m_stride;
		m_vertexStream->m_platform.Lock(context, 0, 0, &vertexLock);
		m_pIndices = static_cast<unsigned int*>(indexLock.data);
		m_pVertices = vertexLock.data;
		m_locked = 1;
	}
}

void SlRuntimePrimStreamPair::Unlock(SlRenderContext& context)
{
	if (m_locked != 0)
	{
		if (m_pIndices != 0)
		{
			m_indexStream->m_platform.Unlock(context);
		}
		if (m_pVertices != 0)
		{
			m_vertexStream->m_platform.Unlock(context);
		}
		Forget();
	}
}

// the streams' platform parts mark themselves when the device is lost (their OnDeviceLost)
bool SlRuntimePrimStreamPair::IsLost() const
{
	const unsigned int kLock_DeviceLost = 0x40000000;
	const bool indexLost = m_indexStream.Get() != 0 && (m_indexStream->m_platform.m_lockFlags & kLock_DeviceLost) != 0;
	return (m_vertexStream.Get() != 0 && (m_vertexStream->m_platform.m_lockFlags & kLock_DeviceLost) != 0) || indexLost;
}

void SlRuntimePrimStreamPair::Forget()
{
	m_pVertices = 0;
	m_pIndices = 0;
	m_locked = 0;
}

void SlRuntimePrimRenderBuffer::cb_RT_Lock(SlRenderContext& context)
{
	m_bLost = 0;
	m_posCol.Lock(context);
	m_posColTex.Lock(context);
}

void SlRuntimePrimRenderBuffer::cb_RT_Unlock(SlRenderContext& context)
{
	if (m_bLost == 0)
	{
		m_posCol.Unlock(context);
		m_posColTex.Unlock(context);
	}
}

// A vertex stream and an index stream, locked for a frame's writing.
SlRuntimePrimStreamPair::~SlRuntimePrimStreamPair()
{
	m_indexStream.Reset();
	m_vertexStream.Reset();
}

void SlRuntimePrim::Shutdown_Task(SlRenderContext& context, void*)
{
	if (ms_bInitialised != 0)
	{
		ISlRuntimePrimCallback* callback = ms_pCallbacks;
		while (callback != 0)
		{
			ISlRuntimePrimCallback* const next = callback->m_pNext;
			ms_pCallbacks = next;
			callback->cb_Shutdown(context, ms_uiMaxFramesToBuffer);
			callback = next;
		}
		ms_bInitialised = 0;
	}
	ms_pCallbacks = 0;
	ms_BufferChain.Shutdown(context);
	if (ms_BufferChain.m_pStorage != 0)
	{
		delete[] ms_BufferChain.m_pStorage;
		ms_BufferChain.m_pStorage = 0;
	}
	ms_pvtxDeclaration_PosCol.Reset();
	ms_pvtxDeclaration_PosColTex.Reset();
}

void SlRuntimePrimStreamPair::SetVertexStream(SlResPtr<SlVertexStream> stream)
{
	m_vertexStream = stream;
}

void SlRuntimePrimStreamPair::SetIndexStream(SlResPtr<SlIndexStream> stream)
{
	m_indexStream = stream;
}

// every primitive used so far is cleared
void SlPrimitivePool::Reset(bool flag)
{
	for (int i = 0; i <= m_current; ++i)
	{
		(*m_pPrimitives)[i]->Reset(flag);
	}
	m_current = -1;
}

// Writing takes the device, and finds out whether the device was lost since the last frame.
void SlRuntimePrimRenderBuffer::cb_BeginWrite()
{
	SlRenderer_LockDevice(1);
	if (m_posCol.IsLost())
	{
		m_posCol.Forget();
		m_bLost = 1;
	}
	else
	{
		m_bLost = m_bLost != 0;
	}
	if (m_posColTex.IsLost())
	{
		m_posColTex.Forget();
		m_bLost = 1;
	}
	else
	{
		m_bLost = m_bLost != 0;
	}
	for (int i = 0; i < 2; ++i)
	{
		m_pools[i].Reset(true);
	}
}

void SlRuntimePrimRenderBuffer::cb_ReadComplete(SlRenderContext& context)
{
	for (ISlRuntimePrimCallback* callback = SlRuntimePrim::ms_pCallbacks; callback != 0; callback = callback->m_pNext)
	{
		callback->cb_ReadComplete(context, m_index);
	}
	for (int i = 0; i < 2; ++i)
	{
		m_pools[i].Reset(false);
	}
}

// the pool starts with count primitives
void SlPrimitivePool::Initialise(unsigned int count)
{
	m_pPrimitives = new ::std::vector<SlRtPrimitive*>;
	m_pPrimitives->resize(count);
	for (unsigned int i = 0; i != count; ++i)
	{
		(*m_pPrimitives)[i] = new SlRtPrimitive;
		(*m_pPrimitives)[i]->Reset(false);
	}
}

// the pools, and the streams at the sizes of the preferences
void SlRuntimePrimRenderBuffer::cb_Init(SlRenderContext& context, void*)
{
	m_bLost = 0;
	for (unsigned int i = 0; i < 2; ++i)
	{
		m_pools[i].Initialise(SlRuntimePrim::ms_Prefs.m_bufferCounts[i]);
	}

	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = SlRuntimePrim::ms_Prefs.m_maxPosColVertices;
	vertexParams.stride = SlRuntimePrim::ms_pvtxDeclaration_PosCol->GetStreamStride(0);
	SlResPtr<SlVertexStream> vertices = SlVertexStream_Create();
	vertices->Create(context, &vertexParams);
	m_posCol.SetVertexStream(vertices);

	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = SlRuntimePrim::ms_Prefs.m_maxPosColIndices;
	indexParams.indexSize = 4;
	SlResPtr<SlIndexStream> indices = SlIndexStream_Create();
	indices->Create(context, &indexParams);
	m_posCol.SetIndexStream(indices);

	vertexParams.vertexCount = SlRuntimePrim::ms_Prefs.m_maxPosColTexVertices;
	vertexParams.stride = SlRuntimePrim::ms_pvtxDeclaration_PosColTex->GetStreamStride(0);
	vertexParams.dynamic = 1;
	vertices = SlVertexStream_Create();
	vertices->Create(context, &vertexParams);
	m_posColTex.SetVertexStream(vertices);

	// (this index stream is sized with the other format's limit too)
	indexParams.indexCount = SlRuntimePrim::ms_Prefs.m_maxPosColIndices;
	indexParams.dynamic = 1;
	indices = SlIndexStream_Create();
	indices->Create(context, &indexParams);
	m_posColTex.SetIndexStream(indices);
}

SlPrimitivePool::~SlPrimitivePool()
{
	if (m_pPrimitives != 0)
	{
		for (unsigned int i = 0; i < m_pPrimitives->size(); ++i)
		{
			delete (*m_pPrimitives)[i];
		}
		m_pPrimitives->clear();
		delete m_pPrimitives;
	}
}

SlRuntimePrimRenderBuffer::SlRuntimePrimRenderBuffer()
{
}

SlRuntimePrimRenderBuffer::~SlRuntimePrimRenderBuffer()
{
}

void SlRuntimePrim::Init_RT_Task(SlRenderContext& context, void*)
{
	ms_pvtxDeclaration_PosCol = SlVertexDeclaration_Create();
	SlVertexElement* elements = ms_pvtxDeclaration_PosCol->SetNumElements(context, 2);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position, 0);
	elements[1].Set(0, 0xC, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour, 0);
	ms_pvtxDeclaration_PosCol->Create(context);

	ms_pvtxDeclaration_PosColTex = SlVertexDeclaration_Create();
	elements = ms_pvtxDeclaration_PosColTex->SetNumElements(context, 3);
	elements[0].Set(0, 0, SlVertexElementType_Float, 3, SlVertexElementUsage_Position, 0);
	elements[1].Set(0, 0xC, SlVertexElementType_UByteN, 4, SlVertexElementUsage_Colour, 0);
	elements[2].Set(0, 0x10, SlVertexElementType_Float, 2, SlVertexElementUsage_TexCoord, 0);
	ms_pvtxDeclaration_PosColTex->Create(context);

	ms_BufferChain.Init(context, ms_uiMaxFramesToBuffer, 0, SlThBlockingBitDoler::kMode_Default);
	ms_bInitialised = 1;
	for (ISlRuntimePrimCallback* callback = ms_pCallbacks; callback != 0; callback = callback->m_pNext)
	{
		callback->cb_Init(context, ms_uiMaxFramesToBuffer);
	}
	ms_bCanSubmit = 1;
}
