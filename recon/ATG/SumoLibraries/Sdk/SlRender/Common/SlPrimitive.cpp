#include "SlRender/Common/SlPrimitive.h"
#include "SlMemory/Common/SlMemory.h"
#include "SlIndexStream.h"
#include "SlMaterial2.h"
#include "SlRender/PcDx9/SlMaterial2_Platform.h"
#include "SlVertexDeclaration.h"
#include "SlVertexStream.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include <d3d9.h>
#include <new>
#include "SlResourceCounter.h"
#include "SlPrimitiveType.h"
#include "SlRenderAllocator.h"
#include "ATG/SumoLibraries/Sdk/SlRender/PcDx9/SlPrimitive_Platform.h"

// A primitive (a model's draw call, SlRender/Common/SlPrimitive.h): its type and ranges, the material
// and its pass, the vertex declaration, up to eight vertex streams, the index stream and the
// platform part (the primitive itself and the primitive count).

SlResourceCounter g_SlPrimitiveCounter("SlPrimitive");  // 0x00EBFF94

// Draw: with a material its pass is set; the declaration's Direct3D declaration is set on the
// device, each stream with a Direct3D buffer is bound from the first vertex at its stride, the
// index buffer is set and then it is drawn indexed or not with the Direct3D type for its type
// (g_PrimitiveTypeToEntry); the material is unset afterwards.
void SlPrimitive::Draw(SlRenderContext& context)
{
	if (m_material.IsValid())
	{
		SlMaterial2_Platform::Set(context, &m_material.Get()->m_platform, m_pass, 0, false);
	}
	context.m_pDevice->SetVertexDeclaration(m_declaration->m_platform.m_pDeclaration);
	for (unsigned int stream = 0; stream < 8; ++stream)
	{
		if (!m_streams[stream].IsValid() || m_streams[stream].Get()->m_platform.m_pVertexBuffer == 0)
		{
			continue;
		}
		SlVertexStream* const vertices = m_streams[stream].Get();
		const unsigned int stride = vertices->m_platform.m_pOwner->m_stride;
		context.m_pDevice->SetStreamSource(stream, vertices->m_platform.m_pVertexBuffer, m_baseVertex * stride, stride);
	}
	if (m_indices.IsValid() && m_indices.Get()->m_platform.m_pIndexBuffer != 0)
	{
		context.m_pDevice->SetIndices(m_indices.Get()->m_platform.m_pIndexBuffer);
	}
	SlPrimitive* const primitive = m_platform.m_pPrimitive;
	if (primitive->m_indices.IsValid())
	{
		context.m_pDevice->DrawIndexedPrimitive(static_cast<D3DPRIMITIVETYPE>(g_PrimitiveTypeToEntry[primitive->m_type]), 0,
			primitive->m_minIndex, primitive->m_vertexCount, primitive->m_startIndex, m_platform.m_primCount);
	}
	else
	{
		context.m_pDevice->DrawPrimitive(static_cast<D3DPRIMITIVETYPE>(g_PrimitiveTypeToEntry[primitive->m_type]), primitive->m_startIndex,
			m_platform.m_primCount);
	}
	if (m_material.IsValid())
	{
		m_material.Get()->Unset(context);
	}
}

// Destroying a primitive: the live primitive count drops and its counted resources go (each
// destroyed and freed when this was the last reference): the index stream, the eight vertex
// streams (last first), the vertex declaration (deleted through the render allocator) and the
// material.
SlPrimitive::~SlPrimitive()
{
	InterlockedDecrement(&g_SlPrimitiveCounter.m_count);
}

// Creating a primitive from its parameters: the type, ranges and pass, the material, the vertex
// declaration, the index stream (without one the index count is the vertex count) and the eight
// vertex streams, each counted reference swapped in; then the primitive count is worked out from
// the index count, as SlPrimitive_Platform::CalcNumPrims does.

void SlPrimitive::Create(SlRenderContext&, SlPrimitiveCreationParams* params)
{
	m_type = params->m_type;
	m_baseVertex = params->m_baseVertex;
	m_minIndex = params->m_minIndex;
	m_vertexCount = params->m_vertexCount;
	m_startIndex = params->m_startIndex;
	m_indexCount = params->m_indexCount;
	m_pass = params->m_pass;
	m_material = params->m_material;
	m_declaration = params->m_declaration;
	m_indices = params->m_indices;
	if (m_indices.Get() == 0)
	{
		m_indexCount = m_vertexCount;
	}
	for (unsigned int stream = 0; stream < 8; ++stream)
	{
		m_streams[stream] = params->m_streams[stream];
	}
	const SlPrimitive* const primitive = m_platform.m_pPrimitive;
	const PrimitiveEntry& entry = g_PrimitiveEntries[g_PrimitiveTypeToEntry[primitive->m_type]];
	m_platform.m_primCount = (primitive->m_indexCount - entry.m_leadingIndices) / entry.m_indicesPerPrimitive;
}

// New creation parameters: a type 3 primitive with empty ranges and no resources (the streams are
// cleared once more after they are built).
SlPrimitiveCreationParams::SlPrimitiveCreationParams()
	: m_type(SlPrimitiveType_TriangleList), m_baseVertex(0), m_minIndex(0), m_vertexCount(0), m_startIndex(0), m_indexCount(0), m_pass(0),
	m_callbackData(0), m_callback(0)
{
	for (unsigned int stream = 0; stream < 8; ++stream)
	{
		m_streams[stream].Reset();
	}
}

// a new primitive (0x5C bytes, 16-byte aligned, from the render allocator) handed back counted
SlResPtr<SlPrimitive> SlPrimitive_Create()
{
	void* const memory = g_SlRenderAllocator.Alloc(sizeof(SlPrimitive), 0x10);
	SlPrimitive* const primitive = new (memory) SlPrimitive();
	return SlResPtr<SlPrimitive>(primitive);
}

SlPrimitiveCreationParams::~SlPrimitiveCreationParams()
{
}

// A new primitive: an uncounted resource of type 3 with empty ranges and no resources, its platform
// part pointing back at it; the live primitive count rises.
SlPrimitive::SlPrimitive()
	: m_type(SlPrimitiveType_TriangleList), m_baseVertex(0), m_minIndex(0), m_vertexCount(0), m_startIndex(0), m_indexCount(0), m_pass(0)
{
	m_platform.m_pPrimitive = this;
	m_platform.m_primCount = 0;
	InterlockedIncrement(&g_SlPrimitiveCounter.m_count);
	for (unsigned int stream = 0; stream < 8; ++stream)
	{
		m_streams[stream].Reset();
	}
}
