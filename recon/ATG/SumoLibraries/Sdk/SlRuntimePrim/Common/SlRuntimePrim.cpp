// The runtime primitives' two vertex declarations (position + colour, and position + colour +
// texture coordinate), counted resource pointers released at exit. Names from the original build's
// static members; which is which from the buffers that use them (GetPosColBuffer and GetPosColTexBuffer each read one of them).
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
#include "SlCore/Common/SlDebug.h"
#include "SlRender/PcDx9/SlDisplay_Platform.h"

// The limits: the four sizes are constant data; the two buffer counts are stored at start-up.
// The original's counts presumably came from another file; the counts are set here by a start-up object instead.
SlRuntimePrimPrefs SlRuntimePrim::ms_Prefs = { 30000, 30000, 30000, 30000 };   // 0x00B192C4

namespace
{
	struct PrefsBufferCounts
	{
		PrefsBufferCounts()
		{
			for (int i = 0; i < 2; ++i)
			{
				SlRuntimePrim::ms_Prefs.m_bufferCounts[i] = 1;
			}
		}
	};
}
static PrefsBufferCounts s_prefsBufferCounts;
SlResPtr<SlVertexDeclaration> SlRuntimePrim::ms_pvtxDeclaration_PosCol;      // 0x00BC6974
SlResPtr<SlVertexDeclaration> SlRuntimePrim::ms_pvtxDeclaration_PosColTex;   // 0x00BC693C
// the chain of render buffers the primitives are written to (the original's ms_BufferChain)
SlRenderBufferChain<SlRuntimePrimRenderBuffer> SlRuntimePrim::ms_BufferChain;   // 0x00BC6940
int SlRuntimePrim::ms_bCanSubmit;                                               // 0x00BC6924
// the buffer primitives are going into; 0 once it is full or none could be had
SlRuntimePrimRenderBuffer* SlRuntimePrim::ms_pWriteBuffer;                    // 0x00BC6928
// the same buffer until the end of the frame, when it goes to the render thread
SlRuntimePrimRenderBuffer* SlRuntimePrim::ms_pSubmitBuffer;                   // 0x00BC692C
// the buffer the window is drawing the runtime primitives from (set by its render task)
SlRuntimePrimRenderBuffer* SlRuntimePrim::ms_pReadBuffer;                     // 0x00BC6930
ISlRuntimePrimCallback* SlRuntimePrim::ms_pCallbacks;                         // 0x00BC6934
int SlRuntimePrim::ms_bInitialised;                                             // 0x00BC6938

// the primitive types that are never extended by a later request, by SlPrimitiveType
static const unsigned char s_primitiveTypeCannotExtend[8] = { 0, 0, 1, 0, 1, 1, 0, 1 };   // 0x009F39DC

const unsigned int SlRuntimePrim::ms_uiMaxFramesToBuffer = 3;   // 0x009F39D8

int SlRuntimePrimStreamPair::AllocatePosCol(unsigned int numIndices, unsigned int numVertices,
	unsigned int** outIndices, SlPrimVertex_PosCol** outVertices)
{
	if (m_pIndices != 0 && m_pVertices != 0)
	{
		*outIndices = m_pIndices + m_indexCount;
		*outVertices = static_cast<SlPrimVertex_PosCol*>(m_pVertices) + m_vertexCount;
		m_indexCount += numIndices;
		m_vertexCount += numVertices;
		return 1;
	}
	*outIndices = 0;
	*outVertices = 0;
	return 0;
}

int SlRuntimePrimStreamPair::AllocatePosColTex(unsigned int numIndices, unsigned int numVertices,
	unsigned int** outIndices, SlPrimVertex_PosColTex** outVertices)
{
	if (m_pIndices != 0 && m_pVertices != 0)
	{
		*outIndices = m_pIndices + m_indexCount;
		*outVertices = static_cast<SlPrimVertex_PosColTex*>(m_pVertices) + m_vertexCount;
		m_indexCount += numIndices;
		m_vertexCount += numVertices;
		return 1;
	}
	*outIndices = 0;
	*outVertices = 0;
	return 0;
}

// the frame's writing is over: the buffer to hand to the render thread (0 when none, or when
// nothing may be submitted any more). The callbacks and the buffer's own chain hear of it first.
SlRuntimePrimRenderBuffer* SlRuntimePrim::EndWrite()
{
	SlRuntimePrimRenderBuffer* const buffer = ms_pSubmitBuffer;
	ms_pSubmitBuffer = 0;
	ms_pWriteBuffer = 0;
	if (buffer != 0)
	{
		for (ISlRuntimePrimCallback* callback = ms_pCallbacks; callback != 0; callback = callback->m_pNext)
		{
			callback->cb_EndWrite(buffer->m_index);
		}
		for (ISlRenderBufferCB* next = buffer->m_pNext; next != 0; next = next->m_pNext)
		{
			next->cb_EndWrite(0);
		}
		buffer->cb_EndWrite(0);
		buffer->m_pChain->m_pWriteBuffer = 0;
		buffer->m_writing = 2;
		if (ms_bCanSubmit == 0)
		{
			return 0;
		}
	}
	return buffer;
}

// Start-up and shut-down, both on the render thread.
void SlRuntimePrim::Init()
{
	SlRenderer::QueueFunctionTask(&Init_RT_Task, 0, 0);
}

void SlRuntimePrim::Shutdown()
{
	ms_bCanSubmit = 0;
	EndWrite();
	SlScene_QueuePrimFlush();
	SlRenderer::QueueFunctionTask(&Shutdown_Task, 0, 0);
}

SlRuntimePrimRenderBuffer* SlRuntimePrim::BeginWrite()
{
	if (ms_bCanSubmit == 0 || ms_pSubmitBuffer != 0 || g_SlDisplay_Platform_resetting != 0)
	{
		return 0;
	}
	SlRuntimePrimRenderBuffer* const buffer = static_cast<SlRuntimePrimRenderBuffer*>(ms_BufferChain.BeginWrite());
	ms_pWriteBuffer = buffer;
	ms_pSubmitBuffer = buffer;
	if (buffer == 0)
	{
		return 0;
	}
	if (buffer->m_bLost != 0)
	{
		ms_pWriteBuffer = 0;
		return 0;
	}
	for (ISlRuntimePrimCallback* callback = ms_pCallbacks; callback != 0; callback = callback->m_pNext)
	{
		callback->cb_BeginWrite(buffer->m_index);
	}
	return buffer;
}

// on to the next primitive, growing the pool when it runs out
void SlPrimitivePool::Next()
{
	++m_current;
	if (m_current >= static_cast<int>(m_pPrimitives->size()))
	{
		m_pPrimitives->push_back(new SlRtPrimitive);
		(*m_pPrimitives)[m_pPrimitives->size() - 1]->Reset(false);
	}
}

// Room for numIndices and numVertices in the frame's PosCol streams. The primitive in use is extended
// when it draws the same way, otherwise the next of the pool starts here.
int SlRuntimePrim::GetPosColBuffer(SlMaterial2* material, SlPrimitiveType type, unsigned int numIndices,
	unsigned int numVertices, SlPrimPacket_PosCol& packet, unsigned int sortKey,
	unsigned int poolIndex,
	void (*callback)(const SlPrimitiveCreationParams*, SlRenderContext&, bool),
	void* data)
{
	static int s_warnedIndices;
	static int s_warnedVertices;

	SlRuntimePrimRenderBuffer* buffer = ms_pWriteBuffer;
	if (buffer == 0)
	{
		buffer = BeginWrite();
		if (buffer == 0)
		{
			return 0;
		}
	}
	SlRuntimePrimStreamPair& streams = buffer->m_posCol;
	SlPrimitivePool* const pool = &buffer->m_pools[poolIndex];

	if (streams.m_indexCount + numIndices > ms_Prefs.m_maxPosColIndices)
	{
		if (s_warnedIndices == 0)
		{
			s_warnedIndices = 1;
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlRuntimePrim.cpp", 0x54);
			SlDebugPrintfNoLevel("SePrimManager::GetPosColBuffer Cannot satisfy request for %d Indices, %d / %d indices already in use.\n",
				numIndices, streams.m_indexCount, ms_Prefs.m_maxPosColIndices);
		}
		return 0;
	}
	if (streams.m_vertexCount + numVertices > ms_Prefs.m_maxPosColVertices)
	{
		if (s_warnedVertices == 0)
		{
			s_warnedVertices = 1;
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlRuntimePrim.cpp", 0x5A);
			SlDebugPrintfNoLevel("SePrimManager::GetPosColBuffer Cannot satisfy request for %d Vertices, %d / %d vertices already in use.\n",
				numVertices, streams.m_vertexCount, ms_Prefs.m_maxPosColVertices);
		}
		return 0;
	}

	bool isNew = false;
	SlRtPrimitive* primitive = 0;
	if (pool->m_current != -1)
	{
		primitive = (*pool->m_pPrimitives)[pool->m_current];
	}
	if (primitive == 0 || primitive->m_material.Get() != material || primitive->m_callbackData != data ||
		primitive->m_callback != callback || primitive->m_type != static_cast<unsigned int>(type) ||
		s_primitiveTypeCannotExtend[type] != 0 || primitive->m_declaration.Get() != ms_pvtxDeclaration_PosCol.Get() ||
		primitive->m_sortKey != sortKey)
	{
		isNew = true;
		pool->Next();
		if (pool->m_current == -1)
		{
			return 0;
		}
		primitive = (*pool->m_pPrimitives)[pool->m_current];
		if (primitive == 0)
		{
			return 0;
		}
	}

	packet.m_baseVertex = primitive->m_vertexCount;
	const unsigned int firstVertex = streams.m_vertexCount;
	const unsigned int firstIndex = streams.m_indexCount;
	if (!streams.AllocatePosCol(numIndices, numVertices, &packet.m_pIndices, &packet.m_pVertices))
	{
		return 0;
	}
	if (isNew)
	{
		primitive->m_indices = SlResPtr<SlIndexStream>(streams.m_indexStream);
		primitive->m_streams[0] = SlResPtr<SlVertexStream>(streams.m_vertexStream);
		primitive->m_material = SlResPtr<SlMaterial2>(material);
		primitive->m_baseVertex = firstVertex;
		primitive->m_callbackData = data;
		primitive->m_callback = callback;
		primitive->m_type = type;
		primitive->m_startIndex = firstIndex;
		primitive->m_declaration = SlResPtr<SlVertexDeclaration>(ms_pvtxDeclaration_PosCol);
		primitive->m_sortKey = sortKey;
		primitive->m_indexCount = 0;
		primitive->m_vertexCount = 0;
	}
	primitive->m_indexCount += numIndices;
	primitive->m_vertexCount += numVertices;
	return 1;
}

// Room for numIndices and numVertices in the frame's PosColTex streams. The primitive in use is extended
// when it draws the same way, otherwise the next of the pool starts here.
int SlRuntimePrim::GetPosColTexBuffer(SlMaterial2* material, SlPrimitiveType type, unsigned int numIndices,
	unsigned int numVertices, SlPrimPacket_PosColTex& packet, unsigned int sortKey,
	unsigned int poolIndex,
	void (*callback)(const SlPrimitiveCreationParams*, SlRenderContext&, bool),
	void* data)
{
	static int s_warnedIndices;
	static int s_warnedVertices;

	SlRuntimePrimRenderBuffer* buffer = ms_pWriteBuffer;
	if (buffer == 0)
	{
		buffer = BeginWrite();
		if (buffer == 0)
		{
			return 0;
		}
	}
	SlRuntimePrimStreamPair& streams = buffer->m_posColTex;
	SlPrimitivePool* const pool = &buffer->m_pools[poolIndex];

	if (streams.m_indexCount + numIndices > ms_Prefs.m_maxPosColTexIndices)
	{
		if (s_warnedIndices == 0)
		{
			s_warnedIndices = 1;
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlRuntimePrim.cpp", 0xBE);
			SlDebugPrintfNoLevel("SePrimManager::GetPosColTexBuffer Cannot satisfy request for %d Indices, %d / %d indices already in use.\n",
				numIndices, streams.m_indexCount, ms_Prefs.m_maxPosColTexIndices);
		}
		return 0;
	}
	if (streams.m_vertexCount + numVertices > ms_Prefs.m_maxPosColTexVertices)
	{
		if (s_warnedVertices == 0)
		{
			s_warnedVertices = 1;
			SlDebugPrintfNoLevel("%s(%d)\n", "..\\..\\Common\\SlRuntimePrim.cpp", 0xC4);
			SlDebugPrintfNoLevel("SePrimManager::GetPosColTexBuffer Cannot satisfy request for %d Vertices, %d / %d vertices already in use.\n",
				numVertices, streams.m_vertexCount, ms_Prefs.m_maxPosColTexVertices);
		}
		return 0;
	}

	bool isNew = false;
	SlRtPrimitive* primitive = 0;
	if (pool->m_current != -1)
	{
		primitive = (*pool->m_pPrimitives)[pool->m_current];
	}
	if (primitive == 0 || primitive->m_material.Get() != material || primitive->m_callbackData != data ||
		primitive->m_callback != callback || primitive->m_type != static_cast<unsigned int>(type) ||
		s_primitiveTypeCannotExtend[type] != 0 || primitive->m_declaration.Get() != ms_pvtxDeclaration_PosColTex.Get() ||
		primitive->m_sortKey != sortKey)
	{
		isNew = true;
		pool->Next();
		if (pool->m_current == -1)
		{
			return 0;
		}
		primitive = (*pool->m_pPrimitives)[pool->m_current];
		if (primitive == 0)
		{
			return 0;
		}
	}

	packet.m_baseVertex = primitive->m_vertexCount;
	const unsigned int firstVertex = streams.m_vertexCount;
	const unsigned int firstIndex = streams.m_indexCount;
	if (!streams.AllocatePosColTex(numIndices, numVertices, &packet.m_pIndices, &packet.m_pVertices))
	{
		return 0;
	}
	if (isNew)
	{
		primitive->m_indices = SlResPtr<SlIndexStream>(streams.m_indexStream);
		primitive->m_streams[0] = SlResPtr<SlVertexStream>(streams.m_vertexStream);
		primitive->m_material = SlResPtr<SlMaterial2>(material);
		primitive->m_baseVertex = firstVertex;
		primitive->m_callbackData = data;
		primitive->m_callback = callback;
		primitive->m_type = type;
		primitive->m_startIndex = firstIndex;
		primitive->m_declaration = SlResPtr<SlVertexDeclaration>(ms_pvtxDeclaration_PosColTex);
		primitive->m_sortKey = sortKey;
		primitive->m_indexCount = 0;
		primitive->m_vertexCount = 0;
	}
	primitive->m_indexCount += numIndices;
	primitive->m_vertexCount += numVertices;
	return 1;
}
