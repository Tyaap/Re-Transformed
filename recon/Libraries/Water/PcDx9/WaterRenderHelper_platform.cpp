// Direct3D 9: IDirect3DDevice9::DrawIndexedPrimitive with D3DPT_TRIANGLELIST, no base vertex or
// start index, `count` vertices and count / 3 triangles. The index stream is not used.
#include "SlMemory/Common/SlMemory.h"
#include "WaterRenderHelper_Platform.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include <d3d9.h>

class SlIndexStream;

void WaterRenderHelper_Platform::RenderTriangleList(SlRenderContext& context, unsigned int count, SlIndexStream* stream)
{
	context.m_pDevice->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, count, 0, count / 3);
}
