#include "SeWindowLetterboxWindowTask.h"

#include "SlRender/Common/SlIndexStream.h"
#include "SlRender/Common/SlMaterial2.h"
#include "SlRender/Common/SlPrimitive.h"
#include "SlRender/Common/SlRenderState.h"
#include "SlRender/Common/SlRenderStateManager.h"
#include "SlRender/Common/SlRenderer.h"
#include "SlRender/Common/SlTexture.h"
#include "SlRender/Common/SlVertexDeclaration.h"
#include "SlRender/Common/SlVertexStream.h"
#include "SlRender/PcDx9/SlRenderContext.h"
#include "ATG/SumoLibraries/Sdk/SlRender/Common/SlStreamLock.h"
#include <math.h>
#include "ATG/SumoLibraries/Sdk/SlCore/Common/SlColourStatic.h"
#include "SeRender/Common/SeWindow.h"
#include "SlRender/Common/SlPrimitiveType.h"

// The bars' primitive (a render task): with the quad declaration and material, twelve indices
// (two quads as triangle pairs) and eight vertices of position and colour, the clear colour: the
// top bar from the viewport's top down by the bar's share (the part of the height outside the
// inner height, and two units over), the bottom bar the same up from the bottom.
namespace
{
	struct LetterboxVertex
	{
		float x, y, z;
		float colour[4];
	};
}

// a window's bar: its 16:9 top and height (of a 1000-high screen) and the ones fitted to the
// display; the primitive is made on the render thread

SeWindowLetterboxWindowTask::SeWindowLetterboxWindowTask(float top, float fittedTop, float height, float fittedHeight)
{
	m_top = top;
	m_fittedTop = fittedTop;
	m_height = height;
	m_innerHeight = fittedHeight;
}

SeWindowLetterboxWindowTask::~SeWindowLetterboxWindowTask()
{
}

void SeWindowLetterboxWindowTask::Render(SlRenderContext& context)
{
	if (context.m_pWindow == 0)
	{
		return;
	}
	const SlTexture* const mainWindow = SeWindowManager::ms_pSE_RTTI_SINGLETON->m_pFrameTarget.Get();
	const unsigned int height = mainWindow != 0 ? mainWindow->m_height : 0x2D0;
	const float scale = static_cast<float>(height) / g_MouseRangeY;
	const SlViewport& current = *SlRenderer::GetCurrentViewport(context);
	SlViewport bar = current;
	const unsigned short top = static_cast<unsigned short>(scale * m_top);
	bar.m_y = top;
	bar.m_scissorY = top;
	const unsigned short barHeight = static_cast<unsigned short>(scale * m_height);
	bar.m_height = barHeight;
	bar.m_scissorHeight = barHeight;
	SlRenderer::PushViewport(context, current);
	SlRenderer::SetViewport(context, bar);
	SlRenderState state;
	state.m_bits.m_depthEnable = 0;
	state.m_bits2.m_depthEnable = 0;
	state.m_bits.m_depthWriteEnable = 0;
	state.m_bits2.m_depthWriteEnable = 0;
	state.m_masks[0] = 0xC000000;
	SlRenderStateManager::PushState(context, state, 1);
	if (m_primitive.IsValid())
	{
		m_primitive->Draw(context);
	}
	SlRenderStateManager::PopState(context, 1);
	SlRenderer::PopViewport(context);
}

void SeWindowLetterboxWindowTask::CreatePrimitive_Task(SlRenderContext& context, void*)
{
	float edge = 2.0f / m_innerHeight + (1.0f - m_innerHeight / m_height);
	SlResPtr<SlVertexDeclaration> declaration;
	SlResPtr<SlMaterial2> material;
	SlRenderer_GetQuadResources(declaration, material);
	SlIndexStreamCreationParams indexParams;
	indexParams.indexCount = 12;
	indexParams.dynamic = 0;
	SlResPtr<SlIndexStream> indices = SlIndexStream_Create();
	SlIndexStream* const indexStream = indices.Get();
	indexStream->Create(context, &indexParams);
	SlIndexStreamLockResult indexLock;
	indexLock.indexSize = indexStream->m_indexSize;
	indexStream->m_platform.Lock(context, 0, 0, &indexLock);
	unsigned short* const index = static_cast<unsigned short*>(indexLock.data);
	index[0] = 0;
	index[1] = 1;
	index[2] = 2;
	index[3] = 1;
	index[4] = 2;
	index[5] = 3;
	index[6] = 4;
	index[7] = 5;
	index[8] = 6;
	index[9] = 5;
	index[10] = 6;
	index[11] = 7;
	indexStream->m_platform.Unlock(context);
	SlVertexStreamCreationParams vertexParams;
	vertexParams.vertexCount = 8;
	vertexParams.stride = declaration->GetStreamStride(0);
	vertexParams.dynamic = 0;
	SlResPtr<SlVertexStream> vertices = SlVertexStream_Create();
	SlVertexStream* const vertexStream = vertices.Get();
	vertexStream->Create(context, &vertexParams);
	SlVertexStreamLockResult vertexLock;
	vertexLock.stride = vertexStream->m_stride;
	vertexStream->m_platform.Lock(context, 0, 0, &vertexLock);
	const SlColourfRGBA colour = SlColourStatic<SlColourfRGBA>::BLACK;
	const float topEdge = 1.0f - edge;
	edge = edge - 1.0f;
	LetterboxVertex* const v = static_cast<LetterboxVertex*>(vertexLock.data);
	v[0].x = -1.0f;
	v[0].y = 1.0f;
	v[0].z = 0.0f;
	v[0].colour[0] = colour.m_v[0];
	v[0].colour[1] = colour.m_v[1];
	v[0].colour[2] = colour.m_v[2];
	v[0].colour[3] = colour.m_v[3];
	v[1].x = 1.0f;
	v[1].y = 1.0f;
	v[1].z = 0.0f;
	v[1].colour[0] = colour.m_v[0];
	v[1].colour[1] = colour.m_v[1];
	v[1].colour[2] = colour.m_v[2];
	v[1].colour[3] = colour.m_v[3];
	v[2].x = -1.0f;
	v[2].y = topEdge;
	v[2].z = 0.0f;
	v[2].colour[0] = colour.m_v[0];
	v[2].colour[1] = colour.m_v[1];
	v[2].colour[2] = colour.m_v[2];
	v[2].colour[3] = colour.m_v[3];
	v[3].x = 1.0f;
	v[3].y = topEdge;
	v[3].z = 0.0f;
	v[3].colour[0] = colour.m_v[0];
	v[3].colour[1] = colour.m_v[1];
	v[3].colour[2] = colour.m_v[2];
	v[3].colour[3] = colour.m_v[3];
	v[4].x = -1.0f;
	v[4].y = edge;
	v[4].z = 0.0f;
	v[4].colour[0] = colour.m_v[0];
	v[4].colour[1] = colour.m_v[1];
	v[4].colour[2] = colour.m_v[2];
	v[4].colour[3] = colour.m_v[3];
	v[5].x = 1.0f;
	v[5].y = edge;
	v[5].z = 0.0f;
	v[5].colour[0] = colour.m_v[0];
	v[5].colour[1] = colour.m_v[1];
	v[5].colour[2] = colour.m_v[2];
	v[5].colour[3] = colour.m_v[3];
	v[6].x = -1.0f;
	v[6].y = -1.0f;
	v[6].z = 0.0f;
	v[6].colour[0] = colour.m_v[0];
	v[6].colour[1] = colour.m_v[1];
	v[6].colour[2] = colour.m_v[2];
	v[6].colour[3] = colour.m_v[3];
	v[7].x = 1.0f;
	v[7].y = -1.0f;
	v[7].z = 0.0f;
	v[7].colour[0] = colour.m_v[0];
	v[7].colour[1] = colour.m_v[1];
	v[7].colour[2] = colour.m_v[2];
	v[7].colour[3] = colour.m_v[3];
	vertexStream->m_platform.Unlock(context);
	SlPrimitiveCreationParams params;
	params.m_type = SlPrimitiveType_TriangleList;
	params.m_vertexCount = vertexStream->m_vertexCount;
	params.m_indexCount = indices->m_indexCount;
	params.m_material = material;
	params.m_pass = 0;
	params.m_indices = indices;
	params.m_streams[0] = vertices;
	params.m_declaration = declaration;
	SlResPtr<SlPrimitive> primitive = SlPrimitive_Create();
	primitive->Create(context, &params);
	m_primitive = primitive;
}

void SeWindowLetterboxWindowTask::QueueCreatePrimitive()
{
	SlRenderer::AddRenderTask(this, &SeWindowLetterboxWindowTask::CreatePrimitive_Task, 0, 0);
}
