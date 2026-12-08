// End draws it from those buffers: with the primitive's material set (its platform part, the pass,
// the flags), the declaration's Direct3D declaration set on the device (SetVertexDeclaration), then
// the device's DrawIndexedPrimitiveUP with the Direct3D primitive type for the primitive's type, the
// vertex count, the primitive count from the index count (indices per primitive and extra indices),
// 16 or 32 bit indices (2 = 16 bit) and the declaration's stride.
// Begin hands out the two buffers of the primitive.
#include "SlMemory/Common/SlMemory.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlMaterial2_Platform.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include <d3d9.h>

extern const int g_SlTempPrimitive_D3DPrimitiveType[8] = { 1, 2, 3, 4, 5, 6, 1, 1 };  // 0x00A62110 (by primitive type)
extern const unsigned int g_SlTempPrimitive_D3DPrimitiveCount[7][2] = { { 0, 0 },{ 1, 0 },{ 2, 0 },{ 1, 1 },{ 3, 0 },{ 1, 2 },{ 1, 2 } }; // 0x00A62130 (indices per primitive, extra indices)

void SlTempPrimitive_Platform::Begin(SlRenderContext& context, void** vertices, void** indices)
{
	*vertices = m_pVertices;
	*indices = m_pIndices;
}

void SlTempPrimitive_Platform::End(SlRenderContext& context)
{
	if (m_pPrimitive->m_material.IsValid())
	{
		SlMaterial2_Platform::Set(context, &m_pPrimitive->m_material->m_platform, m_pPrimitive->m_pass, m_pPrimitive->m_passArg, false);
	}
	context.m_pDevice->SetVertexDeclaration(m_pPrimitive->m_declaration->m_platform.m_pDeclaration);
	const int type = g_SlTempPrimitive_D3DPrimitiveType[m_pPrimitive->m_type];
	context.m_pDevice->DrawIndexedPrimitiveUP(static_cast<D3DPRIMITIVETYPE>(type), 0, m_pPrimitive->m_vertexCount,
		(m_pPrimitive->m_indexCount - g_SlTempPrimitive_D3DPrimitiveCount[type][1]) / g_SlTempPrimitive_D3DPrimitiveCount[type][0], m_pIndices,
		m_pPrimitive->m_indexSize != 2 ? D3DFMT_INDEX32 : D3DFMT_INDEX16, m_pVertices, m_pPrimitive->m_declaration->GetStreamStride(0));
	if (m_pPrimitive->m_material.IsValid())
	{
		m_pPrimitive->m_material->Unset(context);
	}
}
