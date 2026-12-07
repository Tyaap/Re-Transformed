// End draws it from those buffers: with the primitive's material set (its platform part, the pass,
// the flags), the declaration's Direct3D declaration set on the device (SetVertexDeclaration), then
// the device's DrawIndexedPrimitiveUP with the Direct3D primitive type for the primitive's type, the
// vertex count, the primitive count from the index count (indices per primitive and extra indices),
// 16 or 32 bit indices (2 = 16 bit) and the declaration's stride.
// Begin hands out the two buffers of the primitive.
#include "SlMemory/Common/SlMemory.h"
#include "SlRenderContext.h"
#include "SlRender/Common/SlTempPrimitive.h"
#include <d3d9.h>
#include "SlRender/Common/SlMaterial2.h"
#include "SlMaterial2_Platform.h"
#include "SlRender/Common/SlVertexDeclaration.h"

void SlTempPrimitive_Platform::Begin(SlRenderContext& context, void** vertices, void** indices)
{
	*vertices = m_pVertices;
	*indices = m_pIndices;
}

extern const int g_SlTempPrimitive_D3DPrimitiveType[8] = { 1, 2, 3, 4, 5, 6, 1, 1 };                     // 0x00A62110 (by primitive type)
extern const unsigned int g_SlTempPrimitive_D3DPrimitiveCount[7][2] = { { 0, 0 },{ 1, 0 },{ 2, 0 },{ 1, 1 },{ 3, 0 },{ 1, 2 },{ 1, 2 } }; // 0x00A62130 (indices per primitive, extra indices)

void SlTempPrimitive_Platform::End(SlRenderContext& context)
{
	SlTempPrimitive* const primitive = m_pPrimitive;
	SlMaterial2* const material = primitive->m_material.Get();
	if (material != 0)
	{
		SlMaterial2_Platform::Set(context, &material->m_platform, primitive->m_pass, primitive->m_passArg, false);
	}
	IDirect3DDevice9* const device = context.m_pDevice;
	const SlVertexDeclaration* const declaration = primitive->m_declaration.Get();
	device->SetVertexDeclaration(declaration->m_platform.m_pDeclaration);
	const int type = g_SlTempPrimitive_D3DPrimitiveType[primitive->m_type];
	const unsigned int indices = primitive->m_indexCount;
	const unsigned int primitives = (indices - g_SlTempPrimitive_D3DPrimitiveCount[type][1]) / g_SlTempPrimitive_D3DPrimitiveCount[type][0];
	const D3DFORMAT format = primitive->m_indexSize != 2 ? D3DFMT_INDEX32 : D3DFMT_INDEX16;
	device->DrawIndexedPrimitiveUP(static_cast<D3DPRIMITIVETYPE>(type), 0, primitive->m_vertexCount, primitives, m_pIndices, format, m_pVertices,
		declaration->GetStreamStride(0));
	if (material != 0)
	{
		material->Unset(context);
	}
}
