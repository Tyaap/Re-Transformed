// A temporary primitive drawn this frame: by default a list of type 3 with two-component data
//, no material, linked to itself; the live count goes up.
//
// The meaning of the first words is a guess.
#include "SlMemory/Common/SlMemory.h"
#include "SlTempPrimitive.h"
#include "SlThreadScratch.h"
#include "SlCore/PcDx9/SlThread_Platform.h"
#include "SlRender/Common/SlPrimitiveType.h"

SlTempPrimitive::SlTempPrimitive()
{
	m_type = SlPrimitiveType_TriangleList;
	m_vertexCount = 0;
	m_indexCount = 0;
	m_indexSize = 2;
	m_platform.m_pPrimitive = this;
	m_platform.m_pVertices = 0;
	m_platform.m_pIndices = 0;
	InterlockedIncrement(&g_SlTempPrimitiveCounter.m_count);
}

// Create: the primitive takes the creation parameters (the type, the vertex count, the index count, the index size, the material, the vertex declaration) and reserves its vertices and indices in this thread's current temporary buffer (the used sizes from the thread-local array, the current one by index), each 4-byte aligned.

void SlTempPrimitive::Create(SlRenderContext&, SlTempPrimitiveCreationParams& params)
{
	m_type = params.m_type;
	m_vertexCount = params.m_vertexCount;
	m_indexCount = params.m_indexCount;
	m_indexSize = params.m_indexSize;
	m_declaration = params.m_declaration;
	m_material = params.m_material;
	m_pass = params.m_pass;
	m_passArg = params.m_passArg;
	const unsigned int stride = params.m_declaration->GetStreamStride(0);
	char*& top = g_tlsThreadLocalStorage.m_tops[g_tlsThreadLocalStorage.m_current];
	const unsigned int vertices = (reinterpret_cast<unsigned int>(top) + 3) & ~3u;
	top = reinterpret_cast<char*>(((stride * params.m_vertexCount + 3) & ~3u) + vertices);
	m_platform.m_pVertices = reinterpret_cast<void*>(vertices);
	const unsigned int indices = (reinterpret_cast<unsigned int>(top) + 3) & ~3u;
	top = reinterpret_cast<char*>(((params.m_indexSize * params.m_indexCount + 3) & ~3u) + indices);
	m_platform.m_pIndices = reinterpret_cast<void*>(indices);
}
